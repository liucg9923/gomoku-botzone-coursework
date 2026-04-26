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

mkdir -p experiments

echo "================================================"
echo "  五子棋 AI 周迭代  ($(date +%Y-%m-%d))"
echo "================================================"
echo

# ---- Step 1: 合并 ----
echo "[1/3] 合并队员提交"
python3 tools/merge.py --base Gomoku.cpp --inbox 队员提交/ --out "$CANDIDATE"
echo

# ---- Step 2: 对战 ----
echo "[2/3] candidate vs 当前主版本（${GAMES} 局, 限时 ${TIME_LIMIT}s）"
python3 tools/arena.py "$CANDIDATE" Gomoku.cpp -n "$GAMES" -t "$TIME_LIMIT" \
    | tee "$LOG_FILE"

# 提取 candidate 胜率（百分比，整数部分）
WINS_LINE=$(grep "candidate_${TODAY}" "$LOG_FILE" | head -1 || true)
WIN_PCT=$(echo "$WINS_LINE" | grep -oE '[0-9]+\.[0-9]' | head -1 || echo "0")
WIN_INT=${WIN_PCT%.*}

echo
echo "[3/3] 决策"
echo "------------------------------------------------"
echo "  candidate 胜率: ${WIN_PCT}%   阈值: ${WIN_THRESHOLD}%"

if [ "$WIN_INT" -ge "$WIN_THRESHOLD" ]; then
    echo "  ✅ 达标"
    read -r -p "  替换主版本 Gomoku.cpp 吗? (y/N) " ans
    if [ "$ans" = "y" ] || [ "$ans" = "Y" ]; then
        cp "$CANDIDATE" Gomoku.cpp
        git add Gomoku.cpp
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
