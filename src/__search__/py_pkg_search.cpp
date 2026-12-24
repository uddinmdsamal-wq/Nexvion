
#include "py_pkg_search.hpp"

#include <iostream>
#include <string>
#include <vector>
#include <cstdlib>
#include <cstdio>
#include <cctype>
#include <sstream>
#include <filesystem>

namespace nex {

static const std::string SERVER =
    "https://m-nexvion-789ui-364GB-7dFu5F-volt.onrender.com";

static std::string shellQuote(const std::string& value) {

    std::string result = "'";

    for (char c : value) {
        if (c == '\'')
            result += "'\\''";
        else
            result += c;
    }

    return result + "'";
}

static bool run(const std::string& command) {
    return std::system(command.c_str()) == 0;
}

static bool validSearchName(const std::string& name) {

    if (name.empty())
        return false;

    for (unsigned char c : name) {
        if (!std::isalnum(c) && c != '_' && c != '-')
            return false;
    }

    return true;
}

static std::string downloadResponse(
    const std::string& url,
    bool& success
) {

    std::string command =
        "curl -fLsS --max-time 180 " +
        shellQuote(url) +
        " 2>/dev/null";

    FILE* pipe = popen(command.c_str(), "r");

    if (!pipe) {
        success = false;
        return "";
    }

    std::string output;
    char buffer[1024];

    while (fgets(buffer, sizeof(buffer), pipe))
        output += buffer;

    int status = pclose(pipe);

    success = (status == 0);

    return output;
}

static bool getBoolean(
    const std::string& json,
    const std::string& key
) {

    std::string search = "\"" + key + "\"";

    size_t pos = json.find(search);

    if (pos == std::string::npos)
        return false;

    pos = json.find(':', pos);

    if (pos == std::string::npos)
        return false;

    pos = json.find_first_not_of(" \t\r\n", pos + 1);

    if (pos == std::string::npos)
        return false;

    return json.compare(pos, 4, "true") == 0;
}

static std::vector<std::string> getStringArray(
    const std::string& json,
    const std::string& key
) {

    std::vector<std::string> values;

    std::string search = "\"" + key + "\"";

    size_t pos = json.find(search);

    if (pos == std::string::npos)
        return values;

    pos = json.find('[', pos);

    if (pos == std::string::npos)
        return values;

    size_t end = json.find(']', pos);

    if (end == std::string::npos)
        return values;

    while (pos < end) {

        size_t first = json.find('"', pos + 1);

        if (first == std::string::npos || first >= end)
            break;

        size_t last = json.find('"', first + 1);

        if (last == std::string::npos || last >= end)
            break;

        std::string value =
            json.substr(first + 1, last - first - 1);

        if (validSearchName(value))
            values.push_back(value);

        pos = last + 1;
    }

    return values;
}

void searchPython(const std::string& package) {

    if (!validSearchName(package)) {
        std::cout << "\033[1;31mInvalid package name \033[0m\n";
        return;
    }

    std::cout << "\033[1;33mNexvion hosts a large collection of Python packages, so the search may take a little time.\033[0m\n";

    bool wakeSuccess = false;

    downloadResponse(SERVER + "/", wakeSuccess);

    if (!wakeSuccess) {
        std::cout << "server connection failed\n";
        return;
    }

    std::cout << "\n\033[1;32msearching.... \033[0m\n";

    bool searchSuccess = false;

    std::string response = downloadResponse(
        SERVER + "/search/python/" + package,
        searchSuccess
    );

    if (!searchSuccess || response.empty()) {
        std::cout << "package search failed\n";
        return;
    }

    bool available = getBoolean(response, "available");

    if (!available) {
        std::cout << "\n"
                  << package
                  << " is not available in Nexvion Python packages;\n";

        return;
    }

    std::cout << "\n"
              << package
              << " is available\n\n";

    const std::string GREEN = "\033[1;32m";
    const std::string RESET = "\033[0m";

    std::cout << GREEN
              << "  " << package
              << RESET << "\n";

    std::vector<std::string> related =
        getStringArray(response, "related");

    if (!related.empty()) {

        std::cout << "\nRelated packages:\n";

        for (const auto& name : related) {
            std::cout << GREEN
                      << "  " << name
                      << RESET << "\n";
        }
    }
}

}
