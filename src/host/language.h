#pragma once

#include <filesystem>
#include <string>

// Traducao do jogo (languages/texts/<codigo>.tsv). Monta em `output` uma copia da pasta do disco: atalhos
// (hard links) para os arquivos originais e, reescritos, so os textos do ingles e as fontes. Nada do disco muda.
bool buildTarzanLanguageDisc(const std::filesystem::path& disc, const std::filesystem::path& table,
                             const std::filesystem::path& output, std::string& error);
