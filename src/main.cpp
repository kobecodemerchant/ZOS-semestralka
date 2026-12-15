#include "shell.hpp"

#include <iostream>

#ifdef _WIN32
#include <cstdio>
#include <fcntl.h>
#include <io.h>
#endif

int main(int argc, char** argv) {
    if (argc != 2 || std::string(argv[1]).empty()) {
        std::cerr << "Usage: fatfs <filesystem-image>\n";
        return 1;
    }
#ifdef _WIN32
    if (_setmode(_fileno(stdout), _O_BINARY) == -1) {
        std::cerr << "IO ERROR: cannot set binary output\n";
        return 1;
    }
#endif
    try {
        fat::Shell shell(argv[1], std::cout);
        shell.run(std::cin);
    } catch (const std::exception& error) {
        std::cerr << "ERROR: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
