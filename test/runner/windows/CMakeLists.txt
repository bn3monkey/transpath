# 코어 테스트 러너 (Windows 콘솔)
add_executable(transpath_test_runner main.cpp)
target_link_libraries(transpath_test_runner PRIVATE transpath_test gtest)

add_test(NAME transpath_tests COMMAND transpath_test_runner)
