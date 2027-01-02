// Formatos (BF_ReadBlock 0x475740, CDictionnary::Load 0x47b070 e CalculateCheckSum 0x47b670):
//  - X.FAT: antes de cada nome "/gamedata/...", a 24 bytes: posicao no X.000, tamanho, soma dos blocos comprimidos.
//  - bloco: tamanho, tamanho comprimido, 0xDEADBABE, flags (1 = LZO1X, 2 = ultimo), dados.
//  - .etf: cabecalho de 26 bytes (+12 = soma dos bytes das frases, +16 = quantidade), frases com o tamanho
//    na frente, em UTF-16LE terminado em zero, e depois os nomes internos.
#include "language.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <map>
#include <stdexcept>
#include <unordered_map>
#include <vector>

namespace fs = std::filesystem;

namespace {

using Bytes = std::vector<uint8_t>;

constexpr uint32_t kMagic = 0xDEADBABEu;
constexpr size_t kBlockSize = 8192;

uint32_t u32(const Bytes& b, size_t at) {
    uint32_t v;
    if (at + 4 > b.size()) throw std::runtime_error("arquivo do jogo truncado");
    std::memcpy(&v, b.data() + at, 4);
    return v;
}
void put32(Bytes& b, size_t at, uint32_t v) { std::memcpy(b.data() + at, &v, 4); }
void add32(Bytes& b, uint32_t v) { b.insert(b.end(), reinterpret_cast<uint8_t*>(&v), reinterpret_cast<uint8_t*>(&v) + 4); }

Bytes readFile(const fs::path& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) throw std::runtime_error("nao abriu " + path.filename().string());
    return Bytes(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}
void writeFile(const fs::path& path, const Bytes& data) {
    std::error_code ec;
    fs::remove(path, ec); // pode ser um atalho para o original: nunca escrever por cima
    std::ofstream out(path, std::ios::binary);
    out.write(reinterpret_cast<const char*>(data.data()), static_cast<std::streamsize>(data.size()));
    if (!out) throw std::runtime_error("nao gravou " + path.filename().string());
}

Bytes lzo1x(const uint8_t* src, size_t size) {
    Bytes out;
    size_t ip = 0;
    const auto next = [&]() -> uint32_t {
        if (ip >= size) throw std::runtime_error("bloco comprimido truncado");
        return src[ip++];
    };
    const auto run = [&](uint32_t base) {
        uint32_t n = 0, byte;
        while ((byte = next()) == 0) n += 255;
        return n + base + byte;
    };
    const auto literals = [&](uint32_t n) {
        if (ip + n > size) throw std::runtime_error("bloco comprimido truncado");
        out.insert(out.end(), src + ip, src + ip + n);
        ip += n;
    };
    uint32_t state = 0;
    if (size && src[0] > 17) {
        const uint32_t n = next() - 17;
        literals(n);
        state = n < 4 ? n : 4;
    }
    for (;;) {
        const uint32_t t = next();
        uint32_t distance, length;
        if (t < 16) {
            if (state == 0) {
                literals((t ? t : run(15)) + 3);
                state = 4;
                continue;
            }
            distance = (state < 4 ? 1u : 2049u) + (t >> 2) + (next() << 2);
            length = state < 4 ? 2 : 3;
            state = t & 3;
        } else if (t >= 64) {
            distance = 1 + ((t >> 2) & 7) + (next() << 3);
            length = (t >> 5) + 1;
            state = t & 3;
        } else {
            length = (t >= 32 ? ((t & 31) ? (t & 31) : run(31)) : ((t & 7) ? (t & 7) : run(7))) + 2;
            uint32_t low = next();
            low |= next() << 8;
            state = low & 3;
            if (t >= 32) {
                distance = 1 + (low >> 2);
            } else {
                distance = ((t & 8) << 11) + (low >> 2);
                if (distance == 0) return out;
                distance += 0x4000;
            }
        }
        if (distance > out.size()) throw std::runtime_error("bloco comprimido invalido");
        for (uint32_t i = 0; i < length; ++i) out.push_back(out[out.size() - distance]);
        literals(state);
    }
}

// Um X.000 + X.FAT. Os arquivos trocados vao para o fim do .000, sem compressao.
struct BigFile {
    Bytes fat, data;

