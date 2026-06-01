#pragma once

#include <optional>
#include <string>
#include <string_view>

namespace transpath {

// 클립보드 추상화. 코어는 이 인터페이스로만 클립보드를 안다.
// 실제 구현(Win32 / xclip 등)은 app/<os> 계층에 두고 main()이 주입한다.
struct IClipboard {
    virtual ~IClipboard() = default;
    // 클립보드 텍스트(UTF-8). 접근 실패 시 nullopt.
    virtual std::optional<std::string> read() = 0;
    // 텍스트(UTF-8)를 클립보드에 쓴다. 성공 시 true.
    virtual bool write(std::string_view text) = 0;
};

} // namespace transpath
