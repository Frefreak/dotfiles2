import MetalKit
import ScreenSaver

@objc(NebulaEclipseView)
final class EclipseView: ScreenSaverView {
    private let renderer: Renderer
    private let canvas: MTKView
    private let time = NSTextField(labelWithString: "")
    private let date = NSTextField(labelWithString: "")
    private var minute: Int?

    override init?(frame: NSRect, isPreview: Bool) {
        guard let device = MTLCreateSystemDefaultDevice(),
              let resources = Bundle(for: EclipseView.self).resourceURL
        else { return nil }
        do {
            renderer = try Renderer(device: device, resources: resources,
                                    fragment: "eclipse")
        } catch {
            NSLog("Nebula Eclipse: %@", String(describing: error))
            return nil
        }
        canvas = MTKView(frame: .zero, device: device)
        super.init(frame: frame, isPreview: isPreview)
        animationTimeInterval = 1.0 / 30
        canvas.isPaused = true
        canvas.delegate = renderer
        addSubview(canvas)
        for label in [time, date] {
            label.alignment = .center
            label.textColor = .white
            addSubview(label)
        }
        updateClock()
    }

    required init?(coder: NSCoder) { nil }

    override func layout() {
        super.layout()
        canvas.frame = bounds
        let unit = min(bounds.width, bounds.height)
        guard unit > 0 else { return }
        time.font = .monospacedDigitSystemFont(ofSize: unit * 0.072,
                                               weight: .light)
        date.font = .systemFont(ofSize: unit * 0.017, weight: .medium)
        date.textColor = .init(white: 0.9, alpha: 0.85)
        for label in [time, date] {
            let offset = label === time ? 0.016 : -0.043
            let height = label.intrinsicContentSize.height
            let y = bounds.midY + (isFlipped ? -offset : offset) * unit
            label.frame = NSRect(x: 0, y: y - height / 2,
                                 width: bounds.width, height: height)
        }
    }

    private func updateClock() {
        let now = Date()
        let current = Int(now.timeIntervalSince1970 / 60)
        guard current != minute else { return }
        minute = current
        let format = DateFormatter()
        format.locale = Locale(identifier: "en_US_POSIX")
        format.dateFormat = "HH:mm"
        time.stringValue = format.string(from: now)
        format.dateFormat = "EEE  ·  dd MMM"
        date.stringValue = format.string(from: now).uppercased()
    }

    override func animateOneFrame() {
        updateClock()
        canvas.draw()
    }
}
