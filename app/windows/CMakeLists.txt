# transpath 실행 파일 (Windows) — main + Win32 클립보드 구현
add_executable(transpath
    main.cpp
    WindowsClipboard.cpp
)

target_link_libraries(transpath PRIVATE transpath_core)

# 산출물을 배포 디렉토리 bin/windows/<arch> 로 적재
set_target_properties(transpath PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/bin/windows/${CMAKE_SYSTEM_PROCESSOR}"
)
