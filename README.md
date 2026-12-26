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
| Q | 半径 250 cm 范围攻击，消耗 35 能量，基础伤害 35，冷却 4 秒。受伤存活目标输出降低 30%，持续 3 秒 |
| E | 4 秒内伤害乘 1.5，消耗 25 能量，冷却 9 秒 |

生命初始值 100。能量每半秒回复 5 点，最多 100。玩家死亡后自动重生，清完一波后生成下一波。绿条为队友，红条为敌人。多人测试与编译命令见 [运行手册](Docs/Networking.md)。

## 学习顺序

- [战斗规则](Source/AetherCombat/Combat/CombatRules.h) 和 [独立测试](Tests/Rules.cpp) 可先脱离引擎阅读。
- [战斗系统](Docs/CombatSystem.md) 解释一次攻击从输入到死亡通知的路径。
- [技能](Docs/AbilitySystem.md) 说明共享动作锁、技能冷却、连击和免伤的边界。
- [架构](Docs/Architecture.md) 说明角色、敌人、波次和表现的职责。
- [性能实验](Docs/Performance.md) 提供压力场景和测量方法。

敌人通过 AIController、行为树、黑板和动态 Recast 导航巡逻、追击与绕墙。冲刺接入 SavedMove，战斗由服务器判定。HUD 展示技能冷却和 Gameplay Tags。独立 C++20 任务队列与战斗重放实验见 [并发测试](Tests/Jobs.cpp)。

## 可选骨骼动画

默认克隆即可使用几何角色。已有 UE 5.8 第三人称模板工程时，关闭编辑器并从仓库根目录运行以下命令，将参数替换为模板工程目录。

```powershell
./Scripts/ImportMannequins.ps1 -TemplateProject 'D:\MyThirdPersonProject'
```

重启后自动选择 Quinn 和 Manny，播放待机、移动、下落、三段连击、闪避、重击、受击和死亡序列。资源不全或骨架不匹配时回退到几何角色。传入 `-ArenaShapes` 可强制回退。模板文件只保存在本地，请勿提交资源。动画采用单序列切换，未做蒙太奇混合、服务器回溯命中或在线匹配。

## 独立回归测试

在 VS x64 开发者命令行执行以下命令。无需安装 UE 即可运行战斗规则与并发重放测试。

```bat
cmake -S Tests -B Intermediate\NativeTests -G "NMake Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build Intermediate\NativeTests
ctest --test-dir Intermediate\NativeTests --output-on-failure
```

## License

[MIT](LICENSE) covers the original project code and documentation. Unreal Engine and built-in assets are separate prerequisites under Epic's terms.
