#include "WindowsClipboard.hpp"
#include "cli.hpp"

int main(int argc, char** argv) {
    transpath::WindowsClipboard clipboard;
    return transpath::runCli(argc, argv, clipboard);
}
