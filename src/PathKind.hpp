#pragma once

namespace transpath {

// 경로 문자열의 분류. 탐지(PathDetector)와 변환(PathConverter)의 공용 어휘.
enum class PathKind {
    Unknown,          // 경로로 인식 불가 (빈 문자열, 여러 줄 등)
    WindowsAbsolute,  // C:\Users\foo  또는  C:/Users/foo
    WindowsUNC,       // \\server\share\foo
    PosixDriveMsys,   // /c/Users/foo          (Git Bash / MSYS2 드라이브 마운트)
    PosixDriveWsl,    // /mnt/c/Users/foo      (WSL 드라이브 마운트)
    PosixAbsolute,    // /usr/local/bin        (대응 드라이브 없는 POSIX 절대경로)
    Relative          // foo/bar, foo\bar, ./x (구분자만 정규화)
};

} // namespace transpath
