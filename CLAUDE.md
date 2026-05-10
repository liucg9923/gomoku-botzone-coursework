# CLAUDE.md —— 五子棋整合助手指引

> Claude Code 启动时会自动加载本文件。下面是本项目的运营手册——背景、流程、坑、边界、当前进度。看完即可上岗。

---

## TL;DR — 最常见的一次任务

用户说「跑本周迭代」/「整合本周提交」/「iterate」时：

1. 列出 `队员提交/<姓名>/` 各人最新 cpp，让用户确认没遗漏
2. 跑 `bash tools/iterate.sh`，流式汇报 5 步结果
3. **决策步等用户回 y/N，绝不替用户决定**
4. y → push、提醒上 Botzone；N → 候选已自动归档到 `experiments/`

绝不未经用户许可 commit/push；不能自动上 Botzone（无 API）。

---

## 项目背景

- 数据结构课设——Botzone 平台五子棋 AI（Gomoku-Swap1 一手交换规则）
- 15×15 棋盘，每步限时 1 秒，内存 256MB
- 4 人小组，单文件 `Gomoku.cpp` 用 `// region:` 注释划分四块，每人负责一块
- 仓库 `liucg9923/gomoku-botzone-coursework` (Private)
- 集成者：刘承庚（用户）；其他三人不会 git，所有协作走微信群

## 队员与区块

| 姓名 | 区块 | 职责 | GitHub | 邮箱（co-author 用） |
|---|---|---|---|---|
| 吴轲凡 | evaluator | 棋型识别、评分 | `syyyg2` | `279700631+syyyg2@users.noreply.github.com` |
| 刘承庚 | search | minimax / α-β / 哈希表 | `liucg9923` | （集成者，不写 co-author） |
| 王承琪 | candidates | 走法生成、剪枝 | （未提供） | `wcq@coursework.local`（占位） |
| 孙晨 | main_strategy | IO / 开局 / 一手交换 / 卡时 | （未提供） | `sc@coursework.local`（占位） |

王承琪、孙晨提供 GitHub 用户名后，**更新 `tools/iterate.sh` 的 `get_email()`**，参考吴轲凡的 commit (`d484046`)：
```bash
gh api -X PUT /repos/liucg9923/gomoku-botzone-coursework/collaborators/<username>
# 然后改 get_email() 里 <姓名>) echo "<id>+<username>@users.noreply.github.com"
```

---

## 周迭代流程（详细）

### 触发词

「跑本周迭代」/「整合本周提交」/「iterate」/「跑这周」/「队员提交都到位了」

### 步骤

**1. 预检收件箱**

```bash
ls "队员提交/吴轲凡/" "队员提交/王承琪/" "队员提交/孙晨/" "队员提交/刘承庚/"
```

发现常见问题，对应处理：
- 文件在子文件夹（如 `第一次提交/`）→ `cp` 到顶层（`merge.py` 不递归）
- 文件名缺日期 → 保持原样，提醒用户用 `Gomoku_<姓名>_<MMDD>.cpp`
- 编码非 UTF-8 → `merge.py` 已自动处理，无需手动转

**2. 跑 iterate.sh**

```bash
bash tools/iterate.sh
# 自定义参数：GAMES=20 TIME_LIMIT=1.0 WIN_THRESHOLD=50 bash tools/iterate.sh
```

5 步串联（任何一步失败立即 abort，向用户报告失败原因）：

| 步骤 | 内容 | 失败原因 |
|---|---|---|
| 1 merge | 按区块合并各人提交 | 没人提交（exit）|
| 2 validate | 检查候选含 4 个区块 | 区块标记被弄坏 |
| 3 compile | g++ 编译候选 | 语法错误 |
| 4 smoke | 候选自我对战 1 局 | 程序崩溃/超时/非法落子 |
| 5 arena | 候选 vs 主版本 N 局 | （正常都能跑完，结果决定后续）|

**3. 决策步骤（关键：等用户决定）**

- 胜率 < 阈值（默认 55%）：脚本自动判负，候选归档到 `experiments/candidate_<MMDD>.cpp`，主版本不变。**没有 y/N 提问**——直接结束。向用户汇报结果即可。
- 胜率 ≥ 阈值：脚本卡在 `read` 等 stdin。**等用户回 y/N，不要替用户决定**。

> ⚠ 用户回 y/N 之前，**iterate.sh 在 stdin 等待**。如果是非交互式跑（如 `<<< "N"`），脚本会按预先输入处理。Claude 在常规对话中，应让脚本中断在决策步，再问用户。

**4. y 之后（脚本自动）**

- 抓走 cp 之前的 Gomoku.cpp 作为 diff baseline
- 替换主版本
- 用 `merge.py --to-utf8` 把每人原始 cpp 归档到 `贡献记录/v<MMDD>/<姓名>.cpp`
- 用 awk 算每人 +/- 行数
- 调 `update_status.py`：更新 README 当前状态 + 在 CHANGELOG.md 顶部插入新条目
- 一次 git commit（含 Co-Authored-By），打 tag `v<MMDD>`

**4.5 提交记录归档（merge 步骤后立即执行，与 y/N 无关）**

iterate.sh 在 merge 一过就把每位贡献者的 cpp 归档到 `提交记录/v<MMDD>/<姓名>.cpp` 并 commit（含 Co-Authored-By）。这样：

- 即使候选不达标 / 用户回 N，**提交者也已在 GitHub 上有 footprint**
- 这层与 `贡献记录/` 互补：提交记录 = 有努力；贡献记录 = 已合入
- commit 是本地的，运行结束后 Claude 帮用户 push（无论 y/N 都需要 push 这层）

Claude 此时帮用户：`git push origin main --tags`，并提醒：

