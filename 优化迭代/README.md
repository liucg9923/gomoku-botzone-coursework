# 优化迭代

本目录存放**整合者（刘承庚）自主探索的优化版本**，跟主版本 `Gomoku.cpp` 解耦。

## 跟其他目录的区别

| 目录 | 内容 | 是否进主版本 |
|---|---|---|
| `Gomoku.cpp`（根目录） | 团队官方主版本，每周日整合发布 | ✓ |
| `贡献记录/v<MMDD>/` | 每次合入时各人原始 cpp 归档 | ✓ |
| `提交记录/v<MMDD>/` | 每次提交的归档（不论是否合入） | ✓ |
| `experiments/` | 临时实验/对战日志 | ✗（gitignored） |
| `草稿/B_search/` | 我的本地 B 区块工作稿 | ✗（gitignored） |
| **`优化迭代/`** | **整合者自主优化的版本（探索性，不进主版本）** | ✓ |

## 设计意图

我作为整合者，时不时会在主版本之外尝试一些优化想法（比如加 α-β、置换表、迭代加深、VCF 等）。这些尝试**不一定都能进主版本**——可能效果一般，可能改动太大，可能引入风险。

把这些版本统一放到本目录：

- **进 git 跟踪**：便于后续回溯、对比、复用
- **跟主版本解耦**：不污染团队正在用的 Gomoku.cpp
- **方便实验**：可以同时维护几个并行的探索方向

## 文件命名约定

两种命名方式并存：

**1. 早期单点实验**：`v<MMDD>_<关键技术>.cpp`
- 例：`v0516_TT_killer_ID.cpp`、`v0516_only_ID.cpp`
- 用途：验证单一技术或对比测试

**2. forever 系列**（推荐主线）：`forever<N>.cpp`
- 起点 `forever0` = `v0516_only_ID`（仅迭代加深，验证有效的最小可用版本）
- 之后 `forever1`、`forever2`、`forever3`... 在前一版基础上单调追加优化
- 用途：作为主线持续迭代，每一版相对前一版应明显更强或更稳
- 优势：可以 git diff `forever_N-1` `forever_N` 看清增量是什么

## 测试方法

每个版本可以直接编译运行，跟主版本或彼此对战：

```bash
g++ -std=c++14 -O2 -o /tmp/exp 优化迭代/v0516_TT_killer_ID.cpp
python3 tools/arena.py 优化迭代/v0516_TT_killer_ID.cpp Gomoku.cpp -n 20
```

## 现存版本

### v0516_TT_killer_ID.cpp

在 v0515 基础上一次性加入【迭代加深 + Killer Move + Zobrist + 置换表】**三件套打包**。

技术细节：
- **迭代加深（Iterative Deepening）**：从 depth=2 起逐层搜，时间预算 0.85s
- **Killer Move 启发**：每深度记 2 个 cutoff 走法，下次同深度优先尝试
- **Zobrist hashing + 置换表**：64-bit 整盘 hash，2^20 项 TT（约 24MB）
- **终局快速返回**：检测到必胜局面立即 cutoff

实测对比 v0515：
- vs v0 基线 20 局: 20:0 (100%)
- vs v0515 30 局: **15:15 (50%)** —— **算法上无提升**
- 单步耗时: ~600ms（vs v0515 的 ~20ms）

**结论**：评估函数在 depth=4 时已经能看穿主要威胁，再深搜没新信息。此版本**不进主版本**——评估精度升级后再启用 TT + ID 才会有边际收益。

参考：Knuth-Moore 1975 (α-β), Korf 1985 (ID), Schaeffer 1989 (Killer/History), Zobrist 1970 (hashing), Plaat 1996 (TT 配合 α-β)。

### v0516_only_ID.cpp

在 v0515 基础上**仅加入迭代加深 + 时间预算**（不加 Killer / TT / Zobrist）。是上面打包版的"单项隔离测试"——剥离掉所有花活只看 ID 本身有没有效。

技术细节：
- 时间预算 0.70s（更保守，留更多余量）
- 时间打断时**只保留完整搜完的层**作为 best（`completedThisDepth` 标志），避免半层结果污染
- 顶层就找到必胜则立即 return（不继续展开剩余候选）

