# CLAUDE.md — transpath

> 모든 세션이 이 프로젝트의 맥락을 동일하게 이해하기 위한 문서. 작업 전 반드시 읽는다.
> 상세 설계는 [architecture.html](architecture.html), 원 요구사항은 [requirement.md](requirement.md) 참조.

## 1. 프로젝트 한 줄 요약

Windows 경로(PowerShell/CMD) ↔ Git Bash/POSIX 경로를 양방향 변환하는 **단일 C++ 바이너리** `transpath`.
PowerShell과 Git Bash를 오갈 때 경로 형식을 손으로 고치는 번거로움을 없애는 게 목적이다.

## 2. CLI 계약 (절대 변경 금지 — 사용자 워크플로의 핵심)

| 명령 | 입력 | 동작 | stdout |
|------|------|------|--------|
| `transpath linux` | 클립보드 | Windows→Bash 변환, 클립보드에 되쓰기. 이미 Bash면 유지 | `원본 -> 변환` (성공) / `Invalid clipboard` (실패) |
| `transpath windows` | 클립보드 | Bash→Windows 변환, 클립보드에 되쓰기. 이미 Windows면 유지 | `원본 -> 변환` / `Invalid clipboard` |
| `transpath linux <path>` | 인자 | 인자를 Bash 경로로 변환 | **변환 결과 한 줄만** (셸 치환용) |
| `transpath windows <path>` | 인자 | 인자를 Windows 경로로 변환 | **변환 결과 한 줄만** |

- **클립보드 모드**(인자 없음): 사람이 읽는 `원본 -> 변환` 출력 + 변환 결과를 클립보드에 되씀.
- **인자 모드**: `VALUE=$(transpath linux 'C:\x')` 처럼 쓰이므로 장식 없이 한 줄만 출력.
- 종료 코드: `0` 성공 · `1` 변환 실패(Invalid) · `2` 사용법 오류 · `3` 클립보드 접근 실패.

## 3. 변환 규칙