> 下一步上 Botzone：① 打开 https://botzone.org.cn/ ② 进入你的 bot → "增加新版本" ③ 上传 Gomoku.cpp ④ 创建桌跟上版打一局验证 ⑤ 加入天梯

**5. N 之后**

候选保留在 `experiments/candidate_<MMDD>.cpp`，主版本不动，仓库无变化。无需 push。

---

## 工具速查

| 工具 | 用途 | 详细 |
|---|---|---|
| `tools/arena.py` | 五子棋裁判（实现 Botzone 简单交互协议 + 一手交换规则） | 接两个 cpp，跑 N 局，输出胜率 |
| `tools/merge.py` | 按 region 合并队员提交 | `--validate`、`--to-utf8` 模式 |
| `tools/iterate.sh` | 一键周迭代 | 上述 5 步 + 决策 + y 分支 |
| `tools/update_status.py` | 文档自动更新 | `--version --win-rate --contributors --prepend-changelog --tick` |

详见 [`tools/README.md`](tools/README.md)。

---

## 已知坑（首次集成时遇到，已在脚本里防御）

| 坑 | 触发场景 | 防御 |
|---|---|---|
| GBK/GB18030 编码 | Windows 默认中文编码 | `read_cpp()` 多编码 fallback |
| 文件无尾换行 | 某些编辑器默认不加 | `read_cpp()` 自动补 \n |
| 子文件夹提交 | 队员习惯按"第一次提交/"组织 | Claude 帮 cp 到顶层 + 提醒队员 |
| 改了非己区块 | 队员误碰公共代码 | merge 警告但仍只取己方 region |
| 决策步胜率正则误抓 | 「限时 0.95s」被当胜率 | 现在正则要求同时含名字+「胜」 |

---

## 解读对战结果的思维框架

光看胜率会误判。要看几个标志性数据：

| 现象 | 含义 |
|---|---|
| 每局手数都一样 + 错误数全 0 + 全部判换手 | 双方都是确定性策略（如一层贪心），胜率取决于先后手 |
| 手数差异大 + 某方 timeout 多 | 那一方搜索过深没卡时（找 D/main_strategy） |
| 手数差异大 + 错误数全 0 | 真正的棋力差异 |
| 候选 0% 胜率 + 自身 100% smoke 通过 | 可能是协议交互或 region 接口问题 |

**非线性优化**——精确评估单独打不过简单评估 + 一层贪心，要等搜索/剪枝跟上才会爆发。这种情况要：

1. 解释清楚给用户，不让贡献者沮丧
2. 候选保留 `experiments/`，未来主版本演进后回测
3. 用户群里发反馈时，强调"不是代码弱，是配套未到"

---

## 用户的沟通偏好

- 用人话讲技术，不堆术语
- 表格、bullet 适度用，但别每条回答都满屏 bullet
- 别滥用 emoji（最多 ✓ ❌ 这种状态标记）
- **不灌水、不夸赞、不假装客观中立**
- 直接表态："我推荐 A"、"这是真问题"、"不建议这么做"
- 给选项时列出权衡，但**不替用户决定**
- 中文回复
- **代码改动前先讨论方案再实施**——除非是显而易见的小修

---

## 边界（绝对不做）

- ❌ 直接修改主版本 `Gomoku.cpp` 里用户负责的 B/search 区块
  - 可以做：解释原理、debug、review、设计讨论
  - 可以做：在 `参考实现/` 目录下提供完整可运行的范例代码（教学/参照用，独立文件，不进主版本）
  - 不可以做：把代码直接 patch 到 `Gomoku.cpp` 主版本的 `// region: search` 区块——那是用户要自己理解后亲手写的部分
  - 立场：参考实现 = 教材；主版本 search 区块 = 用户的作业产出。两者物理隔离，知识可借鉴，代码不替代
- ❌ 未经用户确认 commit / push（这是 CLAUDE.md 明确约束）
- ❌ 自动上传 Botzone（平台无 API，只能人工）
- ❌ 跨过决策步骤代替用户回 y/N

---

## 当前状态（2026-04-29）

- 最新 main: `9ab5b9d 处理 Windows 队员的非 UTF-8 / 无尾换行 cpp`
- 自 v0 基线以来还**未成功合入新版本**（v1+ 尚未产生）
- **实验区**：`experiments/candidate_0429.cpp`（吴轲凡 evaluator 升级，本地 50% 胜率，因非线性优化暂存等回测）
- **GitHub 接入进度**：吴轲凡 ✓（syyyg2 已邀请）、王承琪 ✗、孙晨 ✗
- **优化方向.md**：还没勾选任何 item（A 方案下不会自动勾，等 v1 真合入再勾）

### 待办（Claude 看到可主动提及）

- 王承琪、孙晨给 GitHub 用户名 → 加 collaborator + 改 `get_email()`
- 实验区 candidate_0429 等 B/C 任意一人交了通过的优化后，可建议用户跑回测对比
- 第一次合入 Botzone 后，让用户拿同一份 cpp 在 Botzone 也跑一局，对比落子序列以验证 `arena.py` 的一手交换协议实现是否正确

---

## 进一步阅读

| 文件 | 内容 |
|---|---|
| [`README.md`](README.md) | 仓库结构、协作流程、区块分工表 |
| [`tools/README.md`](tools/README.md) | 三个脚本的详细用法和 API |
| [`五子棋AI协作开发方案.md`](五子棋AI协作开发方案.md) | 完整协作方案文稿 |
| [`优化方向.md`](优化方向.md) | 7 个候选优化点对应到 4 个区块 |
| [`贡献记录/README.md`](贡献记录/README.md) | 三层归档证据的说明 |
| [`CHANGELOG.md`](CHANGELOG.md) | 自动维护的迭代日志（每次合入追加）|
