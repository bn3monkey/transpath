# Path 변환기

## 배경

1. git bash와 Powershell을 번갈아 가면서 사용하고 싶음.
2. 윈도우 탐색기에서 사용하는 Windows path를 git bash에서 명령어로 붙여넣기 위해서 굳이 변경을 해야하는 게 너무 짜증남.
3. 오히려 역으로 git bash에서 받은 path를 복사해서 Powershell script에서 수행해야 되는데 변경을 해야 하는 게 너무 짜증남.

# 요구사항

1. C/C++로 단일 바이너리를 구축할 것.
2. 이 바이너리가 제공하는 기능은 아래와 같음

   1. `transpath linux` : clipBoard에 있는 path가 windows path(powershell, cmd)이면 bash path로 전환함. 이미 linux path면 그대로 둠.
      - 변환 성공 시, `${원본 path} -> ${변환된 path}`로 터미널에 나옴 
      - 변환 실패 시, `Invalid clipboard`라고 터미널에 나옴

   2. `transpath windows` : clipBoard에 있는 path가 bash path이면 windows path(powershell, cmd)로 전환함. 이미 windows path면 그대로 둠.        
      - 변환 성공 시, `${원본 path} -> ${변환된 path}`로 터미널에 나옴 
      - 변환 실패 시, `Invalid clipboard`라고 터미널에 나옴

    3. `transpath linux ${windows path 이름}` : 인자로 넘긴 path가 windows path(powershell, cmd)이면 bash path로 전환하고 terminal에 출력. 이미 linux path면 그대로 출력. 사용자가 복사하거나 아니면 `VALUE=${transpath linux ${windows path 이름}}` 같은 식으로 터미널에서 바로 사용할 수 있게 하기를 위함.
    
    4. `transpath windows ${linux path 이름}` :  : 인자로 넘긴 path가 linux path이면 windows path(powershell, cmd)로 전환하고 terminal에 출력. 이미 linux path면 그대로 출력. 사용자가 복사하거나 아니면 `VALUE=${transpath linux ${windows path 이름}}` 같은 식으로 터미널에서 바로 사용할 수 있게 하기를 위함.

3. github repository에 이미 build된 binary가 존재하여, 사용자가 자신의 프로젝트에 원하는 위치에 바로 다운로드 받을 수 있게 하려고 하고 있음. 가능하면 무결성 검증 기능도 있으면 좋을 것 같음.

4. 디렉토리 구조는 아래와 같이 가져가면 좋을 것 같음

- CMakeLists.txt : 전체 binary. 
  - 빌드 환경이 linux/windows냐에 따라서 app/linux에 있는 CMakeLists.txt를 포함할지 app/windows/CMakeLists.txt를 포함할지 결정한다.
  - 빌드 환경이 linux/windows냐에 따라서 테스트 러너를 test/runner/linux에 있는 CMakeLists.txt를 포함할지 test/runner/windows에 있는 CMakeLists.txt를 포함할지 결정한다.
- src : 실제 c++ 소스
- app : 앱이 빌드될 소스. main()이 정의 됨
  - linux : linux console에서만 필요한 os binding된 로직을 포함한다.
  - windows : windows console에서만 필요한 os binding된 로직을 포함한다.
- test : src에 있는 각 모듈들이 잘 동작하는지 테스트한다. test를 수행하는 라이브러리 헤더가 있으며, void runTest(int argc, char** argv)로 gtest 관련 인자를 받아올 수 있게 한다. 
  - linux : 라이브러리를 linux에서 돌리는 콘솔이다.
  - windows : 라이브러리를 windows에서 돌리는 콘솔이다.
- bin : 빌드된 앱들이 저장된 곳이다.
  - linux : linux 용 빌드 앱이다
    - cpu architecture별로 폴더가 분화된다.
  - windows : windows용 빌드된 앱
    - cpu architecture 별로 폴더가 분화된다.

5. 이 맥락을 모든 세션이 이해할 수 있도록 CLAUDE.md가 만들어져야 함.