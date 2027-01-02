#include "iop_spu2.h"

#include <algorithm>
#include <cstring>

namespace ps2x::iop::detail
{
    namespace
    {
        constexpr uint32_t RamWords = 0x100000u;
        constexpr uint32_t CoreStride = 0x400u;

        constexpr uint32_t RegNon = 0x184u;
        constexpr uint32_t RegVmixL = 0x188u;
        constexpr uint32_t RegVmixEL = 0x18Cu;
        constexpr uint32_t RegVmixR = 0x190u;
        constexpr uint32_t RegVmixER = 0x194u;
        constexpr uint32_t RegAttr = 0x19Au;
        constexpr uint32_t RegIrqa = 0x19Cu;
        constexpr uint32_t RegKon = 0x1A0u;
        constexpr uint32_t RegKoff = 0x1A4u;
        constexpr uint32_t RegTsa = 0x1A8u;
        constexpr uint32_t RegData = 0x1ACu;
        constexpr uint32_t RegAdmas = 0x1B0u;
        constexpr uint32_t RegVoiceAddress = 0x1C0u;
        constexpr uint32_t RegVoiceAddressEnd = RegVoiceAddress + 24u * 12u;
        constexpr uint32_t RegEndx = 0x340u;
        constexpr uint32_t RegStatx = 0x344u;
        constexpr uint32_t RegMmix = 0x198u;
        // Reverb: inicio e fim da area de efeito e os enderecos do filtro (32 bits cada).
        constexpr uint32_t RegEsa = 0x2E0u;
        constexpr uint32_t RegApf1Size = 0x2E4u;
        constexpr uint32_t RegApf2Size = 0x2E8u;
        constexpr uint32_t RegSameDst = 0x2ECu; // L, depois R (+4)
        constexpr uint32_t RegComb1 = 0x2F4u;
        constexpr uint32_t RegComb2 = 0x2FCu;
        constexpr uint32_t RegSameSrc = 0x304u;
        constexpr uint32_t RegDiffDst = 0x30Cu;
        constexpr uint32_t RegComb3 = 0x314u;
        constexpr uint32_t RegComb4 = 0x31Cu;
        constexpr uint32_t RegDiffSrc = 0x324u;
        constexpr uint32_t RegApf1Dst = 0x32Cu;
        constexpr uint32_t RegApf2Dst = 0x334u;
        constexpr uint32_t RegEea = 0x33Cu; // so a parte alta
        constexpr uint32_t RegCoefficients = 0x774u; // nucleo 1 em +0x28
        constexpr uint16_t AttrEffectEnable = 1u << 7;
        constexpr uint32_t RegVolumes = 0x760u; // nucleo 1 em +0x28
        constexpr uint32_t RegIrqInfo = 0x7C2u;

        constexpr uint16_t AttrIrqEnable = 1u << 6;

        int32_t clamp16(int32_t value) { return std::clamp(value, -0x8000, 0x7FFF); }

        // Volume fixo: 15 bits com sinal, dobrado. Com o bit 15 e uma varredura: vale o destino.
        int32_t volume(uint16_t raw)
        {
            if (raw & 0x8000u)
                return (raw & 0x2000u) ? 0 : 0x7FFF;
            return static_cast<int16_t>(raw << 1);
        }
    }

    Spu2::Spu2() : m_ram(RamWords) { reset(); }

    void Spu2::reset()
    {
        std::fill(m_ram.begin(), m_ram.end(), uint16_t{0});
        m_regs.fill(0);
        m_cores = {};
        m_pending = {};
        m_cycle = 0;
        m_position = 0;
        m_noise = 1;
        m_samples = 0;
        for (int core = 0; core < 2; ++core)
        {
            const uint32_t base = static_cast<uint32_t>(core) * CoreStride / 2u;
            // Valores de reset do console: tudo passa pela mixagem e a area de efeito fica no topo da memoria.
            m_regs[base + RegMmix / 2u] = core ? 0x0FFFu : 0x0FF0u;
            m_regs[base + RegEsa / 2u] = core ? 0x000Fu : 0x000Eu;
            m_regs[base + RegEsa / 2u + 1u] = 0xFFF8u;
            m_regs[base + RegEea / 2u] = core ? 0x000Fu : 0x000Eu;
        }
    }

