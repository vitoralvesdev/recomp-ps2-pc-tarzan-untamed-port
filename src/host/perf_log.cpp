#include "perf_log.h"

#include "native_gpu_stats.h"
#include "ps2_runtime.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ps2_profile.h"

#include <chrono>
#include <cstdio>
#include <cstring>

namespace {

// Contador de trocas de tela concluidas pelo jogo (o mesmo endereco do diagnostico TARZAN_TRACE).
constexpr uint32_t kSwapDone = 0x6b04f8u;

struct Sample {
    unsigned long long swaps, vsync, vu1, vu1Jobs, vu1Cycles, vif1, gif, vtx, prims, iop, vuWait;
    unsigned long long worker, present, sync, flush, read, clear, blocked, draws;
};

Sample take(PS2Runtime& runtime) {
    uint32_t swaps = 0;
    std::memcpy(&swaps, runtime.memory().getRDRAM() + kSwapDone, sizeof(swaps));
    namespace p = Ps2Profile;
    namespace g = DisneyGpuStats;
    return {swaps, runtime.eeScheduler().currentVSyncTick(), p::vu1Ns.load(), p::vu1Jobs.load(), p::vu1Cycles.load(),
            p::vif1Ns.load(), p::gifNs.load(), p::gsVtxNs.load(), p::gsSubmits.load(), p::iopNs.load(), p::mtvuWaitNs.load(), g::workerBusyNs.load(),
            g::presentWaitNs.load(), g::syncWaitNs.load(), g::flushWaitNs.load() + g::syncOpWaitNs.load(),
            g::readWaitNs.load(), g::clearWaitNs.load(), g::queueBlockNs.load(), g::glDrawCalls.load()};
}

} // namespace

void tarzanPerfFrame(PS2Runtime& runtime) {
    using Clock = std::chrono::steady_clock;
    static Clock::time_point start = Clock::now();
    static Sample last = take(runtime);
    static unsigned frames = 0;
    ++frames;
    const double seconds = std::chrono::duration<double>(Clock::now() - start).count();
    if (seconds < 5.0) return;
    const Sample now = take(runtime);
    const auto percent = [&](unsigned long long a, unsigned long long b) {
        return static_cast<double>(a - b) / (seconds * 1e7);
    };
    const double swaps = static_cast<double>(now.swaps - last.swaps);
    std::fprintf(stderr,
                 "[desempenho] jogo=%.1f fps vsync=%.1f/s janela=%.1f fps | vu1=%.0f%% (%.0f trabalhos/s, %.0f ciclos) "
                 "vif1=%.0f%% gif=%.0f%% vertices=%.0f%% iop=%.0f%% espera-vu1=%.0f%% | gpu=%.0f%% espera: present=%.0f%% sync=%.0f%% flush=%.0f%% "
                 "leitura=%.0f%% limpeza=%.0f%% fila=%.0f%% | por quadro: primitivas=%.0f desenhos=%.0f\n",
                 swaps / seconds, (now.vsync - last.vsync) / seconds, frames / seconds, percent(now.vu1, last.vu1),
                 (now.vu1Jobs - last.vu1Jobs) / seconds,
                 now.vu1Jobs > last.vu1Jobs
                     ? static_cast<double>(now.vu1Cycles - last.vu1Cycles) / static_cast<double>(now.vu1Jobs - last.vu1Jobs)
                     : 0.0,
                 percent(now.vif1, last.vif1), percent(now.gif, last.gif), percent(now.vtx, last.vtx), percent(now.iop, last.iop), percent(now.vuWait, last.vuWait),
                 percent(now.worker, last.worker), percent(now.present, last.present), percent(now.sync, last.sync),
                 percent(now.flush, last.flush), percent(now.read, last.read), percent(now.clear, last.clear),
                 percent(now.blocked, last.blocked), swaps > 0 ? (now.prims - last.prims) / swaps : 0.0,
                 swaps > 0 ? (now.draws - last.draws) / swaps : 0.0);
    std::fflush(stderr);
    last = now;
    start = Clock::now();
    frames = 0;
}
