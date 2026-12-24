#include <iostream>
#include <string>

#include "__version__/version.hpp"
#include "__version__/py_pkg_version.hpp"
#include "__install__/py_pkg_installer.hpp"
#include "__uninstall__/py_pkg_uninstaller.hpp"
#include "__search__/py_pkg_search.hpp"

int main(int argc, char* argv[]) {

    // nex --version
    if (nex::handleVersionCommand(argc, argv))
        return 0;

    // nex
    if (argc == 1) {
        std::cout << "\033[1;32mNexvion New Package Manager is ready! \033[0m\n";
        std::cout << "\033[1;33mVersion: 1.6.2 \033[0m\n";
        return 0;
    }

    // nex -py package --version
    if (argc == 4 &&
        std::string(argv[1]) == "-py" &&
        std::string(argv[3]) == "--version") {

        nex::showPythonPackageVersion(argv[2]);
        return 0;
    }

    // nex install -py package
    if (argc == 4 &&
        std::string(argv[1]) == "install" &&
        std::string(argv[2]) == "-py") {

        nex::installPython(argv[3]);
        return 0;
    }

    // nex uninstall -py package
    if (argc == 4 &&
        std::string(argv[1]) == "uninstall" &&
        std::string(argv[2]) == "-py") {

        nex::uninstallPython(argv[3]);
        return 0;
    }

    // nex search -py package
    if (argc == 4 &&
        std::string(argv[1]) == "search" &&
        std::string(argv[2]) == "-py") {

        nex::searchPython(argv[3]);
        return 0;
    }

    std::cout << "\033[1;31mInvalid command \033[0m\n";
    
    return 1;
}