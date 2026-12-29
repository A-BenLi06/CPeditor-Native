import Foundation

struct FilenameRule: Codable, Equatable {
    private static let maximumComponentBytes = 255
    var pattern = ""
    var format = "$1"

    private func expression() -> NSRegularExpression? {
        guard !pattern.isEmpty, !format.isEmpty,
              let regex = try? NSRegularExpression(pattern: pattern) else { return nil }
        var characters = format.makeIterator()
        while let character = characters.next() {
            guard character == "$" else { continue }
            guard let token = characters.next() else { return nil }
            if token == "$" { continue }
            guard token.isASCII, let group = token.wholeNumberValue,
                  group <= regex.numberOfCaptureGroups else { return nil }
        }
        return regex
    }

    var isValid: Bool { pattern.isEmpty || expression() != nil }

    func suggestion(for title: String, fileExtension: String) -> String? {
        guard let regex = expression() else { return nil }
        let deadline = ContinuousClock.now + .milliseconds(100)
        var match: NSTextCheckingResult?
        regex.enumerateMatches(in: title, options: .reportProgress, range: NSRange(title.startIndex..., in: title)) { result, _, stop in
            if let result { match = result }
            if result != nil || ContinuousClock.now >= deadline { stop.pointee = true }
        }
        guard let match else { return nil }
        let source = title as NSString
        var stem = ""
        var characters = format.makeIterator()
        while let character = characters.next() {
            if character == "$", let token = characters.next() {
                if let group = token.wholeNumberValue {
                    let range = match.range(at: group)
                    if range.location != NSNotFound { stem += source.substring(with: range) }
                } else {
                    stem.append("$")
                }
            } else {
                stem.append(character)
            }
            guard stem.utf8.count <= Self.maximumComponentBytes else { return nil }
        }
        guard !stem.isEmpty, stem.first != ".", stem.first != " ", stem.last != ".", stem.last != " ",
              !stem.unicodeScalars.contains(where: { "<>:\"/\\|?*".unicodeScalars.contains($0) }),
              !stem.unicodeScalars.contains(where: { $0.value < 32 }) else { return nil }
        let base = stem.prefix(while: { $0 != "." }).uppercased()
        guard !["CON", "PRN", "AUX", "NUL"].contains(base) else { return nil }
        if base.count == 4, base.hasPrefix("COM") || base.hasPrefix("LPT"),
           let digit = base.last, "123456789¹²³".contains(digit) { return nil }
        let suffix = fileExtension.isEmpty ? "" : "." + fileExtension
        let name = stem.hasSuffix(suffix) ? stem : stem + suffix
        return name.utf8.count <= Self.maximumComponentBytes ? name : nil
    }
}
