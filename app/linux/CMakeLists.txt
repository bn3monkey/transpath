# transpath 실행 파일 (Linux) — main + xclip/xsel/wl-clipboard 위임 구현
add_executable(transpath
    main.cpp
    LinuxClipboard.cpp
)

target_link_libraries(transpath PRIVATE transpath_core)

# 산출물을 배포 디렉토리 bin/linux/<arch> 로 적재
set_target_properties(transpath PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/bin/linux/${CMAKE_SYSTEM_PROCESSOR}"
)
