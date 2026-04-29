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
ARCHIVE_DIR="贡献记录/v${TODAY}"
SUBMIT_DIR="提交记录/v${TODAY}"

# 姓名 → 区块 / 邮箱（用于 commit 的 Co-Authored-By）
INTEGRATOR="刘承庚"
ALL_NAMES="吴轲凡 王承琪 孙晨 刘承庚"
get_region() {
    case "$1" in
        吴轲凡) echo "evaluator" ;;
        王承琪) echo "candidates" ;;
        孙晨)   echo "main_strategy" ;;
        刘承庚) echo "search" ;;
    esac
}
get_email() {
    case "$1" in
        吴轲凡) echo "279700631+syyyg2@users.noreply.github.com" ;;  # GitHub: syyyg2
        王承琪) echo "wcq@coursework.local" ;;
        孙晨)   echo "sc@coursework.local" ;;
    esac
}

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

# 解析本轮收到的贡献者（merge log 中的"合入 X 的"行）
CONTRIBS=$(python3 -c "
import re
text = open('$MERGE_LOG', encoding='utf-8').read()
names = re.findall(r'\[merge\] ✓ 合入 (\S+) 的', text)
print(','.join(names))
")

# ---- 收到提交即归档（与 y/N 决策无关）----
# 凡是发到 队员提交/ 且通过 merge 的文件，都立即归档到 提交记录/v<MMDD>/
# 用 Co-Authored-By 写 commit message，让队员在 GitHub 上可见自己的贡献。
if [ -n "$CONTRIBS" ]; then
    echo "[archive] 归档本轮提交到 ${SUBMIT_DIR}/（独立于 y/N 决策）"
    mkdir -p "$SUBMIT_DIR"
    for name in $(echo "$CONTRIBS" | tr ',' ' '); do
        [ -z "$name" ] && continue
        latest=$(ls -t "队员提交/${name}"/*.cpp 2>/dev/null | head -1 || true)
        if [ -n "$latest" ]; then
            python3 tools/merge.py --to-utf8 "$latest" "$SUBMIT_DIR/${name}.cpp" >/dev/null
        fi
    done
    git add "$SUBMIT_DIR"
    if git diff --cached --quiet -- "$SUBMIT_DIR"; then
        echo "[archive] ${SUBMIT_DIR}/ 与 HEAD 一致，无需新 commit"
    else
        SUBMIT_MSG="$(mktemp -t gomoku_submit)"
        {
            echo "v${TODAY} 收到提交: $(echo "$CONTRIBS" | tr ',' '、')"
            echo
            echo "本周收到的代码提交（归档进 提交记录/，独立于是否合入主版本）："
            for name in $(echo "$CONTRIBS" | tr ',' ' '); do
                [ -z "$name" ] && continue
                region=$(get_region "$name")
                echo "- ${name} (${region})"
            done
            echo
            for name in $(echo "$CONTRIBS" | tr ',' ' '); do
                [ -z "$name" ] && continue
                [ "$name" = "$INTEGRATOR" ] && continue
                email=$(get_email "$name")
                echo "Co-Authored-By: ${name} <${email}>"
            done
            echo "Co-Authored-By: Claude Opus 4.7 (1M context) <noreply@anthropic.com>"
        } > "$SUBMIT_MSG"
        git commit -F "$SUBMIT_MSG" >/dev/null
        rm -f "$SUBMIT_MSG"
        echo "[archive] ✓ 已 commit 提交记录（运行结束后记得 git push）"
    fi
    echo
fi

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
        # —— 在 cp 之前先抓"上一版" Gomoku.cpp 用于 diff 统计 ——
        PREV_GOMOKU="$(mktemp -t gomoku_prev)"
        cp Gomoku.cpp "$PREV_GOMOKU"

        # 替换主版本
        cp "$CANDIDATE" Gomoku.cpp

        # CONTRIBS 已在 merge 步骤后解析，这里直接用
        echo
        echo "  本轮合入贡献者: ${CONTRIBS:-无（沿用 base）}"

        # —— 归档每个贡献者的原始 cpp 到 贡献记录/v<MMDD>/<姓名>.cpp ——
        # 用 merge.py --to-utf8 转码，避免 Windows 队员的 GBK 文件污染仓库
        mkdir -p "$ARCHIVE_DIR"
        for name in $(echo "$CONTRIBS" | tr ',' ' '); do
            [ -z "$name" ] && continue
            latest=$(ls -t "队员提交/${name}"/*.cpp 2>/dev/null | head -1 || true)
            if [ -n "$latest" ]; then
                python3 tools/merge.py --to-utf8 "$latest" "$ARCHIVE_DIR/${name}.cpp" >/dev/null
            fi
        done
        echo "  ✓ 已归档原始提交至 $ARCHIVE_DIR/（统一 UTF-8）"

        # —— 构建 CHANGELOG 条目 ——
        CHANGELOG_ENTRY="$(mktemp -t gomoku_changelog)"
        {
            echo "## v${TODAY} ($(date +%Y-%m-%d))"
            echo
            echo "胜率 ${WIN_PCT}%（对上一版 ${GAMES} 局对战）"
            echo
            echo "本轮贡献："
            for name in $(echo "$CONTRIBS" | tr ',' ' '); do
                [ -z "$name" ] && continue
                region=$(get_region "$name")
                archived="$ARCHIVE_DIR/${name}.cpp"
                if [ -f "$archived" ]; then
                    diff_out=$(diff -u "$PREV_GOMOKU" "$archived" 2>/dev/null || true)
                    added=$(printf '%s' "$diff_out" | awk '/^\+[^+]/{c++} END{print c+0}')
                    removed=$(printf '%s' "$diff_out" | awk '/^-[^-]/{c++} END{print c+0}')
                    echo "- **${name}** (\`${region}\`): +${added} / -${removed} 行"
                else
                    echo "- **${name}** (\`${region}\`)"
                fi
            done
            # 未提交者
            for name in $ALL_NAMES; do
                if ! echo ",$CONTRIBS," | grep -q ",$name,"; then
                    region=$(get_region "$name")
                    echo "- ${name} (\`${region}\`): 本轮未提交"
                fi
            done
            echo
        } > "$CHANGELOG_ENTRY"

        # —— 构建 commit message（含 Co-Authored-By 行）——
        COMMIT_MSG="$(mktemp -t gomoku_commit)"
        {
            echo "v${TODAY}: 整合本轮四人优化（对前版胜率 ${WIN_PCT}%）"
            echo
            echo "本轮合入区块："
            for name in $(echo "$CONTRIBS" | tr ',' ' '); do
                [ -z "$name" ] && continue
                region=$(get_region "$name")
                echo "- ${name} (${region})"
            done
            echo
            # Co-Authored-By：除整合者外的所有贡献者
            for name in $(echo "$CONTRIBS" | tr ',' ' '); do
                [ -z "$name" ] && continue
                [ "$name" = "$INTEGRATOR" ] && continue
                email=$(get_email "$name")
                echo "Co-Authored-By: ${name} <${email}>"
            done
            echo "Co-Authored-By: Claude Opus 4.7 (1M context) <noreply@anthropic.com>"
        } > "$COMMIT_MSG"

        # —— 调 update_status.py：更新 README + 追加 CHANGELOG ——
        python3 tools/update_status.py \
            --version "v${TODAY}" \
            --win-rate "$WIN_PCT" \
            --contributors "$CONTRIBS" \
            --prepend-changelog "$CHANGELOG_ENTRY"

        # —— 一并提交：主文件 + 归档 + 文档 ——
        git add Gomoku.cpp README.md CHANGELOG.md "$ARCHIVE_DIR"
        git commit -F "$COMMIT_MSG"
        TAG="v${TODAY}"
        git tag -a "$TAG" -m "周迭代 ${TODAY}：胜率 ${WIN_PCT}%"

        rm -f "$PREV_GOMOKU" "$CHANGELOG_ENTRY" "$COMMIT_MSG"

        echo
        echo "  ✓ 已合入主版本，打 tag: ${TAG}"
        echo "  ✓ 已归档贡献者原始 cpp、追加 CHANGELOG、写入 Co-Authored-By"
        echo "  ✓ 别忘了 git push origin main --tags"
        echo
        echo "  下一步：上传到 Botzone"
        echo "    1. 打开 https://botzone.org.cn/"
        echo "    2. 进入你的 bot，'增加新版本'"
        echo "    3. 上传 Gomoku.cpp"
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