    uint16_t Spu2::reg(int core, uint32_t offset) const
    {
        return m_regs[(offset + static_cast<uint32_t>(core) * CoreStride) / 2u];
    }

    uint32_t Spu2::address(int core, uint32_t offset) const
    {
        return ((static_cast<uint32_t>(reg(core, offset)) << 16) | reg(core, offset + 2u)) & (RamWords - 1u);
    }

    uint32_t Spu2::mask(int core, uint32_t offset) const
    {
        return reg(core, offset) | (static_cast<uint32_t>(reg(core, offset + 2u)) << 16);
    }

    uint16_t Spu2::read16(uint32_t offset) const
    {
        offset &= RegisterSize - 2u;
        if (offset >= RegVolumes)
            return m_regs[offset / 2u];

        const int core = static_cast<int>(offset / CoreStride);
        const uint32_t local = offset % CoreStride;
        const Core &state = m_cores[core];

        if (local < 24u * 16u)
        {
            const Voice &voice = state.voices[local / 16u];
            switch (local % 16u)
            {
            case 0xA: return static_cast<uint16_t>(voice.envelope);
            case 0xC: return static_cast<uint16_t>(volume(m_regs[(offset - 0xCu) / 2u]));
            case 0xE: return static_cast<uint16_t>(volume(m_regs[(offset - 0xCu) / 2u]));
            default: return m_regs[offset / 2u];
            }
        }
        if (local >= RegVoiceAddress && local < RegVoiceAddressEnd)
        {
            const uint32_t index = local - RegVoiceAddress;
            const Voice &voice = state.voices[index / 12u];
            const uint32_t field = (index % 12u) / 4u;
            const bool high = (index % 4u) == 0u;
            if (field == 1u)
                return static_cast<uint16_t>(high ? voice.loop >> 16 : voice.loop);
            if (field == 2u)
                return static_cast<uint16_t>(high ? voice.next >> 16 : voice.next);
            return m_regs[offset / 2u];
        }
        if (local == RegEndx)
            return static_cast<uint16_t>(state.endx);
        if (local == RegEndx + 2u)
            return static_cast<uint16_t>((state.endx >> 16) & 0xFFu);
        return m_regs[offset / 2u];
    }

    void Spu2::write16(uint32_t offset, uint16_t value)
    {
        offset &= RegisterSize - 2u;
        if (offset >= RegVolumes)
        {
            m_regs[offset / 2u] = value;
            return;
        }

        const int core = static_cast<int>(offset / CoreStride);
        const uint32_t local = offset % CoreStride;
        Core &state = m_cores[core];
        m_regs[offset / 2u] = value;

        if (local >= RegVoiceAddress && local < RegVoiceAddressEnd)
        {
            const uint32_t index = local - RegVoiceAddress;
            Voice &voice = state.voices[index / 12u];
            const uint32_t field = (index % 12u) / 4u;
            const bool high = (index % 4u) == 0u;
            uint32_t *target = field == 1u ? &voice.loop : field == 2u ? &voice.next : nullptr;
            if (target)
            {
                *target = high ? (*target & 0xFFFFu) | (static_cast<uint32_t>(value & 0xFu) << 16)
                               : (*target & 0xF0000u) | (value & 0xFFF8u);
                if (field == 1u)
                    voice.loopWritten = true;
            }
            return;
        }

        switch (local)
        {
        case RegKon: keyOn(core, value); break;
        case RegKon + 2u: keyOn(core, static_cast<uint32_t>(value & 0xFFu) << 16); break;
        case RegKoff: keyOff(core, value); break;
        case RegKoff + 2u: keyOff(core, static_cast<uint32_t>(value & 0xFFu) << 16); break;
        case RegTsa:
        case RegTsa + 2u: state.transfer = address(core, RegTsa); break;
        case RegData:
            checkIrq(state.transfer, 1u);
            m_ram[state.transfer] = value;
            state.transfer = (state.transfer + 1u) & (RamWords - 1u);
            break;
        case RegAttr:
            if (!(value & AttrIrqEnable))
            {
                state.irqRaised = false;
                m_regs[RegIrqInfo / 2u] &= static_cast<uint16_t>(~(4u << core));
            }
            state.transfer = address(core, RegTsa);
            if (value & 0x30u)
                m_regs[(offset - RegAttr + RegStatx) / 2u] |= 0x80u;
            break;
        case RegAdmas:
            if (!(value & 3u))
            {
                state.stream = nullptr;
                state.streamLeft = 0;
            }
            break;
        case RegEndx: state.endx &= 0xFF0000u; break;
        case RegEndx + 2u: state.endx &= 0xFFFFu; break;
        default: break;
        }
    }

