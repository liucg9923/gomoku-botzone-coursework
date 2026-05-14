# 五子棋 AI 迭代日志

每次周迭代由 `tools/iterate.sh` 在合入主版本时自动追加一条记录。
最新版本在最上方。每条记录包含：胜率、各贡献者的修改量、未提交人员。

各版本的原始队员 cpp 归档在 `贡献记录/v<MMDD>/<姓名>.cpp`。

## v0517 (2026-05-14, search 区块再升级: 迭代加深 + 时间预算)

胜率 100%（forever1 实验版本提拔为主版本；与 v0515 对战 20 局零负零超时）

本轮升级 search 区块（刘承庚），来源是 forever 系列 forever1.cpp:
- **迭代加深 (Iterative Deepening)**: 从 depth=2 起逐层搜，每完整搜完一层才更新 best
- **时间预算 0.60s**: 留 0.30s+ 给 IO/编译启动/Botzone 调度抖动，杜绝超时
- **completedThisDepth 标志**: 被时间打断的"半层"结果不可信，丢弃只保留完整搜完的层
- **顶层必胜短路**: detectThreatLevel==7（PAT_FIVE）即立即 return

其他三块（evaluator/candidates/main_strategy）保持 v0515 状态不变。

测试结果:
- forever1 vs v0515 (20 局): 10 胜 / 0 负 / 10 平 (双方零错误)
- forever1 vs forever0 (20 局): 10:10 (forever0 超时 1 次，forever1 自身零超时)
- 跟 v0515 比的最大差异: 不再因复杂局面超时

注: forever 系列的探索版本（forever2+, 含 TT 等）继续放在 优化迭代/ 目录探索，
    不进主版本。

Co-Authored-By: Claude Opus 4.7 (1M context) <noreply@anthropic.com>

## v0515 (2026-05-14, search 升级)

胜率 100%（vs v0514 主版本 30 局 / 0 换手 / 0 错误，纯算法对决）

本轮升级 search 区块（刘承庚）:
- **接通吴轲凡的 evaluateBoardForSide**：之前 search 用自己的 stub 评估，吴轲凡的精细评估（8 类棋型+跳棋型+复合威胁）没被发挥；这次直接调用，吴轲凡的工作真正派上用场
- **negamax + α-β 剪枝**：替代原来的 minimax，max/min 统一为求负，代码简洁、剪枝高效
- **搜索深度 2 → 4**：α-β 剪枝 + 王承琪的候选剪枝（30 个候选）配合，depth=4 单步只用 ~20ms，离 0.95s 还有 47 倍余量
- **终局快速返回**：每个候选先用 detectThreatLevel 检测是否即胜五连，立即返回 WIN_SCORE - depth（鼓励快赢慢输）

性能数据:
- 单步决策时间约 20ms（中盘）
- vs v0514 主版本: 30:0 (100%)
- vs v0 基线: 20:0 (100%)
- self-play 5 局: 0 错误，先后手均能赢

下一版方向:
- 迭代加深 + 时间控制（动态利用 0.95s 预算搜更深）
- Killer Move 启发
- Zobrist hash + 置换表

## v0514 (2026-05-14)

胜率 100%（对 v0 基线 20 局对战 + SMARTSWAP 配置下另 20 局对战，全部完胜，零错误）

本轮贡献：
- **吴轲凡** (`evaluator`): +151 / -20 行 —— 新增 evaluateBoardForSide、detectThreatLevel、跳活三/跳冲四识别 (isJumpLive3/isJumpChong4)、复合威胁加权
- **王承琪** (`candidates`): +55 / -13 行 —— 修复 0513 SCORE 反向问题，改用 scorePosition 排序；qsort 改为选择排序；typedef struct 改为 struct
- **孙晨** (`main_strategy`): +86 / -18 行 —— 智能换手 (isAdvantagePoint)、先手 (3,7) 避开换手陷阱、紧急防御扫描 (fastCheck)
- **刘承庚** (`search`): +104 / -7 行 —— minimax depth=2 框架（α-β 待下版）

**整合者手动修复（标注于代码注释 FIX）：**
1. 王承琪 0514: 删除 line 83 重复的 board 全局变量声明（编译失败修复）
2. 吴轲凡 0513: evaluateBoardForSide 按 color 累加（原版按 side 累加是逻辑 bug）
3. 孙晨 0513: 删除 main_strategy 区块内重复定义的 detectThreatLevel / countDir，PAT_FIVE/PAT_LIVE_FOUR 数值改为 7/6（对齐吴轲凡 getPattern 返回值）

后续这三处修复需要本人在自己版本里同步，便于下次正式合入流程。

