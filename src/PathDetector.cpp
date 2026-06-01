#include "PathDetector.hpp"

namespace transpath {

namespace {
constexpr auto npos = std::string_view::npos;

bool isAlpha(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}
} // namespace

PathKind PathDetector::detect(std::string_view s) {
    if (s.empty()) return PathKind::Unknown;
    // 단일 경로 한 줄만 취급한다. 줄바꿈이 섞이면 경로로 보지 않는다.
    if (s.find('\n') != npos || s.find('\r') != npos) return PathKind::Unknown;

    // UNC: \\server\share
    if (s.size() >= 2 && s[0] == '\\' && s[1] == '\\') return PathKind::WindowsUNC;

    // Windows 절대경로: X: 뒤에 구분자 또는 문자열 끝 (드라이브 루트 C: 포함)
    if (s.size() >= 2 && isAlpha(s[0]) && s[1] == ':') {
        if (s.size() == 2 || s[2] == '\\' || s[2] == '/') return PathKind::WindowsAbsolute;
    }

    if (s[0] == '/') {
        // WSL 드라이브 마운트: /mnt/<letter> 뒤에 '/' 또는 끝
        if (s.size() >= 6 && s.substr(0, 5) == "/mnt/" && isAlpha(s[5]) &&
            (s.size() == 6 || s[6] == '/')) {
            return PathKind::PosixDriveWsl;
        }
        // MSYS 드라이브 마운트: /<letter> 뒤에 '/' 또는 끝  (ADR-2: 단일 문자 첫 세그먼트는 드라이브로 우선 해석)
        if (s.size() >= 2 && isAlpha(s[1]) && (s.size() == 2 || s[2] == '/')) {
            return PathKind::PosixDriveMsys;
        }
        return PathKind::PosixAbsolute;
    }

    return PathKind::Relative;
}

} // namespace transpath
