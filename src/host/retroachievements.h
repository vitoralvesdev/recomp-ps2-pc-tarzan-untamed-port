#pragma once

// RetroAchievements (rcheevos rc_client) no runtime do port.
//
// O runtime le as credenciais de %LOCALAPPDATA%\HighSky\TarzanUntamed\retroachievements.ini
// (TARZAN_RA_CONFIG sobrepoe o caminho), faz login, identifica o jogo pelo hash de PS2 do
// SLES_503.50 e avalia as conquistas uma vez por vblank, na thread executora do EE, com o
// guest parado. Sem usuario configurado o modulo fica inerte. Detalhes em
// docs/retroachievements.md.

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace TarzanCheevos {

// Som tocado quando o cartao aparece. Avisos de conta, placar e conexao sao silenciosos.
enum class NotificationSound
{
    None,
    AchievementUnlocked,
    GameCompleted,
};

struct Notification
{
    std::string title;   // linha em destaque (ex.: nome da conquista)
    std::string detail;  // linha secundaria (descricao, pontos, erro)
    float seconds = 5.0f;
    NotificationSound sound = NotificationSound::None;
};

// Chamado por PS2Runtime::run() antes da thread do jogo. elfPath e o SLES_503.50 carregado.
void initialize(uint8_t* rdram, uint8_t* scratchpad, const std::filesystem::path& elfPath);
// Chamado por PS2Runtime::run() depois do join da thread do jogo.
void shutdown();

// Thread executora do EE, no inicio de cada vblank (port_setup.cpp).
void onVBlank();
// Thread de apresentacao, uma vez por quadro do host: mantem o cliente vivo (pings,
// reenvio de desbloqueios) quando o jogo nao gera vblanks, como durante carregamentos.
void hostTick();

// Notificacoes pendentes para o overlay (thread de apresentacao).
std::vector<Notification> drainNotifications();

// Overlay em raylib (retroachievements_overlay.cpp), desenhado antes de EndDrawing().
void drawOverlay(int screenWidth, int screenHeight);
// Libera os sons do overlay; chamar antes de CloseAudioDevice().
void releaseOverlaySounds();

namespace detail {
// Hash de PS2 do rcheevos: MD5 do nome do executavel de boot (como no BOOT2 do SYSTEM.CNF,
// sem "cdrom0:\" e sem ";1") seguido do conteudo inteiro do executavel.
std::string ps2Hash(const std::string& bootName, const std::vector<uint8_t>& elf);
} // namespace detail

} // namespace TarzanCheevos
