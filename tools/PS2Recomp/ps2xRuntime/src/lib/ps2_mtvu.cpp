#include "runtime/ps2_mtvu.h"
#include "runtime/ps2_profile.h"

#include <atomic>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <exception>
#include <mutex>
#include <thread>
#include <utility>
#include <xmmintrin.h>

namespace
{
    struct Job
    {
        std::function<void()> work;
        size_t bytes = 0;
    };

    struct Worker
    {
        std::mutex mutex;
        std::condition_variable work;
        std::condition_variable done;
        std::deque<Job> queue;
        std::atomic<size_t> pending{0}; // trabalhos na fila ou em execucao
        size_t pendingBytes = 0;
        bool started = false;
    };

    // Nunca destruido: a thread pode estar parada nele quando o processo termina.
    Worker &worker()
    {
        static Worker *instance = new Worker();
        return *instance;
    }

    thread_local bool t_isWorker = false;
    constexpr size_t kMaxPendingBytes = 32u * 1024u * 1024u;
    constexpr size_t kMaxPendingJobs = 1u << 16;

    void workerLoop(unsigned csr)
    {
        t_isWorker = true;
        _mm_setcsr(csr); // mesmo modo de ponto flutuante da thread que enviava os graficos
        Worker &w = worker();
        std::deque<Job> batch;
        for (;;)
        {
            {
                std::unique_lock<std::mutex> lock(w.mutex);
                w.work.wait(lock, [&] { return !w.queue.empty(); });
                batch.swap(w.queue);
            }
            size_t bytes = 0;
            for (Job &job : batch)
            {
                try
                {
                    job.work();
                }
                catch (const std::exception &error)
                {
                    std::fprintf(stderr, "[mtvu] %s\n", error.what());
                }
                bytes += job.bytes;
            }
            const size_t count = batch.size();
            batch.clear();
            {
                std::lock_guard<std::mutex> lock(w.mutex);
                w.pendingBytes -= bytes;
                w.pending.fetch_sub(count, std::memory_order_release);
            }
            w.done.notify_all();
        }
    }
}

namespace Ps2Mtvu
{
    bool deferring()
    {
        static const bool enabled = []
        {
            const char *value = std::getenv("PS2X_MTVU");
            return !(value && std::strcmp(value, "0") == 0);
        }();
        return enabled && !t_isWorker;
    }

    void post(std::function<void()> job, size_t bytes)
    {
        Worker &w = worker();
        {
            std::unique_lock<std::mutex> lock(w.mutex);
            if (!w.started)
            {
                w.started = true;
                std::thread(workerLoop, _mm_getcsr()).detach();
            }
            w.done.wait(lock, [&]
                        { return w.pendingBytes < kMaxPendingBytes && w.pending.load() < kMaxPendingJobs; });
            w.queue.push_back({std::move(job), bytes});
            w.pendingBytes += bytes;
            w.pending.fetch_add(1, std::memory_order_relaxed);
        }
        w.work.notify_one();
    }

    void run(std::function<void()> job)
    {
        if (deferring())
            post(std::move(job), 0);
        else
            job();
    }

    void wait()
    {
        Worker &w = worker();
        if (t_isWorker || w.pending.load(std::memory_order_acquire) == 0)
            return;
        Ps2Profile::Timer<decltype(Ps2Profile::mtvuWaitNs)> timer(Ps2Profile::mtvuWaitNs);
        std::unique_lock<std::mutex> lock(w.mutex);
        w.done.wait(lock, [&] { return w.pending.load(std::memory_order_acquire) == 0; });
    }
}