    void Spu2::checkIrq(uint32_t first, uint32_t words)
    {
        for (int core = 0; core < 2; ++core)
        {
            if (!(reg(core, RegAttr) & AttrIrqEnable) || m_cores[core].irqRaised)
                continue;
            const uint32_t irqa = address(core, RegIrqa);
            if (((irqa - first) & (RamWords - 1u)) >= words)
                continue;
            m_cores[core].irqRaised = true;
            m_regs[RegIrqInfo / 2u] |= static_cast<uint16_t>(4u << core);
            m_pending.spu = true;
        }
    }

    void Spu2::keyOn(int core, uint32_t voices)
    {
        for (uint32_t bits = voices; bits != 0u; bits &= bits - 1u)
            ++statKeyOns;
        Core &state = m_cores[core];
        for (uint32_t i = 0; i < 24u; ++i)
        {
            if (!(voices & (1u << i)))
                continue;
            Voice &voice = state.voices[i];
            const uint32_t start = address(core, RegVoiceAddress + i * 12u) & ~7u;
            // Ligar a voz nao mexe no inicio do laco (como no PCSX2): quem o define e o modulo ou a marca no bloco
            // ADPCM. Copiar o inicio fazia a musica, retomada do meio depois do pause, repetir um pedacinho sem parar.
            const uint32_t loop = voice.loop;
            voice = {};
            voice.next = start;
            voice.loop = loop;
            voice.phase = Phase::Attack;
            state.endx &= ~(1u << i);
        }
    }

    void Spu2::keyOff(int core, uint32_t voices)
    {
        for (uint32_t i = 0; i < 24u; ++i)
        {
            Voice &voice = m_cores[core].voices[i];
            if ((voices & (1u << i)) && voice.phase != Phase::Off)
            {
                voice.phase = Phase::Release;
                voice.envelopeCounter = 0;
            }
        }
    }

    bool Spu2::dma(int core, std::span<uint8_t> ram, uint32_t source, uint32_t bytes, bool toSpu)
    {
        if (toSpu)
            statDmaBytes += bytes;
        Core &state = m_cores[core];
        if (source >= ram.size())
            return false;
        bytes = std::min<uint32_t>(bytes, static_cast<uint32_t>(ram.size()) - source);
        m_regs[(RegStatx + static_cast<uint32_t>(core) * CoreStride) / 2u] |= 0x80u;

        if (toSpu && (reg(core, RegAdmas) & (1u << core)))
        {
            state.stream = ram.data() + source;
            state.streamAddress = source;
            state.streamLeft = bytes;
            // A metade que nao esta tocando recebe o primeiro pedaco ja.
            refillStream(core, m_position < 0x100u ? 0x100u : 0u);
            return true;
        }

        const uint32_t words = bytes / 2u;
        checkIrq(state.transfer, words);
        for (uint32_t i = 0; i < words; ++i)
        {
            const uint32_t target = (state.transfer + i) & (RamWords - 1u);
            if (toSpu)
                std::memcpy(&m_ram[target], ram.data() + source + i * 2u, 2u);
            else
                std::memcpy(ram.data() + source + i * 2u, &m_ram[target], 2u);
        }
        state.transfer = (state.transfer + words) & (RamWords - 1u);
        return false;
    }

