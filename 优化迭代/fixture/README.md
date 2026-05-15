# fixture/ 跨区优化迭代

跟 forever 系列不同，本目录允许修改全部四个区块（evaluator/candidates/search/main_strategy），用于探索"跨区合作"撬动搜索层 ceiling 的可能性。

## 起源

forever 系列 14 版本验证: 仅改 search 区块 (PV+Killer+History) 触顶 forever9。
- forever9 vs v0515 = 20:0 (100%)
- 同代头对头 vs forever10/11/12/13/14 = 全部 10:10 (搜索层 ceiling)

`forever9 search` 已经是 evaluator 饱和场景下的搜索极限。要继续提升，必须修改其他区。

## 命名约定

`fixture<N>.cpp` 在 forever14 (= forever9 + LMR) 基础上跨区改动。每个改动用注释 `// fixture<N> <region> 改动: ...` 标注，方便回溯。

## 实测战果汇总

| 版本 | 改动区 | 改动内容 | vs forever9 | vs v0515 | 性质 |
|---|---|---|---|---|---|
| fixture0 | — | = forever14 baseline (LMR + 旧评估器/候选) | 10:10 | 20:0 | baseline |
| fixture1 | evaluator | 活三 900→5000, 眠三 150→400, 组合分提升 | 10:10 | 20:0 (v0515 超时 10) | 〇 中性 |
| fixture2 | candidates | 半径 2→3, 上限 28 | 10:10 | 20:0 (v0515 超时 10) | 〇 中性 |
| fixture3 | main_strategy | 开局库 (7,7) + 智能 swap | **0:20** ❌ | 6:12 ❌ | ❌ **崩盘** |
| **fixture4** | evaluator+candidates | fixture1 + fixture2 合同 | **20:0** ✓ | 20:0 | ✓ 突破 ceiling |
| **fixture5** | evaluator+candidates+search | fixture4 - LMR (回到 forever9 search) | **20:0** ✓ | 20:0 | ⭐ **当前最强** |
| fixture6 | + candidates | fixture5 + 严格威胁过滤 (只挡, 不反击) | 10:10 ⚠️ | 20:0 | ⚠️ vs forever9 退步 |
| fixture7 | + candidates | fixture5 + 宽松威胁过滤 (挡+反击) | 10:10 ⚠️ | 20:0 | ⚠️ 同 fixture6 |

## 关键发现

### 1. 跨区合作真能撬动搜索层 ceiling

仅改 search 区: forever9 vs v0515 = 20:0, vs forever9 头对头 = 10:10 (ceiling)
跨 evaluator + candidates: fixture5 vs forever9 = 20:0!

### 2. LMR 在新评估器下有害

fixture4 (LMR + 新评估器/候选) vs fixture5 (无 LMR + 同) = 1:19 大败
LMR 的"浅搜后重搜"在新评估器下重搜机制失灵。

### 3. 开局库需要研究 swap 协议

fixture3 假设我方是黑棋, 但 forever9 利用 swap 协议 10/20 局换手, 开局库假设全废 → 0:20 灾难。

### 4. 威胁过滤"非传递性"现象

fixture6/7 完胜 fixture5 (20:0), fixture5 完胜 forever9 (20:0), 但 fixture6/7 vs forever9 = 10:10。
威胁过滤改变了搜索深度分布, 对 v0515 / fixture5 友好, 对 forever9 不友好。

## 当前最强: fixture5

```
fixture5 = 跨区合作:
├── evaluator: 活三权重 900→5000, 组合分提升 (fixture1)
├── candidates: 半径 2→3, 上限 28 (fixture2)
├── search: forever9 (PV+Killer+History) 不带 LMR
└── main_strategy: 不动 (沿用 forever14 的 fastCheck)

实测:
- vs forever9 = 20:0 (突破搜索层 ceiling)
- vs v0515   = 20:0 (完美胜率)
- vs fixture4 = 19:1 (移除 LMR 是关键)
```

**强烈推荐**: fixture5 提拔为下一版主版本 (v0518 / v0519 候选).

## 进一步迭代 (fixture8-10)

