#include "py_pkg_uninstaller.hpp"
#include "../__install__/py_pkg_installer.hpp"

#include <iostream>
#include <filesystem>
#include <cstdlib>

namespace fs = std::filesystem;

namespace nex {

void uninstallPython(const std::string& package) {

    if (!validPackageName(package)) {
        std::cout << "\033[1;31mInvalid package name \033[0m\n";
        return;
    }

    const char* prefixEnv = std::getenv("PREFIX");

    if (!prefixEnv) {
        std::cout << "Termux PREFIX not found\n";
        return;
    }

    fs::path metadataFile =
        fs::path(prefixEnv) /
        "nexvion" /
        "python-packages" /
        (package + ".metadata");

    if (!fs::is_regular_file(metadataFile)) {
        std::cout << "Package not found\n";
        return;
    }

    if (!ensureDependencies(false))
        return;

    std::string site = getSitePackages();

    if (site.empty()) {
        std::cout << "Python site-packages not found\n";
        return;
    }

    fs::path packageDir =
        fs::path(site) / "nexvion" / package;

    try {

        fs::remove_all(packageDir);
        fs::remove(metadataFile);

    }
    catch (...) {

        std::cout << "package uninstall failed\n";
        return;
    }

    std::cout << "Removed successfully!..." << package << "\n";
}

}