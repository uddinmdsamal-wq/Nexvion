#include "nex_pkgs_search.hpp"

#include <iostream>
#include <string>
#include <cstdlib>
#include <cstdio>
#include <regex>

namespace nex {

static std::string shellQuote(const std::string& value) {
    std::string result = "'";
    for (char c : value) {
        if (c == '\'') result += "'\\''";
        else result += c;
    }
    return result + "'";
}

static bool validSearchName(const std::string& name) {
    return std::regex_match(
        name,
        std::regex("[A-Za-z0-9][A-Za-z0-9_.-]{0,63}")
    );
}

static std::string serverURL() {
    return "https://m-nexvion-789ui-364GB-7dFu5F-volt.onrender.com";
}

static bool requestJSON(
    const std::string& url,
    std::string& output
) {
    std::string command =
        "curl -fLsS --max-time 30 " +
        shellQuote(url);

    FILE* pipe = popen(command.c_str(), "r");

    if (!pipe) return false;

    char buffer[4096];

    while (fgets(buffer, sizeof(buffer), pipe))
        output += buffer;

    int status = pclose(pipe);

    return status == 0;
}

void searchNative(const std::string& package) {

    if (!validSearchName(package)) {
        std::cerr << "Invalid package name.\n";
        return;
    }

    std::string base = serverURL();

    if (base.empty()) {
        std::cerr << "NEXVION_SERVER_URL is not configured.\n";
        return;
    }

    std::string response;

    std::string url =
        base + "/search/nex/" + package;

    if (!requestJSON(url, response)) {
        std::cerr << "Package search request failed.\n";
        return;
    }

    std::regex availablePattern(
        R"("available"\s*:\s*true)"
    );

    std::cout << "\n\033[1;36m"
              << "Nexvion Native Package Search"
              << "\033[0m\n";

    std::cout << "Package: " << package << '\n';

    if (std::regex_search(response, availablePattern)) {
        std::cout << "\033[1;32mPackage available!\033[0m\n";
    } else {
        std::cout << "\033[1;31mPackage unavailable.\033[0m\n";
    }

    std::cout << "\nServer response:\n"
              << response << '\n';
}

}