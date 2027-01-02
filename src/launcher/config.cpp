#include "config.h"

#include <algorithm>
#include <cwchar>
#include <sstream>

namespace ds {
namespace {

std::string serialize(const Settings& settings) {
    std::ostringstream out;
    out << "; Tarzan Untamed - configuracoes do launcher (o RecompLauncher escreve o mesmo arquivo)\r\n";
    out << "[launcher]\r\n";
    out << "last_iso=" << toUtf8(settings.lastIsoPath) << "\r\n";
    out << "render_scale=" << settings.renderScale << "\r\n";
    out << "renderer=" << (settings.gpuRenderer ? "gpu" : "software") << "\r\n";
    out << "window_mode=" << (settings.windowMode == 1 ? "borderless"
                              : settings.windowMode == 2 ? "fullscreen" : "windowed") << "\r\n";
    out << "widescreen=" << (settings.widescreen ? 1 : 0) << "\r\n";
    out << "textures=" << (settings.hdTextures ? "hd" : "original") << "\r\n";
    out << "vsync=" << (settings.vsync ? 1 : 0) << "\r\n";
    out << "fps_limit=" << settings.fpsLimit << "\r\n";
    out << "language=" << settings.language << "\r\n";
    out << "check_updates=" << (settings.checkUpdatesOnStart ? 1 : 0) << "\r\n";
    out << "close_on_play=" << (settings.closeLauncherOnPlay ? 1 : 0) << "\r\n";
    return out.str();
}

bool parseBool(const std::string& value, bool fallback) {
    const std::string normalized = trimUtf8(value);
    if (normalized == "1" || normalized == "true" || normalized == "yes") return true;
    if (normalized == "0" || normalized == "false" || normalized == "no") return false;
    return fallback;
}

} // namespace

const wchar_t* windowModeEnvValue(int mode) {
    switch (mode) {
    case 1: return L"borderless";
    case 2: return L"fullscreen";
    default: return L"windowed";
    }
}

bool Config::load(const fs::path& path, std::wstring& error) {
    path_ = path;
    error.clear();
    std::error_code ec;
    if (!fs::exists(path, ec)) return true;
    std::vector<uint8_t> bytes;
    if (!readFileBytes(path, bytes, 1024 * 1024, error)) return false;
    std::string text(bytes.begin(), bytes.end());
    if (text.size() >= 3 && static_cast<unsigned char>(text[0]) == 0xef &&
        static_cast<unsigned char>(text[1]) == 0xbb &&
        static_cast<unsigned char>(text[2]) == 0xbf) {
        text.erase(0, 3);
    }
    std::istringstream input(text);
    std::string line;
    while (std::getline(input, line)) {
        line = trimUtf8(line);
        if (line.empty() || line[0] == ';' || line[0] == '#' || line[0] == '[') continue;
        const size_t equals = line.find('=');
        if (equals == std::string::npos) continue;
        const std::string key = trimUtf8(line.substr(0, equals));
        const std::string value = trimUtf8(line.substr(equals + 1));
        if (key == "last_iso") {
            settings_.lastIsoPath = toWide(value);
        } else if (key == "render_scale") {
            for (int scale : {1, 2, 3, 4, 6})
                if (value == std::to_string(scale)) settings_.renderScale = scale;
        } else if (key == "renderer") {
            settings_.gpuRenderer = value != "software";
        } else if (key == "window_mode") {
            settings_.windowMode = value == "borderless" ? 1 : value == "fullscreen" ? 2 : 0;
        } else if (key == "widescreen") {
            settings_.widescreen = parseBool(value, true);
        } else if (key == "textures") {
            settings_.hdTextures = value != "original";
        } else if (key == "vsync") {
            settings_.vsync = parseBool(value, true);
        } else if (key == "language") {
            settings_.language = value == "pt-BR" ? "pt-BR" : "";
        } else if (key == "fps_limit") {
            settings_.fpsLimit = value == "30" ? 30 : value == "50" ? 50 : 60;
        } else if (key == "check_updates") {
            settings_.checkUpdatesOnStart = parseBool(value, true);
        } else if (key == "close_on_play") {
            settings_.closeLauncherOnPlay = parseBool(value, false);
        }
    }
    return true;
}

bool Config::save(const fs::path& path, std::wstring& error) const {
    return writeTextFileAtomic(path, serialize(settings_), error);
}

} // namespace ds