    void Spu2::refillStream(int core, uint32_t half)
    {
        Core &state = m_cores[core];
        if (!state.stream)
            return;
        if (state.streamLeft == 0u)
        {
            state.stream = nullptr;
            m_pending.dma[core] = true;
            return;
        }
        // 0x100 amostras da esquerda seguidas de 0x100 da direita.
        const uint32_t base = 0x2000u + static_cast<uint32_t>(core) * 0x400u + half;
        for (uint32_t side = 0; side < 2u; ++side)
        {
            const uint32_t count = std::min<uint32_t>(state.streamLeft, 0x200u);
            std::memset(&m_ram[base + side * 0x200u], 0, 0x200u);
            std::memcpy(&m_ram[base + side * 0x200u], state.stream, count);
            state.stream += count;
            state.streamAddress += count;
            state.streamLeft -= count;
        }
    }

    bool Spu2::autoDmaPosition(int core, uint32_t &result) const
    {
        if (!m_cores[core].stream)
            return false;
        result = m_cores[core].streamAddress;
        return true;
    }

    void Spu2::decodeBlock(int core, int index)
    {
        static constexpr int32_t kFilters[5][2] = {{0, 0}, {60, 0}, {115, -52}, {98, -55}, {122, -60}};

        Core &state = m_cores[core];
        Voice &voice = state.voices[index];

        if (voice.flags & 1u) // fim do bloco anterior
        {
            state.endx |= 1u << index;
            voice.next = voice.loop;
            if (!(voice.flags & 2u))
            {
                voice.phase = Phase::Off;
                voice.envelope = 0;
            }
        }

        const uint32_t start = voice.next & (RamWords - 1u) & ~7u;
        checkIrq(start, 8u);
        const uint16_t header = m_ram[start];
        voice.flags = static_cast<uint8_t>(header >> 8);
        if ((voice.flags & 4u) && !voice.loopWritten)
            voice.loop = start;

        const int shift = std::min<int>(header & 0xF, 12);
        const int filter = std::min<int>((header >> 4) & 0xF, 4);
        for (int sample = 0; sample < 28; ++sample)
        {
            const uint16_t word = m_ram[(start + 1u + static_cast<uint32_t>(sample / 4)) & (RamWords - 1u)];
            const int nibble = (word >> ((sample % 4) * 4)) & 0xF;
            int32_t value = static_cast<int16_t>(nibble << 12) >> shift;
            value += (voice.history1 * kFilters[filter][0] + voice.history2 * kFilters[filter][1] + 32) >> 6;
            value = clamp16(value);
            voice.history2 = voice.history1;
            voice.history1 = value;
            voice.block[sample] = static_cast<int16_t>(value);
        }
        voice.next = (start + 8u) & (RamWords - 1u);
        voice.index = 0;
    }

    void Spu2::stepEnvelope(Voice &voice, uint16_t adsr1, uint16_t adsr2)
    {
        bool decreasing = false;
        bool exponential = false;
        int shift = 0;
        int32_t step = 0;
        int32_t target = 0;
        switch (voice.phase)
        {
        case Phase::Attack:
            exponential = (adsr1 & 0x8000u) != 0u;
            shift = (adsr1 >> 10) & 0x1F;
            step = 7 - ((adsr1 >> 8) & 3);
            target = 0x7FFF;
            break;
        case Phase::Decay:
            decreasing = exponential = true;
            shift = (adsr1 >> 4) & 0xF;
            step = -8;
            target = ((adsr1 & 0xF) + 1) << 11;
            break;
        case Phase::Sustain:
            exponential = (adsr2 & 0x8000u) != 0u;
            decreasing = (adsr2 & 0x4000u) != 0u;
            shift = (adsr2 >> 8) & 0x1F;
            step = 7 - ((adsr2 >> 6) & 3);
            if (decreasing)
                step = ~step;
            break;
        case Phase::Release:
            decreasing = true;
            exponential = (adsr2 & 0x20u) != 0u;
            shift = adsr2 & 0x1F;
            step = -8;
            break;
        case Phase::Off:
            return;
        }

        uint32_t increment = 0x8000u >> std::max(0, shift - 11);
        int32_t delta = step << std::max(0, 11 - shift);
        if (exponential)
        {
            if (!decreasing && voice.envelope > 0x6000)
                increment >>= 2;
            if (decreasing)
                delta = static_cast<int16_t>((delta * voice.envelope) >> 15);
        }
        voice.envelopeCounter += std::max<uint32_t>(1u, increment);
        if (voice.envelopeCounter >= 0x8000u)
        {
            voice.envelopeCounter = 0;
            voice.envelope = std::clamp(voice.envelope + delta, 0, 0x7FFF);
        }

        if (voice.phase == Phase::Sustain)
            return;
        if ((!decreasing && voice.envelope >= target) || (decreasing && voice.envelope <= target))
        {
            if (voice.phase == Phase::Attack)
                voice.phase = Phase::Decay;
            else if (voice.phase == Phase::Decay)
                voice.phase = Phase::Sustain;
            else
                voice.phase = Phase::Off;
        }
    }

