#include "WindowsClipboard.hpp"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <cstring>

namespace transpath {

namespace {
std::string wideToUtf8(const wchar_t* w) {
    if (!w) return {};
    const int len = WideCharToMultiByte(CP_UTF8, 0, w, -1, nullptr, 0, nullptr, nullptr);
    if (len <= 1) return {};  // len 은 널 종료 포함 길이
    std::string s(static_cast<size_t>(len - 1), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w, -1, s.data(), len, nullptr, nullptr);
    return s;
}

std::wstring utf8ToWide(std::string_view s) {
    if (s.empty()) return {};
    const int len = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
    if (len <= 0) return {};
    std::wstring w(static_cast<size_t>(len), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), w.data(), len);
    return w;
}
} // namespace

std::optional<std::string> WindowsClipboard::read() {
    if (!OpenClipboard(nullptr)) return std::nullopt;

    std::optional<std::string> result;
    if (HANDLE h = GetClipboardData(CF_UNICODETEXT)) {
        if (const auto* p = static_cast<const wchar_t*>(GlobalLock(h))) {
            result = wideToUtf8(p);
            GlobalUnlock(h);
        }
    }
    CloseClipboard();
    return result;
}

bool WindowsClipboard::write(std::string_view text) {
    const std::wstring w = utf8ToWide(text);
    if (!OpenClipboard(nullptr)) return false;

    EmptyClipboard();
    const size_t bytes = (w.size() + 1) * sizeof(wchar_t);
    bool ok = false;
    if (HGLOBAL hg = GlobalAlloc(GMEM_MOVEABLE, bytes)) {
        if (void* dst = GlobalLock(hg)) {
            std::memcpy(dst, w.c_str(), bytes);
            GlobalUnlock(hg);
            if (SetClipboardData(CF_UNICODETEXT, hg)) {
                ok = true;  // 성공 시 소유권이 시스템으로 넘어감 — GlobalFree 금지.
            } else {
                GlobalFree(hg);
            }
        } else {
            GlobalFree(hg);
        }
    }
    CloseClipboard();
    return ok;
}

} // namespace transpath
