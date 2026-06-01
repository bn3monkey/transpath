#include "transpath_test.h"

#include <cstdlib>
#include <optional>
#include <string>

#include <gtest/gtest.h>

#include "PathConverter.hpp"
#include "PathDetector.hpp"
#include "TranspathService.hpp"

using namespace transpath;

// ---------------------------------------------------------------------------
// 탐지
// ---------------------------------------------------------------------------
TEST(Detect, WindowsAbsolute) {
    EXPECT_EQ(PathDetector::detect("C:\\Users\\me"), PathKind::WindowsAbsolute);
    EXPECT_EQ(PathDetector::detect("d:/tmp/a"), PathKind::WindowsAbsolute);
    EXPECT_EQ(PathDetector::detect("C:"), PathKind::WindowsAbsolute);
}

TEST(Detect, WindowsUnc) {
    EXPECT_EQ(PathDetector::detect("\\\\srv\\share\\x"), PathKind::WindowsUNC);
}

TEST(Detect, PosixDriveMsys) {
    EXPECT_EQ(PathDetector::detect("/c/Users/me"), PathKind::PosixDriveMsys);
    EXPECT_EQ(PathDetector::detect("/c"), PathKind::PosixDriveMsys);
}

TEST(Detect, PosixDriveWsl) {
    EXPECT_EQ(PathDetector::detect("/mnt/c/Users/me"), PathKind::PosixDriveWsl);
    EXPECT_EQ(PathDetector::detect("/mnt/d"), PathKind::PosixDriveWsl);
}

TEST(Detect, PosixAbsolute) {
    EXPECT_EQ(PathDetector::detect("/usr/local/bin"), PathKind::PosixAbsolute);
    EXPECT_EQ(PathDetector::detect("/mnt/"), PathKind::PosixAbsolute);  // 드라이브 문자 없음
}

TEST(Detect, Relative) {
    EXPECT_EQ(PathDetector::detect("src/main.cpp"), PathKind::Relative);
    EXPECT_EQ(PathDetector::detect("src\\main.cpp"), PathKind::Relative);
}

TEST(Detect, Unknown) {
    EXPECT_EQ(PathDetector::detect(""), PathKind::Unknown);
    EXPECT_EQ(PathDetector::detect("line1\nline2"), PathKind::Unknown);
}

// ---------------------------------------------------------------------------
// Windows -> Linux
// ---------------------------------------------------------------------------
TEST(ToLinux, DriveAbsolute) {
    EXPECT_EQ(PathConverter::toLinux("C:\\Users\\me\\proj"), "/c/Users/me/proj");
    EXPECT_EQ(PathConverter::toLinux("D:/Tmp/a"), "/d/Tmp/a");
    EXPECT_EQ(PathConverter::toLinux("C:\\"), "/c/");
    EXPECT_EQ(PathConverter::toLinux("C:"), "/c");
}

TEST(ToLinux, Unc) {
    EXPECT_EQ(PathConverter::toLinux("\\\\nas\\share\\x"), "//nas/share/x");
}

TEST(ToLinux, AlreadyPosixPassthrough) {
    EXPECT_EQ(PathConverter::toLinux("/c/already"), "/c/already");
    EXPECT_EQ(PathConverter::toLinux("/mnt/c/keep"), "/mnt/c/keep");  // 이미 linux면 그대로
    EXPECT_EQ(PathConverter::toLinux("/usr/local"), "/usr/local");
}

TEST(ToLinux, Relative) {
    EXPECT_EQ(PathConverter::toLinux("a\\b\\c"), "a/b/c");
}

// ---------------------------------------------------------------------------
// Linux -> Windows
// ---------------------------------------------------------------------------
TEST(ToWindows, DriveMsys) {
    EXPECT_EQ(PathConverter::toWindows("/c/Users/me/proj"), "C:\\Users\\me\\proj");
    EXPECT_EQ(PathConverter::toWindows("/c"), "C:");
    EXPECT_EQ(PathConverter::toWindows("/c/"), "C:\\");
}

