#include "package.h"

namespace ds {

const CheckItem* PackageReport::find(std::wstring_view label) const {
    for (const CheckItem& item : items)
        if (item.label == label) return &item;
    return nullptr;
}

PackageReport inspectPackageForLaunch(const Layout& layout) {
    PackageReport report;
    auto add = [&](const wchar_t* label, bool ok, const std::wstring& detail) {
        report.items.push_back({label, ok ? CheckStatus::Ok : CheckStatus::Error, detail});
        if (!ok) ++report.errorCount;
    };
    const bool runtime = fileExists(layout.runtimeExe());
    add(L"Runtime do jogo", runtime,
        runtime ? L"TarzanUntamedRuntime.exe" : L"falta runtime\\TarzanUntamedRuntime.exe");
    // No repositório o disco já está extraído; numa instalação vale a marca gravada ao final da extração.
    const bool elf = fileExists(layout.gameElf());
    const bool data = elf && (layout.portable || fileExists(layout.installStatePath()));
    add(L"Dados originais", data, data ? L"disco europeu (SLES-50350) extraído" : L"instale a partir da sua ISO");
    report.ready = report.errorCount == 0;
    return report;
}

} // namespace ds
