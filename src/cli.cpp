#include "cli.hpp"

#include <iostream>
#include <string_view>

#include "TranspathService.hpp"

namespace transpath {

namespace {
void usage(std::ostream& os) {
    os << "Usage:\n"
       << "  transpath linux            # clipboard: Windows path -> Bash path\n"
       << "  transpath windows          # clipboard: Bash path -> Windows path\n"
       << "  transpath linux   <path>   # convert argument -> Bash path (stdout)\n"
       << "  transpath windows <path>   # convert argument -> Windows path (stdout)\n";
}
} // namespace

int runCli(int argc, char** argv, IClipboard& clipboard) {
    if (argc < 2) {
        usage(std::cerr);
        return 2;
    }

    const std::string_view sub = argv[1];
    Direction dir;
    if (sub == "linux") {
        dir = Direction::ToLinux;
    } else if (sub == "windows") {
        dir = Direction::ToWindows;
    } else {
        std::cerr << "transpath: unknown subcommand '" << sub << "'\n";
        usage(std::cerr);
        return 2;
    }

    // 인자 모드: 결과 한 줄만 출력 (셸 치환용). 변환 불가 시 입력을 그대로 출력.
    if (argc >= 3) {
        const std::string_view arg = argv[2];
        const auto r = TranspathService::convert(dir, arg);
        std::cout << (r ? *r : std::string(arg)) << "\n";
        return 0;
    }

    // 클립보드 모드: "원본 -> 변환" 출력 + 변환 결과를 클립보드에 되씀.
    TranspathService svc(clipboard);
    const auto res = svc.convertClipboard(dir);
    switch (res.status) {
        case TranspathService::ClipStatus::Converted:
            std::cout << res.original << " -> " << res.converted << "\n";
            return 0;
        case TranspathService::ClipStatus::InvalidContent:
            std::cout << "Invalid clipboard\n";
            return 1;
        case TranspathService::ClipStatus::ClipboardError:
            std::cerr << "transpath: clipboard access failed\n";
            return 3;
    }
    return 0;
}

} // namespace transpath
