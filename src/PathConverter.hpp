#pragma once

#include <optional>
#include <string>
#include <string_view>

namespace transpath {

// 경로 문자열의 양방향 변환. OS 비의존 순수 함수.
//  - 변환 불가 시 std::nullopt 반환 (예: /usr/local 같은 드라이브 없는 POSIX 절대경로 -> Windows).
//  - 이미 목표 형식이면 입력을 그대로 돌려준다 (멱등).
struct PathConverter {
    // Windows / 상대 경로 -> Bash(POSIX) 경로. 이미 POSIX면 그대로.
    static std::optional<std::string> toLinux(std::string_view input);
    // Bash(POSIX) / 상대 경로 -> Windows 경로. 이미 Windows면 그대로.
    static std::optional<std::string> toWindows(std::string_view input);
};

} // namespace transpath