    size_t find(const std::string& name) const { // posicao dos tres campos do arquivo
        const std::string needle = name + '\0';
        const auto hit = std::search(fat.begin(), fat.end(), needle.begin(), needle.end());
        if (hit == fat.end() || hit - fat.begin() < 24) throw std::runtime_error("nao achou " + name);
        return static_cast<size_t>(hit - fat.begin()) - 24;
    }
    std::vector<std::string> names(const std::string& prefix) const {
        std::vector<std::string> found;
        auto from = fat.begin();
        while ((from = std::search(from, fat.end(), prefix.begin(), prefix.end())) != fat.end()) {
            const auto end = std::find(from, fat.end(), 0);
            std::string name(from, end);
            if (!name.empty() && name.back() != '/') found.push_back(name);
            from = end;
        }
        return found;
    }
    Bytes read(const std::string& name) const {
        const size_t at = find(name);
        size_t offset = u32(fat, at);
        const size_t size = u32(fat, at + 4);
        Bytes out;
        while (out.size() < size) {
            const uint32_t plain = u32(data, offset), packed = u32(data, offset + 4);
            if (u32(data, offset + 8) != kMagic) throw std::runtime_error("bloco desconhecido em " + name);
            const bool compressed = (data.at(offset + 12) & 1) != 0;
            const size_t stored = compressed ? packed : plain;
            offset += 13;
            if (offset + stored > data.size()) throw std::runtime_error("arquivo do jogo truncado");
            const Bytes block = compressed ? lzo1x(data.data() + offset, stored)
                                           : Bytes(data.begin() + offset, data.begin() + offset + stored);
            if (block.size() != plain || plain == 0) throw std::runtime_error("bloco invalido em " + name);
            out.insert(out.end(), block.begin(), block.end());
            offset += stored;
        }
        return out;
    }
    void replace(const std::string& name, const Bytes& content) {
        const size_t at = find(name);
        put32(fat, at, static_cast<uint32_t>(data.size()));
        put32(fat, at + 4, static_cast<uint32_t>(content.size()));
        put32(fat, at + 8, static_cast<uint32_t>(content.size()));
        for (size_t from = 0; from < content.size(); from += kBlockSize) {
            const size_t n = std::min(kBlockSize, content.size() - from);
            add32(data, static_cast<uint32_t>(n));
            add32(data, static_cast<uint32_t>(n));
            add32(data, kMagic);
            data.push_back(from + n == content.size() ? 2 : 0);
            data.insert(data.end(), content.begin() + from, content.begin() + from + n);
        }
    }
};

// ---------------------------------------------------------------- textos

uint64_t fnv1a(const std::string& text) {
    uint64_t hash = 0xcbf29ce484222325ull;
    for (const unsigned char c : text) hash = (hash ^ c) * 0x100000001b3ull;
    return hash;
}

std::string toUtf8(const std::u16string& text) { // o jogo so usa o plano basico
    std::string out;
    for (const uint32_t c : text) {
        if (c < 0x80) out += static_cast<char>(c);
        else if (c < 0x800) { out += static_cast<char>(0xC0 | (c >> 6)); out += static_cast<char>(0x80 | (c & 63)); }
        else { out += static_cast<char>(0xE0 | (c >> 12)); out += static_cast<char>(0x80 | ((c >> 6) & 63)); out += static_cast<char>(0x80 | (c & 63)); }
    }
    return out;
}

// Traducao para as letras do jogo. {87} etc. sao os icones de botao. A fonte nao tem Ã e Õ: eles sao
// desenhados no lugar de Ä e Ö, que o portugues nao usa.
std::u16string toGame(const std::string& utf8) {
    std::u16string out;
    for (size_t i = 0; i < utf8.size();) {
        const unsigned char a = utf8[i];
        if (a == '{' && i + 3 < utf8.size() && utf8[i + 3] == '}') {
            out += static_cast<char16_t>(std::stoul(utf8.substr(i + 1, 2), nullptr, 16));
            i += 4;
            continue;
        }
        const int extra = a >= 0xE0 ? 2 : a >= 0xC0 ? 1 : 0;
        uint32_t c = extra == 2 ? a & 15 : extra == 1 ? a & 31 : a;
        for (int k = 1; k <= extra && i + k < utf8.size(); ++k) c = (c << 6) | (utf8[i + k] & 63);
        i += 1 + extra;
        if (c == 0xC3) c = 0xC4;
        if (c == 0xD5) c = 0xD6;
        out += static_cast<char16_t>(c);
    }
    return out;
}

std::unordered_map<uint64_t, std::u16string> readTable(const fs::path& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) throw std::runtime_error("nao abriu a traducao " + path.filename().string());
    std::unordered_map<uint64_t, std::u16string> table;
    for (std::string line; std::getline(in, line);) {
        while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) line.pop_back();
        const size_t tab = line.find('\t');
        if (line.empty() || line[0] == '#' || tab != 16) continue;
        table[std::stoull(line.substr(0, 16), nullptr, 16)] = toGame(line.substr(tab + 1));
    }
    return table;
}

