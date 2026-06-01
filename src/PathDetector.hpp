#pragma once

#include <string_view>

#include "PathKind.hpp"

namespace transpath {

// 경로 문자열을 PathKind 로 분류한다. OS 비의존 순수 함수.
struct PathDetector {
    static PathKind detect(std::string_view input);
};

} // namespace transpath
