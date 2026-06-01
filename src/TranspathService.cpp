#include "TranspathService.hpp"

#include "PathConverter.hpp"

namespace transpath {

namespace {
constexpr auto npos = std::string_view::npos;

std::string_view trim(std::string_view s) {
    constexpr const char* ws = " \t\r\n";
    const auto b = s.find_first_not_of(ws);
    if (b == npos) return {};
    const auto e = s.find_last_not_of(ws);
    return s.substr(b, e - b + 1);
}
} // namespace

std::optional<std::string> TranspathService::convert(Direction dir, std::string_view input) {
    const std::string_view t = trim(input);
    if (t.empty()) return std::nullopt;
    return dir == Direction::ToLinux ? PathConverter::toLinux(t) : PathConverter::toWindows(t);
}

TranspathService::ClipResult TranspathService::convertClipboard(Direction dir) {
    const auto raw = clip_.read();
    if (!raw) return {ClipStatus::ClipboardError, "", ""};

    std::string original(trim(*raw));
    const auto conv = convert(dir, original);
    if (!conv) return {ClipStatus::InvalidContent, original, ""};

    if (!clip_.write(*conv)) return {ClipStatus::ClipboardError, original, *conv};
    return {ClipStatus::Converted, original, *conv};
}

} // namespace transpath