Bytes translate(const Bytes& etf, const std::unordered_map<uint64_t, std::u16string>& table) {
    const uint32_t count = u32(etf, 16);
    uint32_t sum = u32(etf, 12);
    Bytes out(etf.begin(), etf.begin() + 26);
    size_t at = 26;
    for (uint32_t i = 0; i < count; ++i) {
        const size_t size = u32(etf, at);
        if (size < 2 || size % 2 || at + 4 + size > etf.size()) throw std::runtime_error("texto invalido");
        const uint8_t* bytes = etf.data() + at + 4;
        std::u16string text(size / 2 - 1, u'\0');
        std::memcpy(text.data(), bytes, size - 2);
        const auto found = table.find(fnv1a(toUtf8(text)));
        if (found != table.end()) text = found->second;
        const uint32_t newSize = static_cast<uint32_t>((text.size() + 1) * 2);
        const uint8_t* fresh = reinterpret_cast<const uint8_t*>(text.c_str());
        for (size_t k = 0; k < size; ++k) sum -= bytes[k];
        for (size_t k = 0; k < newSize; ++k) sum += fresh[k];
        add32(out, newSize);
        out.insert(out.end(), fresh, fresh + newSize);
        at += 4 + size;
    }
    out.insert(out.end(), etf.begin() + at, etf.end());
    put32(out, 12, sum);
    return out;
}

// ---------------------------------------------------------------- fontes

// Letra de uma fonte (font.bin): referencia da textura, caixa e coordenadas nela.
struct Glyph { uint32_t texture; int x, y, w, h; };

// Texturas 256x256 de 8 bits: 304 bytes de cabecalho, os indices (linhas de baixo para cima) e a paleta.
struct Texture {
    Bytes bytes;
    uint8_t& pixel(const Glyph& g, int x, int y) { return bytes.at(304 + (g.y + g.h - 1 - y) * 256 + g.x + x); }
    const uint8_t* color(uint8_t index) const {
        const int swapped = (index & 0xE7) | ((index & 8) << 1) | ((index & 16) >> 1);
        return bytes.data() + bytes.size() - 1024 + swapped * 4;
    }
    uint8_t closest(const uint8_t* rgba) const {
        int best = 0, bestDistance = INT32_MAX;
        for (int i = 0; i < 256; ++i) {
            const uint8_t* c = color(static_cast<uint8_t>(i));
            int distance = 0;
            for (int k = 0; k < 4; ++k) distance += (c[k] - rgba[k]) * (c[k] - rgba[k]);
            if (distance < bestDistance) { best = i; bestDistance = distance; }
        }
        return static_cast<uint8_t>(best);
    }
};

// Troca o trema de `target` pelo til de `source` (o Ñ). `plain` e `base` sao as letras sem acento.
void drawTilde(Texture& into, const Glyph& target, const Glyph& plain, Texture& from, const Glyph& source,
               const Glyph& base) {
    const int dots = target.h - plain.h, tilde = source.h - base.h;
    if (dots <= 0 || tilde <= 0 || tilde > dots) throw std::runtime_error("fonte com medidas inesperadas");
    const uint8_t background = into.pixel(target, 0, 0);
    for (int y = 0; y < dots; ++y)
        for (int x = 0; x < target.w; ++x) into.pixel(target, x, y) = background;
    const int shift = (target.w - source.w) / 2;
    for (int y = 0; y < tilde; ++y)
        for (int x = 0; x < source.w; ++x) {
            if (x + shift < 0 || x + shift >= target.w) continue;
            const uint8_t* ink = from.color(from.pixel(source, x, y));
            uint8_t& out = into.pixel(target, x + shift, dots - tilde + y);
            const uint8_t* under = into.color(out);
            if (ink[3] > under[3] || (ink[3] == under[3] && ink[0] > under[0])) out = into.closest(ink);
        }
}

