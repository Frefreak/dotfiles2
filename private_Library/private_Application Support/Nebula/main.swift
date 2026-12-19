import AppKit
import MetalKit

final class Renderer: NSObject, MTKViewDelegate {
    let device: MTLDevice
    let queue: MTLCommandQueue
    let pipeline: MTLRenderPipelineState
    let photo: MTLTexture
    let start = CACurrentMediaTime()

    init(device: MTLDevice, resources: URL) throws {
        self.device = device
        guard let queue = device.makeCommandQueue() else {
            throw CocoaError(.featureUnsupported)
        }
        self.queue = queue
        let source = try String(
            contentsOf: resources.appendingPathComponent("Cloud.metal"),
            encoding: .utf8
        )
        let library = try device.makeLibrary(source: source, options: nil)
        let spec = MTLRenderPipelineDescriptor()
        spec.vertexFunction = library.makeFunction(name: "fullscreen")
        spec.fragmentFunction = library.makeFunction(name: "nebula")
        spec.colorAttachments[0].pixelFormat = .bgra8Unorm
        pipeline = try device.makeRenderPipelineState(descriptor: spec)
        photo = try MTKTextureLoader(device: device).newTexture(
            URL: resources.appendingPathComponent("Nebula.png"),
            options: [.SRGB: false]
        )
    }

    func mtkView(_ view: MTKView, drawableSizeWillChange size: CGSize) {}

    func draw(in view: MTKView) {
        guard let buffer = queue.makeCommandBuffer(),
              let pass = view.currentRenderPassDescriptor,
              let drawable = view.currentDrawable,
              let encoder = buffer.makeRenderCommandEncoder(descriptor: pass)
        else { return }

        let size = view.drawableSize
        var frame = SIMD3<Float>(
            Float(size.width), Float(size.height),
            Float(CACurrentMediaTime() - start)
        )
        encoder.setRenderPipelineState(pipeline)
        encoder.setFragmentTexture(photo, index: 0)
        encoder.setFragmentBytes(&frame, length: MemoryLayout.size(ofValue: frame),
                                 index: 0)
        encoder.drawPrimitives(type: .triangle, vertexStart: 0, vertexCount: 3)
        encoder.endEncoding()
        buffer.present(drawable)
        buffer.commit()
    }
}

@MainActor
final class Desktop: NSObject, NSApplicationDelegate, NSWindowDelegate {
    let renderer: Renderer
    var windows: [NSWindow] = []
    var sleeping = false
    var locked = false

    init(renderer: Renderer) {
        self.renderer = renderer
    }

    func applicationDidFinishLaunching(_ notification: Notification) {
        let workspace = NSWorkspace.shared.notificationCenter
        workspace.addObserver(self, selector: #selector(sleep(_:)),
                              name: NSWorkspace.screensDidSleepNotification,
                              object: nil)
        workspace.addObserver(self, selector: #selector(wake(_:)),
                              name: NSWorkspace.screensDidWakeNotification,
                              object: nil)
        let center = DistributedNotificationCenter.default()
        center.addObserver(self, selector: #selector(lock(_:)),
                           name: .init("com.apple.screenIsLocked"), object: nil)
        center.addObserver(self, selector: #selector(unlock(_:)),
                           name: .init("com.apple.screenIsUnlocked"), object: nil)
        rebuild()
    }

    func applicationDidChangeScreenParameters(_ notification: Notification) {
        rebuild()
    }

    func rebuild() {
        for window in windows { window.orderOut(nil) }
        windows = NSScreen.screens.map { screen in
            let window = NSWindow(contentRect: screen.frame,
                                  styleMask: .borderless,
                                  backing: .buffered, defer: false)
            window.level = .init(
                Int(CGWindowLevelForKey(.desktopWindow)) + 1
            )
            window.collectionBehavior = [.canJoinAllSpaces, .stationary,
                                         .ignoresCycle]
            window.ignoresMouseEvents = true
            window.hasShadow = false
            window.delegate = self
            let view = MTKView(frame: window.contentLayoutRect,
                               device: renderer.device)
            view.preferredFramesPerSecond = 30
            view.isPaused = true
            view.delegate = renderer
            window.contentView = view
            window.orderFrontRegardless()
            return window
        }
        updatePlayback()
    }

    func windowDidChangeOcclusionState(_ notification: Notification) {
        updatePlayback()
    }

    @objc func sleep(_ notification: Notification) {
        sleeping = true
        updatePlayback()
    }

    @objc func wake(_ notification: Notification) {
        sleeping = false
        updatePlayback()
    }

    @objc func lock(_ notification: Notification) {
        locked = true
        updatePlayback()
    }

    @objc func unlock(_ notification: Notification) {
        locked = false
        updatePlayback()
    }

    func updatePlayback() {
        for window in windows {
            let view = window.contentView as? MTKView
            view?.isPaused = sleeping || locked ||
                !window.occlusionState.contains(.visible)
        }
    }
}

guard let device = MTLCreateSystemDefaultDevice(),
      let resources = Bundle.main.resourceURL else {
    fatalError("Nebula requires Metal and its bundled resources")
}
let renderer = try Renderer(device: device, resources: resources)
MainActor.assumeIsolated {
    let app = NSApplication.shared
    app.setActivationPolicy(.accessory)
    let desktop = Desktop(renderer: renderer)
    app.delegate = desktop
    withExtendedLifetime(desktop) { app.run() }
}
