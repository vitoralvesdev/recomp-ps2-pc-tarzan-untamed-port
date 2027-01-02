#pragma once

#include "config.h"
#include "layout.h"
#include "validate.h"

#include <functional>

namespace ds {

enum class InstallStep { Validate = 0, Extract, Verify, Count };

const wchar_t* installStepName(InstallStep step);

enum class StepState { Pending, Running, Done, Warning, Failed, Skipped };

struct InstallEvent {
    InstallStep step = InstallStep::Validate;
    StepState state = StepState::Pending;
    int stepPercent = 0;
    int overallPercent = 0;
    std::wstring message;
    std::wstring logLine;
};

struct InstallOptions {
    fs::path isoPath;
};

struct InstallResult {
    bool ok = false;
    bool cancelled = false;
    bool wrongImage = false; // a imagem não é o disco esperado
    std::wstring message;
    IsoValidation validation;
};

// Valida a ISO do jogador, extrai o disco para {dados}\game e grava a marca de instalação.
InstallResult performInstall(const Layout& layout, Settings& settings, const InstallOptions& options,
                             const CancelToken& cancel, const std::function<void(const InstallEvent&)>& onEvent);

// Remove o disco extraído; saves, configuração e logs ficam.
bool uninstallGame(const Layout& layout, std::wstring& error);

} // namespace ds
