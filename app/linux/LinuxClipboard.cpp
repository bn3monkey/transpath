#include "LinuxClipboard.hpp"

#include <array>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace transpath {

namespace {
bool commandExists(const char* name) {
    const std::string cmd = std::string("command -v ") + name + " >/dev/null 2>&1";
    return std::system(cmd.c_str()) == 0;
}

std::optional<std::string> runRead(const char* cmd) {
    FILE* p = popen(cmd, "r");
    if (!p) return std::nullopt;
    std::string out;
    std::array<char, 4096> buf;
    size_t n;
    while ((n = std::fread(buf.data(), 1, buf.size(), p)) > 0) {
        out.append(buf.data(), n);
    }
    if (pclose(p) != 0) return std::nullopt;
    return out;
}

bool runWrite(const char* cmd, std::string_view text) {
    FILE* p = popen(cmd, "w");
    if (!p) return false;
    std::fwrite(text.data(), 1, text.size(), p);
    return pclose(p) == 0;
}
} // namespace

std::optional<std::string> LinuxClipboard::read() {
    if (commandExists("wl-paste")) return runRead("wl-paste --no-newline 2>/dev/null");
    if (commandExists("xclip")) return runRead("xclip -selection clipboard -o 2>/dev/null");
    if (commandExists("xsel")) return runRead("xsel --clipboard --output 2>/dev/null");
    return std::nullopt;
}

bool LinuxClipboard::write(std::string_view text) {
    if (commandExists("wl-copy")) return runWrite("wl-copy 2>/dev/null", text);
    if (commandExists("xclip")) return runWrite("xclip -selection clipboard -i 2>/dev/null", text);
    if (commandExists("xsel")) return runWrite("xsel --clipboard --input 2>/dev/null", text);
    return false;
}

} // namespace transpath
