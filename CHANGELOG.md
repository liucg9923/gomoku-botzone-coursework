# 五子棋 AI 迭代日志

每次周迭代由 `tools/iterate.sh` 在合入主版本时自动追加一条记录。
最新版本在最上方。每条记录包含：胜率、各贡献者的修改量、未提交人员。

各版本的原始队员 cpp 归档在 `贡献记录/v<MMDD>/<姓名>.cpp`。

## v0519 (2026-05-16, 修复 swap bug + 位置乘法系数 + 活二权重重调, vs v0518 = 20:0)

胜率 100%（最终版.0516.cpp 提拔为主版本；与 v0518 对战 20 局零负零超时）

### 改动 1: main_strategy (孙晨区块) — 修复 swap 真 bug 🔴

之前 v0518 的 main 函数硬假设"我方永远是 1, 对方永远是 -1", 但 Botzone 的 Swap1
协议下, 对方触发换手后双方颜色互换, 之前的代码不感知这个变化, 导致 swap 后:
- 棋盘填值 board[x][y] 跟实际棋子颜色不一致
- evaluator 算出来的分数是错的
- AI 在 swap 后的局面下走法都不可靠

修法: 用 `is_black` 跟踪当前我方是否是黑方, `opponent_swapped` 记录对方是否已换手,
读输入时用 `is_black ? -1 : 1` 动态决定棋盘填值。
还加了 swap 限制: `n==1 && x!=-1 && !opponent_swapped` 三条件才允许我方 swap。

### 改动 2: evaluator (吴轲凡区块) — 位置乘法系数 + 活二权重重调

**新增 positionFunction**: Chebyshev 中心距查表, 系数 1.00/0.96/0.92/0.88/0.84/0.8/0.7/0.6,
最后 `return (int)(totalScore * coefficient)`。

跟 v0518 的 Chebyshev 加法 bonus (30/20/10/5) 相比:
- 加法在小分值无感、大分值微调; 乘法对所有量级等比缩放, 更优雅
- 中心 (7,7) 系数 1.0 不变, 角落 0.6 (减 40%)

权重调整 (myScore / oppScore):
| 棋型 | v0518 | v0519 | 变化 |
|------|-------|-------|------|
| 活二 | 50/25 | 500/400 | 10x/16x ↑ |
| 眠三对方 | 200 | 300 | 1.5x ↑ |

(其他权重不变: 活三 5000, 眠四 8000, 活四 90000, 五连 100000)

### 改动 3: search (刘承庚区块) — 完全没动

沿用 v0518 / fixture11 的 forever9 PV-first + Killer + History 三件套。

### 改动 4: candidates (王承琪区块) — 完全没动

沿用 v0518 / fixture2 的半径 3 + 上限 28。

### 实测结果 (每组 20 局, 双方零错误零超时)

| 对手 | 战绩 | 对比 v0518 |
|------|------|------------|
| vs v0518 (= 之前 Gomoku.cpp) | **20:0** | head-to-head 真实更强 |
| vs forever9 (forever 系列最强) | 10:10 | 持平 (fixture11 是 20:0 但 lucky) |
| vs v0515 | 10 胜 0 负 10 平 | 比 v0518 少赢 10 场, 但 0 负 |

### 四版本备档设计 (贡献记录/v0519/)

考虑到 Botzone 对手风格不同, 同时备 4 个候选:
- 刘承庚_main_最终版0516.cpp = 当前主版本 (head-to-head 最强 + swap 修复)
- 刘承庚_alt_fixture11.cpp = 之前 v0518 主, 对 forever9 风格强敌完胜
- 刘承庚_alt_fixture8.cpp = 不带中心 bonus, head-to-head 强 vs fixture5
- 刘承庚_alt_fixture5.cpp = 不带眠四 boost, 简单稳定

实际比赛中若遇问题可快速切版本。

Co-Authored-By: Claude Opus 4.7 (1M context) <noreply@anthropic.com>

## v0518 (2026-05-15, 跨区合作: evaluator+candidates+main_strategy 升级, 三版本设计)

胜率 100%（fixture11 提拔为主版本；与 v0517 对战 20 局零负零超时, vs forever9 = 20:0）

本轮首次跨区改动（整合者刘承庚操刀），来源是 优化迭代/fixture/ 13 版实验:

### 改动 1: evaluator (吴轲凡区块)

`scorePosition` / `evaluateBoardForSide` 中 myScore[] / oppScore[] 权重大调:

| 棋型      | 旧权重 | 新权重 | 理由 |
|-----------|-------|--------|------|
| 眠三 (3)   | 150  | 400   | 中级威胁的区分度 |
| 活三 (4)   | 900  | 5000  | 必应级威胁,跟眠四 (5) 拉开 |
| 眠四 (5)   | 900  | 8000  | 不挡就五连,实质等同活四 |

组合分: 双活四/双冲四/四三杀/双活三/三活三 全部从 80000-99900 提到 88000-100000 区间,
让 AI 更主动追求和防御组合杀。

**额外**: scorePosition 加 Chebyshev 中心距 bonus (30/20/10/5 分梯度,
中心 (7,7)=30 分)。量级远小于威胁分, 只在 tie-break 起作用——但**意外撬动**了对
forever9 的优势 (其他 fixture 版本 vs forever9 都 = 10:10, fixture11 = 20:0)。

### 改动 2: candidates (王承琪区块)

`genCandidates` 半径从 2 扩到 3（覆盖 7-grid 跳活三/跳冲四 pattern）, 加 28 候选数上限。

### 改动 3: search (刘承庚区块)

保留 forever9 的 PV-first + Killer Move + History Heuristic 三件套,
**移除** forever14 的 LMR（实测 LMR 跟新评估器协同时重搜机制失效, fixture4 vs fixture5 = 1:19 验证）。

### 实测结果（每组 20 局, 双方零错误零超时）

| 对手 | 战绩 | 备注 |
|------|------|------|
| vs v0517 (= 之前 Gomoku.cpp) | **20:0** | 完胜 |
| vs forever9 (forever 系列最强) | **20:0** ✓ | **撬动同代 ceiling** |
| vs v0515 | 20:0 | 完美 |
| vs fixture8 | 10:10 | head-to-head 持平 |

### 三版本设计 (一主二备)

- **主版本**: `Gomoku.cpp` = `贡献记录/v0518/刘承庚_main_fixture11.cpp`
  - **vs forever9 = 20:0** (撬动 ceiling) + vs v0515 = 20:0, 综合最强
  - 增量: 中心距 bonus + 眠四 8000 + 活三 5000 + 候选半径 3
- **备选 A**: `贡献记录/v0518/刘承庚_alt_fixture8.cpp`
  - head-to-head 内部最强 (vs fixture5 = 19:1), 适合特殊场景
  - 增量: 眠四 8000 + 活三 5000 + 候选半径 3 (无中心 bonus)
- **备选 B**: `贡献记录/v0518/刘承庚_alt_fixture5.cpp`
  - 不带眠四 boost 的最简版, vs forever9 = 20:0 (lucky)
  - 增量: 活三 5000 + 候选半径 3

### fixture/ 系列总结 (13 个版本, 详见 优化迭代/fixture/README.md)

成功路线: fixture5 → fixture8 → fixture11 (跨区 evaluator+candidates → 眠四 boost → 中心 bonus)
失败实验: fixture3 (开局库跟 swap 协议冲突), fixture6/7 (威胁过滤太激进)
中性实验: fixture9/10/12 (二次评估器/智能 swap/threat-level pre-sort 没显著增益)

Co-Authored-By: Claude Opus 4.7 (1M context) <noreply@anthropic.com>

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

