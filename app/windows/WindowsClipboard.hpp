#pragma once

#include "IClipboard.hpp"

namespace transpath {

// Win32 Clipboard API 기반 구현 (CF_UNICODETEXT, UTF-8 <-> UTF-16 변환).
class WindowsClipboard : public IClipboard {
public:
    std::optional<std::string> read() override;
    bool write(std::string_view text) override;
};

} // namespace transpath