void patchFonts(BigFile& big) {
    const Bytes font = big.read("/gamedata/binary/binary_vr/_fix/dialogs/font.bin");
    // A fonte em negrito usa as texturas 0x2c e 0x2d; a normal, a 0x2b.
    const std::map<uint32_t, std::string> names = {{0x2b, "tznormal"}, {0x2c, "tzbold3d1"}, {0x2d, "tzbold3d2"}};
    std::map<std::pair<bool, uint32_t>, Glyph> glyphs; // (negrito, letra)
    for (size_t i = 0; i + 42 <= font.size(); ++i) {
        const uint32_t ref = u32(font, i + 38); // a textura vem depois do registro
        if ((ref >> 8) != 0x800000u || !names.count(ref & 255)) continue;
        uint16_t code;
        std::memcpy(&code, &font[i], 2);
        const int w = static_cast<int>(u32(font, i + 10)), h = static_cast<int>(u32(font, i + 14));
        if (u32(font, i + 2) != 256 || u32(font, i + 6) != 256 || w <= 0 || w >= 80 || h <= 0 || h >= 80) continue;
        float uv[4];
        std::memcpy(uv, &font[i + 22], 16);
        const int x = static_cast<int>(std::min(uv[0], uv[1]) * 256.f + .5f);
        const int y = static_cast<int>(std::min(uv[2], uv[3]) * 256.f + .5f);
        if (x < 0 || y < 0 || x + w > 256 || y + h > 256) continue;
        glyphs[{(ref & 255) != 0x2b, code}] = {ref & 255, x, y, w, h};
    }

    std::map<uint32_t, Texture> textures;
    const std::string folder = "/gamedata/world/graphics/textures/alphabet/";
    for (const auto& [id, name] : names) {
        textures[id].bytes = big.read(folder + name + ".tsd");
        if (textures[id].bytes.size() != 304 + 65536 + 1024) throw std::runtime_error("textura de fonte inesperada");
    }
    for (const bool bold : {false, true}) {
        const auto glyph = [&](uint32_t code) {
            const auto found = glyphs.find({bold, code});
            if (found == glyphs.end()) throw std::runtime_error("letra ausente na fonte");
            return found->second;
        };
        const Glyph n = glyph('N'), tilde = glyph(0xD1);
        for (const auto& [target, plain] : {std::pair<uint32_t, uint32_t>{0xC4, 'A'}, {0xD6, 'O'}}) {
            const Glyph t = glyph(target);
            drawTilde(textures[t.texture], t, glyph(plain), textures[tilde.texture], tilde, n);
        }
    }
    for (const auto& [id, name] : names) big.replace(folder + name + ".tsd", textures[id].bytes);
}

} // namespace

bool buildTarzanLanguageDisc(const fs::path& disc, const fs::path& table, const fs::path& output, std::string& error) {
    try {
        const auto translation = readTable(table);
        const fs::path bigDir = fs::path("GAMEDATA") / "BINARY" / "BIG";
        const std::vector<fs::path> changed = {bigDir / "LOC" / "ETF.000", bigDir / "LOC" / "ETF.FAT",
                                               bigDir / "FIX_DATA.000", bigDir / "FIX_DATA.FAT"};

        for (auto it = fs::recursive_directory_iterator(disc); it != fs::recursive_directory_iterator(); ++it) {
            const fs::path relative = it->path().lexically_relative(disc);
            if (it->is_directory()) {
                if (relative == "mc0" || relative == "mc1") it.disable_recursion_pending();
                else fs::create_directories(output / relative);
                continue;
            }
            if (std::find(changed.begin(), changed.end(), relative) != changed.end()) continue;
            std::error_code ec;
            const fs::path copy = output / relative;
            if (fs::exists(copy, ec) && fs::file_size(copy, ec) == it->file_size()) continue;
            fs::create_directories(copy.parent_path());
            fs::remove(copy, ec);
            fs::create_hard_link(it->path(), copy, ec);
            if (ec) fs::copy_file(it->path(), copy);
        }

        fs::create_directories(output / bigDir / "LOC");
        BigFile text{readFile(disc / changed[1]), readFile(disc / changed[0])};
        for (const std::string& name : text.names("/gamedata/localization/english/")) {
            if (name.size() < 4 || name.compare(name.size() - 4, 4, ".etf") != 0) continue;
            if (name.find("/sndos.etf") != std::string::npos) continue; // outro formato: erros do motor de som
            text.replace(name, translate(text.read(name), translation));
        }
        writeFile(output / changed[0], text.data);
        writeFile(output / changed[1], text.fat);

        BigFile fix{readFile(disc / changed[3]), readFile(disc / changed[2])};
        patchFonts(fix);
        writeFile(output / changed[2], fix.data);
        writeFile(output / changed[3], fix.fat);
        return true;
    } catch (const std::exception& problem) {
        error = problem.what();
        return false;
    }
}