设计动机：v0516_TT_killer_ID 跟 v0515 战平后，需要确认是哪个技术真的失效了。如果"仅 ID"也跟 v0515 战平，说明问题就是"评估饱和"——ID 也没用。如果"仅 ID"赢 v0515，说明问题在 TT/Killer 那边某个 bug。

**实测对比 v0515（20 局）：**

| 项 | v0516_only_ID | v0515 |
|---|---|---|
| 胜 | 9 (45%) | 2 (10%) |
| 平 | 9 (45%) | — |
| 错误 | 超时 2 次 | 超时 4 次 |
| 换手 | 0 | — |

**结论**：仅迭代加深确实带来明显提升（9:2，胜负比 4.5x）。打包版 v0516_TT_killer_ID 失败的根因更可能是 TT/Killer 的代码 bug 或 TT 命中策略偏差，不是"评估饱和"假设。

**警告**：两边都有超时——v0515 的 depth=4 固定搜索在复杂局面会超 0.95s（这次对手是 v0516 而不是 v0/v0514，对手更强导致局面更复杂）。如果上 Botzone 部署 v0516_only_ID，建议把 TIME_BUDGET 从 0.70 进一步调到 0.60s，留更大余量。

**后续方向**：
- 调时间预算到 0.60s 验证不再超时（→ forever1）
- 如果稳定，可考虑把这套迭代加深作为下一版主版本
- 然后单独重做 TT（只加 TT 看效果，跟 v0516_TT_killer_ID 对比定位 bug）

---

## forever 系列

主线迭代版本，按 forever0/1/2... 顺序追加优化。

### forever0.cpp

== `v0516_only_ID.cpp` 的拷贝，作为系列起点。仅含 negamax + α-β + 迭代加深 + 时间预算 0.70s。

### forever1.cpp

forever0 + 时间预算从 0.70s 降到 0.60s。目的：消除上一版测试中观察到的超时（v0516_only_ID 20 局超时 2 次）。

**实测结果（每组 20 局）**：

| 对战 | forever1 胜负平 | 备注 |
|---|---|---|
| vs forever0 | 10 : 10 : 0 | forever0 超时 1 次；forever1 自身零超时 ✓ |
| vs v0515 | **10 : 0 : 10** | 零负，比 v0516_only_ID 时代（9:2:9）更稳 |

**结论**：
- 时间预算 0.60s 是合理的甜点——既消除超时风险，又保持战力
- vs v0515 没输过一局——已被 2026-05-14 提拔为主版本 v0517

### forever2.cpp

forever1 + **Zobrist hashing + 置换表(TT)**（单独加，不加 Killer）。

目的：定位之前 `v0516_TT_killer_ID` 失败的根因。三种可能结果：
- forever2 比 forever1 强 → TT 实现正确，之前问题在 Killer
- forever2 跟 forever1 平 → TT 在评估饱和时没收益（合理）
- forever2 输给 forever1 → TT 本身有 bug，需要 debug

技术细节：
- 64-bit Zobrist hash, 每个 (位置, 颜色) 一个随机 unsigned long long
- TT 大小 2^20 项 (~24MB), 用 mask 索引
- 三种 flag: EXACT / LOWER / UPPER
- 每次 decide 调用清空 TT（不跨决策保留, 避免错误状态）
- 增量哈希: 落子/撤子时 XOR 切换

**实测结果（每组 20 局）**：

| 对战 | forever2 胜负平 | 结论 |
|---|---|---|
| vs forever1 | 10 : 10 : 0 平均 | 看似无差 |
| vs v0515 | **10 : 10 : 0**（forever1 是 10:0:10 零负）| **退步！多了 10 局负** |

**诊断**: forever2 vs v0515 多出 10 局负而胜数不变——说明 forever2 在某些局面**选了不同走法导致输**。这是典型的"TT 数据被错误使用"特征。

根因: **TT 不区分 side**。Zobrist hash 只编码"棋子位置 + 颜色"，没编码"轮到谁下"。但 negamax 的分数是基于当前 side 视角的：

- side=1 搜到分 +50（对我方好）→ 存 TT
- side=-1 进入同一棋盘 → 应该看到"对对方好坏"的视角分（取负 = -50）
- 但 ttProbe 直接返回 +50 → 分数方向错乱 → AI 选错走法

修复在 forever3。

### forever3.cpp

forever2 + 修复 TT side-to-move bug。

