# transpath_core — 플랫폼 비의존 순수 코어 (경로 탐지/변환 + CLI 로직)
add_library(transpath_core STATIC
    PathDetector.cpp
    PathConverter.cpp
    TranspathService.cpp
    cli.cpp
)

target_include_directories(transpath_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_features(transpath_core PUBLIC cxx_std_17)
