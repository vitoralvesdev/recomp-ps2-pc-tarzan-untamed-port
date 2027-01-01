#pragma once

#include <algorithm>
#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <mutex>
#include <thread>
#include <vector>

// Divide as linhas de uma primitiva grande entre os nucleos do host. O desenho continua
// sincrono: run() so volta quando todas as linhas terminaram, entao a ordem entre
// primitivas e a mesma do rasterizador de uma thread.
class GsRowPool
{
public:
    static GsRowPool &instance()
    {
        static GsRowPool pool;
        return pool;
    }

    template <typename Fn>
    void run(int first, int last, int width, Fn &&row)
    {
        const int rows = last - first + 1;
        if (m_threads.empty() || rows < 2 * kChunk || static_cast<int64_t>(rows) * width < kMinPixels)
        {
            for (int y = first; y <= last; ++y)
                row(y);
            return;
        }

        {
            std::unique_lock<std::mutex> lock(m_mutex);
            m_job = [](void *context, int y) { (*static_cast<std::remove_reference_t<Fn> *>(context))(y); };
            m_context = &row;
            m_last = last;
            m_next.store(first, std::memory_order_relaxed);
            m_busy = static_cast<int>(m_threads.size());
            ++m_generation;
        }
        m_start.notify_all();
        work();
        std::unique_lock<std::mutex> lock(m_mutex);
        m_done.wait(lock, [this] { return m_busy == 0; });
    }

private:
    static constexpr int kChunk = 8;
    static constexpr int64_t kMinPixels = 16384;

    GsRowPool()
    {
        const unsigned cores = std::thread::hardware_concurrency();
        const unsigned helpers = cores > 2u ? std::min(cores - 2u, 10u) : 0u;
        for (unsigned i = 0; i < helpers; ++i)
            m_threads.emplace_back([this] { loop(); });
    }

    ~GsRowPool()
    {
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            m_stop = true;
        }
        m_start.notify_all();
        for (std::thread &thread : m_threads)
            thread.join();
    }

    void work()
    {
        for (;;)
        {
            const int begin = m_next.fetch_add(kChunk, std::memory_order_relaxed);
            if (begin > m_last)
                return;
            const int end = std::min(begin + kChunk - 1, m_last);
            for (int y = begin; y <= end; ++y)
                m_job(m_context, y);
        }
    }

    void loop()
    {
        uint64_t seen = 0;
        for (;;)
        {
            {
                std::unique_lock<std::mutex> lock(m_mutex);
                m_start.wait(lock, [&] { return m_stop || m_generation != seen; });
                if (m_stop)
                    return;
                seen = m_generation;
            }
            work();
            std::lock_guard<std::mutex> lock(m_mutex);
            if (--m_busy == 0)
                m_done.notify_one();
        }
    }

    std::vector<std::thread> m_threads;
    std::mutex m_mutex;
    std::condition_variable m_start;
    std::condition_variable m_done;
    void (*m_job)(void *, int) = nullptr;
    void *m_context = nullptr;
    std::atomic<int> m_next{0};
    int m_last = -1;
    int m_busy = 0;
    uint64_t m_generation = 0;
    bool m_stop = false;
};
