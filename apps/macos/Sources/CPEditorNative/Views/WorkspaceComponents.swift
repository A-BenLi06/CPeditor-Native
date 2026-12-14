import AppKit
import SwiftUI
import NativeCoreBridge

enum VerdictTone: Sendable {
    case passed, error, warning, running, cancelled, neutral

    // Match WinUI MainWindow::VerdictBrush in both appearances.
    var color: Color {
        let rgb: (light: Int, dark: Int)
        switch self {
        case .passed: rgb = (0x0F7B0F, 0x6CCB5F)
        case .error: rgb = (0xC42B1C, 0xFF99A4)
        case .warning: rgb = (0x9D5D00, 0xFCE100)
        case .running: rgb = (0x005FB8, 0x60CDFF)
        case .cancelled: rgb = (0x646464, 0xAFAFAF)
        case .neutral: rgb = (0x5F5F5F, 0xB4B4B4)
        }
        return Color(nsColor: NSColor(name: nil) { appearance in
            let value = appearance.bestMatch(from: [.darkAqua, .aqua]) == .darkAqua ? rgb.dark : rgb.light
            return NSColor(srgbRed: CGFloat(value >> 16) / 255,
                           green: CGFloat((value >> 8) & 255) / 255,
                           blue: CGFloat(value & 255) / 255, alpha: 1)
        })
    }
}

struct VerdictDescriptor: Sendable {
    let label: String
    let symbol: String
    let tone: VerdictTone

    static func forVerdict(_ verdict: String) -> Self {
        switch verdict {
        case "AC", "Accepted":
            return Self(label: verdict, symbol: "checkmark.circle.fill", tone: .passed)
        case "WA", "WrongAnswer":
            return Self(label: verdict, symbol: "xmark.circle.fill", tone: .error)
        case "TLE":
            return Self(label: verdict, symbol: "clock.badge.exclamationmark", tone: .warning)
        case "OLE":
            return Self(label: verdict, symbol: "doc.badge.ellipsis", tone: .warning)
        case "RE":
            return Self(label: verdict, symbol: "exclamationmark.octagon.fill", tone: .warning)
        case "CE":
            return Self(label: L10n.string("verdict_ce"), symbol: "hammer.fill", tone: .error)
        case "CheckerError", "InfrastructureError":
            return Self(label: verdict, symbol: "wrench.and.screwdriver.fill", tone: .warning)
        case "Cancelled":
            return Self(label: verdict, symbol: "slash.circle", tone: .cancelled)
        case "Unchecked":
            return Self(label: verdict, symbol: "minus.circle", tone: .neutral)
        default:
            return Self(label: verdict, symbol: "questionmark.circle", tone: .neutral)
        }
    }

    static func summary(for result: BatchResult) -> Self {
        if result.buildOutcome == "Cancelled" {
            return .forVerdict("Cancelled")
        }
        if result.buildOutcome != "Succeeded" && result.buildOutcome != "NotRequired" {
            return .forVerdict("CE")
        }
        if result.tests.isEmpty {
            if result.buildOutcome == "Succeeded" && result.build != nil {
                return Self(label: L10n.string("verdict_compiled"), symbol: "checkmark.circle.fill", tone: .passed)
            }
            return .forVerdict("Unchecked")
        }
        if result.tests.allSatisfy({ $0.verdict == "AC" }) {
            return .forVerdict("AC")
        }
        if let priority = ["CheckerError", "RE", "TLE", "OLE", "WA", "Cancelled", "Unchecked"]
            .first(where: { candidate in result.tests.contains { $0.verdict == candidate } }) {
            return .forVerdict(priority)
        }
        return .forVerdict(result.tests[0].verdict)
    }
}

struct InlineStatusText: View {
    let label: String
    let tone: VerdictTone

    init(_ label: String, tone: VerdictTone) {
        self.label = label
        self.tone = tone
    }

    init(_ descriptor: VerdictDescriptor) {
        self.init(descriptor.label, tone: descriptor.tone)
    }

    var body: some View {
        Text(label)
            .font(.system(size: 12))
            .foregroundStyle(tone.color)
            .lineLimit(1)
    }
}

enum NoticeKind {
    case info
    case warning
    case error

