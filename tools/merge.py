#!/usr/bin/env python3
"""
merge.py —— 把队员提交的 cpp 按区块归属合并到主版本

机制：
- 主文件 Gomoku.cpp 用 `// region: <name>` / `// end region: <name>` 划分区块
- 每个区块在 README 里有指定的负责人姓名
- 队员的提交文件也是带相同区块标记的完整 cpp
- 本工具：扫 队员提交/<姓名>/ 目录，找每人最新文件，
  抽取该队员负责的区块，替换进 base 版本，输出合并后的候选 cpp

用法:
    python3 tools/merge.py --base Gomoku.cpp --inbox 队员提交/ --out candidate.cpp
"""

from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path
from typing import Dict, List, Optional, Tuple

REPO_ROOT = Path(__file__).resolve().parent.parent

# 姓名 → 区块名的映射，与 README/Gomoku.cpp 中的标记一致
OWNER_TO_REGION: Dict[str, str] = {
    "吴轲凡":  "evaluator",
    "刘承庚":  "search",
    "王承琪":  "candidates",
    "孙晨":    "main_strategy",
}

REGION_RE = re.compile(
    r"//\s*=+\s*\n"
    r"//\s*region:\s*(\w+)\s+负责人:\s*(\S+)\s*\n"
    r"(.*?)"
    r"//\s*end\s+region:\s*\1\s*\n"
    r"//\s*=+\s*\n",
    re.DOTALL,
)


def read_cpp(path: Path) -> str:
    """统一读 cpp，自动适配 UTF-8 / GB18030 / GBK。
    队员可能在 Windows 下编辑导致编码不是 UTF-8。
    末尾保证有 \\n，避免 EOF 直接接区块结束标记导致正则不匹配。"""
    raw = path.read_bytes()
    text = None
    for enc in ("utf-8", "utf-8-sig", "gb18030", "gbk", "big5"):
        try:
            text = raw.decode(enc)
            break
        except UnicodeDecodeError:
            continue
    if text is None:
        text = raw.decode("utf-8", errors="replace")
    if not text.endswith("\n"):
        text += "\n"
    return text


def find_regions(text: str) -> Dict[str, Tuple[int, int, str, str]]:
    """返回 {region_name: (start, end, owner, body)}。"""
    regions = {}
    for m in REGION_RE.finditer(text):
        name = m.group(1)
        owner = m.group(2)
        body = m.group(3)
        regions[name] = (m.start(), m.end(), owner, body)
    return regions


def latest_file(folder: Path) -> Optional[Path]:
    """从队员目录里挑最新的 .cpp（按文件名内日期 → 修改时间兜底）。"""
    if not folder.is_dir():
        return None
    candidates = list(folder.glob("*.cpp"))
    if not candidates:
        return None
    # 优先按文件名里的日期数字（4 位 MMDD 或 8 位 YYYYMMDD）
    def sort_key(p: Path):
        # 提取所有数字串，取最长的作为日期
        digits = re.findall(r"\d+", p.stem)
        date_key = max((d for d in digits if len(d) >= 4), key=len, default="")
        return (date_key, p.stat().st_mtime)
    return max(candidates, key=sort_key)


def extract_region(src_text: str, region_name: str) -> Optional[str]:
    """从源码里抽出指定区块的整段文本（含起止标记）。"""
    regions = find_regions(src_text)
    if region_name not in regions:
        return None
    start, end, _, _ = regions[region_name]
    return src_text[start:end]


def replace_region(base_text: str, region_name: str, new_block: str) -> str:
    """把 base 的指定区块整段替换为 new_block（含标记）。"""
    regions = find_regions(base_text)
    if region_name not in regions:
        raise ValueError(f"base 中找不到区块 {region_name}")
    start, end, _, _ = regions[region_name]
    return base_text[:start] + new_block + base_text[end:]


