#pragma once
#include <icu.h>
#include <algorithm>
#include <memory>
#include <optional>
#include <string>
#include <string_view>

#pragma comment(lib, "icuin.lib")

namespace cpn::windows {
// Match the title once. Only the template becomes the filename, never the unmatched text.
class FilenameRule {
    static constexpr size_t max_component_units = 255;
    static constexpr int32_t match_step_limit = 100;
    std::u16string input_;
    std::unique_ptr<URegularExpression, decltype(&uregex_close)> regex_{nullptr, &uregex_close};
    std::wstring format_;

public:
    FilenameRule(std::wstring_view pattern, std::wstring_view format) : format_(format) {
        if (pattern.empty() || format.empty()) return;
        std::u16string expression(pattern.begin(), pattern.end());
        UErrorCode status = U_ZERO_ERROR;
        regex_.reset(uregex_open(expression.data(), static_cast<int32_t>(expression.size()), 0, nullptr, &status));
        if (U_FAILURE(status)) { regex_.reset(); return; }
        uregex_setTimeLimit(regex_.get(), match_step_limit, &status);
        auto const groups = uregex_groupCount(regex_.get(), &status);
        if (U_FAILURE(status)) { regex_.reset(); return; }
        for (size_t i = 0; i < format.size(); ++i) {
            if (format[i] != L'$') continue;
            ++i;
            if (i == format.size()) {
                regex_.reset();
                return;
            }
            auto const token = format[i];
            if (token != L'$' && (token < L'0' || token > L'9' || token - L'0' > groups)) {
                regex_.reset();
                return;
            }
        }
    }

    bool valid() const { return regex_ != nullptr; }

    std::optional<std::wstring> suggest(std::wstring_view title, std::wstring_view extension) {
        if (!valid()) return {};
        input_.assign(title.begin(), title.end());
        UErrorCode status = U_ZERO_ERROR;
        uregex_setText(regex_.get(), input_.data(), static_cast<int32_t>(input_.size()), &status);
        if (!uregex_find(regex_.get(), 0, &status) || U_FAILURE(status)) return {};
        std::wstring stem;
        for (size_t i = 0; i < format_.size(); ++i) {
            if (format_[i] != L'$') {
                stem += format_[i];
            } else if (format_[i + 1] == L'$') {
                stem += L'$';
                ++i;
            } else {
                ++i;
                auto const group = format_[i] - L'0';
                auto const first = uregex_start(regex_.get(), group, &status);
                auto const last = uregex_end(regex_.get(), group, &status);
                if (U_FAILURE(status)) return {};
                if (first >= 0) stem += title.substr(first, last - first);
            }
            if (stem.size() > max_component_units) return {};
        }
        if (stem.empty() || stem.front() == L'.' || stem.front() == L' ' || stem.back() == L'.' ||
            stem.back() == L' ' || stem.find_first_of(L"<>:\"/\\|?*") != std::wstring::npos ||
            std::any_of(stem.begin(), stem.end(), [](wchar_t c) { return c < 32; })) return {};
        auto base = stem.substr(0, stem.find(L'.'));
        for (auto& c : base) if (c >= L'a' && c <= L'z') c -= L'a' - L'A';
        if (base == L"CON" || base == L"PRN" || base == L"AUX" || base == L"NUL" ||
            (base.size() == 4 && (base.starts_with(L"COM") || base.starts_with(L"LPT")) &&
             std::wstring_view{L"123456789¹²³"}.find(base.back()) != std::wstring_view::npos)) return {};
        if (!stem.ends_with(extension)) stem += extension;
        if (stem.size() > max_component_units) return {};
        return stem;
    }
};
}
