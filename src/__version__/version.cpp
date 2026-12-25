#include "version.hpp"

#include <iostream>
#include <string>

namespace nex {

bool handleVersionCommand(int argc, char* argv[]) {

    if (argc == 2 &&
        std::string(argv[1]) == "--version") {

        std::cout << "v1.8.2\n";
        return true;
    }

    return false;
}

}