
#include <iostream>
#include <string>
#include <filesystem>
#include <cstdlib>
#include <fstream>
#include <algorithm>
#include <cctype>
#include <vector>

namespace fs = std::filesystem;

const std::string SERVER =
    "https://m-nexvion-789ui-364GB-7dFu5F-volt.onrender.com";

std::string shellQuote(const std::string& value) {
    std::string result = "'";

    for (char c : value) {
        if (c == '\'')
            result += "'\\''";
        else
            result += c;
    }

    return result + "'";
}

bool run(const std::string& command) {
    return std::system(command.c_str()) == 0;
}

bool commandExists(const std::string& command) {
    return run(
        "command -v " + shellQuote(command) +
        " >/dev/null 2>&1"
    );
}

bool ensureDependencies(bool networkRequired) {
    std::vector<std::string> missing;

    if (networkRequired && !commandExists("curl"))
        missing.push_back("curl");

    if (networkRequired && !commandExists("unzip"))
        missing.push_back("unzip");

    if (!commandExists("python"))
        missing.push_back("python");

    if (missing.empty())
        return true;

    std::cout << "Dependencies installing...\n";

    std::string command = "pkg install -y";

    for (const auto& dependency : missing)
        command += " " + dependency;

    command += " >/dev/null 2>&1";

    if (!run(command)) {
        std::cout << "Dependencies installation failed\n";
        return false;
    }

    for (const auto& dependency : missing) {
        if (!commandExists(dependency)) {
            std::cout << "Missing dependency: "
                      << dependency << "\n";
            return false;
        }
    }

    return true;
}

bool validPackageName(const std::string& name) {
    if (name.empty())
        return false;

    return std::all_of(
        name.begin(),
        name.end(),
        [](unsigned char c) {
            return std::isalnum(c) ||
                   c == '_' ||
                   c == '-';
        }
    );
}

std::string trim(std::string value) {
    while (!value.empty() &&
           std::isspace(
               static_cast<unsigned char>(value.back())
           ))
        value.pop_back();

    while (!value.empty() &&
           std::isspace(
               static_cast<unsigned char>(value.front())
           ))
        value.erase(value.begin());

    return value;
}

std::string getSitePackages() {
    std::string command =
        "python -c \"import sysconfig; "
        "print(sysconfig.get_paths()['purelib'])\" "
        "2>/dev/null";

    FILE* pipe = popen(command.c_str(), "r");

    if (!pipe)
        return "";

    std::string output;
    char buffer[512];

    while (fgets(buffer, sizeof(buffer), pipe))
        output += buffer;

    int status = pclose(pipe);

    if (status != 0)
        return "";

    return trim(output);
}

void installPython(const std::string& package) {

    if (!validPackageName(package)) {
        std::cout << "invalid package name\n";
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

    if (fs::is_regular_file(metadataFile)) {
        std::cout << package << " already installed\n";
        return;
    }

    if (!ensureDependencies(true))
        return;

    std::string site = getSitePackages();

    if (site.empty()) {
        std::cout << "Python site-packages not found\n";
        return;
    }

    fs::path metadataDir = metadataFile.parent_path();

    fs::path siteDir =
        fs::path(site) / "nexvion";

    fs::path packageDir = siteDir / package;

    fs::path tempDir =
        fs::temp_directory_path() /
        ("nexvion_" + package);

    fs::path zipFile =
        tempDir / (package + ".zip");

    try {
        fs::create_directories(tempDir);
        fs::create_directories(metadataDir);
    }
    catch (...) {
        std::cout << "directory creation failed\n";
        return;
    }

    std::cout << "waiting....\n";

    std::string wakeCommand =
        "curl -fLsS --max-time 180 " +
        shellQuote(SERVER + "/") +
        " -o /dev/null 2>/dev/null";

    if (!run(wakeCommand)) {
        std::cout << "server connection failed\n";
        fs::remove_all(tempDir);
        return;
    }

    std::cout << "check the " << package << ".....\n";

    std::string downloadCommand =
        "curl -fLsS --max-time 180 " +
        shellQuote(
            SERVER + "/install/python/" + package
        ) +
        " -o " + shellQuote(zipFile.string()) +
        " 2>/dev/null";

    if (!run(downloadCommand)) {
        std::cout << "package not found\n";
        fs::remove_all(tempDir);
        return;
    }

    std::string extractCommand =
        "unzip -oq " +
        shellQuote(zipFile.string()) +
        " -d " + shellQuote(tempDir.string()) +
        " >/dev/null 2>&1";

    if (!run(extractCommand)) {
        std::cout << "package extraction failed\n";
        fs::remove_all(tempDir);
        return;
    }

    fs::path extractedPackage = tempDir / package;

    fs::path verifyFile =
        extractedPackage / "verify.code";

    fs::path recordsFile =
        extractedPackage / "records.json";

    fs::path mainFile =
        extractedPackage / "main.py";

    fs::path initFile =
        extractedPackage / "__init__.py";

    if (!fs::is_directory(extractedPackage) ||
        !fs::is_regular_file(verifyFile) ||
        !fs::is_regular_file(recordsFile) ||
        !fs::is_regular_file(mainFile) ||
        !fs::is_regular_file(initFile)) {

        std::cout << "package verification failed\n";
        fs::remove_all(tempDir);
        return;
    }

    std::ifstream verifyInput(verifyFile);

    std::string verifyCode(
        (std::istreambuf_iterator<char>(verifyInput)),
        std::istreambuf_iterator<char>()
    );

    verifyCode = trim(verifyCode);

    if (verifyCode.size() != 10) {
        std::cout << "package verification failed\n";
        fs::remove_all(tempDir);
        return;
    }

    try {
        fs::create_directories(siteDir);

        fs::copy(
            extractedPackage,
            packageDir,
            fs::copy_options::recursive
        );

        fs::copy_file(
            recordsFile,
            metadataFile,
            fs::copy_options::overwrite_existing
        );
    }
    catch (...) {
        fs::remove_all(packageDir);
        fs::remove(metadataFile);
        fs::remove_all(tempDir);

        std::cout << "package installation failed\n";
        return;
    }

    fs::remove_all(tempDir);

    std::cout << package << " installing.....\n";
    std::cout << "pkg installed succesfully!\n";
}

void uninstallPython(const std::string& package) {

    if (!validPackageName(package)) {
        std::cout << "invalid package name\n";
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
        std::cout << "package not found\n";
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

    std::cout << package << " removed successfully!\n";
}

int main(int argc, char* argv[]) {

    if (argc == 1) {
        std::cout
            << "Nexvion Package Manager is ready!\n";
        std::cout << "Version: 1.1.0\n";
        return 0;
    }

    if (argc == 2 &&
        std::string(argv[1]) == "--version") {
        std::cout << "v1.1.0\n";
        return 0;
    }

    if (argc == 4 &&
        std::string(argv[1]) == "install" &&
        std::string(argv[2]) == "-py") {
        installPython(argv[3]);
        return 0;
    }

    if (argc == 4 &&
        std::string(argv[1]) == "uninstall" &&
        std::string(argv[2]) == "-py") {
        uninstallPython(argv[3]);
        return 0;
    }

    std::cout << "Invalid command\n";
    return 1;
}