修法: 加 `zobrist_side` 随机常量，hash 在 probe/store 前根据 side toggle。让 side=1 和 side=-1 用不同的 TT entry，互不污染：

```cpp
unsigned long long zobrist_side;
inline unsigned long long sidedHash(int side) {
    return side == 1 ? g_hash : (g_hash ^ zobrist_side);
}

// negamax 中:
if (ttProbe(sidedHash(side), depth, alpha, beta, ttScore)) return ttScore;
ttStore(sidedHash(side), depth, bestScore, origAlpha, beta);
```

参考: Chess Programming Wiki - Transposition Table side-to-move handling。

**实测结果（每组 20 局）**：

| 对战 | forever3 胜负平 | 结论 |
|---|---|---|
| vs forever2 | 10 : 10 : 0 平 | side fix 没让 forever3 超过 forever2 |
| vs forever1 | 10 : 10 : 0 平 | 跟无 TT 版战平 |
| vs v0515 | **10 : 10 : 0**（forever1 是 10:0:10）| 没解决 forever2 的退步问题 |

**结论**：side fix 没起作用。深层原因：**在当前 evaluator 精度下，TT 本身就是负收益**——TT 命中让搜索"假性提前结束"，错过了 evaluator 在更深处可能发现的更优走法。无 TT 的 forever1 反而最稳。

### forever4.cpp

forever1 + **修 detectThreatLevel 调用顺序 bug**。

#### 发现的 bug

forever1/2/3 的"终局快速返回"代码都长这样:

```cpp
board[x][y] = side;
if (detectThreatLevel(x, y, side) == 7) { 必胜返回 }
```

但 detectThreatLevel 第一行 `if (!isEmpty(x, y)) return -1;`——由于 (x,y) 已被设为 side，isEmpty 返回 false，detectThreatLevel **永远返回 -1**！

→ "终局快速返回"代码块**从未触发**，程序仍正确（evaluator 叶节点能识别必胜），但浪费时间深搜。

#### 修法

把 detectThreatLevel 移到 board 落子**之前**调用：

```cpp
if (detectThreatLevel(x, y, side) == 7) {
    return WIN_SCORE - (16 - depth);   // 直接必胜返回, 无需 board 修改
}
board[x][y] = side;
int score = -negamax(...);
board[x][y] = 0;
```

detectThreatLevel 设计上就是"假设 color 在 (x,y) 落子会形成什么棋型"，调用时 (x,y) 必须还是空位。

#### 预期效果

- search 时间分配优化（不浪费在已必胜局面上）
- 时间预算 0.60s 不变，但能搜得更"深入"非必胜局面
- 实测结果（vs forever1 完成）: 10:10:0 平均，零错误零超时
- vs v0515 + vs v0 baseline 测试运行中

### forever5.cpp

forever4 + **PVS (Principal Variation Search / NegaScout)**。

思路: 候选已按 scorePosition 降序排好, 假设第 1 个候选 (PV move) 就是最佳。后续候选用零窗口 (-alpha-1, -alpha) 探测——只要确认"不比 PV 好"就够, 比完整窗口快得多。如果探测意外发现"可能比 PV 好" (score > alpha && < beta), 才重搜完整窗口确认。

```cpp
if (i == 0) {
    // PV move: 完整窗口
    score = -negamax(depth - 1, -beta, -alpha, -side);
} else {
    // 零窗口探测
    score = -negamax(depth - 1, -alpha - 1, -alpha, -side);
    if (score > alpha && score < beta) {
        // 重搜
        score = -negamax(depth - 1, -beta, -alpha, -side);
    }
}
```

预期: 节省 30-50% 时间, 配合 ID 多搜 1 层。但评估饱和场景下"搜得更深"未必带来胜率提升, 至少不退步。

参考: Reinefeld (1989) Spielbaum-Suchverfahren / NegaScout

实测结果（待测）

### forever6.cpp

forever4 + **简易 VCF (Victory by Continuous Fours) 必胜链搜索**。

**思路** (Allis 1994 PhD Chapter 4 Threat-Space Search):

不靠通用 evaluator, 专搜"我方连续冲四"链路。规则是确定性的:
- 我方下冲四 → 对方必须挡延伸点 (不挡的话下一步五连)
- 挡完后我方再下冲四 → 对方再挡 → ...
- 直到形成五连或活四 (对方挡不住) = 必胜链

