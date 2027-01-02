// Controles de PC, como no port do Skate (src/host/pc_pad.cpp). Substitui o ps2_pad.cpp do runtime:
// o teclado vale sempre, com ou sem controle; WASD/setas tambem movem o analogico esquerdo e IJKL o direito.
// O Tarzan e de um jogador, entao todos os controles conectados valem para ele (no Skate, um por jogador):
// um aparelho mudo, enumerado na frente, nao deixa o controle bom sem resposta.
#include "pc_pad.h"
#include "runtime/ps2_pad.h"
#include "ps2_host_backend.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstring>
#include <iostream>

namespace {

constexpr int kMaxGamepads = 4;
constexpr float kDeadZone = 0.18f;

// Bits do pacote do pad do PS2 (ativos em 0).
enum : uint16_t {
    PAD_SELECT = 0x0001, PAD_L3 = 0x0002, PAD_R3 = 0x0004, PAD_START = 0x0008,
    PAD_UP = 0x0010, PAD_RIGHT = 0x0020, PAD_DOWN = 0x0040, PAD_LEFT = 0x0080,
    PAD_L2 = 0x0100, PAD_R2 = 0x0200, PAD_L1 = 0x0400, PAD_R1 = 0x0800,
    PAD_TRIANGLE = 0x1000, PAD_CIRCLE = 0x2000, PAD_CROSS = 0x4000, PAD_SQUARE = 0x8000,
};

struct Binding { int input; uint16_t bit; };

constexpr Binding kKeys[] = {
    {KEY_UP, PAD_UP}, {KEY_W, PAD_UP}, {KEY_DOWN, PAD_DOWN}, {KEY_S, PAD_DOWN},
    {KEY_LEFT, PAD_LEFT}, {KEY_A, PAD_LEFT}, {KEY_RIGHT, PAD_RIGHT}, {KEY_D, PAD_RIGHT},
    {KEY_X, PAD_CROSS}, {KEY_SPACE, PAD_CROSS}, {KEY_C, PAD_CIRCLE}, {KEY_ESCAPE, PAD_CIRCLE},
    {KEY_Z, PAD_SQUARE}, {KEY_KP_0, PAD_SQUARE}, {KEY_V, PAD_TRIANGLE}, {KEY_KP_1, PAD_TRIANGLE},
    {KEY_Q, PAD_L1}, {KEY_E, PAD_R1},
    {KEY_LEFT_SHIFT, PAD_L2}, {KEY_ONE, PAD_L2}, {KEY_RIGHT_SHIFT, PAD_R2}, {KEY_THREE, PAD_R2},
    {KEY_ENTER, PAD_START}, {KEY_TAB, PAD_SELECT},
    {KEY_LEFT_CONTROL, PAD_L3}, {KEY_RIGHT_CONTROL, PAD_R3},
};

// Por posicao do botao: A/Cruz, B/Circulo, X/Quadrado, Y/Triangulo.
constexpr Binding kButtons[] = {
    {GAMEPAD_BUTTON_LEFT_FACE_UP, PAD_UP}, {GAMEPAD_BUTTON_LEFT_FACE_DOWN, PAD_DOWN},
    {GAMEPAD_BUTTON_LEFT_FACE_LEFT, PAD_LEFT}, {GAMEPAD_BUTTON_LEFT_FACE_RIGHT, PAD_RIGHT},
    {GAMEPAD_BUTTON_RIGHT_FACE_DOWN, PAD_CROSS}, {GAMEPAD_BUTTON_RIGHT_FACE_RIGHT, PAD_CIRCLE},
    {GAMEPAD_BUTTON_RIGHT_FACE_LEFT, PAD_SQUARE}, {GAMEPAD_BUTTON_RIGHT_FACE_UP, PAD_TRIANGLE},
    {GAMEPAD_BUTTON_LEFT_TRIGGER_1, PAD_L1}, {GAMEPAD_BUTTON_RIGHT_TRIGGER_1, PAD_R1},
    {GAMEPAD_BUTTON_LEFT_TRIGGER_2, PAD_L2}, {GAMEPAD_BUTTON_RIGHT_TRIGGER_2, PAD_R2},
    {GAMEPAD_BUTTON_MIDDLE_RIGHT, PAD_START}, {GAMEPAD_BUTTON_MIDDLE_LEFT, PAD_SELECT},
    {GAMEPAD_BUTTON_LEFT_THUMB, PAD_L3}, {GAMEPAD_BUTTON_RIGHT_THUMB, PAD_R3},
};

// Teclas apertadas desde a ultima leitura do jogo.
std::atomic<uint16_t> latchedKeys{0};

struct Stick {
    float x = 0.0f, y = 0.0f, length = 0.0f;

