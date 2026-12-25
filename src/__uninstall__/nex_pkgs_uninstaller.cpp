#include "nex_pkgs_uninstaller.hpp"

#include <iostream>
#include <string>
#include <cstdlib>
#include <filesystem>
#include <regex>

namespace fs = std::filesystem;

namespace nex {

void uninstallNative(const std::string& package) {

    if (!std::regex_match(
        package,
        std::regex("[A-Za-z0-9][A-Za-z0-9_.-]{0,63}")
    )) {
        std::cerr << "Invalid package name.\n";
        return;
    }

    const char* prefix = std::getenv("PREFIX");

    if (!prefix || !*prefix) {
        std::cerr << "PREFIX environment variable not found.\n";
        return;
    }

    fs::path root =
        fs::path(prefix) / "nexvion" / "nexvion-packages";

    fs::path target = root / package;

    if (!fs::is_directory(target)) {
        std::cerr << "Package is not installed: "
                  << package << '\n';
        return;
    }

    std::error_code ec;
    fs::remove_all(target, ec);

    if (ec) {
        std::cerr << "Uninstallation failed: "
                  << ec.message() << '\n';
        return;
    }

    std::cout << "\033[1;32m"
              << package << " removed successfully!"
              << "\033[0m\n";
}

}