- **Windows→Linux**: `C:\Users\me` → `/c/Users/me` (드라이브 소문자 + `\`→`/`). UNC `\\srv\share` → `//srv/share`.
- **Linux→Windows**: `/c/Users/me` → `C:\Users\me`. WSL `/mnt/c/...`도 인식. `/usr/...`처럼 대응 드라이브 없으면 **변환 불가(Invalid)**.
- **멱등성**: 이미 목표 형식이면 그대로 둔다. `toLinux(toLinux(x)) == toLinux(x)`.
- **출력 통일**: `toLinux` 출력은 Git Bash 표준 `/c/` 형식으로 통일(WSL `/mnt/c/` 입력도 `/c/`로 산출).
- 파일시스템 접근/정규화 없음 — 순수 문자열 변환.

## 4. 디렉토리 구조와 책임

```
src/          ← transpath_core (정적 라이브러리, OS 비의존, 순수 변환 로직)
              PathKind / PathDetector / PathConverter / TranspathService / IClipboard(인터페이스)
app/<os>/     ← 실행 파일. main() + OS 클립보드 구현. (linux: xclip/xsel/wl-clipboard, windows: Win32 API)
test/         ← transpath_test 라이브러리 (GoogleTest). void runTest(int argc, char** argv) 진입점.
test/runner/<os>/ ← runTest()를 호출하는 OS별 콘솔 main().
bin/<os>/<arch>/  ← 빌드 산출 바이너리 (배포용).
```

**철칙: OS API(클립보드/콘솔)는 `app/<os>`에만 둔다. `src`에는 어떤 OS 헤더도 넣지 않는다.**
클립보드는 `src/IClipboard.hpp` 인터페이스로만 코어에 노출하고, `main()`이 구현을 주입한다.
이 분리 덕분에 변환 로직은 양 플랫폼에서 동일 테스트로 검증된다.

## 5. 빌드

### MSVC (Windows) — 2단계: 생성 → 빌드

1. **빌드 스크립트 생성**: `script/generate-msvc-build-script.sh`를 실행해 `script/build.sh`를 만든다.
   이 스크립트가 VsDevCmd.bat·cmake.exe·빌드 디렉토리·아키텍처를 자동 탐색해 머신에 맞는 `build.sh`를 박아 넣는다.
2. **빌드**: 생성된 `script/build.sh`로 빌드한다.

```bash
bash script/generate-msvc-build-script.sh   # → script/build.sh 생성 (마지막 줄에 경로 출력)
bash script/build.sh                         # 빌드 (--rebuild: clean 후 재구성+빌드, --clean: 캐시만 삭제)
```

> **중요 — 빌드 실패 시 대응:** 위에서 생성된 `script/build.sh`로 빌드가 안 되면, 임의로 재시도하거나 우회하지 말고
> **사용자에게 원인과 "왜 안 되는지"를 함께 보고**한다. 로그의 `[INFO]/[WARN]/[ERROR]/[BUILD]` 접두사를 근거로
> 어느 단계에서(VsDevCmd 탐색 / cmake 탐색 / configure / build) 무슨 이유로 실패했는지 구체적으로 설명한다.
> (예: "VsDevCmd.bat를 못 찾음 → VS 미설치 또는 경로 다름", "cmake configure 실패 → CMakeLists 오류 …".)
> 환경이 바뀌었다면 `generate-msvc-build-script.sh`를 다시 실행해 `build.sh`를 갱신한다.

### 그 외

```bash
bash d:/claude_config/android_cmake.sh .     # Android cross-compile
```

- 전역 글로벌 규칙상 CMake 빌드는 래퍼 스크립트를 사용한다. Windows MSVC는 위 `generate-msvc-build-script.sh` 흐름을 우선 사용한다.
- 최상위 `CMakeLists.txt`가 `WIN32` 여부로 `app/windows` vs `app/linux`, `test/runner/windows` vs `.../linux`를 선택 포함한다.
- C++17. gtest는 `FetchContent`로 가져온다(외부 설치 불필요).
- 각 app은 `RUNTIME_OUTPUT_DIRECTORY`를 `bin/<os>/<arch>`로 지정한다.

## 6. 테스트

- 실제 케이스는 `test/transpath_test.cpp`에, 진입점은 `test/transpath_test.h`의 `void runTest(int argc, char** argv)`.
- 러너 `main()`은 `runTest(argc, argv)`만 호출 → `runTest`가 `::testing::InitGoogleTest`로 인자 전달.
- 클립보드 흐름은 `IClipboard`의 테스트 더블(`FakeClipboard`)로 OS 없이 검증.
- 커버리지: 탐지 경계값(`C:\`, `C:/`, `/c/`, `/mnt/c/`, UNC, 상대, 빈 문자열), 양방향 변환, 멱등성, 왕복 안정성, 변환 실패 케이스.

## 7. 배포 & 무결성

- **CI**: [.github/workflows/release.yml](.github/workflows/release.yml) — 태그 `v*` push 시 windows/ubuntu 러너에서 Release 빌드(Ninja, 테스트 OFF) → `SHA256SUMS` 생성 → GitHub Release 에 자동 첨부. 자산명: `transpath-windows-x64.exe`, `transpath-linux-x86_64`.
- **설치 스크립트** (OS/arch 감지 → 다운로드 → SHA256 검증 → 설치):
  - bash: [script/install.sh](script/install.sh) `[설치_디렉토리]`
  - PowerShell: [script/install.ps1](script/install.ps1) `-Dest <설치_디렉토리>`
  - 환경변수 `TRANSPATH_REPO`(기본 `bn3monkey/transpath`), `TRANSPATH_VERSION`(기본 `latest`)로 override.
- `SHA256SUMS`는 `sha256sum`(GNU) 형식(`<hash> *<name>`). install 스크립트가 `*` prefix·바이너리모드를 모두 처리하고, 불일치 시 설치를 중단한다.
- **주의**: repo 슬러그 기본값 `bn3monkey/transpath`는 실제 저장소에 맞게 확인/수정할 것.

## 8. 작업 시 주의

- **Git 커밋 메시지는 전부 영어로 작성한다** (제목·본문 모두). 코드/문서 본문은 한국어를 유지하되 커밋 메시지만 영어.
- 위 **CLI 계약(§2)과 출력 형식**은 사용자 워크플로의 핵심이다. 바꾸지 말고, 변경이 필요하면 먼저 확인받는다.
- 새 코드는 레이어 규칙(§4)을 지킨다. OS 의존이 생기면 `app/<os>`로 격리한다.
- 설계 결정(드라이브 마운트 해석, 출력 형식 통일 등)은 [architecture.html](architecture.html) §13 ADR 참조.

### 테스트 함정 — Git Bash 인자 경로 자동변환 (중요)

**Git Bash(MSYS2)에서 `transpath` 인자 모드를 테스트하면 결과가 깨져 보인다.** 이는 코드 버그가 아니라
MSYS가 프로그램에 인자를 넘기기 *전에* POSIX 모양 인자를 Windows 경로로 자동 재작성하기 때문이다.
예: `transpath windows /usr/local/bin` 호출 시 프로그램이 받는 `argv[2]`는 이미 `D:\Program Files\Git\usr\local\bin`로 변형돼 있다.

- **인자 모드 검증은 PowerShell에서 한다** (MSYS 변형 없음). 또는 git bash라면 `MSYS_NO_PATHCONV=1 transpath ...`.
- **클립보드 모드는 양쪽 셸 모두 정상** (인자를 거치지 않으므로). 이게 주 사용 경로다.

### 현재 구현 상태 (2026-06-01)

- 코어(`src`)·Windows 앱(`app/windows`)·Linux 앱(`app/linux`)·테스트 전부 구현·빌드·통과 완료.
  - Windows 산출물: `bin/windows/AMD64/transpath.exe` (MSVC, `build.sh`)
  - Linux 산출물: `bin/linux/x86_64/transpath` (WSL Ubuntu 24.04, g++ 13.3)
- 테스트 23개 양 플랫폼 PASS. GoogleTest는 **최상위 CMakeLists.txt**에서 URL(tarball) FetchContent로 가져온다(git 불필요 — `build.sh`의 PATH sanitize 대응).
- Linux 빌드(WSL/네이티브): `cmake -S . -B out/build/linux -DCMAKE_BUILD_TYPE=Debug && cmake --build out/build/linux`.
- **M4 검증 참고**: 헤드리스 WSL2(디스플레이 없음)는 실제 xclip/xsel 런타임이 불가하므로, `LinuxClipboard`의 popen read/write 배관은 파일 기반 shim 도구로 end-to-end 검증함(왕복 정상). 실제 X/Wayland 클립보드 검증은 디스플레이 있는 Linux에서 가능.
- **M5 완료**: release 워크플로 + `SHA256SUMS` + install.sh/.ps1 구현. 검증 로직(정상 통과 + 변조 감지)은 양 플랫폼에서 실측 확인. 실제 Release 게시·다운로드는 git 저장소 초기화 + 태그 push 후 가능(현재 repo 미초기화).
- 미완: 없음(M1–M5 완료). 실 배포는 repo 초기화 → `git tag v0.1.0` → push 로 트리거.