    // Zona morta radial, reescalada para comecar em zero; fica o analogico mais inclinado.
    void merge(float rawX, float rawY) {
        rawX = std::clamp(rawX, -1.0f, 1.0f);
        rawY = std::clamp(rawY, -1.0f, 1.0f);
        const float magnitude = std::sqrt(rawX * rawX + rawY * rawY);
        if (magnitude <= kDeadZone) return;
        const float scaled = std::min(1.0f, (magnitude - kDeadZone) / (1.0f - kDeadZone));
        if (scaled <= length) return;
        length = scaled;
        x = rawX * scaled / magnitude;
        y = rawY * scaled / magnitude;
    }
};

uint8_t axisByte(float value) {
    return static_cast<uint8_t>(std::clamp(128L + std::lround(value * 127.0f), 1L, 255L));
}

// Teclas opostas: -1, 0 ou 1.
int keyAxis(bool negative, bool positive) { return static_cast<int>(positive) - static_cast<int>(negative); }

} // namespace

// O GLFW pode entregar o aperto e a soltura entre duas leituras do jogo; sem guardar, o toque se perde.
void tarzanCaptureHostPadEvents() {
    uint16_t pressed = 0;
    for (int key = GetKeyPressed(); key != 0; key = GetKeyPressed())
        for (const Binding& binding : kKeys)
            if (binding.input == key) pressed |= binding.bit;
    if (pressed) latchedKeys.fetch_or(pressed, std::memory_order_release);

    static bool connected[kMaxGamepads]{};
    for (int index = 0; index < kMaxGamepads; ++index) {
        const bool available = IsGamepadAvailable(index);
        if (available == connected[index]) continue;
        connected[index] = available;
        if (available)
            std::cout << "[input] controle " << index << ": " << GetGamepadName(index) << std::endl;
        else
            std::cout << "[input] controle " << index << " desconectado" << std::endl;
    }
}

bool PSPadBackend::readState(int port, int slot, uint8_t* data, size_t size) {
    if (!data || size < 32) return false;

    std::memset(data, 0, 32);
    data[0] = 0x01;
    data[1] = 0x73; // DualShock 2 em modo analogico
    data[2] = data[3] = 0xFF;
    data[4] = data[5] = data[6] = data[7] = 128;
    if (port != 0 || slot != 0) return true; // um jogador: as outras portas ficam paradas

    uint16_t pressed = latchedKeys.exchange(0, std::memory_order_acq_rel);
    for (const Binding& binding : kKeys)
        if (IsKeyDown(binding.input)) pressed |= binding.bit;

    Stick left, right;
    for (int index = 0; index < kMaxGamepads; ++index) {
        if (!IsGamepadAvailable(index)) continue;
        for (const Binding& binding : kButtons)
            if (IsGamepadButtonDown(index, binding.input)) pressed |= binding.bit;
        left.merge(GetGamepadAxisMovement(index, GAMEPAD_AXIS_LEFT_X), GetGamepadAxisMovement(index, GAMEPAD_AXIS_LEFT_Y));
        right.merge(GetGamepadAxisMovement(index, GAMEPAD_AXIS_RIGHT_X), GetGamepadAxisMovement(index, GAMEPAD_AXIS_RIGHT_Y));
    }

    const uint16_t buttons = static_cast<uint16_t>(~pressed);
    data[2] = static_cast<uint8_t>(buttons & 0xFF);
    data[3] = static_cast<uint8_t>(buttons >> 8);
    data[4] = axisByte(right.x);
    data[5] = axisByte(right.y);
    data[6] = axisByte(left.x);
    data[7] = axisByte(left.y);

    // O teclado manda no analogico enquanto a tecla esta apertada. O direcional do teclado vem das mesmas teclas.
    const int lx = keyAxis(IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT), IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT));
    const int ly = keyAxis(IsKeyDown(KEY_W) || IsKeyDown(KEY_UP), IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN));
    const int rx = keyAxis(IsKeyDown(KEY_J), IsKeyDown(KEY_L));
    const int ry = keyAxis(IsKeyDown(KEY_I), IsKeyDown(KEY_K));
    if (lx != 0) data[6] = axisByte(static_cast<float>(lx));
    if (ly != 0) data[7] = axisByte(static_cast<float>(ly));
    if (rx != 0) data[4] = axisByte(static_cast<float>(rx));
    if (ry != 0) data[5] = axisByte(static_cast<float>(ry));
    return true;
}