    void Spu2::mixVoices(int core, int32_t (&dry)[2], int32_t (&wet)[2])
    {
        Core &state = m_cores[core];
        const uint32_t noise = mask(core, RegNon);
        const uint32_t dryLeft = mask(core, RegVmixL);
        const uint32_t dryRight = mask(core, RegVmixR);
        const uint32_t wetLeft = mask(core, RegVmixEL);
        const uint32_t wetRight = mask(core, RegVmixER);

        for (int i = 0; i < 24; ++i)
        {
            Voice &voice = state.voices[i];
            const uint32_t base = static_cast<uint32_t>(i) * 16u;
            // Simplificacao: voz parada nao continua lendo a memoria (no console ainda poderia disparar a IRQ).
            if (voice.phase == Phase::Off)
                continue;

            voice.counter += std::min<uint32_t>(reg(core, base + 4u), 0x3FFFu);
            while (voice.counter >= 0x1000u && voice.phase != Phase::Off)
            {
                voice.counter -= 0x1000u;
                if (voice.index >= 28u)
                    decodeBlock(core, i);
                voice.previous = voice.current;
                voice.current = voice.block[voice.index++];
            }
            if (voice.phase == Phase::Off)
                continue;

            int32_t sample = voice.previous +
                             (((voice.current - voice.previous) * static_cast<int32_t>(voice.counter)) >> 12);
            if (noise & (1u << i))
                sample = static_cast<int16_t>(m_noise);

            stepEnvelope(voice, reg(core, base + 6u), reg(core, base + 8u));
            sample = (sample * voice.envelope) >> 15;
            const int32_t left = (sample * volume(reg(core, base + 0u))) >> 15;
            const int32_t right = (sample * volume(reg(core, base + 2u))) >> 15;
            if (dryLeft & (1u << i))
                dry[0] += left;
            if (dryRight & (1u << i))
                dry[1] += right;
            if (wetLeft & (1u << i))
                wet[0] += left;
            if (wetRight & (1u << i))
                wet[1] += right;
        }
    }

