#pragma once

#include "common.h"

namespace ds {

// RecompLauncher (recomplauncher.com) define RECOMPLAUNCHER=1 em todo jogo que abre e RECOMPLAUNCHER_DATA (a
// pasta recompdata da instalação) para quem tem recomplauncher.json.
bool underRecompLauncher();
fs::path recompLauncherData();

// Onde ficam o launcher, o disco extraído, o runtime e os dados do jogador. As pastas são as mesmas nos três
// modos: {dados}\game, {dados}\saves, {dados}\logs e {dados}\launcher (no repositório, o disco é
// original\extracted).
struct Layout {
    fs::path exePath;
    fs::path exeDir;
    fs::path dataRoot;
    fs::path gameDir;
    fs::path runtimeDir;
    fs::path savesDir; // saves\profile-1: arquivos comuns no Windows
    fs::path logsDir;
    fs::path stateDir;
    fs::path configPath;
    bool portable = false; // repositório de desenvolvimento

    static Layout detect(const fs::path& exePath);

    fs::path gameElf() const;
    fs::path runtimeExe() const;
    fs::path gameLog() const;
    fs::path launcherLog() const;
    fs::path installStatePath() const;

    bool ensureUserDirectories(std::wstring& error) const;
    std::wstring describe() const;
};

} // namespace ds
