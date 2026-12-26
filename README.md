# AetherCombat

A source-only third-person co-op combat sandbox for Unreal Engine 5.8.2 and C++20.

这是一个可本地联机的第三人称战斗实验场。玩家共同迎战多轮敌人，利用每第三击的伤害加成、闪避无敌时间和技能能量管理生存。场地、掩体和几何角色都在运行时创建。只引用本机引擎的 Entry 地图与 BasicShapes，仓库不分发 Epic 资产。

## 在 Windows 上运行

1. 安装 Unreal Engine 5.8.2、Visual Studio 2026 的 C++ 游戏开发工具、MSVC 14.50 和 Windows SDK。
2. 克隆仓库，右键 AetherCombat.uproject 生成 VS 项目文件，编译 AetherCombatEditor（Development Editor / Win64）。
3. 打开工程进入 Play。编辑模式下空场景是预期行为。运行后在场地中央附近寻找红色血条的敌人。

| 操作 | 效果 |
| --- | --- |
| WASD / 鼠标 / 空格 | 移动、转动相机、跳跃。角色朝移动方向转身 |
| 左 Shift | 按住冲刺 |
| 鼠标左键 | 沿角色朝向挥击，冷却 0.5 秒。1.1 秒内续击，第三击造成 30 点基础伤害 |
| 鼠标右键 | 向前闪避，消耗 20 能量，免伤 0.3 秒，冷却 1.2 秒 |
| Q | 半径 250 cm 范围攻击，消耗 35 能量，基础伤害 35，冷却 4 秒 |
| E | 4 秒内伤害乘 1.5，消耗 25 能量，冷却 9 秒 |

生命初始值 100。能量每半秒回复 5 点，最多 100。玩家死亡后自动重生，清完一波后生成下一波。绿条为队友，红条为敌人。多人测试与编译命令见 [运行手册](Docs/Networking.md)。

## 学习顺序

- [战斗规则](Source/AetherCombat/Combat/CombatRules.h) 和 [独立测试](Tests/Rules.cpp) 可先脱离引擎阅读。
- [战斗系统](Docs/CombatSystem.md) 解释一次攻击从输入到死亡通知的路径。
- [技能](Docs/AbilitySystem.md) 说明共享动作锁、技能冷却、连击和免伤的边界。
- [架构](Docs/Architecture.md) 说明角色、敌人、波次和表现的职责。
- [性能实验](Docs/Performance.md) 提供压力场景和测量方法。

公开版本使用 C++ 绑定按键和配置文件中的轴映射，不需要模板蓝图。动作表现是程序化挥击、受击倾斜和倒下，敌人采用定时决策和直线追击，可能卡在掩体边缘。尚未实现骨骼蒙太奇、行为树导航、在线匹配或延迟补偿。

## License

[MIT](LICENSE) covers the original project code and documentation. Unreal Engine and built-in assets are separate prerequisites under Epic's terms.