    // Reverb do SPU2 (como no PCSX2): filtro a 24 kHz, um lado por amostra, com FIR de 39 pontos na
    // descida e na subida. A area de trabalho e circular, entre ESA e EEA.
    void Spu2::reverb(int core, const int32_t (&input)[2], int32_t (&output)[2])
    {
        static constexpr int32_t kTaps = 39;
        static constexpr int32_t kFir[kTaps] = {-1, 0, 2, 0, -10, 0, 35, 0, -103, 0, 266, 0, -616, 0, 1332, 0,
                                                -2960, 0, 10246, 16384, 10246, 0, -2960, 0, 1332, 0, -616, 0,
                                                266, 0, -103, 0, 35, 0, -10, 0, 2, 0, -1};
        output[0] = output[1] = 0;
        Core &state = m_cores[core];
        const uint32_t start = address(core, RegEsa);
        const uint32_t high = (static_cast<uint32_t>(reg(core, RegEea)) & 0xFu) << 16;
        if (start >= (high | 0xFFF8u))
            return;
        const uint32_t size = (high | 0xFFFFu) - start + 1u;

        const uint32_t position = state.reverbPosition;
        for (int side = 0; side < 2; ++side)
            state.down[side][position] = state.down[side][position | 64u] = static_cast<int16_t>(clamp16(input[side]));

        const uint32_t right = m_samples & 1u;
        const uint32_t first = (position - kTaps) & 63u;
        int32_t in = 0;
        for (int32_t i = 0; i < kTaps; ++i)
            in += state.down[right][first + i] * kFir[i];
        in = clamp16(in >> 15);

        const auto at = [&](uint32_t offset)
        { return (start + ((m_samples >> 1) + offset) % size) & (RamWords - 1u); };
        const uint32_t side = right * 2u * 2u; // registrador do lado direito vem 4 bytes depois
        const uint32_t cross = (right ^ 1u) * 4u;
        const uint32_t sameSource = at(address(core, RegSameSrc + side));
        const uint32_t sameTarget = at(address(core, RegSameDst + side));
        const uint32_t samePrevious = at(address(core, RegSameDst + side) - 1u);
        const uint32_t diffSource = at(address(core, RegDiffSrc + cross));
        const uint32_t diffTarget = at(address(core, RegDiffDst + side));
        const uint32_t diffPrevious = at(address(core, RegDiffDst + side) - 1u);
        const uint32_t comb1 = at(address(core, RegComb1 + side));
        const uint32_t comb2 = at(address(core, RegComb2 + side));
        const uint32_t comb3 = at(address(core, RegComb3 + side));
        const uint32_t comb4 = at(address(core, RegComb4 + side));
        const uint32_t apf1Source = at(address(core, RegApf1Dst + side) - address(core, RegApf1Size));
        const uint32_t apf1Target = at(address(core, RegApf1Dst + side));
        const uint32_t apf2Source = at(address(core, RegApf2Dst + side) - address(core, RegApf2Size));
        const uint32_t apf2Target = at(address(core, RegApf2Dst + side));
        for (const uint32_t touched : {sameSource, sameTarget, samePrevious, diffSource, diffTarget, diffPrevious, comb1,
                                       comb2, comb3, comb4, apf1Source, apf1Target, apf2Source, apf2Target})
            checkIrq(touched, 1u);

        // IIR, COMB1..4, WALL, APF1, APF2, IN_L, IN_R
        const uint32_t coefficients = (RegCoefficients + static_cast<uint32_t>(core) * 0x28u) / 2u;
        const auto coefficient = [&](uint32_t index)
        { return static_cast<int32_t>(static_cast<int16_t>(m_regs[coefficients + index])); };
        const auto sample = [&](uint32_t target)
        { return static_cast<int32_t>(static_cast<int16_t>(m_ram[target])); };
        const auto mul = [](int32_t a, int32_t b)
        { return static_cast<int32_t>((static_cast<int64_t>(a) * b) >> 15); };

        in = mul(coefficient(8u + right), in);
        const int32_t same = mul(coefficient(0u), in + mul(coefficient(5u), sample(sameSource)) - sample(samePrevious)) +
                             sample(samePrevious);
        const int32_t diff = mul(coefficient(0u), in + mul(coefficient(5u), sample(diffSource)) - sample(diffPrevious)) +
                             sample(diffPrevious);
        int32_t value = mul(coefficient(1u), sample(comb1)) + mul(coefficient(2u), sample(comb2)) +
                        mul(coefficient(3u), sample(comb3)) + mul(coefficient(4u), sample(comb4));
        const int32_t apf1 = value - mul(coefficient(6u), sample(apf1Source));
        value = sample(apf1Source) + mul(coefficient(6u), apf1);
        const int32_t apf2 = value - mul(coefficient(7u), sample(apf2Source));
        value = sample(apf2Source) + mul(coefficient(7u), apf2);

        if (reg(core, RegAttr) & AttrEffectEnable)
        {
            m_ram[sameTarget] = static_cast<uint16_t>(clamp16(same));
            m_ram[diffTarget] = static_cast<uint16_t>(clamp16(diff));
            m_ram[apf1Target] = static_cast<uint16_t>(clamp16(apf1));
            m_ram[apf2Target] = static_cast<uint16_t>(clamp16(apf2));
        }

        state.up[right][position] = state.up[right][position | 64u] = static_cast<int16_t>(clamp16(value));
        state.up[right ^ 1u][position] = state.up[right ^ 1u][position | 64u] = 0;
        state.reverbPosition = (position + 1u) & 63u;

        const uint32_t from = (state.reverbPosition - kTaps) & 63u;
        for (int channel = 0; channel < 2; ++channel)
        {
            int32_t sum = 0;
            for (int32_t i = 0; i < kTaps; ++i)
                sum += state.up[channel][from + i] * std::clamp(kFir[i] * 2, -0x8000, 0x7FFF);
            output[channel] = clamp16(sum >> 15);
        }
    }

