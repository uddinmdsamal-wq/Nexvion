
#include "py_pkg_version.hpp"

#include <iostream>
#include <string>
#include <cstdio>
#include <cstdlib>
#include <cctype>

namespace nex {

static const std::string VERSION_SERVER =
    "https://m-nexvion-789ui-364GB-7dFu5F-volt.onrender.com";

static std::string quoteVersionShell(const std::string& value) {

    std::string result = "'";

    for (char c : value) {
        if (c == '\'')
            result += "'\\''";
        else
            result += c;
    }

    return result + "'";
}

static bool validVersionPackage(const std::string& package) {

    if (package.empty())
        return false;

    for (unsigned char c : package) {
        if (!std::isalnum(c) && c != '_' && c != '-')
            return false;
    }

    return true;
}

static std::string requestVersion(
    const std::string& url,
    bool& success
) {

    std::string command =
        "curl -fLsS --max-time 180 " +
        quoteVersionShell(url) +
        " 2>/dev/null";

    FILE* pipe = popen(command.c_str(), "r");

    if (!pipe) {
        success = false;
        return "";
    }

    std::string response;
    char buffer[1024];

    while (fgets(buffer, sizeof(buffer), pipe))
        response += buffer;

    int status = pclose(pipe);

    success = (status == 0);

    return response;
}

static std::string extractVersion(const std::string& json) {

    const std::string key = "\"version\"";

    size_t position = json.find(key);

    if (position == std::string::npos)
        return "";

    position = json.find(':', position + key.size());

    if (position == std::string::npos)
        return "";

    position = json.find('"', position + 1);

    if (position == std::string::npos)
        return "";

    size_t end = json.find('"', position + 1);

    if (end == std::string::npos)
        return "";

    std::string version =
        json.substr(position + 1, end - position - 1);

    // Accept only major.minor.patch
    int dots = 0;
    bool digitExpected = true;

    for (char c : version) {

        if (c == '.') {
            if (digitExpected)
                return "";

            ++dots;
            digitExpected = true;
        }
        else if (c >= '0' && c <= '9') {
            digitExpected = false;
        }
        else {
            return "";
        }
    }

    if (dots != 2 || digitExpected)
        return "";

    return version;
}

void showPythonPackageVersion(const std::string& package) {

    if (!validVersionPackage(package)) {
        std::cout << "\033[1;31mInvalid package name \033[0m\n";
        return;
    }
    
    std::cout << "\033[1;32mThe Nexvion Python package repository is extensive, so a thorough search is required.\033[0m\n";
    std::cout << "\033[1;32mFinding " 
          << "\033[1;36m" << package
          << "\033[0m...\n";

    // Wake the Nexvion server
    bool wakeSuccess = false;

    requestVersion(VERSION_SERVER + "/", wakeSuccess);

    if (!wakeSuccess) {
        std::cout << "server connection failed!\n";
        return;
    }

    // Request only the package version
    bool searchSuccess = false;

    std::string response = requestVersion(
        VERSION_SERVER + "/version/python/" + package,
        searchSuccess
    );

    if (!searchSuccess) {
        std::cout << package << " not found\n";
        return;
    }

    std::string version = extractVersion(response);

    if (version.empty()) {
        std::cout << "package version not found\n";
        return;
    }

    std::cout << "\033[1;32m"
          << package << " is found!\n"
          << "v" << version
          << "\033[0m\n";
}

}
