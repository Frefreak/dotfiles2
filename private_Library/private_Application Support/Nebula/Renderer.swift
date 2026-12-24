import AppKit
import MetalKit

final class Renderer: NSObject, MTKViewDelegate {
    let device: MTLDevice
    let queue: MTLCommandQueue
    let pipeline: MTLRenderPipelineState
    let photo: MTLTexture
    let start = CACurrentMediaTime()

    init(device: MTLDevice, resources: URL, fragment: String = "nebula") throws {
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
        spec.fragmentFunction = library.makeFunction(name: fragment)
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