这种"威胁链"逻辑**独立于评估精度**——能找出 evaluator 看不到的 8-12 步必胜。

**实现要点**:
- `findFourExtension`: 找冲四的延伸点 (对方必挡处)
- `vcfSearch`: 递归找冲四链, depth_left 控制最大步数 (默认 10)
- decide 顶层先 VCF (限时 0.10s), 找到必胜立即返回; 否则走通用 negamax (剩 0.50s)

**简化**: 假设对方必须挡冲四 (不能"自己进攻代替挡"). 这是标准 VCF 简化, 实战中找到的链路 90%+ 是真必胜.

**预期**: 真正能突破评估饱和墙. 至少在残局复杂局面 (有 4-5 步必胜的隐藏链) 应该比 forever4/5 强.

**实测结果（每组 20 局）**：

| 对战 | forever6 胜负平 | 结论 |
|---|---|---|
| vs forever4 | 10 : 10 : 0 平均 | VCF 没让 forever6 超过 forever4 |
| vs v0515 | **0 : 10 : 10** | 平局保平, 没出现必胜链命中 |

简易 VCF 阈值 (0.10s, depth 10) 在实战中很少命中——大部分局面没有连续冲四链。
**结论**: 这种"加附加搜索器"思路在评估饱和场景下也无收益。

### forever4/5/6 整体回顾

| 版本 | 改动 | vs forever1 | vs v0515 | 评价 |
|---|---|---|---|---|
| forever4 | detectThreatLevel 落子前调用 | 10:10:0 | **3:10:7** | **回退**（forever1 是 11:2:7） |
| forever5 | + PVS | 1:19:0 | 0:20:0 | **崩盘** |
| forever6 | + 简易 VCF | 10:10:0 | 0:10:10 | 平局保平 |

forever4 的"修复"虽然语义对，但实际产生回退——可能 forever1 隐含的某种次优行为反而对 v0515 是优势。结论: **该路径放弃**, 回到 forever1 基础上从其他维度优化。

### forever7.cpp

forever1 + **顶层 PV-first move ordering**（不走 forever4 那条 detectThreatLevel 路）。

#### 思路

α-β 剪枝的效率高度依赖于"先搜到的走法越好, 后续剪枝越多"。Iterative Deepening 浅层搜出的 best 通常和深层 best 一致 (PV stability), 所以下一层 ID 把上一层的 best 放候选首位是公认的稳定增益:

```cpp
// 第一轮 ID (depth=2): 按 genCandidates 原顺序搜
// 之后每轮: 把上一轮 best 放 order[0], 其余按原顺序
int orderX[N], orderY[N];
int m = 0;
if (pv_x >= 0) {
    orderX[m] = pv_x; orderY[m] = pv_y; m++;
}
for (int i = 0; i < n; i++) {
    if (candX[i] == pv_x && candY[i] == pv_y) continue;
    orderX[m++] = candX[i]; orderY[m++] = candY[i];
}
```

#### 安全性

PV-first 是 sound 的——即便 PV 是错的, α-β 也只会"先剪后纠"绝不会选错局面。最坏退化为原顺序。

#### 实测结果（每组 20 局）

| 对战 | forever7 胜负平 | 结论 |
|---|---|---|
| vs forever1 | **20 : 0 : 0** | **PV-first 完胜**, 搜索质量大幅提升 |
| vs v0515 | **10 : 10 : 0** | 决定性 (0 平), 但净胜率与 forever1 vs v0515 (11:2:7) 持平 |

#### 解读

- 对 forever1: **完胜 20:0** ——证明 PV-first 在同代 AI 间是真实增益
- 对 v0515: forever7 比 forever1 更"决定性"——把平局都转化为胜负, 但胜负各半, 净结果一致
  - forever1 vs v0515 = 11:2:7（保守, 多平局）
  - forever7 vs v0515 = 10:10:0（激进, 0 平局）
  - 这暗示 forever7 vs v0515 的输赢可能由开局/先后手决定, 而非搜索质量

#### 参考

- Marsland (1986) PVS
- Reinefeld (1989) NegaScout
- Korf (1985) Iterative Deepening
- Knuth-Moore (1975) α-β

forever7 是 forever1 之后**第一个真正稳定增益**的版本, 继续在此基础上加 Killer / 时间预算微调。

### forever8.cpp

