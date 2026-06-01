#include "PathConverter.hpp"

#include <cctype>

#include "PathDetector.hpp"

namespace transpath {

namespace {
std::string replaceChar(std::string_view s, char from, char to) {
    std::string r(s);
    for (char& c : r) {
        if (c == from) c = to;
    }
    return r;
}

char toLower(char c) { return static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }
char toUpper(char c) { return static_cast<char>(std::toupper(static_cast<unsigned char>(c))); }
} // namespace

std::optional<std::string> PathConverter::toLinux(std::string_view s) {
    switch (PathDetector::detect(s)) {
        case PathKind::WindowsAbsolute: {
            // C:\Users\me -> /c/Users/me  (드라이브 소문자, '\' -> '/')
            std::string r = "/";
            r += toLower(s[0]);
            r += replaceChar(s.substr(2), '\\', '/');
            return r;
        }
        case PathKind::WindowsUNC:
            // \\srv\share -> //srv/share
            return replaceChar(s, '\\', '/');
        case PathKind::Relative:
            return replaceChar(s, '\\', '/');
        case PathKind::PosixDriveMsys:
        case PathKind::PosixDriveWsl:
        case PathKind::PosixAbsolute:
            // 이미 Bash 경로 — 그대로 둔다 (요구사항: 이미 linux면 그대로).
            return std::string(s);
        case PathKind::Unknown:
        default:
            return std::nullopt;
    }
}

std::optional<std::string> PathConverter::toWindows(std::string_view s) {
    switch (PathDetector::detect(s)) {
        case PathKind::PosixDriveMsys: {
            // /c/Users/me -> C:\Users\me
            std::string r;
            r += toUpper(s[1]);
            r += ':';
            r += replaceChar(s.substr(2), '/', '\\');
            return r;
        }
        case PathKind::PosixDriveWsl: {
            // /mnt/c/Users/me -> C:\Users\me   (인덱스 5 = 드라이브 문자, 6부터 나머지)
            std::string r;
            r += toUpper(s[5]);
            r += ':';
            r += replaceChar(s.substr(6), '/', '\\');
            return r;
        }
        case PathKind::Relative:
            return replaceChar(s, '/', '\\');
        case PathKind::WindowsAbsolute:
        case PathKind::WindowsUNC:
            // 이미 Windows 경로 — 그대로 둔다.
            return std::string(s);
        case PathKind::PosixAbsolute:  // 대응 드라이브 없음 -> 변환 불가
        case PathKind::Unknown:
        default:
            return std::nullopt;
    }
}

} // namespace transpath
