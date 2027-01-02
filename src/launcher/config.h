#pragma once

#include "common.h"

namespace ds {

struct Settings {
    std::wstring lastIsoPath;
    int renderScale = 3; // PS2X_GS_HW_SCALE: 1, 2, 3, 4 ou 6 (4K)
    bool gpuRenderer = true;
    int windowMode = 0; // TARZAN_WINDOW_MODE: 0 janela, 1 sem borda, 2 tela cheia
    bool widescreen = true; // TARZAN_WIDESCREEN
    bool hdTextures = true; // DISNEY_TEXTURES: filtro HD nas texturas do jogo (so no renderizador GPU)
    bool vsync = true;  // TARZAN_VSYNC
    int fpsLimit = 60;  // TARZAN_FPS: 30, 50 (ritmo do disco PAL) ou 60
    std::string language; // TARZAN_IDIOMA: vazio (textos do disco) ou "pt-BR"
    bool checkUpdatesOnStart = true;
    bool closeLauncherOnPlay = false; // fecha o launcher depois que o jogo abre
};

class Config {
public:
    // A missing file is not an error: defaults are used.
    bool load(const fs::path& path, std::wstring& error);
    bool save(const fs::path& path, std::wstring& error) const;

    Settings& settings() { return settings_; }
    const Settings& settings() const { return settings_; }
    fs::path path() const { return path_; }

private:
    Settings settings_;
    fs::path path_;
};

// Valor de DISNEY_WINDOW_MODE para Settings::windowMode.
const wchar_t* windowModeEnvValue(int mode);

} // namespace ds
