#pragma once

// SPU2 do PS2: 2 nucleos de 24 vozes, 2 MB de memoria de som, DMA, AutoDMA e interrupcoes.
// Mapa de registradores e comportamento conferidos no SPU2 do PCSX2 (GPL-3.0+).
// Nao emulados: modulacao de pitch e varredura de volume.

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace ps2x::iop::detail
{
    class Spu2
    {
    public:
        static constexpr uint32_t RegisterSize = 0x800u;
        static constexpr uint32_t CyclesPerSample = 768u; // 36,864 MHz / 48 kHz

        struct Interrupts
        {
            bool spu = false;
            bool dma[2] = {false, false};
        };

        // Port: contadores da linha [som] do log, zerados a cada relatorio.
        uint32_t statKeyOns = 0;
        uint32_t statDmaBytes = 0;

        Spu2();
        void reset();

        [[nodiscard]] uint16_t read16(uint32_t offset) const;
        void write16(uint32_t offset, uint16_t value);

        // Transferencia pelo canal do nucleo. Devolve true quando e AutoDMA: a interrupcao de fim
        // sai de takeInterrupts(), no ritmo em que o som e tocado.
        bool dma(int core, std::span<uint8_t> ram, uint32_t address, uint32_t bytes, bool toSpu);

        // Gera audio ate o ciclo de IOP informado. Estereo 16 bits a 48 kHz em out.
        void advance(uint64_t iopCycle, std::vector<int16_t> &out);
        [[nodiscard]] Interrupts takeInterrupts();
        // Posicao atual do AutoDMA, para o MADR que alguns drivers acompanham.
        [[nodiscard]] bool autoDmaPosition(int core, uint32_t &address) const;

    private:
        enum class Phase : uint8_t
        {
            Off,
            Attack,
            Decay,
            Sustain,
            Release
        };

        struct Voice
        {
            uint32_t next = 0; // endereco do proximo bloco, em palavras de 16 bits
            uint32_t loop = 0;
            uint32_t counter = 0; // posicao fracionaria (0x1000 = 1 amostra)
            uint32_t envelopeCounter = 0;
            int32_t envelope = 0;
            int32_t history1 = 0;
            int32_t history2 = 0;
            int32_t previous = 0;
            int32_t current = 0;
            std::array<int16_t, 28> block{};
            uint8_t index = 28;
            uint8_t flags = 0;
            Phase phase = Phase::Off;
            bool loopWritten = false;
        };

        struct Core
        {
            std::array<Voice, 24> voices{};
            uint32_t transfer = 0;
            uint32_t endx = 0;
            const uint8_t *stream = nullptr; // AutoDMA em andamento
            uint32_t streamAddress = 0;
            uint32_t streamLeft = 0; // bytes
            bool irqRaised = false;
            // Reverb: historico do reamostrador 48 kHz <-> 24 kHz (duplicado para ler sem dar a volta).
            int16_t down[2][128] = {};
            int16_t up[2][128] = {};
            uint32_t reverbPosition = 0;
        };

        [[nodiscard]] uint16_t reg(int core, uint32_t offset) const;
        [[nodiscard]] uint32_t address(int core, uint32_t offset) const;
        [[nodiscard]] uint32_t mask(int core, uint32_t offset) const;
        void checkIrq(uint32_t first, uint32_t words);
        void keyOn(int core, uint32_t voices);
        void keyOff(int core, uint32_t voices);
        void decodeBlock(int core, int voice);
        void stepEnvelope(Voice &voice, uint16_t adsr1, uint16_t adsr2);
        void mixVoices(int core, int32_t (&dry)[2], int32_t (&wet)[2]);
        void reverb(int core, const int32_t (&input)[2], int32_t (&output)[2]);
        void refillStream(int core, uint32_t half);

        std::vector<uint16_t> m_ram;
        std::array<uint16_t, RegisterSize / 2u> m_regs{};
        std::array<Core, 2> m_cores{};
        Interrupts m_pending;
        uint64_t m_cycle = 0;
        uint32_t m_position = 0; // posicao nos buffers de AutoDMA (0..0x1FF)
        uint32_t m_noise = 1;
        uint32_t m_samples = 0; // amostras geradas; define o lado do reverb e a posicao na area de efeito
    };
}
