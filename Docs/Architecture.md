# 模块与生命周期

ArenaMode 只存在于服务器。InitGame 创建可复制场地和四个出生点，BeginPlay 启动每秒一次的波次检查。死亡角色禁用移动和碰撞，两秒后销毁，游戏模式重新生成没有 Pawn 的玩家。新组件实例自然重置生命、能量和冷却。

AArenaFighter 封装玩家和敌人的共同状态，构造时创建两个默认子对象，BeginPlay 用 AddUObject 订阅死亡。OnRep 可能先于订阅发生，因此 BeginPlay 也会检查是否已死亡。角色外观使用引擎基础形状。

AArenaPlayer 独有相机与输入。AEnemyCharacter 每 0.2 秒在服务器寻找 1150 cm 内最近的存活玩家，无目标时巡逻，接近后每 1.6 秒尝试攻击。首轮决策使用随机偏移。敌人沿直线移动，碰撞由 CharacterMovement 处理，尚无绕障寻路。

AArenaHUD 使用 Canvas 绘制本地生命、能量和其他角色的血条。目前会显示墙后的血条，战斗遮挡和 HUD 可见性是两套规则。
