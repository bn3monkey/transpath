#pragma once

#include "IClipboard.hpp"

namespace transpath {

// CLI 진입점. argv 파싱 + 변환 + 출력 + 종료 코드 산출까지 담당한다.
// 클립보드 구현은 app/<os>의 main()이 주입한다.
//
// 종료 코드:  0 성공 · 1 변환 실패(Invalid) · 2 사용법 오류 · 3 클립보드 접근 실패
int runCli(int argc, char** argv, IClipboard& clipboard);

} // namespace transpath
