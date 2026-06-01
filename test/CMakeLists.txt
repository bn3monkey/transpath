# transpath_test — 코어 단위 테스트 묶음 (GoogleTest). runTest() 진입점 제공.
# googletest 는 최상위 CMakeLists.txt 에서 FetchContent 로 가져온다(gtest 타깃 사용).
add_library(transpath_test STATIC transpath_test.cpp)
target_link_libraries(transpath_test PUBLIC transpath_core gtest)
target_include_directories(transpath_test PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
