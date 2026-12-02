#include "ThreadPool.h"

#include <algorithm>

// Starts the worker threads once; the calling thread counts as one of them.
ThreadPool::ThreadPool(int threadCount)
{
    const int workerCount = std::max(threadCount, 1) - 1;
    m_workers.reserve(workerCount);

    for (int i = 0; i < workerCount; ++i)
        m_workers.emplace_back(&ThreadPool::WorkerLoop, this, i + 1);
}

// Wakes the workers, asks them to stop and waits for them to exit.
ThreadPool::~ThreadPool()
{
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_stopping = true;
    }

    m_wake.notify_all();

    for (std::thread& worker : m_workers)
        worker.join();
}

// Returns the number of threads that run tasks, the calling thread included.
int ThreadPool::GetThreadCount() const
{
    return static_cast<int>(m_workers.size()) + 1;
}

// Runs task(index, thread) for every index in [0, count) on all threads and returns once all of them are done; tasks must not throw.
void ThreadPool::ParallelFor(int count, const Task& task)
{
    if (m_workers.empty() || count <= 1)
    {
        for (int i = 0; i < count; ++i)
            task(i, 0);
        return;
    }

    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_task = &task;
        m_taskCount = count;
        m_nextTask.store(0, std::memory_order_relaxed);
        m_busyWorkers = static_cast<int>(m_workers.size());
        ++m_generation;
    }

    m_wake.notify_all();
    RunTasks(0);

    std::unique_lock<std::mutex> lock(m_mutex);
    m_done.wait(lock, [this] { return m_busyWorkers == 0; });
    m_task = nullptr;
}

// Sleeps until a new batch of tasks arrives, takes part in it, then reports that it is done.
void ThreadPool::WorkerLoop(int thread)
{
    uint64_t seenGeneration = 0;

    while (true)
    {
        {
            std::unique_lock<std::mutex> lock(m_mutex);
            m_wake.wait(lock, [&] { return m_stopping || m_generation != seenGeneration; });

            if (m_stopping)
                return;

            seenGeneration = m_generation;
        }

        RunTasks(thread);

        std::lock_guard<std::mutex> lock(m_mutex);
        if (--m_busyWorkers == 0)
            m_done.notify_one();
    }
}

// Takes the next free index from the shared counter until none are left.
void ThreadPool::RunTasks(int thread)
{
    while (true)
    {
        const int index = m_nextTask.fetch_add(1, std::memory_order_relaxed);
        if (index >= m_taskCount)
            return;

        (*m_task)(index, thread);
    }
}
