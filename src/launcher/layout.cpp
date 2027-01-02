#include "layout.h"

namespace ds {
namespace {

std::wstring environmentValue(const wchar_t* name) {
    wchar_t buffer[32768]{};
    const DWORD length = GetEnvironmentVariableW(name, buffer, 32768);
    return length > 0 && length < 32768 ? std::wstring(buffer, length) : std::wstring();
}

} // namespace

bool underRecompLauncher() { return environmentValue(L"RECOMPLAUNCHER") == L"1"; }

fs::path recompLauncherData() { return environmentValue(L"RECOMPLAUNCHER_DATA"); }

Layout Layout::detect(const fs::path& exePath) {
    Layout layout;
    layout.exePath = exePath;
    layout.exeDir = exePath.parent_path();
    layout.runtimeDir = layout.exeDir / L"runtime";

    std::error_code ec;
    layout.dataRoot = recompLauncherData();
    if (layout.dataRoot.empty() && fs::is_directory(layout.exeDir / L"original" / L"extracted", ec)) {
        layout.portable = true;
        layout.dataRoot = layout.exeDir;
        layout.gameDir = layout.exeDir / L"original" / L"extracted";
    } else {
        if (layout.dataRoot.empty()) layout.dataRoot = localAppDataDirectory() / L"HighSky" / L"TarzanUntamed";
        layout.gameDir = layout.dataRoot / L"game";
    }
    layout.savesDir = layout.dataRoot / L"saves" / L"profile-1";
    layout.logsDir = layout.dataRoot / L"logs";
    layout.stateDir = layout.dataRoot / L"launcher";
    layout.configPath = layout.stateDir / L"config.ini";
    return layout;
}

fs::path Layout::gameElf() const { return gameDir / L"SLES_503.50"; }
fs::path Layout::runtimeExe() const { return runtimeDir / L"TarzanUntamedRuntime.exe"; }
fs::path Layout::gameLog() const { return logsDir / L"game.log"; }
fs::path Layout::launcherLog() const { return logsDir / L"launcher.log"; }
fs::path Layout::installStatePath() const { return stateDir / L"install-state.ini"; }

bool Layout::ensureUserDirectories(std::wstring& error) const {
    return ensureDirectory(dataRoot, error) && ensureDirectory(gameDir, error) &&
           ensureDirectory(savesDir, error) && ensureDirectory(logsDir, error) &&
           ensureDirectory(stateDir, error);
}

std::wstring Layout::describe() const {
    return std::wstring(L"Modo: ") + (portable ? L"portátil (repositório)" : L"instalado") +
           L"\nDados: " + dataRoot.wstring() + L"\nJogo: " + gameDir.wstring();
}

} // namespace ds
