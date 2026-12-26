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

服务器执行攻击请求和 AI，决定伤害与免伤。生命值复制给所有相关连接，能量仅复制给拥有者。动作表现用不可靠多播，丢失不会改变伤害结果。移动使用 CharacterMovement，冲刺切换本地速度并向服务器发送请求。未扩展 SavedMove，弱网下仍可能修正位置。

UE 5.8.2 Win64 实测通过编辑器目标编译、无窗口敌人击杀玩家与重生、独立服务器模式和单客户端回环连接。客户端发起攻击，服务器扣血，客户端收到生命值和死亡通知。无帧率限制的 NullRHI 客户端出现过 CreateSavedMove 达到 96 条上限的警告，限制为 60 FPS 后本次未复现。尚未验证多人同时操作、跨机器、打包 Server 目标或渲染画面。
