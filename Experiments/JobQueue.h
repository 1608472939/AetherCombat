#pragma once
#include <condition_variable>
#include <deque>
#include <functional>
#include <future>
#include <mutex>
#include <stdexcept>
#include <thread>
#include <vector>

namespace Aether
{
// CPU-only, deliberately independent of UE. Submit from the producer thread.
// Workers must not block waiting on other jobs in the same pool.
class JobQueue
{
    std::mutex Mutex;
    std::condition_variable Wake;
    std::deque<std::packaged_task<void()>> Jobs;
    bool Closing = false;
    std::vector<std::thread> Workers;

    void Work()
    {
        for (;;)
        {
            std::packaged_task<void()> Job;
            {
                std::unique_lock Lock(Mutex);
                Wake.wait(Lock,[this]{ return Closing || !Jobs.empty(); });
                if (Jobs.empty()) return;
                Job = std::move(Jobs.front());
                Jobs.pop_front();
            }
            Job();
        }
    }

    void Drain()
    {
        {
            std::lock_guard Lock(Mutex);
            Closing = true;
        }
        Wake.notify_all();
        for (auto& Worker : Workers) Worker.join();
    }

public:
    explicit JobQueue(unsigned Count)
    {
        if (!Count) throw std::invalid_argument("A worker is required");
        Workers.reserve(Count);
        try
        {
            for (unsigned i=0; i<Count; ++i) Workers.emplace_back([this]{ Work(); });
        }
        catch (...) { Drain(); throw; }
    }

    ~JobQueue() { Drain(); }
    JobQueue(const JobQueue&) = delete;
    JobQueue& operator=(const JobQueue&) = delete;

    template<class F>
    auto Submit(F Function)
    {
        std::packaged_task<std::invoke_result_t<F&>()> Task(std::move(Function));
        auto Result = Task.get_future();
        {
            std::lock_guard Lock(Mutex);
            Jobs.emplace_back([Task=std::move(Task)]() mutable { Task(); });
        }
        Wake.notify_one();
        return Result;
    }
};
}
