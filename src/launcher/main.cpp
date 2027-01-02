// Launcher do Tarzan Untamed, no modelo do launcher do port do Extreme Skate Adventure.
// Contrato do RecompLauncher (recomplauncher.json):
//   --prepare --game=<iso>  extrai o disco; imprime "progress <0..1> <texto>" e "wrong-input game <motivo>"
//   --play                  abre o jogo sem janela; sai com 20 se ainda não foi instalado
#include "app.h"
#include "install.h"
#include "layout.h"
#include "package.h"

#include <objbase.h>
#include <shellapi.h>

#include <algorithm>
#include <cstdio>

namespace {

void line(const std::wstring& text) {
    const std::string utf8 = ds::toUtf8(text) + "\n";
    std::fwrite(utf8.data(), 1, utf8.size(), stdout);
    std::fflush(stdout);
}

int prepare(const ds::Layout& layout, const std::wstring& iso) {
    if (ds::inspectPackageForLaunch(layout).find(L"Dados originais")->status == ds::CheckStatus::Ok) {
        line(L"progress 1 Already built");
        return 0;
    }
    if (iso.empty()) {
        line(L"Escolha a ISO europeia (SLES_503.50).");
        return 1;
    }
    ds::Settings settings;
    ds::InstallOptions options;
    options.isoPath = iso;
    ds::CancelToken cancel;
    int last = -1;
    const ds::InstallResult result = ds::performInstall(layout, settings, options, cancel, [&](const ds::InstallEvent& e) {
        if (e.overallPercent == last) return;
        last = e.overallPercent;
        wchar_t text[64];
        swprintf(text, 64, L"progress %.2f Extracting the disc", std::min(e.overallPercent / 100.0, 0.99));
        line(text);
    });
    if (result.ok) line(L"progress 1 " + result.message);
    else line((result.wrongImage ? L"wrong-input game " : L"") + result.message);
    return result.ok ? 0 : result.wrongImage ? 2 : 1;
}

} // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int) {
    int count = 0;
    LPWSTR* arguments = CommandLineToArgvW(GetCommandLineW(), &count);
    bool preparing = false, playNow = false;
    std::wstring iso;
    for (int i = 1; i < count; ++i) {
        const std::wstring a = arguments[i];
        if (a == L"--prepare") preparing = true;
        else if (a == L"--play") playNow = true;
        else if (a.rfind(L"--game=", 0) == 0) iso = a.substr(7);
    }
    LocalFree(arguments);

    const ds::Layout layout = ds::Layout::detect(ds::thisExecutablePath());
    if (preparing) return prepare(layout, iso);
    if (playNow) {
        const int code = ds::playWithoutWindow(layout);
        if (code == ds::kPlayNotInstalled) line(L"O jogo ainda não foi instalado.");
        return code;
    }

    const HRESULT com = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    ds::App& app = ds::App::instance();
    int code = 1;
    if (app.initialize(instance, false)) code = app.run();
    app.shutdown();
    if (SUCCEEDED(com)) CoUninitialize();
    return code;
}
