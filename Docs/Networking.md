# 本机联机验证

在 Windows PowerShell 中进入仓库根目录，按本机路径设置引擎位置。两台终端分别执行开头两个变量赋值。

```powershell
$engineDir = 'D:\UE5\UE_5.8\Engine'
$projectFile = (Resolve-Path .\AetherCombat.uproject).Path
& "$engineDir\Build\BatchFiles\Build.bat" AetherCombatEditor Win64 Development "-Project=$projectFile" -NoUBA -MaxParallelActions=2
# 终端一
& "$engineDir\Binaries\Win64\UnrealEditor-Cmd.exe" $projectFile /Engine/Maps/Entry -server -port=17872 -multihome=127.0.0.1 -nullrhi -nosound -log
# 终端二
& "$engineDir\Binaries\Win64\UnrealEditor.exe" $projectFile 127.0.0.1:17872 -game -windowed -ResX=1280 -ResY=720 -log
```

可再开一个客户端加入同一地址。开发构建传入 `-ArenaSmoke` 会每 0.6 秒从本地玩家发起一次普通挥击。无窗口复测使用 UnrealEditor-Cmd.exe 加 `-nullrhi -nosound -ExecCmds="t.MaxFPS 60" -LogCmds="LogAetherCombat Verbose"`。测试结束后退出两端。

服务器执行攻击请求和 AI，决定伤害与免伤。生命值复制给所有相关连接，能量仅复制给拥有者。动作表现用不可靠多播，丢失不会改变伤害结果。

[ArenaMovement.cpp](../Source/AetherCombat/ArenaMovement.cpp) 把冲刺意图放入 FLAG_Custom_0，客户端立即按输入预测速度，服务器从每个移动包恢复该标志。不同按键状态的移动不能合并，服务器校正后的重放通过 PrepMoveFor 恢复历史输入。角色平滑沿用 CharacterMovement。技能伤害仍以服务器收到请求的时刻为准，没有回溯命中或攻击预测。

## 双客户端测试

```powershell
./Scripts/NetworkSmoke.ps1 -EngineDir $engineDir -LagMs 60
```

UE 5.8.2 Win64 本机回环验证通过。脚本启动一个编辑器专服和两个限制 60 FPS 的 NullRHI 客户端。Alpha 执行冲刺、专注、范围攻击、闪避与普攻，Bravo 持续普攻。检查两次登录、服务器收到冲刺状态变化和三个技能、服务器记录伤害、两端均观察到敌人生命归零。客户端 PktLag 参数控制发包模拟延迟，不代表实测往返时延。日志位于 Saved/Loopback-*。该流程没有测量校正幅度或跨机器表现。

## 独立 Server 包

本机安装版引擎拒绝 AetherCombatServer 目标，报错 `Server targets are not currently supported from this engine distribution.` 上述专服验证通过 UnrealEditor-Cmd 的 -server 模式运行。准备好支持 Server 目标的 UE 5.8 源码构建后，可测试以下打包脚本。输出在 Saved/ServerPackage，尚未完成独立包验证。

```powershell
./Scripts/PackageServer.ps1 -EngineDir 'D:\UnrealEngine\Engine'
```
