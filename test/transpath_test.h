#pragma once

// 코어 모듈 테스트 진입점. OS별 러너(test/runner/<os>)의 main()이 호출한다.
// gtest 관련 인자(argc, argv)를 그대로 받아 InitGoogleTest 에 전달한다.
void runTest(int argc, char** argv);
