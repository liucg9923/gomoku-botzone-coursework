#!/usr/bin/env bash
#
# iterate.sh —— 一键周迭代脚本
#
# 流程:
#   1. 把 队员提交/<姓名>/ 里每人最新的 cpp 按区块合并成 candidate
#   2. 让 candidate 与当前主版本 Gomoku.cpp 对战 N 局
#   3. 如果胜率达标，提示是否替换主版本（替换则 git commit + 打 tag）
#   4. 不替换则把 candidate 归档进 experiments/
#
# 用法: bash tools/iterate.sh

set -euo pipefail

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$REPO_ROOT"

GAMES="${GAMES:-50}"
TIME_LIMIT="${TIME_LIMIT:-0.95}"
WIN_THRESHOLD="${WIN_THRESHOLD:-55}"
TODAY="$(date +%m%d)"

CANDIDATE="experiments/candidate_${TODAY}.cpp"
LOG_FILE="experiments/arena_${TODAY}.log"
MERGE_LOG="experiments/merge_${TODAY}.log"

mkdir -p experiments

echo "================================================"
echo "  五子棋 AI 周迭代  ($(date +%Y-%m-%d))"
echo "================================================"
echo

# ---- Step 1: 合并 ----
echo "[1/5] 合并队员提交"
python3 tools/merge.py --base Gomoku.cpp --inbox 队员提交/ --out "$CANDIDATE" \
    | tee "$MERGE_LOG"
echo

# ---- Step 2: 预检 - 区块结构 ----
echo "[2/5] 预检 1: 合并产物的区块结构"
python3 tools/merge.py --validate "$CANDIDATE" || {
    echo "❌ 候选缺少完整区块结构，请检查 merge 阶段告警"
    exit 1
}
echo

# ---- Step 3: 预检 - 编译 ----
echo "[3/5] 预检 2: 候选编译"
PRECHECK_BIN="$(mktemp -t gomoku_precheck)"
trap "rm -f $PRECHECK_BIN" EXIT
if ! g++ -std=c++14 -O2 -o "$PRECHECK_BIN" "$CANDIDATE" 2>&1; then
    echo "❌ 候选编译失败（详见上方 g++ 报错）"
    echo "   请逐个排查：哪份提交把语法搞坏了"
    exit 1
fi
echo "✓ 编译通过"
echo

# ---- Step 4: 预检 - 单局烟雾测试 ----
echo "[4/5] 预检 3: 候选自我对战 1 局烟雾测试"
python3 tools/arena.py "$CANDIDATE" "$CANDIDATE" -n 1 -t "$TIME_LIMIT" 2>&1 | tail -8 || {
    echo "❌ 候选无法完成一局对战，请用 -v 详细排查"
    exit 1
}
echo

# ---- Step 5: 对战 ----
echo "[5/5] candidate vs 当前主版本（${GAMES} 局, 限时 ${TIME_LIMIT}s）"
python3 tools/arena.py "$CANDIDATE" Gomoku.cpp -n "$GAMES" -t "$TIME_LIMIT" \
    | tee "$LOG_FILE"

# 提取 candidate 胜率（百分比）；只匹配统计行（同时含名字和"胜"）
WINS_LINE=$(grep "candidate_${TODAY}.*胜" "$LOG_FILE" | head -1 || true)
WIN_PCT=$(echo "$WINS_LINE" | grep -oE '[0-9]+\.[0-9]' | head -1 || echo "0")
WIN_INT=${WIN_PCT%.*}

echo
echo "[决策]"
echo "------------------------------------------------"
echo "  candidate 胜率: ${WIN_PCT}%   阈值: ${WIN_THRESHOLD}%"

if [ "$WIN_INT" -ge "$WIN_THRESHOLD" ]; then
    echo "  ✅ 达标"
    read -r -p "  替换主版本 Gomoku.cpp 吗? (y/N) " ans
    if [ "$ans" = "y" ] || [ "$ans" = "Y" ]; then
        cp "$CANDIDATE" Gomoku.cpp

        # 解析本轮合入的贡献者（从 merge log 抓）
        CONTRIBS=$(python3 -c "
import re
text = open('$MERGE_LOG', encoding='utf-8').read()
names = re.findall(r'\[merge\] ✓ 合入 (\S+) 的', text)
print(','.join(names))
")
        echo
        echo "  本轮合入贡献者: ${CONTRIBS:-无（沿用 base）}"
        echo "  本轮完成的优化点（用 优化方向.md 中的精确名称，逗号分隔；回车跳过）"
        read -r -p "  > " TICKS

        # 自动更新 README + 优化方向.md
        TICK_ARG=""
        if [ -n "$TICKS" ]; then
            TICK_ARG="--tick $TICKS"
        fi
        python3 tools/update_status.py \
            --version "v${TODAY}" \
            --win-rate "$WIN_PCT" \
            --contributors "$CONTRIBS" \
            $TICK_ARG

        # 一并提交所有改动（主文件 + 文档）
        git add Gomoku.cpp README.md "优化方向.md"
        git commit -m "v${TODAY}: 整合本轮四人优化（对前版胜率 ${WIN_PCT}%）"
        TAG="v${TODAY}"
        git tag -a "$TAG" -m "周迭代 ${TODAY}：胜率 ${WIN_PCT}%"
        echo
        echo "  ✓ 已合入主版本，打 tag: ${TAG}"
        echo "  ✓ 别忘了 git push origin main --tags"
        echo
        echo "  下一步：上传到 Botzone"
        echo "    1. 打开 https://botzone.org.cn/"
        echo "    2. 进入你的 bot，'增加新版本'"
        echo "    3. 上传 Gomoku.cpp（或这份 ${CANDIDATE}）"
        echo "    4. 创建游戏桌验证一下，加入天梯排名"
    else
        echo "  → 候选保留在 ${CANDIDATE}，主版本未变"
    fi
else
    echo "  ❌ 未达标"
    echo "  候选已归档到实验区: ${CANDIDATE}"
    echo "  对战日志:           ${LOG_FILE}"
    echo "  可以让队友看下日志找原因，或等下一轮回测"
fi
echo "================================================"