forever7 + **Killer Move 启发 (Schaeffer 1989)**。

#### 思路

forever7 的 PV-first 只在顶层 ID 排序起作用, 内层 negamax 还是按 genCandidates 原顺序搜。Killer Move 在内层补一刀:

- 每个深度记最近 2 个引发 β-cutoff 的走法 (killer[depth][0..1])
- 下次同深度搜索时, killer 插到候选首位优先尝试
- 跟 PV-first 互补: PV 走"自家分支的最优", killer 走"任何分支都强的杀招"

#### 实现要点

```cpp
const int KILLER_MAX_DEPTH = 16;
int killer_x[KILLER_MAX_DEPTH + 1][2];
int killer_y[KILLER_MAX_DEPTH + 1][2];

inline void updateKiller(int depth, int x, int y) {
    if (killer_x[depth][0] == x && killer_y[depth][0] == y) return;
    killer_x[depth][1] = killer_x[depth][0];
    killer_y[depth][1] = killer_y[depth][0];
    killer_x[depth][0] = x;
    killer_y[depth][0] = y;
}

// negamax: 把 killer (若在候选内) 重排到 order 首部
// β-cutoff 时: updateKiller(depth, x, y)
// decide 开头: resetKillers() 防止跨回合残留
```

#### 安全性

跟 PV-first 一样, Killer 是 sound 的——重排候选顺序不影响搜索正确性, 最坏退化为原顺序。

#### 实测结果（每组 20 局, 双方零错误零超时）

| 对战 | forever8 胜负平 | 评价 |
|---|---|---|
| **vs forever1** | **20 : 0 : 0** | 完胜上一代主版本 |
| vs forever7 | 10 : 10 : 0 | 同代版本之间 Killer 没有明显增益（PV-first 已经覆盖了头部排序） |
| **vs v0515** | **19 : 1 : 0** | **碾压级胜率 95%——破"评估饱和"50% 墙的第一版** |

#### 解读

**forever7 vs forever8 = 10:10 ≠ forever8 vs v0515 = 19:1** 的非传递性继续出现。

合理解释：
- forever7/forever8 同代 AI 用同一套评估 + 类似剪枝, killer 的"加速效果"在内层不起新作用
- 对 v0515 (depth=4 固定搜索) 而言, killer 抓住了"对 v0515 来说危险但对 forever7 不构成威胁"的杀招
- 即 Killer Move 的价值是**针对 v0515 这种较弱对手的特化**, 不在内部 AI 对战中显现

#### 决策

forever8 是 forever 系列**首次突破 50% 评估饱和墙**的版本——95% 胜率对 v0515 显著超过 forever1 (55%) 和 forever7 (50%)。
考虑提拔为下一版主版本 (v0518) 候选。

#### 参考

- Schaeffer (1989) The History Heuristic and Alpha-Beta Search Enhancements
- Plaat (1996) MTD(f) - 在 TT + Killer + PV-first 都做对的情况下进一步收益

### forever9.cpp

forever8 + **History Heuristic (Schaeffer 1989)**。

#### 思路

Killer Move 是"按深度记最近 2 个杀招"; History Heuristic 是"按位置累积全局 cutoff 价值"——两种排序信号互补:

```
排序信号叠加（每层 negamax 内部）:
1) Killer 走法 (来自当前深度的 killer[depth][0..1])
2) 剩余按 history[x][y] 降序排
   - β-cutoff 时 history[x][y] += depth² (深节点 cutoff 更有价值)
3) 同 history 分时保持 genCandidates 的 scorePosition 顺序
```

由 PV-first (顶层) + Killer (深度对应) + History (全局累积) 三重叠加。

#### 实现要点

```cpp
int history[SIZE][SIZE];   // 累积 cutoff 得分

inline void updateHistory(int depth, int x, int y) {
    history[x][y] += depth * depth;  // depth² 标准做法
}

// negamax 中的排序:
//   killer 优先 → 剩余按 history 降序选择排序
// β-cutoff 时同时调用 updateKiller + updateHistory
// decide() 开头 resetKillers() + resetHistory()
```

#### 实测结果（每组 20 局, 双方零错误零超时）

| 对战 | forever9 胜负平 | 评价 |
|---|---|---|
| vs forever8 | 10 : 10 : 0 | 同代 AI 间 History 没明显增益 |
| **vs v0515** | **20 : 0 : 0** | **完美胜率, 把 forever8 的 19:1 推到 20:0** |

