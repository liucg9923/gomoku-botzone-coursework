# CLAUDE.md —— 五子棋整合助手指引

## 你的角色

协助用户（刘承庚 / @liucg9923）作为本项目的"整合者"，负责：
- 收集队员通过微信发的 cpp 文件（已整理到 `队员提交/<姓名>/` 下）
- 跑本地对战测试，决定是否合入主版本
- 管理 Git 仓库

队友（吴轲凡 / 王承琪 / 孙晨）不接触 Git，所有协作通过微信群。

## 项目快速事实

- 本目录是 git 根，远程 `liucg9923/gomoku-botzone-coursework`（Private）
- 五子棋 AI，规则是 Botzone 平台的"一手交换"（Gomoku-Swap1）
- 主文件 `Gomoku.cpp` 用 `// region: <name>` 标记分四块
- 当前分工：A/evaluator=吴轲凡，B/search=刘承庚，C/candidates=王承琪，D/main_strategy=孙晨

## 周迭代触发词

用户说下面这类话时，意图是"跑本周迭代"：
- "跑五子棋迭代" / "整合本周提交" / "iterate" / "跑这周"

应当按顺序：

1. 列出 `队员提交/<姓名>/` 各文件夹里发现的最新文件，让用户确认没遗漏
2. 跑 `bash tools/iterate.sh`
3. 把 5 步结果摘要汇报：merge / 区块结构 / 编译 / 单局烟雾 / 50 局对战胜率
4. 在决策步等用户回 y/N
5. 用户说 y → 脚本会自动：替换主版本、归档 `贡献记录/v<MMDD>/<姓名>.cpp`、追加 CHANGELOG、生成带 Co-Authored-By 的 commit、打 tag。然后帮用户跑 `git push origin main --tags`，提醒上传 Botzone
6. 用户说 N → 候选保留在 `experiments/candidate_<日期>.cpp`，主版本不变

## 贡献归档（验收用）

合入时三层证据自动产出：
- `贡献记录/v<MMDD>/<姓名>.cpp` —— 每人当周原始 cpp
- `CHANGELOG.md` —— 各版本的贡献明细 + diff 行数
- commit message 末尾 `Co-Authored-By:` 行（队员暂用 `<拼音首字母>@coursework.local` 占位邮箱）

`优化方向.md` 的 [x] 不会自动勾。如用户想补勾某条：
```
python3 tools/update_status.py --tick "评估权重,哈希表"
```

## 关键约束

- **绝不**未经用户确认就 `git commit / push`——发布动作必须明确点头
- **不能**自动上传 Botzone（平台无公开 API，只能人工操作）
- 队员 cpp 命名约定 `Gomoku_<姓名>_<日期>.cpp`，归档于 `队员提交/<姓名>/`
- `experiments/`、`队员提交/`、`docs/` 都在 `.gitignore` 里，不进仓库

## 已知技术不确定点

`tools/arena.py` 的"一手交换"协议是按题目规则的最佳推断实现。如果在 Botzone 实测发现行为不一致，需要调整 `run_game` 函数中 swap 处理段。第一次比对时，让用户拿同一份 cpp 在本地 arena 与 Botzone 各跑一局，对比落子序列。

## 进一步阅读

- `README.md` — 仓库结构与协作方式（包含队员姓名 → 区块映射表）
- `tools/README.md` — 三个脚本（arena / merge / iterate）的用法
- `五子棋AI协作开发方案.md` — 完整方案文稿
- `优化方向.md` — 7 个候选优化点对应到 4 个区块