    var symbol: String {
        switch self {
        case .info: return "info.circle.fill"
        case .warning: return "exclamationmark.triangle.fill"
        case .error: return "xmark.octagon.fill"
        }
    }

    var color: Color {
        switch self {
        case .info: return .accentColor
        case .warning: return .orange
        case .error: return .red
        }
    }
}

struct NoticeBannerView<Actions: View>: View {
    let kind: NoticeKind
    let message: String
    private let actions: Actions

    init(kind: NoticeKind, message: String, @ViewBuilder actions: () -> Actions) {
        self.kind = kind
        self.message = message
        self.actions = actions()
    }

    var body: some View {
        HStack(alignment: .center, spacing: 8) {
            Image(systemName: kind.symbol)
                .foregroundStyle(kind.color)
                .font(.callout)
            Text(message)
                .font(.caption)
                .foregroundStyle(.primary)
                .textSelection(.enabled)
                .frame(maxWidth: .infinity, alignment: .leading)
            actions
        }
        .padding(.horizontal, 12)
        .padding(.vertical, 7)
        .background(kind.color.opacity(0.10))
        .overlay(alignment: .bottom) {
            Divider()
        }
    }
}

extension NoticeBannerView where Actions == EmptyView {
    init(kind: NoticeKind, message: String) {
        self.init(kind: kind, message: message) { EmptyView() }
    }
}

struct PanelIconHoverChrome: ViewModifier {
    let size: CGFloat
    let cornerRadius: CGFloat
    let isEnabled: Bool
    @State private var isHovering = false

    func body(content: Content) -> some View {
        content
            .frame(width: size, height: size)
            .background {
                if isHovering && isEnabled {
                    RoundedRectangle(cornerRadius: cornerRadius, style: .continuous)
                        .fill(Color.primary.opacity(0.08))
                }
            }
            .contentShape(RoundedRectangle(cornerRadius: cornerRadius, style: .continuous))
            .onHover { isHovering = $0 }
    }
}

extension View {
    func panelIconHoverChrome(size: CGFloat = 24, cornerRadius: CGFloat = 5, enabled: Bool = true) -> some View {
        modifier(PanelIconHoverChrome(size: size, cornerRadius: cornerRadius, isEnabled: enabled))
    }
}

struct PanelIconButton: View {
    let systemImage: String
    let helpKey: String
    var accessibilityKey: String? = nil
    var tint: Color? = nil
    var size: CGFloat = 22
    var cornerRadius: CGFloat = 6
    var font: Font = .system(size: 11.5, weight: .medium)
    var isDisabled = false
    let action: () -> Void

    var body: some View {
        Button(action: action) {
            Image(systemName: systemImage)
                .font(font)
                .foregroundStyle(isDisabled ? AnyShapeStyle(.quaternary) : AnyShapeStyle(tint ?? .secondary))
                .panelIconHoverChrome(size: size, cornerRadius: cornerRadius, enabled: !isDisabled)
        }
        .buttonStyle(.plain)
        .disabled(isDisabled)
        .help(L10n.string(helpKey))
        .accessibilityLabel(L10n.string(accessibilityKey ?? helpKey))
    }
}

struct CopyTextButton: View {
    let text: String

    var body: some View {
        Button {
            NSPasteboard.general.clearContents()
            NSPasteboard.general.setString(text, forType: .string)
        } label: {
            Image(systemName: "doc.on.doc")
                .font(.caption2)
                .foregroundStyle(text.isEmpty ? AnyShapeStyle(.quaternary) : AnyShapeStyle(.secondary))
                .panelIconHoverChrome(size: 18, cornerRadius: 4, enabled: !text.isEmpty)
        }
        .buttonStyle(.plain)
        .disabled(text.isEmpty)
        .help(L10n.string("copy_clipboard"))
    }
}

enum PanelSurfaceStyle {
    static let cornerRadius: CGFloat = 7
    static let cellHeaderHeight: CGFloat = 26
    static let cellHeaderBackground = Color.primary.opacity(0.035)
    static let hairlineBorder = Color(nsColor: .separatorColor).opacity(0.55)
}

