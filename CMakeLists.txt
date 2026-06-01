cmake_minimum_required(VERSION 3.20)
project(transpath CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 플랫폼 비의존 코어 (항상 빌드)
add_subdirectory(src)

# 실행 파일: 빌드 환경에 따라 OS별 app 선택
if(WIN32)
    add_subdirectory(app/windows)
else()
    add_subdirectory(app/linux)
endif()

# 테스트 (기본 ON, 네트워크 없는 환경에서는 -DTRANSPATH_BUILD_TESTS=OFF 로 끌 수 있음)
option(TRANSPATH_BUILD_TESTS "Build tests" ON)
if(TRANSPATH_BUILD_TESTS)
    enable_testing()

    # GoogleTest — git 대신 URL(tarball) 다운로드(git 불필요).
    # build.sh 가 PATH 를 sanitize 하여 git 이 보이지 않으므로 URL 방식이 견고하다.
    include(FetchContent)
    FetchContent_Declare(googletest
        URL      https://github.com/google/googletest/archive/refs/tags/v1.15.2.tar.gz
        URL_HASH SHA256=7b42b4d6ed48810c5362c265a17faebe90dc2373c885e5216439d37927f02926
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    )
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)  # Windows MSVC 런타임(/MD) 불일치 방지
    FetchContent_MakeAvailable(googletest)

    add_subdirectory(test)
    if(WIN32)
        add_subdirectory(test/runner/windows)
    else()
        add_subdirectory(test/runner/linux)
    endif()
endif()