    void Spu2::advance(uint64_t iopCycle, std::vector<int16_t> &out)
    {
        constexpr uint64_t kMaxBacklog = 12000u * CyclesPerSample; // 250 ms
        if (iopCycle < m_cycle)
            m_cycle = iopCycle;
        else if (iopCycle - m_cycle > kMaxBacklog)
            m_cycle = iopCycle - kMaxBacklog;
        while (iopCycle - m_cycle >= CyclesPerSample)
        {
            m_cycle += CyclesPerSample;
            m_noise = (m_noise >> 1) ^ ((0u - (m_noise & 1u)) & 0xB400u);

            int32_t output[2] = {0, 0};
            for (int core = 0; core < 2; ++core)
            {
                int32_t voiceDry[2] = {0, 0};
                int32_t voiceWet[2] = {0, 0};
                mixVoices(core, voiceDry, voiceWet);

                const uint32_t volumes = (RegVolumes + static_cast<uint32_t>(core) * 0x28u) / 2u;
                const uint32_t input = 0x2000u + static_cast<uint32_t>(core) * 0x400u + m_position;
                checkIrq(input, 1u);
                checkIrq(input + 0x200u, 1u);
                const uint16_t mmix = reg(core, RegMmix);
                int32_t dry[2];
                int32_t wet[2];
                for (int side = 0; side < 2; ++side)
                {
                    // Os volumes de entrada, externa e de efeito sao de 16 bits diretos, sem o dobro das vozes.
                    const int32_t data = (static_cast<int16_t>(m_ram[input + static_cast<uint32_t>(side) * 0x200u]) *
                                          static_cast<int16_t>(m_regs[volumes + 6u + side])) >> 15;
                    // O nucleo 0 entra pela entrada externa do nucleo 1.
                    const int32_t external =
                        core == 1 ? (output[side] * static_cast<int16_t>(m_regs[volumes + 4u + side])) >> 15 : 0;
                    // Portas do MMIX: bits pares sao a direita.
                    const int shift = side == 0 ? 1 : 0;
                    dry[side] = (mmix & (0x400u << shift) ? voiceDry[side] : 0) +
                                (mmix & (0x040u << shift) ? data : 0) + (mmix & (0x004u << shift) ? external : 0);
                    wet[side] = (mmix & (0x100u << shift) ? voiceWet[side] : 0) +
                                (mmix & (0x010u << shift) ? data : 0) + (mmix & (0x001u << shift) ? external : 0);
                }

                int32_t effect[2];
                reverb(core, wet, effect);
                for (int side = 0; side < 2; ++side)
                {
                    const int32_t mixed =
                        clamp16(dry[side] + ((effect[side] * static_cast<int16_t>(m_regs[volumes + 2u + side])) >> 15));
                    output[side] = (mixed * volume(m_regs[volumes + side])) >> 15;
                }
            }
            ++m_samples;
            out.push_back(static_cast<int16_t>(clamp16(output[0])));
            out.push_back(static_cast<int16_t>(clamp16(output[1])));

            m_position = (m_position + 1u) & 0x1FFu;
            if (m_position == 0u)
                for (int core = 0; core < 2; ++core)
                    refillStream(core, 0x100u);
            else if (m_position == 0x100u)
                for (int core = 0; core < 2; ++core)
                    refillStream(core, 0u);
        }
    }

    Spu2::Interrupts Spu2::takeInterrupts()
    {
        const Interrupts result = m_pending;
        m_pending = {};
        return result;
    }
}