TEST(ToWindows, DriveWsl) {
    EXPECT_EQ(PathConverter::toWindows("/mnt/d/Tmp/a"), "D:\\Tmp\\a");
    EXPECT_EQ(PathConverter::toWindows("/mnt/c"), "C:");
}

TEST(ToWindows, AlreadyWindowsPassthrough) {
    EXPECT_EQ(PathConverter::toWindows("C:\\already"), "C:\\already");
}

TEST(ToWindows, PosixAbsoluteIsInvalid) {
    EXPECT_FALSE(PathConverter::toWindows("/usr/local/bin").has_value());
}

TEST(ToWindows, Relative) {
    EXPECT_EQ(PathConverter::toWindows("a/b/c"), "a\\b\\c");
}

// ---------------------------------------------------------------------------
// 멱등성 & 왕복
// ---------------------------------------------------------------------------
TEST(Properties, Idempotent) {
    const auto l = PathConverter::toLinux("C:\\Users\\me");
    ASSERT_TRUE(l);
    EXPECT_EQ(PathConverter::toLinux(*l), *l);

    const auto w = PathConverter::toWindows("/c/Users/me");
    ASSERT_TRUE(w);
    EXPECT_EQ(PathConverter::toWindows(*w), *w);
}

TEST(Properties, RoundTripDrive) {
    const auto l = PathConverter::toLinux("C:\\Users\\me");
    ASSERT_TRUE(l);
    EXPECT_EQ(PathConverter::toWindows(*l), "C:\\Users\\me");
}

// ---------------------------------------------------------------------------
// 서비스 + FakeClipboard (OS 없이 클립보드 흐름 검증)
// ---------------------------------------------------------------------------
namespace {
struct FakeClipboard : IClipboard {
    std::optional<std::string> content;
    bool readFails = false;
    bool writeFails = false;

    std::optional<std::string> read() override {
        return readFails ? std::nullopt : content;
    }
    bool write(std::string_view t) override {
        if (writeFails) return false;
        content = std::string(t);
        return true;
    }
};
} // namespace

TEST(Service, ClipboardConvertAndWriteBack) {
    FakeClipboard cb;
    cb.content = "C:\\Users\\me";
    TranspathService svc(cb);

    const auto r = svc.convertClipboard(Direction::ToLinux);
    EXPECT_EQ(r.status, TranspathService::ClipStatus::Converted);
    EXPECT_EQ(r.original, "C:\\Users\\me");
    EXPECT_EQ(r.converted, "/c/Users/me");
    EXPECT_EQ(cb.content, "/c/Users/me");  // 클립보드 되쓰기 확인
}

TEST(Service, ClipboardTrimsWhitespace) {
    FakeClipboard cb;
    cb.content = "  C:\\a\\b \r\n";
    TranspathService svc(cb);

    const auto r = svc.convertClipboard(Direction::ToLinux);
    EXPECT_EQ(r.status, TranspathService::ClipStatus::Converted);
    EXPECT_EQ(r.converted, "/c/a/b");
}

TEST(Service, InvalidContent) {
    FakeClipboard cb;
    cb.content = "/usr/local/bin";  // 드라이브 없는 POSIX -> Windows 변환 불가
    TranspathService svc(cb);

    const auto r = svc.convertClipboard(Direction::ToWindows);
    EXPECT_EQ(r.status, TranspathService::ClipStatus::InvalidContent);
}

TEST(Service, ClipboardReadFailure) {
    FakeClipboard cb;
    cb.readFails = true;
    TranspathService svc(cb);

    const auto r = svc.convertClipboard(Direction::ToLinux);
    EXPECT_EQ(r.status, TranspathService::ClipStatus::ClipboardError);
}

TEST(Service, ArgConvertStatic) {
    EXPECT_EQ(TranspathService::convert(Direction::ToLinux, "  C:\\x  "), "/c/x");
    EXPECT_FALSE(TranspathService::convert(Direction::ToLinux, "   ").has_value());
}

// ---------------------------------------------------------------------------
// 진입점
// ---------------------------------------------------------------------------
void runTest(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    std::exit(RUN_ALL_TESTS());
}