| 版本 | 改动 | vs fixture5 | vs forever9 | vs v0515 | 备注 |
|---|---|---|---|---|---|
| fixture8 | + 眠四 900→8000 | **19:1 ✓** | 10:10 ⚠️ | 20:0 (v0515 超时 10) | head-to-head 最强 |
| fixture9 | + 双眠四 / 活三+眠四 二次加成 | 10:10 (vs fixture8) | 10:10 | 20:0 (v0515 超时 10) | 跟 fixture8 持平 |
| fixture10 | + 智能 swap 决策 | 10:10 (vs fixture8) | 10:10 | 20:0 (v0515 超时 10) | 跟 fixture8 持平 |

### 二次迭代发现

**1. fixture8 在内部 head-to-head 真实超越 fixture5 (19:1)**

眠四权重提升让 fixture8 在中盘紧张局面识别威胁更准。

**2. "vs forever9 = 10:10" 是新 ceiling**

fixture6/7/8/9/10 都达到这个值, 暗示 fixture5 的 vs forever9 = 20:0 是"特定棋路 lucky strike" (rock-paper-scissors dynamics), 不是真实战力。

**3. fixture8 是更可靠的"最强"**

虽然 fixture5 vs forever9 = 20:0 看起来好, 但 fixture5 在 head-to-head 反而输给 fixture8。
对 Botzone 部署, fixture8 (head-to-head 真实最强) 比 fixture5 (vs 单一对手 lucky) 更稳。

## 最终格局 (fixture0-10)

| 版本 | vs head-to-head | vs v0515 | vs forever9 | 综合评 |
|---|---|---|---|---|
| fixture5 | 弱 (输 fixture8 1:19) | 20:0 ✓ | **20:0** ✓ (lucky) | 单一场景强 |
| **fixture8** | **强 (碾压 5/9/10)** | 20:0 (v0515 超时 10) ✓ | 10:10 | **真实最强** |

**双候选推荐**:
- **fixture8** - head-to-head 内部最强, 适合多对手对抗
- **fixture5** - 对特定棋路 (forever9) 完胜, 适合面对类似 forever9 风格的对手

实际部署建议测试两者 botzone 上的天梯效果后选定。

## 第三轮迭代 (fixture11-12)

| 版本 | 改动 | vs fixture8 | vs fixture11 | vs forever9 | vs v0515 | 性质 |
|---|---|---|---|---|---|---|
| fixture11 | + 中心距 bonus (Chebyshev) | 10:10 | — | **20:0** ✓ | 20:0 | ⭐ 新综合最强 |
| fixture12 | + 候选 threat-level pre-sort | 10:10 | 10:10 | 20:0 ✓ | 20:0 (v0515 超时 1) | 跟 fixture11 持平 |

### fixture11 关键突破

`scorePosition` 加 Chebyshev 中心距 bonus (30/20/10/5 分梯度), 中心 (7,7) 给 30 分。
量级远小于威胁分 (5000+), 只在 tie-break 起作用。**意外效果**:

- vs fixture8 = 10:10 (持平最强)
- vs forever9 = **20:0** (完胜! fixture6/7/8/9/10 都只有 10:10)
- vs v0515 = 20:0 (完美)
- vs fixture5 = 10:10 (没像 fixture8 那样压制 fixture5, 但也不退步)

中心 bonus 让 fixture11 下棋更靠中心, 形成"控制力优势"——尤其在中盘对 forever9 时显示出效果。

### 最终格局 (13 个 fixture 版本)

| 候选主版本 | 优势 | 适用场景 |
|---|---|---|
| **fixture11** | 内部不退步 + vs forever9 / v0515 都完胜 | **综合首选** |
| fixture8 | head-to-head 碾压 fixture5 (19:1), 但 vs forever9 = 10:10 | 头对头评估优先 |
| fixture5 | vs forever9 = 20:0 (lucky), 不带眠四 boost 简单稳定 | 备选/快速切换 |

**建议**: 把 Gomoku.cpp 主版本从 fixture8 改成 fixture11, 因为 fixture11 在所有测试维度都不退步且 vs forever9 完胜。