extension View {
    func panelSurfaceWell(borderColor: Color? = nil) -> some View {
        let shape = RoundedRectangle(cornerRadius: PanelSurfaceStyle.cornerRadius, style: .continuous)
        return self
            .background(Color(nsColor: .textBackgroundColor))
            .clipShape(shape)
            .overlay(shape.strokeBorder(borderColor ?? PanelSurfaceStyle.hairlineBorder, lineWidth: 1))
    }
}

struct PanelCellHeaderBar<Trailing: View>: View {
    let title: String?
    let byteCount: UInt64?
    var trailingSubtitle: String? = nil
    var tint: Color? = nil
    private let trailing: Trailing

    init(
        title: String?,
        byteCount: UInt64? = nil,
        trailingSubtitle: String? = nil,
        tint: Color? = nil,
        @ViewBuilder trailing: () -> Trailing
    ) {
        self.title = title
        self.byteCount = byteCount
        self.trailingSubtitle = trailingSubtitle
        self.tint = tint
        self.trailing = trailing()
    }

    var body: some View {
        VStack(spacing: 0) {
            HStack(spacing: 5) {
                if let title {
                    Text(title)
                        .font(.caption.weight(.medium))
                        .foregroundStyle(.secondary)
                        .lineLimit(1)
                }
                if let byteCount {
                    Text(String(format: L10n.string("bytes_count_format"), byteCount))
                        .font(.caption2.monospacedDigit())
                        .foregroundStyle(.tertiary)
                        .fixedSize()
                }
                if let trailingSubtitle, !trailingSubtitle.isEmpty {
                    Text("·")
                        .font(.caption2)
                        .foregroundStyle(.tertiary)
                    Text(trailingSubtitle)
                        .font(.caption2)
                        .foregroundStyle(.secondary)
                        .lineLimit(1)
                        .truncationMode(.tail)
                        .layoutPriority(-1)
                }
                Spacer(minLength: 4)
                trailing
            }
            .padding(.horizontal, 9)
            .frame(height: PanelSurfaceStyle.cellHeaderHeight)
            .background(tint ?? PanelSurfaceStyle.cellHeaderBackground)

            Divider().opacity(0.6)
        }
    }
}

struct PanelBytesContent: View {
    let displayText: String
    let byteCount: UInt64
    var verticalPadding: CGFloat = 6

    var body: some View {
        Group {
            if byteCount == 0 {
                Text(L10n.string("empty_bytes"))
                    .font(.caption.italic())
                    .foregroundStyle(.tertiary)
            } else {
                Text(displayText)
                    .font(.system(.callout, design: .monospaced))
                    .textSelection(.enabled)
                    .fixedSize(horizontal: false, vertical: true)
            }
        }
        .frame(maxWidth: .infinity, alignment: .leading)
        .padding(.horizontal, 10)
        .padding(.vertical, verticalPadding)
    }
}

struct CodeBlockBox: View {
    let title: String?
    let displayText: String
    let byteCount: UInt64
    var trailingSubtitle: String? = nil
    var borderColor: Color? = nil
    var isBinaryPreview = false
    var binaryPreviewShownBytes = 0
    var contentHeight: CGFloat? = nil
    var headerTint: Color? = nil
    var bodyTint: Color? = nil

    var body: some View {
        VStack(alignment: .leading, spacing: 4) {
            VStack(alignment: .leading, spacing: 0) {
                if title != nil || trailingSubtitle != nil {
                    PanelCellHeaderBar(
                        title: title,
                        byteCount: byteCount,
                        trailingSubtitle: trailingSubtitle,
                        tint: headerTint
                    ) {
                        CopyTextButton(text: displayText)
                    }
                }
                Group {
                    if let contentHeight {
                        ScrollView { content }
                            .frame(height: contentHeight)
                    } else {
                        content
                    }
                }
                .background(bodyTint ?? Color.clear)
            }
            .panelSurfaceWell(borderColor: borderColor)

            if isBinaryPreview {
                Text(String(format: L10n.string("output_binary_preview"), binaryPreviewShownBytes, byteCount))
                    .font(.caption2)
                    .foregroundStyle(.secondary)
            }
        }
    }

    private var content: some View {
        PanelBytesContent(displayText: displayText, byteCount: byteCount, verticalPadding: 6)
    }

}
