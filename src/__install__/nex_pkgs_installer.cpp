
#include "nex_pkgs_installer.hpp"

#include <iostream>
#include <string>
#include <cstdlib>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <regex>
#include <unistd.h>

namespace fs = std::filesystem;

namespace nex {

static std::string quote(const std::string& value) {
    std::string result = "'";
    for (char c : value) {
        if (c == '\'') result += "'\\''";
        else result += c;
    }
    return result + "'";
}

static bool validName(const std::string& name) {
    return std::regex_match(
        name,
        std::regex("[A-Za-z0-9][A-Za-z0-9_.-]{0,63}")
    );
}

static std::string serverURL() {
    return "https://m-nexvion-789ui-364GB-7dFu5F-volt.onrender.com";
}

static bool commandExists(const std::string& command) {
    std::string cmd =
        "command -v " + quote(command) + " >/dev/null 2>&1";

    return std::system(cmd.c_str()) == 0;
}

static bool safeArchive(
    const fs::path& archive,
    const std::string& package
) {
    fs::path listing = archive.string() + ".list";

    std::string cmd =
        "unzip -Z1 " + quote(archive.string()) +
        " > " + quote(listing.string());

    if (std::system(cmd.c_str()) != 0) {
        std::error_code ec;
        fs::remove(listing, ec);
        return false;
    }

    std::ifstream file(listing);
    std::string line;
    bool found = false;

    while (std::getline(file, line)) {
        if (line.empty()) continue;

        fs::path path(line);

        if (path.is_absolute() ||
            line.find('\\') != std::string::npos) {
            file.close();
            std::error_code ec;
            fs::remove(listing, ec);
            return false;
        }

        for (const auto& part : path) {
            if (part == "..") {
                file.close();
                std::error_code ec;
                fs::remove(listing, ec);
                return false;
            }
        }

        auto it = path.begin();

        if (it == path.end() || it->string() != package) {
            file.close();
            std::error_code ec;
            fs::remove(listing, ec);
            return false;
        }

        found = true;
    }

    file.close();

    std::error_code ec;
    fs::remove(listing, ec);

    return found;
}

void installNative(const std::string& package) {

    if (!validName(package)) {
        std::cerr << "Invalid package name.\n";
        return;
    }

    const char* prefixEnv = std::getenv("PREFIX");

    if (!prefixEnv || !*prefixEnv) {
        std::cerr << "PREFIX environment variable not found.\n";
        return;
    }

    if (!commandExists("curl") || !commandExists("unzip")) {
        std::cerr << "Required commands missing: curl or unzip.\n";
        return;
    }

    std::string base = serverURL();

    fs::path root =
        fs::path(prefixEnv) / "nexvion" / "nexvion-packages";

    fs::path target = root / package;
    fs::path archive = root / (package + ".zip");

    std::error_code ec;

    fs::create_directories(root, ec);

    if (ec) {
        std::cerr << "Cannot create package directory: "
                  << ec.message() << '\n';
        return;
    }

    std::string url =
        base + "/install/nex/" + package;

    std::cout << "Downloading " << package << "...\n";

    std::string download =
        "curl -fLsS --retry 2 --max-time 120 " +
        quote(url) + " -o " + quote(archive.string());

    if (std::system(download.c_str()) != 0) {
        std::cerr << "Package download failed.\n";
        fs::remove(archive, ec);
        return;
    }

    if (!safeArchive(archive, package)) {
        std::cerr << "Invalid or unsafe package archive.\n";
        fs::remove(archive, ec);
        return;
    }

    // Remove the previous installation.
    fs::remove_all(target, ec);

    if (ec) {
        std::cerr << "Cannot remove existing package.\n";
        fs::remove(archive, ec);
        return;
    }

    // Extract directly into nexvion-packages/.
    std::string extractCommand =
        "unzip -qo " + quote(archive.string()) +
        " -d " + quote(root.string());

    if (std::system(extractCommand.c_str()) != 0) {
        std::cerr << "Package extraction failed.\n";
        fs::remove_all(target, ec);
        fs::remove(archive, ec);
        return;
    }

    // Validate installed package.
    if (!fs::is_directory(target) ||
        !fs::is_regular_file(target / "@nex.markable")) {

        std::cerr << "Invalid package structure.\n";
        fs::remove_all(target, ec);
        fs::remove(archive, ec);
        return;
    }

    // Remove downloaded ZIP.
    fs::remove(archive, ec);

    std::cout << "\033[1;32m"
              << package << " installed successfully!"
              << "\033[0m\n";
}

}
