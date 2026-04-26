#!/usr/bin/env python3
"""
arena.py —— 五子棋本地对战裁判

让两个 cpp 文件按 Botzone "简单交互" 协议互打 N 局，输出胜率统计。
- 自动编译并缓存（按源码 hash）
- 处理一手交换规则
- 检测超时 / 越界 / 占位 / 崩溃，全部判负
- 先后手各半，保证公平

用法:
    python3 tools/arena.py <cpp_A> <cpp_B> [--games 50] [--time 0.95]
"""

from __future__ import annotations

import argparse
import hashlib
import subprocess
import sys
import time
from dataclasses import dataclass, field
from pathlib import Path
from typing import List, Optional, Tuple

REPO_ROOT = Path(__file__).resolve().parent.parent
CACHE_DIR = REPO_ROOT / "tools" / ".cache"
CACHE_DIR.mkdir(parents=True, exist_ok=True)

SIZE = 15
BLACK = 1   # 黑子
WHITE = 2   # 白子
EMPTY = 0


# ============================================================
# 编译
# ============================================================

def compile_cpp(src: Path) -> Path:
    """编译 cpp，按源码哈希缓存。返回二进制路径。"""
    src = src.resolve()
    if not src.is_file():
        raise FileNotFoundError(f"源文件不存在: {src}")
    h = hashlib.md5(src.read_bytes()).hexdigest()[:12]
    binary = CACHE_DIR / f"{src.stem}_{h}"
    if not binary.is_file():
        cmd = ["g++", "-std=c++14", "-O2", "-o", str(binary), str(src)]
        result = subprocess.run(cmd, capture_output=True, text=True)
        if result.returncode != 0:
            raise RuntimeError(f"编译失败 {src.name}:\n{result.stderr}")
    return binary


# ============================================================
# 棋盘 & 胜负判定
# ============================================================

def check_win(board, x: int, y: int, color: int) -> bool:
    """检查在 (x, y) 落 color 子后是否五连。"""
    dirs = [(1, 0), (0, 1), (1, 1), (1, -1)]
    for dx, dy in dirs:
        cnt = 1
        for sign in (1, -1):
            nx, ny = x + sign * dx, y + sign * dy
            while 0 <= nx < SIZE and 0 <= ny < SIZE and board[nx][ny] == color:
                cnt += 1
                nx += sign * dx
                ny += sign * dy
        if cnt >= 5:
            return True
    return False


# ============================================================
# 单局对战
# ============================================================

@dataclass
class GameResult:
    winner: int               # 0 = bot A, 1 = bot B, -1 = 平局
    reason: str               # 'win5' / 'illegal' / 'timeout' / 'crash' / 'draw'
    loser_idx: Optional[int]  # 出错方索引（如果有）
    moves: int                # 总手数
    swap_happened: bool


