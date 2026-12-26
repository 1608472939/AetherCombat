# 技能与效果

[CombatRules.h](../Source/AetherCombat/Combat/CombatRules.h) 定义技能表、动作时间线和效果集合。每个战斗组件各有一个 Timeline。服务器校验动作编号、存活状态、共享动作锁、独立冷却与能量。只有获准请求会推进时间线，截止时刻即可重新使用。空挥计入连击。

| 效果 | 触发条件 | 持续时间 | 规则 |
| --- | --- | --- | --- |
| Status.Immune | 闪避获准 | 0.3 秒 | 拒绝伤害 |
| Status.Empowered | 专注获准 | 4 秒 | 输出乘 1.5 |
| Status.Weakened | 受到范围攻击伤害并存活 | 3 秒 | 输出乘 0.7 |

同类效果保留更晚的截止时间。不同增减伤相乘，再乘攻击者 AttackScale，最后减去目标固定防御，下限为零。死亡优先。例子中基础攻击 20 同时获得专注与虚弱后为 21。

组件向相关连接复制动作锁和效果截止时间，仅向拥有者复制冷却和能量。HUD 通过 GameState 的服务器时间读取 Action 与 Status 原生 Gameplay Tags。标签是时间线的只读视图，客户端不能通过修改标签决定伤害。当前实现固定了三类效果，新增类型时须同步枚举、复制字段和标签映射。

在 VS x64 开发者命令行从仓库根目录执行，保持断言开启。

```bat
cl /nologo /O2 /EHsc /std:c++20 Tests\Rules.cpp && Rules.exe
cl /nologo /O2 /EHsc /std:c++20 Tests\Jobs.cpp && Jobs.exe
```
