#include "../Experiments/JobQueue.h"
#include "../Source/AetherCombat/Combat/CombatRules.h"
#include <atomic>
#include <cassert>
#include <chrono>
#include <iostream>

using namespace Aether;
using Clock = std::chrono::steady_clock;

int Replay(int Seed)
{
    Timeline State;
    int Energy = 100, Damage = 0;
    unsigned Random = Seed;
    for (int i=0; i<10000; ++i)
    {
        Random = 1664525u * Random + 1013904223u;
        const Action Request = Action(Random >> 30);
        if (i%5 == 0) Energy = std::min(100,Energy+5);
        if (State.Try(Request,i*.1,Energy)) Damage += int(State.Power(Request,i*.1)*10);
    }
    return Damage;
}

int main()
{
    std::atomic<int> Completed = 0;
    {
        JobQueue Queue(2);
        auto Failure = Queue.Submit([]{ throw std::runtime_error("job"); });
        try { Failure.get(); assert(false); } catch (const std::runtime_error&) {}
        for (int i=0; i<1000; ++i) Queue.Submit([&]{ ++Completed; });
    }
    assert(Completed == 1000);

    constexpr int Count = 1024;
    JobQueue Queue(4);
    std::vector<int> Reference(Count);
    std::vector<std::future<int>> Results;
    Results.reserve(Count);
    const auto Start = Clock::now();
    for (int i=0; i<Count; ++i) Reference[i] = Replay(i);
    const auto Split = Clock::now();
    for (int i=0; i<Count; ++i) Results.push_back(Queue.Submit([i]{ return Replay(i); }));
    for (int i=0; i<Count; ++i)
    {
        if (Results[i].get() != Reference[i]) return 1;
    }
    const auto End = Clock::now();
    using Millis = std::chrono::duration<double,std::milli>;
    std::cout << "1024 matches, serial ms=" << Millis(Split-Start).count()
              << ", four workers ms=" << Millis(End-Split).count() << '\n';
}
