#include "pkgs_runner.hpp"

#include <iostream>
#include <string>
#include <cstdlib>
#include <filesystem>
#include <regex>
#include <unistd.h>
#include <sys/wait.h>

namespace fs = std::filesystem;

namespace nex {

static bool validRunnerPackage(const std::string& name) {
    return std::regex_match(
        name,
        std::regex("[A-Za-z0-9][A-Za-z0-9_.-]{0,63}")
    );
}

void runNative(const std::string& package) {

    // Validate package name
    if (!validRunnerPackage(package)) {
        std::cerr << "Invalid package name.\n";
        return;
    }

    // Get Termux PREFIX
    const char* prefixEnv = std::getenv("PREFIX");

    if (!prefixEnv || !*prefixEnv) {
        std::cerr << "PREFIX environment variable not found.\n";
        return;
    }

    // Package location
    fs::path packageRoot =
        fs::path(prefixEnv) /
        "nexvion" /
        "nexvion-packages" /
        package;

    std::error_code ec;

    if (fs::is_symlink(packageRoot, ec) ||
        !fs::is_directory(packageRoot, ec)) {

        std::cerr << "Package not installed: "
                  << package << '\n';
        return;
    }

    // Resolve package directory
    fs::path canonicalRoot = fs::canonical(packageRoot, ec);

    if (ec) {
        std::cerr << "Cannot access package directory.\n";
        return;
    }

    // Orchestrator path
    fs::path orgFile = canonicalRoot / "src" / "org.py";

    if (fs::is_symlink(orgFile, ec) ||
        !fs::is_regular_file(orgFile, ec)) {

        std::cerr << "Package orchestrator not found: "
                  << orgFile << '\n';
        return;
    }

    fs::path canonicalOrg = fs::canonical(orgFile, ec);

    if (ec || canonicalOrg.parent_path() !=
              canonicalRoot / "src") {

        std::cerr << "Invalid orchestrator path.\n";
        return;
    }

    // Check Python runtime
    if (access("/data/data/com.termux/files/usr/bin/python", X_OK) != 0) {
        std::cerr << "Python runtime not found.\n";
        return;
    }

    std::cout << "\033[1;36m"
              << "Running Nexvion package: "
              << package
              << "\033[0m\n";

    // Start orchestrator
    pid_t pid = fork();

    if (pid < 0) {
        std::cerr << "Failed to start package process.\n";
        return;
    }

    if (pid == 0) {

        execlp(
            "python",
            "python",
            canonicalOrg.c_str(),
            canonicalRoot.c_str(),
            static_cast<char*>(nullptr)
        );

        std::cerr << "Failed to execute Python orchestrator.\n";
        _exit(127);
    }

    int status = 0;

    if (waitpid(pid, &status, 0) < 0) {
        std::cerr << "Failed to wait for package process.\n";
        return;
    }

    if (WIFEXITED(status)) {

        int exitCode = WEXITSTATUS(status);

        if (exitCode == 0) {
            std::cout << "\n";
        } else {
            std::cerr << "\nPackage exited with code: "
                      << exitCode << '\n';
        }

    } else if (WIFSIGNALED(status)) {

        std::cerr << "\nPackage process terminated by signal: "
                  << WTERMSIG(status) << '\n';
    }
}

}