def run_game(
    bin_a: Path,
    bin_b: Path,
    a_first: bool,
    time_limit: float,
    verbose: bool = False,
) -> GameResult:
    """
    跑一局五子棋。a_first=True 则 bot A 执黑先手。

    协议（每回合 spawn 一次进程，stdin 喂历史，读 stdout）:
        k                       回合编号（从 1 开始）
        x_1对方 y_1对方
        x_1本方 y_1本方
        ...
        x_{k-1}对方 y_{k-1}对方
        x_{k-1}本方 y_{k-1}本方
        x_k对方 y_k对方         （此时本方未下，等 bot 输出）

    一手交换：bot 输出 (-1,-1) 表示换手。仅允许在白方第一手出现。
    换手后：双方所执颜色互换，下一手由"新黑"方下。
    """
    bins = [bin_a, bin_b]
    # bot_color[i] = bot i 当前所执颜色
    bot_color = [BLACK if a_first else WHITE,
                 WHITE if a_first else BLACK]
    board = [[EMPTY] * SIZE for _ in range(SIZE)]

    # moves_history[i] = (x, y, actual_placer_idx)，按物理落子顺序
    moves_history: List[Tuple[int, int, int]] = []

    # 谁先动手（黑棋）
    current = 0 if a_first else 1
    swap_happened = False
    swapper_idx: Optional[int] = None  # 换手的 bot（即换手后的新黑方）
    bot_play_count = [0, 0]  # 物理下子次数，用于判断"是否是其首动"

    def logical_placer(i: int) -> int:
        """考虑换手：换手后第 0 颗子归 swapper 所有。"""
        if swap_happened and i == 0:
            return swapper_idx
        return moves_history[i][2]

    for turn in range(1, SIZE * SIZE + 1):
        my_idx = current
        opp_idx = 1 - current
        # 当前谁是"黑方"：黑方在协议里是先手（第一回合 对方=(-1,-1)）
        am_i_first = (bot_color[my_idx] == BLACK)

        # 按 logical placer 分类 my / opp
        my_moves = []
        opp_moves = []
        for i in range(len(moves_history)):
            x, y, _ = moves_history[i]
            if logical_placer(i) == my_idx:
                my_moves.append((x, y))
            else:
                opp_moves.append((x, y))

        # 计算 k：协议规定 k = 本方将下的回合编号
        if am_i_first:
            # 第 1 回合 对方=(-1,-1) 占位
            k = len(my_moves) + 1
            opp_input_full = [(-1, -1)] + opp_moves
        else:
            k = len(opp_moves)
            opp_input_full = list(opp_moves)
        my_input_full = list(my_moves)

        # 对齐长度：opp 需 k 行，my 需 k-1 行；不足补 (-1,-1)
        while len(opp_input_full) < k:
            opp_input_full.append((-1, -1))
        while len(my_input_full) < k - 1:
            my_input_full.append((-1, -1))
        opp_input_full = opp_input_full[:k]
        my_input_full = my_input_full[:k - 1]

        lines = [str(k)]
        for i in range(k - 1):
            lines.append(f"{opp_input_full[i][0]} {opp_input_full[i][1]}")
            lines.append(f"{my_input_full[i][0]} {my_input_full[i][1]}")
        lines.append(f"{opp_input_full[k - 1][0]} {opp_input_full[k - 1][1]}")
        stdin_data = "\n".join(lines) + "\n"

        # 2) 跑 bot
        t0 = time.monotonic()
        try:
            proc = subprocess.run(
                [str(bins[my_idx])],
                input=stdin_data,
                capture_output=True,
                text=True,
                timeout=time_limit,
            )
        except subprocess.TimeoutExpired:
            return GameResult(
                winner=opp_idx, reason="timeout", loser_idx=my_idx,
                moves=len(moves_history), swap_happened=swap_happened,
            )
        elapsed = time.monotonic() - t0

        if proc.returncode != 0:
            if verbose:
                print(f"[crash] bot {my_idx} exit {proc.returncode}: {proc.stderr.strip()[:200]}")
            return GameResult(
                winner=opp_idx, reason="crash", loser_idx=my_idx,
                moves=len(moves_history), swap_happened=swap_happened,
            )

        # 3) 解析输出
        out = proc.stdout.strip().split()
        if len(out) < 2:
            if verbose:
                print(f"[bad-output] bot {my_idx}: '{proc.stdout!r}'")
            return GameResult(
                winner=opp_idx, reason="illegal", loser_idx=my_idx,
                moves=len(moves_history), swap_happened=swap_happened,
            )
        try:
            nx, ny = int(out[0]), int(out[1])
        except ValueError:
            return GameResult(
                winner=opp_idx, reason="illegal", loser_idx=my_idx,
                moves=len(moves_history), swap_happened=swap_happened,
            )

        if verbose:
            print(f"  turn {turn}  bot{my_idx}({'B' if bot_color[my_idx]==BLACK else 'W'}) "
                  f"-> ({nx},{ny})  [{elapsed*1000:.0f}ms]")

        # 4) 处理 (-1, -1)：换手
        if nx == -1 and ny == -1:
            is_first_move_for_bot = (bot_play_count[my_idx] == 0)
            is_white = (bot_color[my_idx] == WHITE)
            board_has_one_stone = (len(moves_history) == 1)
            if not (is_first_move_for_bot and is_white and board_has_one_stone
                    and not swap_happened):
                if verbose:
                    print(f"[illegal-swap] bot {my_idx} cannot swap here")
                return GameResult(
                    winner=opp_idx, reason="illegal", loser_idx=my_idx,
                    moves=len(moves_history), swap_happened=swap_happened,
                )
            # 换手：颜色互换；现有第 0 颗子的"逻辑归属"转给 swapper
            bot_color[0], bot_color[1] = bot_color[1], bot_color[0]
            swap_happened = True
            swapper_idx = my_idx
            # 按规则"换手后下一手由黑棋下"：现在 my_idx 是新的黑，仍是它的回合
            if verbose:
                print(f"  [swap] bot {my_idx} 换手成功，现在执黑")
            continue

        # 5) 普通落子合法性检查
        if not (0 <= nx < SIZE and 0 <= ny < SIZE):
            return GameResult(
                winner=opp_idx, reason="illegal", loser_idx=my_idx,
                moves=len(moves_history), swap_happened=swap_happened,
            )
        if board[nx][ny] != EMPTY:
            return GameResult(
                winner=opp_idx, reason="illegal", loser_idx=my_idx,
                moves=len(moves_history), swap_happened=swap_happened,
            )

        # 6) 落子
        my_color = bot_color[my_idx]
        board[nx][ny] = my_color
        moves_history.append((nx, ny, my_idx))
        bot_play_count[my_idx] += 1

        # 7) 胜负
        if check_win(board, nx, ny, my_color):
            return GameResult(
                winner=my_idx, reason="win5", loser_idx=None,
                moves=len(moves_history), swap_happened=swap_happened,
            )

        # 8) 切换玩家
        current = 1 - current

    # 棋盘下满（225 步），平局
    return GameResult(
        winner=-1, reason="draw", loser_idx=None,
        moves=len(moves_history), swap_happened=swap_happened,
    )


