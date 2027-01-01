#pragma once

#include "layout.h"

#include <vector>

namespace ds {

enum class CheckStatus { Ok, Warning, Error };

struct CheckItem {
    std::wstring label;
    CheckStatus status = CheckStatus::Ok;
    std::wstring detail;
};

struct PackageReport {
    std::vector<CheckItem> items;
    int errorCount = 0;
    int warningCount = 0;
    bool ready = false;
    std::wstring runtimeStamp;

    const CheckItem* find(std::wstring_view label) const;
};

// O que precisa existir para jogar: o runtime e o disco extraído.
PackageReport inspectPackageForLaunch(const Layout& layout);

} // namespace ds