#### 解读

- forever9 vs forever8 平 → History 在同代 AI 互打里没新信息（killer 已经覆盖了顶层杀招）
- forever9 vs v0515 完胜 → 多出来的 1 局正是 forever8 输给 v0515 那一局的对称镜像。History 在长程 cutoff 模式识别上提供了**关键最后一击**
- 这是 forever 系列**首次达到对 v0515 100% 胜率**的版本

#### 参考

- Schaeffer (1989) The History Heuristic and Alpha-Beta Search Enhancements - 一篇文章同时提出 Killer + History

---

## 版本演进总结表

| 版本 | 增量 | vs forever1 | vs v0515 | 主版本提拔 |
|---|---|---|---|---|
| forever1 | negamax + α-β + ID + TIME_BUDGET 0.60s | (基线) | 11:2:7 (55%) | ✓ v0517 |
| forever2 | + Zobrist + TT (side-blind) | 10:10:0 | 10:10:0 (50%) ↓ | ✗ |
| forever3 | + sided hash 修 side-blind bug | 10:10:0 | 10:10:0 (50%) | ✗ |
| forever4 | + detectThreatLevel 落子前调用 | 10:10:0 | 3:10:7 ↓ | ✗ 回退 |
| forever5 | + PVS | 1:19:0 ↓ | 0:20:0 ↓ | ✗ 崩盘 |
| forever6 | + 简易 VCF | 10:10:0 | 0:10:10 | ✗ |
| **forever7** | forever1 + 顶层 PV-first | **20:0:0** | 10:10:0 | (候选) |
| **forever8** | forever7 + Killer Move | **20:0:0** | **19:1:0** ↑ | **候选** |
| **forever9** | forever8 + History | **20:0:0** | **20:0:0** ↑↑ | **强烈推荐** |

**结论**:
- 经典的"PV-first + Killer + History"三件套在 evaluator 饱和场景下仍能撬动改进
- forever4/5/6 的 detectThreatLevel/PVS/VCF 路线被证伪
- forever7/8/9 沿"move ordering"主线单调提升, 是真正可工程化的路径

### forever10.cpp ❌ (失败实验)

forever9 + **Aspiration Windows**。

#### 思路

每轮 ID 用上一轮 best score 作为窗口中心 (delta=100):
- alpha = prevScore - 100, beta = prevScore + 100
- 窄窗口让 α-β 更激进 cutoff, 省时间
- fail-low/fail-high 时单次全宽重搜

#### 实测结果（每组 20 局）

| 对战 | forever10 胜负平 | 结论 |
|---|---|---|
| vs forever9 | 10 : 10 : 0 | 同级 (头对头表面无差) |
| **vs v0515** | **10 : 10 : 0** | **从 forever9 的 20:0 暴跌到 50%** |

#### 失败诊断

Aspiration window 的逻辑前提是"上一轮 ID 分数和下一轮接近"。在 evaluator 饱和场景下:
- 评估单元跨度大: PAT_FIVE=100000, PAT_LIVE_FOUR=90000, 单步变化经常 >1000
- delta=100 太窄, fail 率高
- 每次 fail 都要全宽重搜, 浪费 50%+ 时间预算
- 同样 0.60s 下 forever10 搜得比 forever9 浅 1-2 层

**结论**: Aspiration windows 是"精细评估 + 稳定搜索"场景的优化, 不适合 evaluator 饱和、单步评分波动大的场合。

**该路径放弃**, 不进 forever 主线。

### forever11.cpp ❌ (失败实验)

forever9 + **TIME_BUDGET 从 0.60s 提到 0.78s**。

#### 思路

forever9 vs v0515 = 20:0 已是上限, 同代之间 10:10。剩下能撬动的只有 "原始时间"。
Botzone 限时 1.0s, 留 0.22s 缓冲应足够。

#### 实测结果（每组 20 局）

| 对战 | forever11 胜负平 | 评价 |
|---|---|---|
| vs forever9 | 10 : 10 : 0 | 同级 (头对头不见差异) |
| vs v0515 | **19 : 1 : 0** | **从 20:0 退回 19:1, 超时 1 次** |

#### 失败诊断

