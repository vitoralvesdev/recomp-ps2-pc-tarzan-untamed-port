#include "port_setup.h"
#include "language.h"
#include "pc_pad.h"
#include "retroachievements.h"

#include "ps2_recompiled_functions.h"
#include "ps2_runtime.h"
#include "raylib.h"

#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <string>

#ifdef TARZAN_VU_GENERATED
void registerGeneratedVu1Programs();  // src/generated-vu/vu1_programs.cpp
#endif

void selectTarzanRenderer(PS2Runtime& runtime); // src/platform/windows/renderer.cpp
// Ganchos do laco de apresentacao (ps2_runtime.cpp): desenho por cima do quadro e encerramento.
extern void (*g_ps2HostOverlay)();
extern void (*g_ps2HostShutdown)();

namespace {

namespace fs = std::filesystem;

std::string setting(const char* name, const char* fallback) {
    const char* value = std::getenv(name);
    return value && *value ? value : fallback;
}

// CAM_vAdjustCameraToViewport (0x3699c0) monta o frustum da camera 3D e chama osrSetFrustum(esquerda, direita,
// baixo, cima, perto, longe). Alargar so esquerda/direita nessa chamada abre o campo de visao (e os planos de corte,
// calculados dos mesmos valores) sem esticar a imagem. O HUD e as letras dos menus nao passam por aqui.
// O fundo do menu (mapa "menu", nome do mapa atual em 0x4d1990) e um cenario feito para 4:3: alargar a camera
// mostraria preto dos lados, entao nele a camera mantem a largura e corta em cima e embaixo.
constexpr uint32_t kCameraFrustumReturn = 0x369a9cu;
constexpr uint32_t kMapName = 0x4d1990u;

void widescreenFrustum(uint8_t* rdram, R5900Context* ctx, PS2Runtime* runtime) {
    if (ctx->pc == 0x3f4c80u && GPR_U32(ctx, 31) == kCameraFrustumReturn) {
        if (_stricmp(reinterpret_cast<const char*>(rdram + kMapName), "menu") == 0) {
            ctx->f[14] *= 3.0f / 4.0f;
            ctx->f[15] *= 3.0f / 4.0f;
        } else {
            ctx->f[12] *= 4.0f / 3.0f;
            ctx->f[13] *= 4.0f / 3.0f;
        }
        static bool reported = false;
        if (!reported) {
            reported = true;
            std::cout << "[widescreen] campo de visao da camera 3D alargado para 16:9" << std::endl;
        }
    }
    osrSetFrustum_0x3f4c80(rdram, ctx, runtime);
}

// Timer_ReadRDTSC (0x496620) e o unico relogio do motor (milissegundos = contador / 294912000). O original le o
// COP0 Count, que aqui soma ciclos estimados a cada volta de laco: nas esperas vazias ele corre a frente do tempo
// real e o jogo anda acelerado. Devolve o tempo do host na mesma unidade.
// O motor chama este relogio a cada quadro, entao a trava de quadros tambem e desfeita aqui: nas fases
// GAM_InitEngineState_Playing grava 1 em 0x6b00b8 (troca de quadro a cada 2 VBlanks, 25 fps) e o menu grava 0
// (a cada VBlank). TARZAN_FPS=60 (padrao) e 30 rodam o VBlank a 60 Hz, 50 mantem o do disco PAL; 30 trava a
// troca de quadro a cada 2 VBlanks.
constexpr uint32_t kFrameLock = 0x6b00b8u;

// Borrao de tela do proprio jogo: GAM_InitEngineState_StartProgram liga osrSetGlobalBlurParams(1, 256, 256, 0.5) e
// osrSwapBuffer, com o byte 0x6b05d8 ligado, mistura sobre cada quadro uma copia dele reduzida a 256x256.
// TARZAN_BLUR=0 desliga (diagnostico da imagem duplicada).
constexpr uint32_t kGlobalBlur = 0x6b05d8u;

// RetroAchievements: o relogio do motor roda na thread do jogo todo quadro, entao avalia as conquistas daqui,
// no maximo uma vez a cada 20 ms (um vblank PAL).
void cheevosFrame(uint8_t* rdram, PS2Runtime* runtime) {
    static bool started = false;
    if (!started) {
        started = true;
        TarzanCheevos::initialize(rdram, runtime->memory().getScratchpad(), PS2Runtime::getIoPaths().elfPath);
    }
    static auto last = std::chrono::steady_clock::time_point{};
    const auto now = std::chrono::steady_clock::now();
    if (now - last < std::chrono::milliseconds(20)) return;
    last = now;
    TarzanCheevos::onVBlank();
}

void hostOverlay() {
    tarzanCaptureHostPadEvents();
    TarzanCheevos::hostTick();
    TarzanCheevos::drawOverlay(GetScreenWidth(), GetScreenHeight());
}

void hostShutdown() {
    TarzanCheevos::shutdown();
    TarzanCheevos::releaseOverlaySounds();
}

// Diagnostico do som: quantas vezes o jogo passa pelo caminho de tocar (a cada 5 s no log).
uint32_t soundCalls[4]; // sincronia, pedido, pedido de canal, tocar

template <int Index, void (*Original)(uint8_t*, R5900Context*, PS2Runtime*), uint32_t Entry>
void countSound(uint8_t* rdram, R5900Context* ctx, PS2Runtime* runtime) {
    if (ctx->pc == Entry) ++soundCalls[Index];
    Original(rdram, ctx, runtime);
}

void reportSound(const uint8_t* rdram) {
    static auto next = std::chrono::steady_clock::now();
    if (std::chrono::steady_clock::now() < next) return;
    next += std::chrono::seconds(5);
    uint32_t started;
    std::memcpy(&started, rdram + 0x6D0A00, sizeof(started)); // SND_gc_bInitOK, testado por SND_fn_lPlaySnd
    std::cout << "[som-ee] iniciado=" << started << " sincronias=" << soundCalls[0] << " pedidos=" << soundCalls[1]
              << " canais=" << soundCalls[2] << " tocar=" << soundCalls[3] << std::endl;
    std::memset(soundCalls, 0, sizeof(soundCalls));
}

void hostTimer(uint8_t* rdram, R5900Context* ctx, PS2Runtime* runtime) {
    reportSound(rdram);
    cheevosFrame(rdram, runtime);
    static const bool half = setting("TARZAN_FPS", "60") == "30";
    rdram[kFrameLock] = half ? 1 : 0;
    static const bool noBlur = setting("TARZAN_BLUR", "1") == "0";
    if (noBlur) rdram[kGlobalBlur] = 0;
    using Ticks = std::chrono::duration<int64_t, std::ratio<1, 294912000>>;
    const int64_t now = std::chrono::duration_cast<Ticks>(std::chrono::steady_clock::now().time_since_epoch()).count();
    std::memcpy(rdram + (GPR_U32(ctx, 4) & 0x01FFFFFFu), &now, sizeof(now));
    ctx->pc = GPR_U32(ctx, 31);
}

// Diagnostico temporario da cor dos personagens: luzes que chegam a cada objeto iluminado. PrepareLightingMaterial
// (0x3fb520) recebe o material em a1 depois de LightObject ter escolhido as luzes: ambiente somado em
// osrGlobal+0x580, ponteiros em +0x590, rotinas de VU1 em +0x5a4 e quantidade em +0x644. Lista da fase em 0x6b0770.
void lightDiagnostic(uint8_t* rdram, R5900Context* ctx, PS2Runtime* runtime) {
    if (ctx->pc == 0x3fb520u) {
        const auto word = [rdram](uint32_t address) {
            uint32_t value = 0;
            std::memcpy(&value, rdram + (address & 0x01FFFFFFu), sizeof(value));
            return value;
        };
        const auto color = [&word](uint32_t address) {
            float v[3];
            for (int i = 0; i < 3; ++i) {
                const uint32_t bits = word(address + i * 4);
                std::memcpy(&v[i], &bits, sizeof(bits));
            }
            char text[64];
            std::snprintf(text, sizeof(text), "%.3f,%.3f,%.3f", v[0], v[1], v[2]);
            return std::string(text);
        };
        const auto number = [](uint32_t value) {
            char text[16];
            std::snprintf(text, sizeof(text), "%x", value);
            return std::string(text);
        };
        static std::map<std::string, int> seen;
        static auto next = std::chrono::steady_clock::now();
        const uint32_t global = word(0x6b00b0u), material = GPR_U32(ctx, 5);
        const uint32_t count = rdram[(global + 0x644u) & 0x01FFFFFFu];
        std::string line = "flags=" + number(rdram[(GPR_U32(ctx, 4) + 0x4cu) & 0x01FFFFFFu]) + " amb=" +
                           color(global + 0x580u) + " mamb=" + color(material + 0x10u) + " mdif=" +
                           color(material + 0x20u) + " memi=" + color(material + 0x30u) + " luzes=" + number(count);
        for (uint32_t i = 0; i < count && i < 4; ++i) {
            const uint32_t light = word(global + 0x590u + i * 4);
            line += " [tipo=" + number(word(light)) + " vu=" + number(word(global + 0x5a4u + i * 4)) + " cor=" +
                    color(light + 0xc0u) + "]";
        }
        ++seen[line];
        if (std::chrono::steady_clock::now() >= next) {
            next = std::chrono::steady_clock::now() + std::chrono::seconds(5);
            for (uint32_t i = 0; i < 256; ++i) {
                const uint32_t light = word(0x6b0770u + i * 4);
                if (!light) continue;
                std::cout << "[luz-fase] " << i << " tipo=" << word(light) << " estado="
                          << number(word(light + 4u) & 0xffffu) << " cor=" << color(light + 0xc0u)
                          << " pos=" << color(light + 0x10u) << " alcance=" << color(light + 0xe0u) << '\n';
            }
            int printed = 0;
            for (const auto& [text, times] : seen) {
                if (++printed > 40) break;
                std::cout << "[luz-obj] " << times << "x " << text << '\n';
            }
            std::cout << std::flush;
            seen.clear();
        }
    }
    PrepareLightingMaterial__FP24GEO_tdstGeometricObject_P19_OSR_VisualMaterialPP8uDMAData_0x3fb520(rdram, ctx, runtime);
}

void setupWindow(PS2Runtime& runtime) {
    const bool widescreen = setting("TARZAN_WIDESCREEN", "1") != "0";
    runtime.setHostDisplayAspect(widescreen ? 16.0f / 9.0f : 4.0f / 3.0f);
    if (widescreen) runtime.replaceFunction(0x3f4c80u, widescreenFrustum);

    if (setting("TARZAN_VSYNC", "1") != "0") SetWindowState(FLAG_VSYNC_HINT);
    g_ps2HostOverlay = hostOverlay;
    g_ps2HostShutdown = hostShutdown;

    _putenv_s("PS2X_VBLANK_HZ", setting("TARZAN_FPS", "60") == "50" ? "50" : "60");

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

// {dados}\game\SLES_503.50 (instalado) ou <projeto>\original\extracted (desenvolvimento).
fs::path dataFolder(const fs::path& disc) {
    return disc.filename() == L"extracted" ? disc.parent_path().parent_path() : disc.parent_path();
}

// Controles que o Windows ve mas o raylib nao reconhece: uma linha no formato do SDL em
// {dados}\gamecontrollerdb.txt, como no port do Skate.
void setupGamepadMappings() {
    std::ifstream file(dataFolder(PS2Runtime::getIoPaths().elfDirectory) / L"gamecontrollerdb.txt");
    if (!file) return;
    const std::string text{std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
    const bool loaded = SetGamepadMappings(text.c_str()) != 0;
    std::cout << "[input] gamecontrollerdb.txt " << (loaded ? "carregado" : "recusado") << std::endl;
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
        root = dataFolder(disc) / L"saves" / L"profile-1";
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

// Traducao (launcher -> Idioma do jogo): o jogo passa a ler uma copia da pasta do disco com os textos trocados.
void setupLanguage() {
    const std::string code = setting("TARZAN_IDIOMA", "");
    if (code.empty() || code.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ-") != std::string::npos)
        return;
    const wchar_t* chosen = _wgetenv(L"TARZAN_IDIOMAS_DIR");
    const fs::path folder = chosen && *chosen ? fs::path(chosen) : fs::path(L"languages");
    PS2Runtime::IoPaths paths = PS2Runtime::getIoPaths();
    const fs::path disc = paths.elfDirectory;
    const fs::path output = disc.parent_path() / (disc.filename().wstring() + L"-" + fs::path(code).wstring());
    std::string error;
    if (!buildTarzanLanguageDisc(disc, folder / L"texts" / (code + ".tsv"), output, error)) {
        std::cerr << "[idioma] " << code << " nao aplicado: " << error << std::endl;
        return;
    }
    paths.cdRoot = output;
    PS2Runtime::setIoPaths(paths);
    std::cout << "[idioma] " << code << std::endl;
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
    runtime.replaceFunction(0x496620u, hostTimer);
    runtime.replaceFunction(0x469ec0u, countSound<0, SND_fn_vSynchroSound_0x469ec0, 0x469ec0u>);
    runtime.replaceFunction(0x46a2f0u, countSound<1, SND_fn_lSendRequestSound_0x46a2f0, 0x46a2f0u>);
    runtime.replaceFunction(0x46a330u, countSound<2, SND_fn_lSendRequestChannelSound_0x46a330, 0x46a330u>);
    runtime.replaceFunction(0x46bf70u, countSound<3, SND_fn_lPlaySnd_0x46bf70, 0x46bf70u>);
    runtime.replaceFunction(0x3fb520u, lightDiagnostic);
    setupSaves();
    setupLanguage();
    setupWindow(runtime);
    setupGamepadMappings();
    selectTarzanRenderer(runtime);
}
