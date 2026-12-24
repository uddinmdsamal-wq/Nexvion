#ifndef NEXVION_PY_PKG_INSTALLER_HPP
#define NEXVION_PY_PKG_INSTALLER_HPP

#include <string>

namespace nex {

void installPython(const std::string& package);

bool validPackageName(const std::string& name);

bool ensureDependencies(bool networkRequired);

std::string getSitePackages();

std::string trim(std::string value);

}

#endif