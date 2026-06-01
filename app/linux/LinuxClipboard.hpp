#pragma once

#include "IClipboard.hpp"

namespace transpath {

// Linux 클립보드 구현. 런타임에 wl-copy/wl-paste -> xclip -> xsel 순으로 탐색해
// 서브프로세스로 위임한다. 셋 다 없으면 read/write 가 실패(=클립보드 접근 실패)한다.
class LinuxClipboard : public IClipboard {
public:
    std::optional<std::string> read() override;
    bool write(std::string_view text) override;
};

} // namespace transpath