# ============================================================
# 多局统计
# ============================================================

@dataclass
class Stats:
    wins_a: int = 0
    wins_b: int = 0
    draws: int = 0
    err_a: dict = field(default_factory=lambda: {"timeout": 0, "illegal": 0, "crash": 0})
    err_b: dict = field(default_factory=lambda: {"timeout": 0, "illegal": 0, "crash": 0})
    swap_count: int = 0

    @property
    def total(self) -> int:
        return self.wins_a + self.wins_b + self.draws

    def add(self, r: GameResult):
        if r.winner == 0:
            self.wins_a += 1
        elif r.winner == 1:
            self.wins_b += 1
        else:
            self.draws += 1
        if r.loser_idx == 0 and r.reason in self.err_a:
            self.err_a[r.reason] += 1
        if r.loser_idx == 1 and r.reason in self.err_b:
            self.err_b[r.reason] += 1
        if r.swap_happened:
            self.swap_count += 1


def run_match(bin_a: Path, bin_b: Path, games: int, time_limit: float,
              verbose: bool, name_a: str, name_b: str) -> Stats:
    stats = Stats()
    for i in range(games):
        a_first = (i % 2 == 0)  # 先后手各半
        if verbose:
            print(f"\n=== Game {i+1}/{games}  ({name_a if a_first else name_b} 先手) ===")
        r = run_game(bin_a, bin_b, a_first=a_first, time_limit=time_limit, verbose=verbose)
        stats.add(r)
        if not verbose:
            tag = {"win5": "5", "illegal": "X", "timeout": "T",
                   "crash": "C", "draw": "="}[r.reason]
            who = name_a if r.winner == 0 else (name_b if r.winner == 1 else "==")
            sys.stdout.write(f"[{i+1:>2}/{games}] {tag} -> {who}  ({r.moves} 手)\n")
            sys.stdout.flush()
    return stats


def print_summary(stats: Stats, name_a: str, name_b: str):
    total = stats.total
    if total == 0:
        print("没有有效对局")
        return
    pct_a = 100.0 * stats.wins_a / total
    pct_b = 100.0 * stats.wins_b / total
    pct_d = 100.0 * stats.draws / total
    print()
    print("=" * 56)
    print(f"对战结果（共 {total} 局）")
    print("-" * 56)
    print(f"  {name_a:30s} 胜 {stats.wins_a:3d}  ({pct_a:5.1f}%)")
    print(f"  {name_b:30s} 胜 {stats.wins_b:3d}  ({pct_b:5.1f}%)")
    print(f"  {'平局':30s}    {stats.draws:3d}  ({pct_d:5.1f}%)")
    print("-" * 56)
    err_a_total = sum(stats.err_a.values())
    err_b_total = sum(stats.err_b.values())
    print(f"  {name_a} 错误: {err_a_total} "
          f"(超时 {stats.err_a['timeout']}, 非法 {stats.err_a['illegal']}, "
          f"崩溃 {stats.err_a['crash']})")
    print(f"  {name_b} 错误: {err_b_total} "
          f"(超时 {stats.err_b['timeout']}, 非法 {stats.err_b['illegal']}, "
          f"崩溃 {stats.err_b['crash']})")
    print(f"  发生换手: {stats.swap_count} 局")
    print("=" * 56)


# ============================================================
# CLI
# ============================================================

def main():
    p = argparse.ArgumentParser(description="五子棋本地对战裁判")
    p.add_argument("cpp_a", type=Path, help="bot A 的源文件路径")
    p.add_argument("cpp_b", type=Path, help="bot B 的源文件路径")
    p.add_argument("-n", "--games", type=int, default=20, help="对战局数（默认 20）")
    p.add_argument("-t", "--time", type=float, default=1.0, help="每步超时秒数（默认 1.0）")
    p.add_argument("-v", "--verbose", action="store_true", help="打印每一手详情")
    args = p.parse_args()

    print(f"编译 {args.cpp_a.name} ...")
    bin_a = compile_cpp(args.cpp_a)
    print(f"编译 {args.cpp_b.name} ...")
    bin_b = compile_cpp(args.cpp_b)

    name_a = args.cpp_a.stem
    name_b = args.cpp_b.stem
    print(f"\n开战：{name_a}  vs  {name_b}   ({args.games} 局, 限时 {args.time}s)\n")

    stats = run_match(bin_a, bin_b, args.games, args.time,
                      verbose=args.verbose, name_a=name_a, name_b=name_b)
    print_summary(stats, name_a, name_b)


if __name__ == "__main__":
    main()
