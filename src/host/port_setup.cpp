#include "port_setup.h"

#include "ps2_recompiled_functions.h"
#include "ps2_runtime.h"
#include "raylib.h"

#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <iostream>
#include <string>

#ifdef TARZAN_VU_GENERATED
void registerGeneratedVu1Programs();  // src/generated-vu/vu1_programs.cpp
#endif

void selectTarzanRenderer(PS2Runtime& runtime); // src/platform/windows/renderer.cpp

namespace {

namespace fs = std::filesystem;

std::string setting(const char* name, const char* fallback) {
    const char* value = std::getenv(name);
    return value && *value ? value : fallback;
}

// CAM_vAdjustCameraToViewport (0x3699c0) monta o frustum da camera 3D e chama osrSetFrustum(esquerda, direita,
// baixo, cima, perto, longe). Alargar so esquerda/direita nessa chamada abre o campo de visao (e os planos de corte,
// calculados dos mesmos valores) sem esticar a imagem. Menus e HUD nao passam por aqui.
constexpr uint32_t kCameraFrustumReturn = 0x369a9cu;

void widescreenFrustum(uint8_t* rdram, R5900Context* ctx, PS2Runtime* runtime) {
    if (ctx->pc == 0x3f4c80u && GPR_U32(ctx, 31) == kCameraFrustumReturn) {
        ctx->f[12] *= 4.0f / 3.0f;
        ctx->f[13] *= 4.0f / 3.0f;
        static bool reported = false;
        if (!reported) {
            reported = true;
            std::cout << "[widescreen] campo de visao da camera 3D alargado para 16:9" << std::endl;
        }
    }
    osrSetFrustum_0x3f4c80(rdram, ctx, runtime);
}

void setupWindow(PS2Runtime& runtime) {
    const bool widescreen = setting("TARZAN_WIDESCREEN", "1") != "0";
    runtime.setHostDisplayAspect(widescreen ? 16.0f / 9.0f : 4.0f / 3.0f);
    if (widescreen) runtime.replaceFunction(0x3f4c80u, widescreenFrustum);

    SetExitKey(KEY_NULL); // o padrao do raylib fecha o jogo no Esc, sem chance de salvar
    SetWindowTitle("Tarzan Untamed");
    const std::string mode = setting("TARZAN_WINDOW_MODE", "windowed");
    if (mode == "borderless" || mode == "fullscreen") {
        // Os dois usam janela sem borda: a tela cheia exclusiva do GLFW minimiza ao perder o foco.
        ToggleBorderlessWindowed();
    } else {
        const int monitor = GetCurrentMonitor();
        const int height = GetMonitorHeight(monitor) >= 1080 ? 720 : 540;
        const int width = widescreen ? height * 16 / 9 : height * 4 / 3;
        SetWindowSize(width, height);
        const Vector2 origin = GetMonitorPosition(monitor);
        SetWindowPosition(static_cast<int>(origin.x) + (GetMonitorWidth(monitor) - width) / 2,
                          static_cast<int>(origin.y) + (GetMonitorHeight(monitor) - height) / 2);
    }
}

// Saves: arquivos comuns do Windows em {dados}\saves\profile-1 (TARZAN_SAVE_ROOT), como no port do Skate.
// Saves antigos, gravados em mc0 ao lado do executavel do disco, sao copiados uma vez.
void setupSaves() {
    PS2Runtime::IoPaths paths = PS2Runtime::getIoPaths();
    const fs::path disc = paths.elfDirectory;
    fs::path root;
    if (const wchar_t* chosen = _wgetenv(L"TARZAN_SAVE_ROOT"); chosen && *chosen) {
        root = chosen;
    } else {
        // {dados}\game\SLES_503.50 (instalado) ou <projeto>\original\extracted (desenvolvimento).
        const fs::path data = disc.filename() == L"extracted" ? disc.parent_path().parent_path() : disc.parent_path();
        root = data / L"saves" / L"profile-1";
    }
    std::error_code ec;
    const bool fresh = !fs::exists(root, ec) || fs::is_empty(root, ec);
    fs::create_directories(root, ec);
    const fs::path old = disc / L"mc0";
    if (fresh && fs::is_directory(old, ec)) {
        fs::copy(old, root, fs::copy_options::recursive | fs::copy_options::skip_existing, ec);
        if (ec) std::cerr << "[saves] nao foi possivel copiar os saves antigos: " << ec.message() << std::endl;
    }
    paths.mcRoot = root;
    PS2Runtime::setIoPaths(paths);
    std::wcout << L"[saves] " << PS2Runtime::getIoPaths().mcRoot.wstring() << std::endl;
}

} // namespace

void setupTarzanPort(PS2Runtime& runtime) {
#ifdef TARZAN_VU_GENERATED
    registerGeneratedVu1Programs();
#endif
    // Microprogramas de VU1 do jogo, para recompila-los: salvos uma vez na pasta de trabalho (logs).
    if (setting("PS2X_VU1_CAPTURE", "").empty()) _putenv_s("PS2X_VU1_CAPTURE", "vu1");
    // Sem launcher (Jogar.cmd, testes): mesma qualidade padrao do launcher, 3x (1080p).
    if (setting("PS2X_GS_HW_SCALE", "").empty()) _putenv_s("PS2X_GS_HW_SCALE", "3");
    setupSaves();
    setupWindow(runtime);
    selectTarzanRenderer(runtime);
}
