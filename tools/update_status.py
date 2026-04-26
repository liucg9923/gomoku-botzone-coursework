#!/usr/bin/env python3
"""
update_status.py —— 更新 README.md 当前状态 + 优化方向.md 复选框

用法（被 iterate.sh 调用）:
    python3 tools/update_status.py \
        --version v0503 \
        --win-rate 64.0 \
        --contributors "吴轲凡,王承琪" \
        --tick "评估权重,哈希表"

也可单独使用，例如手动补登某次没勾的优化点:
    python3 tools/update_status.py --tick "剪枝函数修改"
"""

from __future__ import annotations

import argparse
import re
import sys
from datetime import date
from pathlib import Path
from typing import List

REPO_ROOT = Path(__file__).resolve().parent.parent
README = REPO_ROOT / "README.md"
OPT_MD = REPO_ROOT / "优化方向.md"


def update_readme_status(version: str, win_rate: float, contributors: List[str]) -> None:
    """重写 README.md 的 '## 当前状态' 整段。"""
    text = README.read_text(encoding="utf-8")
    today = date.today().isoformat()
    contrib_str = "、".join(contributors) if contributors else "无（沿用上一版）"

    new_block = (
        f"## 当前状态\n\n"
        f"- 当前主版本：**{version}**（{today} 发布）\n"
        f"- 本轮合入：{contrib_str}\n"
        f"- 本地胜率：{win_rate:.1f}%（vs 上一版 50 局）\n"
        f"- 实验区：见 `experiments/` 目录\n"
        f"- Botzone 提交记录：详见 https://botzone.org.cn/\n"
    )

    pattern = re.compile(
        r"^## 当前状态\n.*?(?=^## |\Z)",
        re.MULTILINE | re.DOTALL,
    )
    if pattern.search(text):
        text = pattern.sub(new_block, text)
        action = "已更新"
    else:
        text = text.rstrip() + "\n\n" + new_block
        action = "已新增"
    README.write_text(text, encoding="utf-8")
    print(f"[update_status] ✓ README.md 当前状态{action} → {version}")


def tick_optimizations(items: List[str]) -> None:
    """把 优化方向.md 中匹配 item 的 [ ] 改成 [x] 并附完成日期。"""
    if not items:
        return
    text = OPT_MD.read_text(encoding="utf-8")
    today = date.today().strftime("%Y-%m-%d")

    matched: List[str] = []
    not_found: List[str] = []
    for item in items:
        item = item.strip()
        if not item:
            continue
        # 匹配格式：- [ ] **<含 item 的文字>**：...   （行末避免重复加日期）
        pattern = re.compile(
            r"^(- )\[ \](\s+\*\*[^*]*"
            + re.escape(item)
            + r"[^*]*\*\*[:：])([^\n]*?)(\s*\*\(完成于 [\d-]+\)\*)?$",
            re.MULTILINE,
        )
        replacement = rf"\1[x]\2\3  *(完成于 {today})*"
        new_text, n = pattern.subn(replacement, text)
        if n > 0:
            text = new_text
            matched.append(item)
        else:
            not_found.append(item)

    OPT_MD.write_text(text, encoding="utf-8")
    for m in matched:
        print(f"[update_status] ✓ 已勾选: {m}")
    for nf in not_found:
        print(f"[update_status] ⚠ 未找到对应优化项: {nf}（拼写要与 优化方向.md 一致）")


def main():
    p = argparse.ArgumentParser(description="自动更新 README + 优化方向.md")
    p.add_argument("--version", help="版本号，例如 v0503")
    p.add_argument("--win-rate", type=float, default=0.0, help="胜率 %")
    p.add_argument("--contributors", default="",
                   help="本轮合入贡献者（逗号分隔）")
    p.add_argument("--tick", default="",
                   help="本轮完成的优化点（逗号分隔）")
    args = p.parse_args()

    if not args.version and not args.tick:
        sys.exit("至少要指定 --version 或 --tick 之一")

    if args.version:
        contributors = [c.strip() for c in args.contributors.split(",") if c.strip()]
        update_readme_status(args.version, args.win_rate, contributors)

    if args.tick:
        items = [c.strip() for c in args.tick.split(",") if c.strip()]
        tick_optimizations(items)


if __name__ == "__main__":
    main()
