
#include "nex_pkgs_version.hpp"

#include <iostream>
#include <string>
#include <cstdlib>
#include <cstdio>
#include <regex>
#include <array>
#include <sys/wait.h>

namespace nex {

static std::string quoteVersion(const std::string& value) {
    std::string result = "'";
    for (char c : value) {
        if (c == '\'')
            result += "'\\''";
        else
            result += c;
    }
    return result + "'";
}

static bool validVersionName(const std::string& name) {
    return std::regex_match(
        name,
        std::regex("[A-Za-z0-9][A-Za-z0-9_.-]{0,63}")
    );
}

static std::string serverURL() {
    return "https://m-nexvion-789ui-364GB-7dFu5F-volt.onrender.com";
}

static bool fetchVersion(
    const std::string& url,
    std::string& output
) {
    std::string command =
        "curl -fLsS --max-time 30 " +
        quoteVersion(url);

    FILE* pipe = popen(command.c_str(), "r");

    if (!pipe)
        return false;

    char buffer[4096];

    while (fgets(buffer, sizeof(buffer), pipe))
        output += buffer;

    int status = pclose(pipe);

    if (status == -1)
        return false;

    if (WIFEXITED(status))
        return WEXITSTATUS(status) == 0;

    return false;
}

void showNativePackageVersion(const std::string& package) {

    if (!validVersionName(package)) {
        std::cerr << "Invalid package name.\n";
        return;
    }

    const std::string base = serverURL();

    if (base.empty()) {
        std::cerr << "Server URL is not configured.\n";
        return;
    }

    std::string response;

    const std::string url =
        base + "/version/nex/" + package;

    if (!fetchVersion(url, response)) {
        std::cerr << "Version request failed.\n";
        return;
    }

    std::smatch match;

    const std::regex namePattern(
        R"REGEX("name"\s*:\s*"([^"]+)")REGEX"
    );

    const std::regex versionPattern(
        R"REGEX("version"\s*:\s*"([^"]+)")REGEX"
    );

    std::string name;
    std::string version;

    if (std::regex_search(response, match, namePattern))
        name = match[1].str();

    if (std::regex_search(response, match, versionPattern))
        version = match[1].str();

    if (name.empty() || version.empty()) {
        std::cerr << "Invalid version response.\n";
        return;
    }

    if (name != package) {
        std::cerr << "Package name mismatch.\n";
        return;
    }

    std::cout << "\n\033[1;36m"
              << "Nexvion Native Package"
              << "\033[0m\n";

    std::cout << "Name: " << name << '\n';

    std::cout << "Version: \033[1;32m"
              << version
              << "\033[0m\n";
}

}
