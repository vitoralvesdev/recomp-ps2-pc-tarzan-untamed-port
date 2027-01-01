// Launcher do Tarzan Untamed: instala a partir da ISO do jogador e abre o runtime.
// Contrato do RecompLauncher (recomplauncher.json):
//   --prepare --game=<iso>  extrai o disco; imprime "progress <0..1> <texto>" e "wrong-input game <motivo>"
//   --play                  abre o jogo sem janela; sai com 20 se ainda nao foi instalado
#include "common.h"
#include "iso.h"

#include <commdlg.h>
#include <shellapi.h>

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <thread>

namespace {

namespace fs = std::filesystem;

constexpr wchar_t kBootElf[] = L"SLES_503.50";
constexpr wchar_t kRuntime[] = L"TarzanUntamedRuntime.exe";
constexpr wchar_t kTitle[] = L"Tarzan Untamed";

struct Layout {
    fs::path exeDir, game, saves, logs, state, runtime;
    bool development = false; // repositorio: o disco extraido ja esta no lugar
    fs::path elf() const { return game / kBootElf; }
    fs::path installState() const { return state / L"install-state.ini"; }
    bool installed() const { return (development || ds::fileExists(installState())) && ds::fileExists(elf()); }
};

std::wstring environment(const wchar_t* name) {
    wchar_t buffer[32768]{};
    const DWORD n = GetEnvironmentVariableW(name, buffer, 32768);
    return n > 0 && n < 32768 ? std::wstring(buffer, n) : std::wstring();
}

Layout detect() {
    Layout l;
    l.exeDir = ds::thisExecutablePath().parent_path();
    l.runtime = l.exeDir / L"runtime" / kRuntime;
    fs::path data = environment(L"RECOMPLAUNCHER_DATA");
    std::error_code ec;
    if (data.empty() && fs::is_directory(l.exeDir / L"original" / L"extracted", ec)) {
        data = l.exeDir; // repositorio de desenvolvimento
        l.game = l.exeDir / L"original" / L"extracted";
        l.development = true;
    } else {
        if (data.empty()) data = ds::localAppDataDirectory() / L"HighSky" / L"TarzanUntamed";
        l.game = data / L"game";
    }
    l.saves = data / L"saves";
    l.logs = data / L"logs";
    l.state = data / L"launcher";
    return l;
}

void line(const std::wstring& text) {
    const std::string utf8 = ds::toUtf8(text) + "\n";
    std::fwrite(utf8.data(), 1, utf8.size(), stdout);
    std::fflush(stdout);
}

// 0 = pronto, 1 = falha, 2 = imagem recusada.
int install(const Layout& l, const fs::path& isoPath, const std::function<void(double)>& progress,
            std::wstring& message) {
    std::wstring error;
    ds::IsoImage iso;
    if (!iso.open(isoPath, error)) { message = error; return 2; }
    if (!iso.find(kBootElf)) {
        message = L"Esta imagem não é o disco europeu (SLES_503.50).";
        return 2;
    }
    for (const fs::path& dir : {l.game, l.saves, l.logs, l.state})
        if (!ds::ensureDirectory(dir, error)) { message = error; return 1; }

    const uint64_t total = iso.payloadBytes();
    uint64_t done = 0;
    ds::CancelToken cancel;
    for (const ds::IsoEntry& entry : iso.entries()) {
        if (entry.directory) continue;
        const fs::path relative = fs::path(ds::toWide(entry.path)).lexically_normal();
        if (relative.empty() || relative.is_absolute() || relative.has_root_name() || *relative.begin() == L"..") {
            message = L"Caminho inválido dentro da imagem.";
            return 2;
        }
        const fs::path destination = l.game / relative;
        if (!ds::ensureDirectory(destination.parent_path(), error) ||
            !iso.extract(entry, destination, cancel, [&](uint64_t bytes) {
                done += bytes;
                if (total) progress(static_cast<double>(done) / static_cast<double>(total));
            }, error)) {
            message = error;
            return 1;
        }
    }
    if (!ds::writeTextFileAtomic(l.installState(), "[install]\nserial=SLES_503.50\n", error)) {
        message = error;
        return 1;
    }
    message = L"Jogo instalado.";
    return 0;
}

// Opcoes de video em {dados}\launcher\config.ini, com as mesmas chaves do port do Skate. O RecompLauncher
// escreve o mesmo arquivo (recomplauncher.json).
struct Settings {
    int renderScale = 3; // PS2X_GS_HW_SCALE
    int windowMode = 0;  // indice em kWindowModes
    bool widescreen = true;
};
constexpr int kScales[] = {1, 2, 3, 4, 6};
constexpr const wchar_t* kScaleLabels[] = {L"Original (512 x 448)", L"2x (1024 x 896) - 720p",
                                           L"3x (1536 x 1344) - 1080p", L"4x (2048 x 1792) - 1440p",
                                           L"4K (3072 x 2688)"};
constexpr const wchar_t* kWindowModes[] = {L"windowed", L"borderless", L"fullscreen"};
constexpr const wchar_t* kWindowLabels[] = {L"Janela", L"Sem borda", L"Tela cheia"};

Settings loadSettings(const Layout& l) {
    Settings s;
    std::ifstream file(l.state / L"config.ini", std::ios::binary);
    std::string text;
    while (std::getline(file, text)) {
        while (!text.empty() && (text.back() == '\r' || text.back() == ' ')) text.pop_back();
        const size_t equals = text.find('=');
        if (equals == std::string::npos) continue;
        const std::string key = text.substr(0, equals), value = text.substr(equals + 1);
        if (key == "render_scale") {
            for (int scale : kScales)
                if (value == std::to_string(scale)) s.renderScale = scale;
        } else if (key == "window_mode") {
            for (int i = 0; i < 3; ++i)
                if (value == ds::toUtf8(kWindowModes[i])) s.windowMode = i;
        } else if (key == "widescreen") {
            s.widescreen = value != "0";
        }
    }
    return s;
}

bool saveSettings(const Layout& l, const Settings& s, std::wstring& error) {
    const std::string text = "render_scale=" + std::to_string(s.renderScale) +
                             "\r\nwindow_mode=" + ds::toUtf8(kWindowModes[s.windowMode]) +
                             "\r\nwidescreen=" + (s.widescreen ? "1" : "0") + "\r\n";
    return ds::ensureDirectory(l.state, error) && ds::writeTextFileAtomic(l.state / L"config.ini", text, error);
}

void applyEnvironment(const Layout& l) {
    const Settings s = loadSettings(l);
    // No modo Big Picture do RecompLauncher o jogo e visto do sofa: tela cheia.
    const int window = environment(L"RECOMPLAUNCHER_MODE") == L"bigpicture" ? 2 : s.windowMode;
    SetEnvironmentVariableW(L"PS2X_GS_HW_SCALE", std::to_wstring(s.renderScale).c_str());
    SetEnvironmentVariableW(L"TARZAN_WINDOW_MODE", kWindowModes[window]);
    SetEnvironmentVariableW(L"TARZAN_WIDESCREEN", s.widescreen ? L"1" : L"0");
    SetEnvironmentVariableW(L"TARZAN_SAVE_ROOT", (l.saves / L"profile-1").c_str());
}

// Abre o runtime com as opcoes escolhidas, os saves em saves\profile-1 e o log em logs\game.log.
bool startGame(const Layout& l, PROCESS_INFORMATION& process, std::wstring& error) {
    if (!ds::fileExists(l.runtime)) { error = L"Falta " + l.runtime.wstring(); return false; }
    if (!ds::ensureDirectory(l.saves, error) || !ds::ensureDirectory(l.logs, error)) return false;
    SECURITY_ATTRIBUTES inherit{sizeof(inherit), nullptr, TRUE};
    HANDLE log = CreateFileW((l.logs / L"game.log").c_str(), GENERIC_WRITE, FILE_SHARE_READ, &inherit,
                             CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    STARTUPINFOW startup{sizeof(startup)};
    if (log != INVALID_HANDLE_VALUE) {
        startup.dwFlags = STARTF_USESTDHANDLES;
        startup.hStdOutput = startup.hStdError = log;
    }
    applyEnvironment(l);
    std::wstring command = ds::quoteArgument(l.runtime.wstring()) + L" " + ds::quoteArgument(l.elf().wstring());
    const BOOL ok = CreateProcessW(l.runtime.c_str(), command.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW,
                                   nullptr, l.logs.c_str(), &startup, &process);
    if (!ok) error = ds::windowsErrorMessage(GetLastError());
    if (log != INVALID_HANDLE_VALUE) CloseHandle(log);
    return ok == TRUE;
}

int play(const Layout& l, std::wstring& error) {
    if (!l.installed()) { error = L"O jogo ainda não foi instalado."; return 20; }
    PROCESS_INFORMATION process{};
    if (!startGame(l, process, error)) return 1;
    WaitForSingleObject(process.hProcess, INFINITE);
    DWORD code = 0;
    GetExitCodeProcess(process.hProcess, &code);
    CloseHandle(process.hProcess);
    CloseHandle(process.hThread);
    return static_cast<int>(code);
}

// --- janela --------------------------------------------------------------------
constexpr int kInstall = 1, kPlay = 2, kScale = 3, kWindow = 4, kWide = 5;
constexpr UINT kProgress = WM_APP, kDone = WM_APP + 1;
HWND gStatus, gInstall, gPlay, gScale, gWindow, gWide;
Layout gLayout;
bool gBusy = false;

void storeSettings(HWND window) {
    Settings s;
    s.renderScale = kScales[std::max<LRESULT>(0, SendMessageW(gScale, CB_GETCURSEL, 0, 0))];
    s.windowMode = static_cast<int>(std::max<LRESULT>(0, SendMessageW(gWindow, CB_GETCURSEL, 0, 0)));
    s.widescreen = SendMessageW(gWide, BM_GETCHECK, 0, 0) == BST_CHECKED;
    std::wstring error;
    if (!saveSettings(gLayout, s, error)) MessageBoxW(window, error.c_str(), kTitle, MB_ICONERROR);
}

void refresh() {
    SetWindowTextW(gStatus, gLayout.installed() ? L"Pronto para jogar."
                                                : L"Escolha a sua ISO europeia (SLES_503.50) para instalar.");
    EnableWindow(gInstall, !gBusy);
    EnableWindow(gPlay, !gBusy && gLayout.installed());
}

void chooseAndInstall(HWND window) {
    wchar_t path[32768]{};
    OPENFILENAMEW dialog{sizeof(dialog)};
    dialog.hwndOwner = window;
    dialog.lpstrFilter = L"Imagem de disco (*.iso)\0*.iso\0";
    dialog.lpstrFile = path;
    dialog.nMaxFile = 32768;
    dialog.Flags = OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;
    if (!GetOpenFileNameW(&dialog)) return;
    gBusy = true;
    refresh();
    std::thread([window, iso = fs::path(path)] {
        int last = -1;
        auto* message = new std::wstring;
        const int result = install(gLayout, iso, [&](double value) {
            const int percent = static_cast<int>(value * 100);
            if (percent != last) PostMessageW(window, kProgress, last = percent, 0);
        }, *message);
        PostMessageW(window, kDone, result, reinterpret_cast<LPARAM>(message));
    }).detach();
}

LRESULT CALLBACK windowProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
    switch (message) {
    case WM_COMMAND:
        if ((LOWORD(wparam) == kScale || LOWORD(wparam) == kWindow) && HIWORD(wparam) == CBN_SELCHANGE)
            storeSettings(window);
        if (LOWORD(wparam) == kWide) storeSettings(window);
        if (LOWORD(wparam) == kInstall) chooseAndInstall(window);
        if (LOWORD(wparam) == kPlay) {
            PROCESS_INFORMATION process{};
            std::wstring error;
            if (startGame(gLayout, process, error)) {
                CloseHandle(process.hProcess);
                CloseHandle(process.hThread);
                DestroyWindow(window);
            } else {
                MessageBoxW(window, error.c_str(), kTitle, MB_ICONERROR);
            }
        }
        return 0;
    case kProgress:
        SetWindowTextW(gStatus, (L"Instalando: " + std::to_wstring(wparam) + L"%").c_str());
        return 0;
    case kDone: {
        std::unique_ptr<std::wstring> text(reinterpret_cast<std::wstring*>(lparam));
        gBusy = false;
        refresh();
        if (wparam != 0) MessageBoxW(window, text->c_str(), kTitle, MB_ICONERROR);
        return 0;
    }
    case WM_CLOSE:
        if (!gBusy) DestroyWindow(window);
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(window, message, wparam, lparam);
}

int runWindow(HINSTANCE instance) {
    WNDCLASSW cls{};
    cls.lpfnWndProc = windowProc;
    cls.hInstance = instance;
    cls.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    cls.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_BTNFACE + 1);
    cls.lpszClassName = L"TarzanLauncher";
    RegisterClassW(&cls);
    HWND window = CreateWindowExW(0, cls.lpszClassName, kTitle, WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
                                  CW_USEDEFAULT, CW_USEDEFAULT, 480, 340, nullptr, nullptr, instance, nullptr);
    const auto font = reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT));
    auto child = [&](const wchar_t* type, const wchar_t* text, DWORD style, int x, int y, int w, int h, int id) {
        HWND c = CreateWindowExW(0, type, text, WS_CHILD | WS_VISIBLE | style, x, y, w, h, window,
                                 reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), instance, nullptr);
        SendMessageW(c, WM_SETFONT, font, TRUE);
        return c;
    };
    gStatus = child(L"STATIC", L"", SS_CENTER, 20, 30, 424, 24, 0);
    const Settings settings = loadSettings(gLayout);
    child(L"STATIC", L"Resolução", 0, 40, 74, 110, 20, 0);
    gScale = child(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL, 156, 70, 268, 200, kScale);
    for (const wchar_t* label : kScaleLabels) SendMessageW(gScale, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(label));
    for (int i = 0; i < 5; ++i)
        if (kScales[i] == settings.renderScale) SendMessageW(gScale, CB_SETCURSEL, i, 0);
    child(L"STATIC", L"Janela", 0, 40, 110, 110, 20, 0);
    gWindow = child(L"COMBOBOX", L"", CBS_DROPDOWNLIST, 156, 106, 268, 200, kWindow);
    for (const wchar_t* label : kWindowLabels) SendMessageW(gWindow, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(label));
    SendMessageW(gWindow, CB_SETCURSEL, settings.windowMode, 0);
    gWide = child(L"BUTTON", L"Widescreen 16:9 (mais cenário dos lados)", BS_AUTOCHECKBOX, 156, 142, 268, 24, kWide);
    SendMessageW(gWide, BM_SETCHECK, settings.widescreen ? BST_CHECKED : BST_UNCHECKED, 0);
    gInstall = child(L"BUTTON", L"Escolher ISO e instalar", BS_PUSHBUTTON, 40, 220, 180, 40, kInstall);
    gPlay = child(L"BUTTON", L"JOGAR", BS_DEFPUSHBUTTON, 244, 220, 180, 40, kPlay);
    refresh();
    ShowWindow(window, SW_SHOW);
    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return static_cast<int>(msg.wParam);
}

} // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int) {
    int count = 0;
    LPWSTR* arguments = CommandLineToArgvW(GetCommandLineW(), &count);
    bool prepare = false, playNow = false;
    std::wstring iso;
    for (int i = 1; i < count; ++i) {
        const std::wstring a = arguments[i];
        if (a == L"--prepare") prepare = true;
        else if (a == L"--play") playNow = true;
        else if (a.rfind(L"--game=", 0) == 0) iso = a.substr(7);
    }
    LocalFree(arguments);

    gLayout = detect();
    std::wstring error;
    if (playNow) {
        const int code = play(gLayout, error);
        if (!error.empty()) line(error);
        return code;
    }
    if (!prepare) return runWindow(instance);

    if (gLayout.installed()) { line(L"progress 1 Already built"); return 0; }
    if (iso.empty()) { line(L"Escolha a ISO europeia (SLES_503.50)."); return 1; }
    int last = -1;
    const int result = install(gLayout, iso, [&](double value) {
        const int percent = static_cast<int>(value * 100);
        if (percent == last) return;
        last = percent;
        wchar_t text[64];
        swprintf(text, 64, L"progress %.2f Extracting the disc", std::min(value, 0.99));
        line(text);
    }, error);
    if (result == 0) line(L"progress 1 " + error);
    else line((result == 2 ? L"wrong-input game " : L"") + error);
    return result;
}
