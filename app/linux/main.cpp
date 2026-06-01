#include "LinuxClipboard.hpp"
#include "cli.hpp"

int main(int argc, char** argv) {
    transpath::LinuxClipboard clipboard;
    return transpath::runCli(argc, argv, clipboard);
}
