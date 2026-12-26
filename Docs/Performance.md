# 可复现实验

服务器命令追加 `-ArenaBots=50 -trace=cpu,frame,bookmark -statnamedevents`。ArenaBots 为每波申请生成的敌人数，范围 1 到 100，测量前应确认实际存活数量。默认模式从两个敌人开始，每波加一，最多六个。

在 Unreal Insights 中查看 Aether_EnemyDecision 和 Aether_MeleeSweep，区分定时决策与碰撞查询。比较 10、50、100 个敌人时应固定客户端数量、视角、帧率限制、操作序列和构建配置，预热后采集相同时间段，报告 Game Thread 中位数和 P95。NullRHI 数据无法评估 GPU 成本。

目前没有可比较的优化前后数据，不声称性能提升。