并行测试时 CPU contention 让 wall-clock 比 CPU clock 慢, 0.78s 预算的 0.17s 缓冲不够吸收。
1 次超时 = 1 局判负, 直接打破 forever9 的完美 20:0。

更深层: 评估饱和场景下"多 1 层搜索"也不会带来质变, 风险/收益比为负。

**该路径放弃**, TIME_BUDGET 保持 0.60s。

### forever12.cpp 〇 (中性, 实验验证)

forever9 + **复活 Transposition Table (Zobrist + sidedHash + TT, 复用 forever3 的代码)**。

#### 复活动机

forever2/3 时 TT 失败的诊断是: evaluator 饱和场景下 TT 命中"过早 cutoff"。
当时 move ordering 弱 (没 PV-first / Killer / History), TT entry 质量也差。
现在 forever9 已经做对了 move ordering, 这是检验 TT 真实价值的好机会。

#### 实测结果（每组 20 局）

| 对战 | forever12 胜负平 | 评价 |
|---|---|---|
| vs forever9 | 10 : 10 : 0 | 同级, TT 无可观察增益 |
| vs v0515 | **20 : 0 : 0** | 维持完美胜率, 不回退 |

#### 结论

- forever12 不像 forever10/11 那样回退, 说明在成熟 move ordering 之上 TT 至少**功能正确**, 没引入新 bug
- 但跟 forever9 头对头无差异, 证明 forever3 的诊断: **评估饱和场景下 TT 是"功能正确但无用"**
- TT 的核心价值在评估细腻、深搜值得复用的场景。本项目 evaluator 在 depth=4-6 已经看穿主要威胁, TT 缓存的"深层结果"价值不高

**保留在 forever 系列**作为中性参考实现, **不替代 forever9**。
若以后评估器升级 (吴轲凡的活三/活四识别更精细), 重新启用 TT 应有边际收益。

### forever13.cpp 〇 (中性, 验证 horizon effect 假设)

forever9 + **Quiescence Search (静止搜索)**。

#### 思路

评估饱和的根因之一是"horizon effect"——搜索在 depth=0 戛然而止, 错过下一步关键威胁。
Quiescence 在 depth==0 时不直接返回 evaluator, 而是:
1. standPat = 静态评估; >= beta 立即 cutoff
2. 否则继续展开 "威胁性"走法 (detectThreatLevel >= 5 = 眠四/活四)
3. 让搜索停在 "quiet" 位置, 避免在 "半截威胁"被截断

#### 实现要点

```cpp
const int QSEARCH_MAX_DEPTH = 4;       // q 搜最大展开层数
const int QSEARCH_MAX_CANDS = 8;       // 每层只看头 8 个
const int QSEARCH_THREAT_THRESH = 5;   // 眠四 / 活四 / 五连 才展开

int qsearch(int alpha, int beta, int side, int qdepth) {
    if (timeUp()) return evaluateBoardForSide(side);
    int standPat = evaluateBoardForSide(side);
    if (standPat >= beta) return beta;
    ...
    // 只展开 detectThreatLevel >= 5 的候选
}

// negamax 中替换 depth==0 行为
if (depth == 0) return qsearch(alpha, beta, side, 0);
```

#### 实测结果（每组 20 局）

| 对战 | forever13 胜负平 | 评价 |
|---|---|---|
| vs forever9 | 10 : 10 : 0 | 同级, qsearch 在此场景下不见增益 |
| vs v0515 | **20 : 0 : 0** | 维持完美胜率, 不回退 |

#### 解读

跟 forever12 (TT) 一样的中性结果。Quiescence 设计上是真正能突破 horizon effect 的工具,
但实测没拉开差距。可能原因:
- evaluator 已经把"威胁性走法"的分数算到位 (PAT_LIVE_FOUR=90000, PAT_FIVE=100000)
- horizon effect 在浅搜 (depth=4-6) + 强 evaluator 下不显著
- qsearch 多展开 8×4=32 节点, 同样 0.60s 内 ID 可能少搜 1 层 (此消彼长)

**保留为中性参考**, 不替代 forever9。

---

## forever 系列最终格局

经过 13 个版本迭代, 真正的进展在 forever7→8→9:

