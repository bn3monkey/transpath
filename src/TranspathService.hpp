#pragma once

#include <optional>
#include <string>
#include <string_view>

#include "IClipboard.hpp"

namespace transpath {

enum class Direction { ToLinux, ToWindows };

// 변환 오케스트레이션: 입력 trim + PathConverter 호출 + 클립보드 입출력.
class TranspathService {
public:
    explicit TranspathService(IClipboard& clip) : clip_(clip) {}

    // 순수 변환(클립보드 미사용). 입력을 trim 한 뒤 변환한다.
    // nullopt = 변환 불가(빈/여러 줄 입력, 드라이브 없는 POSIX 절대경로의 Windows 변환 등).
    static std::optional<std::string> convert(Direction dir, std::string_view input);

    enum class ClipStatus {
        Converted,       // 변환 성공 (클립보드 되쓰기 완료)
        InvalidContent,  // 내용이 변환 불가 -> "Invalid clipboard"
        ClipboardError   // 클립보드 읽기/쓰기 자체 실패
    };
    struct ClipResult {
        ClipStatus status;
        std::string original;
        std::string converted;
    };

    // 클립보드를 읽어 변환하고 결과를 다시 클립보드에 쓴다.
    ClipResult convertClipboard(Direction dir);

private:
    IClipboard& clip_;
};

} // namespace transpath
