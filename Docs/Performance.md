# 性能记录

在提交 `3090095` 的代码上使用 UE 5.8.2 Win64 Development Editor、NullRHI、基础形状、单机静止玩家、无自动反击，启用 CPU、Frame 与 Bookmark 跟踪。每组进程独立启动一次，按 60 Hz 固定模拟步长推进 26 秒，从第 5 秒开始记录 1200 帧，末帧核对存活敌人数。下表单位为毫秒。

| 存活敌人 | 高频决策中位数 | 默认决策中位数 | 高频 P95 | 默认 P95 |
| ---: | ---: | ---: | ---: | ---: |
| 10 | 0.3837 | 0.3588 | 0.5093 | 0.4700 |
| 50 | 0.9911 | 0.9486 | 1.2250 | 1.1016 |
| 100 | 1.5736 | 1.5050 | 1.8123 | 1.7658 |

计时区间从 OnWorldTickStart 到 OnWorldTickEnd，包含世界更新和期间发生的等待，未覆盖完整游戏线程帧、渲染或 GPU。高频组行为树 Wait 为 25 ± 2 ms，默认组为 200 ± 30 ms，实际执行受帧步长限制。决策频率也会影响攻击和玩家重生时序。这是一次探索性对照，无法由此推断稳定帧率提升。后续加入了技能状态复制和移动预测，复测时请记录提交号。

## 复现

先生成 Development Editor，在工程根目录运行以下命令。每次运行会写入 Saved 下的 Bench 日志与 .utrace，保留旧结果请先另存。

```powershell
./Scripts/Benchmark.ps1 -EngineDir 'D:\UE5\UE_5.8\Engine' -Repeats 3
```

重复运行会交替组别顺序。在 Unreal Insights 的 Timing Insights 中比较 Aether_EnemyDecision 和 Aether_MeleeSweep。观察实际画面时去掉 NullRHI，另行通过 stat unit、stat game 和 stat gpu 检查瓶颈。

## 独立并发实验

[JobQueue](../Experiments/JobQueue.h) 以条件变量唤醒固定工作线程，在锁外执行任务，通过 future 传递结果和异常。析构等待队列耗尽。限定外部生产者提交，禁止工作线程等待同池任务。队列无容量上限，实验只一次提交 1024 项。

[Jobs.cpp](../Tests/Jobs.cpp) 使用 1024 个不同种子各重放 10000 次技能请求，逐项比对串行结果。MSVC x64 /O2 单次实测串行 62.4529 ms，四线程 17.2984 ms，线程创建与销毁位于计时区间之外。此实验不接触 UObject，也不能用来估计游戏帧耗时。实际 UE 项目可优先考虑引擎任务系统管理依赖和线程预算。