def merge(base_path: Path, inbox: Path, out_path: Path,
          force: bool = False) -> Tuple[List[str], List[str]]:
    """
    返回 (合入清单, 警告/缺席清单)
    """
    base_text = read_cpp(base_path)
    base_regions = find_regions(base_text)
    if not base_regions:
        raise RuntimeError("base 文件中没找到任何 region 标记，结构有问题")

    merged_text = base_text
    applied: List[str] = []
    warnings: List[str] = []

    for owner, region in OWNER_TO_REGION.items():
        person_dir = inbox / owner
        contrib = latest_file(person_dir)
        if contrib is None:
            warnings.append(f"⚠ {owner} 本轮未提交，{region} 沿用 base")
            continue
        contrib_text = read_cpp(contrib)
        # 检测原编码并提示（便于 archive 阶段统一为 UTF-8）
        raw = contrib.read_bytes()
        try:
            raw.decode("utf-8")
        except UnicodeDecodeError:
            warnings.append(f"⚠ {contrib.name}: 非 UTF-8 编码，已自动转码读取")

        contrib_regions = find_regions(contrib_text)
        if region not in contrib_regions:
            warnings.append(f"⚠ {contrib.name}: 找不到 {region} 区块，{owner} 跳过")
            continue

        # 检查队员是否动了非自己的区块
        contrib_block_text = extract_region(contrib_text, region) or ""
        for other_region, (_, _, other_owner_in_contrib, other_body) in contrib_regions.items():
            if other_region == region:
                continue
            base_other_block = extract_region(base_text, other_region)
            contrib_other_block = extract_region(contrib_text, other_region)
            if base_other_block != contrib_other_block:
                warnings.append(
                    f"⚠ {contrib.name}: {owner} 改动了非己区块 {other_region}（已忽略）"
                )

        # 替换 region
        new_block = extract_region(contrib_text, region)
        merged_text = replace_region(merged_text, region, new_block)
        applied.append(f"✓ 合入 {owner} 的 {region}（来自 {contrib.name}）")

    out_path.write_text(merged_text, encoding="utf-8")
    return applied, warnings


def validate_file(path: Path) -> int:
    """检查文件是否包含全部期望的区块。返回退出码（0=OK）。"""
    if not path.is_file():
        print(f"[validate] ❌ 文件不存在: {path}")
        return 2
    text = read_cpp(path)
    regions = find_regions(text)
    expected = set(OWNER_TO_REGION.values())
    found = set(regions.keys())
    missing = expected - found
    extra = found - expected
    if missing:
        print(f"[validate] ❌ 缺失区块: {', '.join(sorted(missing))}")
    if extra:
        print(f"[validate] ⚠ 出现意外区块: {', '.join(sorted(extra))}")
    if not missing:
        # 显式列出每块及其负责人，便于人工核对
        for region in sorted(found):
            owner = regions[region][2]
            print(f"[validate] ✓ {region:15s} 负责人: {owner}")
        print(f"[validate] ✓ 区块结构完整 ({len(expected)}/4)")
        return 0
    return 1


def main():
    p = argparse.ArgumentParser(description="按区块合并队员提交")
    p.add_argument("--base", type=Path, default=REPO_ROOT / "Gomoku.cpp",
                   help="基础版本路径（默认 Gomoku.cpp）")
    p.add_argument("--inbox", type=Path, default=REPO_ROOT / "队员提交",
                   help="队员提交根目录（默认 队员提交/）")
    p.add_argument("--out", type=Path,
                   help="合并后的输出文件路径")
    p.add_argument("--validate", type=Path,
                   help="（独立模式）检查指定文件是否包含完整 4 区块结构")
    p.add_argument("--to-utf8", nargs=2, metavar=("IN", "OUT"),
                   help="（独立模式）任意编码 cpp 读入并写出 UTF-8 副本")
    args = p.parse_args()

    if args.validate is not None:
        sys.exit(validate_file(args.validate))

    if args.to_utf8:
        src, dst = Path(args.to_utf8[0]), Path(args.to_utf8[1])
        text = read_cpp(src)
        dst.parent.mkdir(parents=True, exist_ok=True)
        dst.write_text(text, encoding="utf-8")
        print(f"[merge] {src} → {dst} (UTF-8)")
        sys.exit(0)

    if args.out is None:
        sys.exit("错误：合并模式必须指定 --out")
    if not args.base.is_file():
        sys.exit(f"base 文件不存在: {args.base}")
    if not args.inbox.is_dir():
        sys.exit(f"inbox 目录不存在: {args.inbox}")

    base_resolved = args.base.resolve()
    inbox_resolved = args.inbox.resolve()
    try:
        print(f"[merge] base  = {base_resolved.relative_to(REPO_ROOT)}")
        print(f"[merge] inbox = {inbox_resolved.relative_to(REPO_ROOT)}")
    except ValueError:
        print(f"[merge] base  = {base_resolved}")
        print(f"[merge] inbox = {inbox_resolved}")
    applied, warnings = merge(args.base, args.inbox, args.out)

    for line in applied:
        print(f"[merge] {line}")
    for line in warnings:
        print(f"[merge] {line}")
    print(f"[merge] 已生成: {args.out}")

    if not applied:
        sys.exit("没有任何区块被合入，请检查队员提交目录")


if __name__ == "__main__":
    main()
