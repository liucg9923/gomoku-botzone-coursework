# 五子棋 AI 迭代日志

每次周迭代由 `tools/iterate.sh` 在合入主版本时自动追加一条记录。
最新版本在最上方。每条记录包含：胜率、各贡献者的修改量、未提交人员。

各版本的原始队员 cpp 归档在 `贡献记录/v<MMDD>/<姓名>.cpp`。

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

