#include "install.h"

#include "iso.h"
#include "log.h"

namespace ds {

const wchar_t* installStepName(InstallStep step) {
    switch (step) {
    case InstallStep::Validate: return L"Validando a imagem do disco";
    case InstallStep::Extract: return L"Extraindo os dados do jogo";
    case InstallStep::Verify: return L"Conferindo o pacote";
    default: return L"";
    }
}

InstallResult performInstall(const Layout& layout, Settings&, const InstallOptions& options,
                             const CancelToken& cancel, const std::function<void(const InstallEvent&)>& onEvent) {
    InstallResult result;
    InstallStep step = InstallStep::Validate;
    int overall = 0;
    auto emit = [&](StepState state, int percent, const std::wstring& message) {
        InstallEvent event;
        event.step = step;
        event.state = state;
        event.stepPercent = percent;
        event.overallPercent = overall;
        event.message = message;
        if (state != StepState::Running) {
            event.logLine = message;
            logInfo(message);
        }
        onEvent(event);
    };
    auto fail = [&](const std::wstring& message, bool wrongImage = false) {
        result.message = message;
        result.wrongImage = wrongImage;
        emit(StepState::Failed, 0, message);
        return result;
    };

    emit(StepState::Running, 0, L"Conferindo o disco...");
    IsoImage image;
    std::wstring error;
    if (!image.open(options.isoPath, error)) return fail(error, true);
    if (!validateIso(image, result.validation))
        return fail(result.validation.errors.empty() ? L"Imagem não reconhecida." : result.validation.errors.front(),
                    true);
    overall = 5;
    emit(StepState::Done, 100, L"Disco europeu (SLES-50350) confirmado.");

    step = InstallStep::Extract;
    if (!layout.ensureUserDirectories(error)) return fail(error);
    // Enquanto extrai, o pacote não vale como instalado.
    std::error_code ec;
    fs::remove(layout.installStatePath(), ec);
    const uint64_t total = image.payloadBytes();
    uint64_t done = 0;
    int lastPercent = -1;
    for (const IsoEntry& entry : image.entries()) {
        if (entry.directory) continue;
        const fs::path relative = fs::path(toWide(entry.path)).lexically_normal();
        if (relative.empty() || relative.is_absolute() || relative.has_root_name() || *relative.begin() == L"..")
            return fail(L"Caminho inválido dentro da imagem.", true);
        const fs::path destination = layout.gameDir / relative;
        const bool extracted =
            ensureDirectory(destination.parent_path(), error) &&
            image.extract(entry, destination, cancel,
                          [&](uint64_t bytes) {
                              done += bytes;
                              const int percent = total ? static_cast<int>(done * 100 / total) : 0;
                              if (percent == lastPercent) return;
                              lastPercent = percent;
                              overall = 5 + percent * 93 / 100;
                              emit(StepState::Running, percent, relative.wstring());
                          },
                          error);
        if (!extracted) {
            result.cancelled = cancel.cancelled();
            return fail(error);
        }
    }
    overall = 98;
    emit(StepState::Done, 100, L"Arquivos extraídos: " + formatBytes(done) + L".");

    step = InstallStep::Verify;
    emit(StepState::Running, 0, L"Gravando o estado da instalação...");
    if (!fileExists(layout.gameElf())) return fail(L"O executável do jogo não foi extraído.");
    if (!writeTextFileAtomic(layout.installStatePath(), "[install]\nserial=SLES_503.50\n", error)) return fail(error);
    overall = 100;
    emit(StepState::Done, 100, L"Jogo instalado.");
    result.ok = true;
    result.message = L"Jogo instalado.";
    return result;
}

bool uninstallGame(const Layout& layout, std::wstring& error) {
    error.clear();
    if (layout.portable) {
        error = L"No repositório de desenvolvimento o disco extraído não é apagado.";
        return false;
    }
    std::error_code ec;
    fs::remove(layout.installStatePath(), ec);
    // Copia traduzida do disco (atalhos para os arquivos do jogo), criada ao jogar em outro idioma.
    fs::remove_all(layout.gameDir.parent_path() / (layout.gameDir.filename().wstring() + L"-pt-BR"), ec);
    fs::remove_all(layout.gameDir, ec);
    if (ec) {
        error = L"Não foi possível apagar " + layout.gameDir.wstring();
        return false;
    }
    return true;
}

} // namespace ds
