#pragma once

#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <functional>
#include <mutex>
#include <thread>
#include <vector>

class ThreadPool
{
public:
    using Task = std::function<void(int index, int thread)>;

    // Starts the worker threads once; the calling thread counts as one of them.
    explicit ThreadPool(int threadCount);

    // Wakes the workers, asks them to stop and waits for them to exit.
    ~ThreadPool();

    ThreadPool(const ThreadPool&) = delete;
    ThreadPool& operator=(const ThreadPool&) = delete;

    // Returns the number of threads that run tasks, the calling thread included.
    int GetThreadCount() const;

    // Runs task(index, thread) for every index in [0, count) on all threads and returns once all of them are done; tasks must not throw.
    void ParallelFor(int count, const Task& task);

private:
    // Sleeps until a new batch of tasks arrives, takes part in it, then reports that it is done.
    void WorkerLoop(int thread);

    // Takes the next free index from the shared counter until none are left.
    void RunTasks(int thread);

    std::vector<std::thread> m_workers;

    std::mutex m_mutex;
    std::condition_variable m_wake;
    std::condition_variable m_done;
    const Task* m_task = nullptr;
    int m_taskCount = 0;
    uint64_t m_generation = 0;
    int m_busyWorkers = 0;
    bool m_stopping = false;

    alignas(64) std::atomic<int> m_nextTask{ 0 };
};