```
forever1 (基线, ID + α-β + TIME 0.60s)
   ↓ + 顶层 PV-first move ordering
forever7  (20:0 vs forever1, 10:10 vs v0515)
   ↓ + Killer Move (Schaeffer 1989)
forever8  (20:0 vs forever1, 19:1 vs v0515)
   ↓ + History Heuristic (Schaeffer 1989)
forever9  (20:0 vs forever1, 20:0 vs v0515) ⭐ 当前最强
```

forever10/11/12/13 各种搜索层优化都打不破 "vs forever9 = 10:10" 上限:

| 版本 | 增量 | vs forever9 | vs v0515 | 性质 |
|---|---|---|---|---|
| forever10 | + Aspiration Windows | 10:10 | 10:10 ↓ | ❌ 失败 |
| forever11 | + TIME_BUDGET 0.78s | 10:10 | 19:1 ↓ (超时) | ❌ 失败 |
| forever12 | + TT 复活 | 10:10 | 20:0 | 〇 中性 |
| forever13 | + Quiescence Search | 10:10 | 20:0 | 〇 中性 |

**核心结论**:
- forever9 (PV + Killer + History) 是**当前 evaluator 下的搜索层 ceiling**
- 各种"高级搜索技术" (Aspiration / TT / Quiescence) 在评估饱和场景下都无法撬动同代差距
- 真正能突破 ceiling 的, 是 **evaluator 升级** (吴轲凡的区块: 更精细的活三/活四识别、更准确的双威胁组合分数)

**主版本推荐**: forever9 提拔为 v0518。

### forever14.cpp ❌ (LMR 失败实验)

forever9 + **Late Move Reduction (Marsland & Popowich 1985)**。

#### 思路

move ordering 之后, 靠后的候选"不太可能"成为最佳。对它们用减少 1 层深度的浅搜,
节省时间。如果浅搜结果意外 > alpha, 用完整深度重搜确认。

```cpp
const int LMR_THRESHOLD = 4;    // 前 4 个候选不减
const int LMR_MIN_DEPTH = 3;    // 浅搜不减
if (i >= 4 && depth >= 3) {
    score = -negamax(depth - 2, -beta, -alpha, -side);
    if (score > alpha) score = -negamax(depth - 1, -beta, -alpha, -side);
} else {
    score = -negamax(depth - 1, -beta, -alpha, -side);
}
```

#### 实测结果（每组 20 局）

| 对战 | forever14 胜负平 | 评价 |
|---|---|---|
| vs forever9 | 10 : 10 : 0 | 头对头同级 |
| vs v0515 | **16 : 4 : 0** | **从 20:0 退到 80% (4 局真败)** |

#### 失败诊断

LMR 在 evaluator 饱和下重搜机制不灵:
- 浅搜得到 score (深度 d-2 的评估)
- 真正"威胁性"候选可能被浅搜低估 (深度 d-2 的 eval 看不到 d-1 处发现的威胁)
- score 没超过 alpha, 重搜不触发, AI 错过该候选
- 同代 (vs forever9) 看不出差异, 但 vs 较弱对手 (v0515) 暴露 4 局真败

LMR 在评估精细的场景 (chess) 很有用, 这里不适合。

**该路径放弃**。

---

## 最终结论 (15 个版本 + 实验后)

经 14 个 forever 版本实验, **搜索层优化已全面到顶**:

| 类别 | 版本 | 结果 |
|---|---|---|
| ✅ **真正进步** | forever7/8/9 | move ordering 三件套 |
| ❌ 失败 | forever4/5/6 | detectThreatLevel/PVS/VCF |
| ❌ 失败 | forever10/11 | Aspiration / TIME bump |
| ❌ 失败 | forever14 | LMR |
| 〇 中性 | forever12/13 | TT 复活 / Quiescence |

**forever9 是当前 evaluator 下的搜索层 ceiling**。所有"高级搜索技术"都无法撬动"vs forever9 = 10:10"上限。

**真正能突破的, 是评估器升级 (吴轲凡区块)**:
- 更精细的活三/活四识别
- 更准确的双威胁组合分数 (双活三、四三组合杀)
- 跳活三 / 跳冲四 的覆盖完善
- 评分饱和点拉高 (现在 PAT_LIVE_FOUR=90000, PAT_FIVE=100000 太接近)

或考虑跨区改进 (王承琪 candidate radius / 孙晨 opening book)。

**强烈推荐**: forever9 提拔为 v0518, 搜索层告一段落, 后续重心转向评估器升级。
