# 参考实现 / —— 教学示范代码

## 这个目录是干什么的

四个区块（evaluator / candidates / search / main_strategy）的**教学版完整范例**。

- 这些代码是**教材**,**不是产出**
- 不要直接 patch 到 `Gomoku.cpp` 主版本
- 看完后用自己的理解、自己的命名风格,在 `Gomoku.cpp` 对应 region 里实现

## 安全用法（三遍法）

详见对话上下文中 [理解+默写] 的方法论。简化版:

1. **第一遍 — 通读理解**(2-3h)
   对照参考逐行问"为什么这么写"。画算法流程图,不写代码。

2. **第二遍 — 闭卷默写伪代码**(3-4h)
   关掉参考。用中文 + 算法符号写每个函数的骨架。卡壳处先想 30 秒再翻。

3. **第三遍 — 翻译成自己的 C++**(6-8h)
   用自己写的伪代码当蓝图,按自己的命名 / 控制流习惯实现到 `Gomoku.cpp`。
   跑测试 → 跟主版本对战 → 调试 → 收敛。

## 不安全用法

- 复制粘贴 → 改变量名 → 提交:MOSS 一查就中
- 跳过第二遍直接抄写:token 级仍高相似
- 不跑测试:默写常有边界 bug(off-by-one、unmake 顺序错)

## 当前已有

- `search_reference.cpp` — search 区块**第一批**:NegaScout (PVS) + Zobrist + Transposition Table

## 计划增加

- search 第二批:Killer Move + History Heuristic + VCF 独立杀棋搜索
- (未来)evaluator 教学版:精确棋型识别(活三/眠三/冲四/活四组合)
- (未来)candidates 教学版:增量维护候选集

## 接口约定（与主版本 Gomoku.cpp 对齐）

参考实现以**独立可编译**的形式存在,接口与主版本 region 注释一致:

- 棋盘:全局 `int board[15][15]`,本方=1, 对方=-1, 空白=0
- 依赖:
  - `int scorePosition(int x, int y)` —— evaluator/吴轲凡
  - `int genCandidates(int outX[], int outY[])` —— candidates/王承琪
- 提供:
  - `void decide(int& new_x, int& new_y)` —— search/刘承庚

参考实现里包含 evaluator/candidates 的 stub,用 `-DSEARCH_REFERENCE_STANDALONE` 编译可独立跑:

```bash
g++ -O2 -std=c++17 -DSEARCH_REFERENCE_STANDALONE 参考实现/search_reference.cpp -o /tmp/search_demo
/tmp/search_demo
```

## 与查重的关系

参考实现是教材。直接复制提交,任何 token 级查重(MOSS / JPlag)秒查出来。
按三遍法学 → 用自己的理解和风格重写 → 你的 token 序列与参考实现自然差异化 → 安全 + 真学到了。
