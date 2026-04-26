# tools/ —— 整合与对战自动化脚本

仅整合者（liucg9923）使用。队友不需要碰这里的任何东西。

## 三个脚本

| 脚本 | 作用 | 何时用 |
|---|---|---|
| `arena.py` | 让两个 cpp 文件互打 N 局，输出胜率 | 任何时候想验证某个修改 |
| `merge.py` | 按区块归属，把队员提交合并成候选 cpp | 每周整合 |
| `iterate.sh` | 一键串起 merge + arena + 决策 | 每周日晚的标准流程 |

## 周日晚标准流程

```bash
# 1. 确认每位队友的最新 cpp 已经在对应文件夹里
ls 队员提交/吴轲凡/   # 应有 Gomoku_吴轲凡_<日期>.cpp
ls 队员提交/王承琪/
ls 队员提交/孙晨/
ls 队员提交/刘承庚/

# 2. 跑一键脚本
bash tools/iterate.sh

# 3. 看胜率，决定是否替换主版本
#    - 胜率 ≥ 55% → 提示你按 y 合入，自动 git commit + 打 tag
#    - 胜率不达标 → 候选自动归档到 experiments/，主版本不动

# 4. （手动）上传新主版本到 Botzone，加入天梯
```

## 单独使用

### arena.py

让两个 cpp 互打：

```bash
# 50 局对战，限时 1 秒
python3 tools/arena.py Gomoku.cpp experiments/candidate_0503.cpp

# 调整局数、限时、看每一手详情
python3 tools/arena.py A.cpp B.cpp -n 20 -t 0.95 -v
```

参数：
- `-n / --games`：对战局数（默认 20）
- `-t / --time`：每步超时秒数（默认 1.0）
- `-v / --verbose`：打印每一手详情

### merge.py

把队员提交合并：

```bash
python3 tools/merge.py --base Gomoku.cpp --inbox 队员提交/ --out /tmp/cand.cpp
```

输出会告诉你：
- 哪些队员的区块被成功合入
- 哪些队员本轮没交（用 base 中的旧版本顶上）
- 是否有人改动了非自己的区块（已忽略并告警）

### iterate.sh

标准入口，无参数：

```bash
bash tools/iterate.sh
```

可调整环境变量：

```bash
GAMES=100 TIME_LIMIT=0.95 WIN_THRESHOLD=60 bash tools/iterate.sh
```

## 实现要点

- **编译缓存**：`tools/.cache/` 按源码 hash 缓存编译产物，没改过就不重编。
- **公平先后手**：arena 中先后手各占一半，避免开局优势影响判断。
- **超时**：用 `subprocess.timeout` 强制，超时一律判负。
- **一手交换**：arena 实现了 Gomoku-Swap1 规则。白方第一手输出 `(-1, -1)` 即换手。换手后双方颜色互换，下一手由新黑方下。
- **协议**：和 Botzone "简单交互" 一致——每回合 spawn 一次进程，stdin 喂历史输入，stdout 读单步落子。

## 已知限制

- arena 的换手协议是按对题目规则的最佳推断实现的。如果在 Botzone 上发现实际行为不一致，可能需要调整 `run_game` 函数中 swap 处理那段。
- 队员提交的 cpp 必须保留所有 `// region: xxx` 标记，否则 merge 无法识别区块。在 `Gomoku.cpp` 顶部已经规定过这条约束。
