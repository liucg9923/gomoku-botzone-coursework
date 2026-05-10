// =============================================================================
// 参考实现 / search_reference.cpp
//
// search 区块教学示范 —— 核心三件套
//   1. Zobrist Hashing       (增量 hash)
//   2. Transposition Table   (置换表 + 三态)
//   3. NegaScout (PVS)       (α-β 升级版,带迭代加深)
//
// 这是独立教学文件,不要直接 patch 到主版本 Gomoku.cpp。
// 学习路径(三遍法):通读理解 → 闭卷默写伪代码 → 用自己的风格在 Gomoku.cpp 实现。
//
// 接口对齐(与主版本 Gomoku.cpp 的 region 约定一致):
//   棋盘:全局 int board[15][15],本方=1, 对方=-1, 空白=0
//   依赖(其他人提供):
//     int scorePosition(int x, int y)       [evaluator/吴轲凡]
//     int genCandidates(int*, int*)         [candidates/王承琪]
//   提供(你自己实现的):
//     void decide(int&, int&)               [search/刘承庚]
//
// 独立编译:
//   g++ -O2 -std=c++17 -DSEARCH_REFERENCE_STANDALONE search_reference.cpp -o /tmp/demo
// =============================================================================

#include <cstdio>
#include <cstdint>
#include <cstring>
#include <cstdlib>
#include <chrono>
#include <random>
#include <algorithm>

constexpr int SIZE = 15;

// 整合到主版本时,删掉这两行(主版本已有 board)
#ifdef SEARCH_REFERENCE_STANDALONE
int board[SIZE][SIZE] = {0};
#else
extern int board[SIZE][SIZE];
#endif

int scorePosition(int x, int y);              // evaluator 提供
int genCandidates(int outX[], int outY[]);    // candidates 提供


// =============================================================================
// 第 1 部分:Zobrist Hashing
//
// 原理:
//   预生成一张随机数表 Z[x][y][color]。
//   棋盘 hash = 所有"已落子(x,y,color)"对应的随机数 XOR 起来。
//   落子和撤销都是单次 XOR,O(1) 增量更新。
//
// 为什么用 XOR:
//   XOR 性质 a^b^b=a → 撤销和落子用同一行代码。
//
// 风险:
//   - 64 位 hash 冲突概率 ≈ 2^-32(生日悖论),在 search 中不致命
//   - TT 里再存一份完整 hash 做槽位冲突检测(见第 2 部分 key 字段)
//   - "轮到谁走"也要 XOR 一个 side 常量,否则两方角色对调的同一局面会撞 hash
// =============================================================================

uint64_t zobrist_table[SIZE][SIZE][3];   // [x][y][color],color: 0=空 1=本方 2=对方
uint64_t zobrist_side;                    // 切换走方时 XOR
uint64_t zobrist_hash;                    // 当前局面的增量 hash
bool     zobrist_seeded = false;

void zobrist_init() {
    // 表只生成一次(用固定 seed,保证 hash 跨多次 IDS 一致)
    if (!zobrist_seeded) {
        std::mt19937_64 rng(0xC0FFEE0DDF00DBADULL);
        for (int x = 0; x < SIZE; x++)
            for (int y = 0; y < SIZE; y++)
                for (int c = 0; c < 3; c++)
                    zobrist_table[x][y][c] = rng();
        zobrist_side = rng();
        zobrist_seeded = true;
    }
    // 每次 IDS 进入前,根据当前 board 同步 hash
    zobrist_hash = 0;
    for (int x = 0; x < SIZE; x++)
        for (int y = 0; y < SIZE; y++) {
            int v = board[x][y];
            if (v != 0) {
                int idx = (v == 1) ? 1 : 2;
                zobrist_hash ^= zobrist_table[x][y][idx];
            }
        }
}

// 落子和撤销共用同一行代码(XOR 自反性)
inline void zobrist_toggle(int x, int y, int color) {
    int idx = (color == 1) ? 1 : 2;
    zobrist_hash ^= zobrist_table[x][y][idx];
    zobrist_hash ^= zobrist_side;
}


// =============================================================================
// 第 2 部分:Transposition Table(置换表)
//
// 原理:
//   搜索中相同局面会被不同走法序列重复到达。把每个局面的搜索结果缓存,
//   下次到达直接复用(如果缓存深度够)。节点数典型 -50%+。
//
// 三态存储 —— 为什么不止存"精确值":
//   α-β 框架返回的不一定是精确分,可能只是上下界:
//     EXACT      = 精确值(搜索时窗口没被截断,alpha < value < beta)
//     LOWERBOUND = 下界(β 截断,实际可能更高,但至少这么多)
//     UPPERBOUND = 上界(α 没改善,实际可能更低,但至多这么多)
//   只存 EXACT 会浪费大量缓存且无法用来剪枝。
//
// 三态怎么用(见 negascout 函数中的 probe 逻辑):
//   命中时先看 depth 够不够,再按 flag 决定:
//     EXACT      → 直接返回
//     LOWERBOUND → 缩窄 alpha,看是否触发 β 截断
//     UPPERBOUND → 缩窄 beta,看是否触发 α 截断
//
// 容量设计:
//   1<<22 = 4M 槽,每槽 24 字节 ≈ 96 MB,在 Botzone 256 MB 限制下安全
//   不要用 std::unordered_map(链表追踪 + 哈希函数,太慢)
//
// 冲突策略(教学版用最简 always-replace):
//   每次 IDS 调用前 tt_clear() 清空,避免跨搜索的脏数据。
//   工程版会用 depth-prefer + age,这里先不做。
// =============================================================================

enum TTFlag : uint8_t {
    TT_EMPTY      = 0,
    TT_EXACT      = 1,
    TT_LOWERBOUND = 2,
    TT_UPPERBOUND = 3,
};

struct TTEntry {
    uint64_t key;     // 完整 hash,用来检测槽位冲突(key != hash 视为 miss)
    int      value;
    int      depth;
    int8_t   best_x;  // hash move:这个局面下的最佳一手,下次搜该局面时优先尝试
    int8_t   best_y;
    uint8_t  flag;    // TTFlag
};

constexpr int      TT_BITS = 22;
constexpr int      TT_SIZE = 1 << TT_BITS;
constexpr uint64_t TT_MASK = TT_SIZE - 1;

TTEntry tt_table[TT_SIZE];

void tt_clear() { std::memset(tt_table, 0, sizeof(tt_table)); }

bool tt_probe(uint64_t hash, TTEntry& out) {
    TTEntry& e = tt_table[hash & TT_MASK];
    if (e.flag == TT_EMPTY) return false;
    if (e.key  != hash)     return false;   // 槽位冲突,视为 miss
    out = e;
    return true;
}

void tt_store(uint64_t hash, int depth, int value, uint8_t flag,
              int best_x, int best_y) {
    TTEntry& e = tt_table[hash & TT_MASK];
    e.key      = hash;
    e.value    = value;
    e.depth    = depth;
    e.best_x   = (int8_t)best_x;
    e.best_y   = (int8_t)best_y;
    e.flag     = flag;
}


// =============================================================================
// 第 3 部分:搜索辅助(终局检测、时间管理、叶节点评估)
// =============================================================================

constexpr int INF  = 1000000;
constexpr int MATE = 100000;   // 必胜分,用 MATE - dist 表示"近的胜利分更高"

// ---- 时间管理 ----
struct SearchState {
    std::chrono::steady_clock::time_point start;
    double  time_limit;
    bool    timeout;
    int64_t nodes;
};
SearchState ss;

bool check_timeout() {
    // 4096 节点查一次时钟(系统调用昂贵,不能每节点都查)
    if ((++ss.nodes & 4095) != 0) return ss.timeout;
    auto now = std::chrono::steady_clock::now();
    double elapsed = std::chrono::duration<double>(now - ss.start).count();
    if (elapsed > ss.time_limit * 0.95) ss.timeout = true;  // 留 5% safety margin
    return ss.timeout;
}

// ---- 终局检测:刚在 (x, y) 落了 color 子,看是否成五 ----
int check_win(int x, int y, int color) {
    static const int dx[] = {1, 0, 1,  1};
    static const int dy[] = {0, 1, 1, -1};
    for (int d = 0; d < 4; d++) {
        int cnt = 1;
        for (int k = 1; k < 5; k++) {
            int nx = x + dx[d] * k, ny = y + dy[d] * k;
            if (nx < 0 || nx >= SIZE || ny < 0 || ny >= SIZE) break;
            if (board[nx][ny] != color) break;
            cnt++;
        }
        for (int k = 1; k < 5; k++) {
            int nx = x - dx[d] * k, ny = y - dy[d] * k;
            if (nx < 0 || nx >= SIZE || ny < 0 || ny >= SIZE) break;
            if (board[nx][ny] != color) break;
            cnt++;
        }
        if (cnt >= 5) return color;
    }
    return 0;
}

// ---- 叶节点静态评估 ----
//
// scorePosition(x,y) 是 evaluator 提供的"在 (x,y) 落本方一子的价值",
// 不是"局面对本方有多优"。两者语义不同。
//
// 教学版 hack:摘掉每颗已落子,算一次 scorePosition,根据该子归属累加 / 取反。
// 这是粗糙包装,真正合理的局面评估应由 evaluator 提供 evaluateBoard()。
// 这块跟吴轲凡商量加接口后可替换;现在先用,先把 search 框架立起来。
//
// 参数 color:1=negascout 当前视角是"本方",-1=视角是"对方"。
int static_eval(int color) {
    int score = 0;
    for (int x = 0; x < SIZE; x++) {
        for (int y = 0; y < SIZE; y++) {
            if (board[x][y] == 0) continue;
            int who = board[x][y];
            board[x][y] = 0;
            int s = scorePosition(x, y);
            board[x][y] = who;
            score += (who == color) ? s : -s;
        }
    }
    return score;
}


// =============================================================================
// 第 4 部分:NegaScout(PVS)主搜索
//
// 核心思想:
//   假设第一个走法(主变)是最好的。对它做全窗口搜索得到精确值;
//   对其他走法,先用宽度为 1 的"零窗口"[alpha, alpha+1] 快速试探:
//     - 试探 ≤ alpha → 这招确实没主变好,跳过
//     - 试探 ∈ (alpha, beta) → 必须全窗口重搜得到精确值
//     - 试探 ≥ beta → β 截断
//
// 为什么 zero-window 比全窗口快很多:
//   窗口越窄越容易触发剪枝。宽度 1 的窗口几乎任何走法非高即低,节点数远少于全窗口。
//
// 整体收益:
//   排序好(主变就是最好的)→ 90% 非主变被快速否决 → 节点数比纯 α-β 少 20-30%
//   排序差 → 触发大量"试探失败 + 全窗口重搜",反而更慢
//   ⇒ NegaScout 严重依赖走法排序,TT 的 hash move 是命脉
//
// 关键细节(fail-soft):
//   重搜时窗口下界用 -value 而非 -beta,即 negascout(d-1, -beta, -value)。
//   因为我们已经知道值至少 > alpha,从 -value 开始搜更紧。这是 NegaScout 精髓。
// =============================================================================

int negascout(int depth, int alpha, int beta, int color) {
    if (check_timeout()) return 0;

    int      alpha_origin = alpha;
    uint64_t hash         = zobrist_hash;

    // ---- 1) TT probe ----
    TTEntry tt_entry;
    bool tt_hit = tt_probe(hash, tt_entry);
    if (tt_hit && tt_entry.depth >= depth) {
        if (tt_entry.flag == TT_EXACT)      return tt_entry.value;
        if (tt_entry.flag == TT_LOWERBOUND) alpha = std::max(alpha, tt_entry.value);
        if (tt_entry.flag == TT_UPPERBOUND) beta  = std::min(beta,  tt_entry.value);
        if (alpha >= beta) return tt_entry.value;
    }

    // ---- 2) 叶子节点 ----
    if (depth == 0) return static_eval(color);

    // ---- 3) 走法生成 ----
    int candX[SIZE * SIZE], candY[SIZE * SIZE];
    int n = genCandidates(candX, candY);
    if (n == 0) return static_eval(color);

    // ---- 4) 走法排序(对 NegaScout 至关重要) ----
    // 策略:hash move 提到位置 0;其余按 scorePosition 降序
    int score_key[SIZE * SIZE];
    for (int i = 0; i < n; i++) {
        score_key[i] = scorePosition(candX[i], candY[i]);
    }

    int hash_idx = -1;
    if (tt_hit && tt_entry.best_x >= 0) {
        for (int i = 0; i < n; i++) {
            if (candX[i] == tt_entry.best_x && candY[i] == tt_entry.best_y) {
                hash_idx = i;
                break;
            }
        }
    }
    if (hash_idx > 0) {
        std::swap(candX[0], candX[hash_idx]);
        std::swap(candY[0], candY[hash_idx]);
        std::swap(score_key[0], score_key[hash_idx]);
        hash_idx = 0;
    }

    int sort_start = (hash_idx == 0) ? 1 : 0;
    for (int i = sort_start + 1; i < n; i++) {
        int kx = candX[i], ky = candY[i], ks = score_key[i];
        int j = i - 1;
        while (j >= sort_start && score_key[j] < ks) {
            candX[j + 1]     = candX[j];
            candY[j + 1]     = candY[j];
            score_key[j + 1] = score_key[j];
            j--;
        }
        candX[j + 1]     = kx;
        candY[j + 1]     = ky;
        score_key[j + 1] = ks;
    }

    // ---- 5) 主搜索循环 ----
    int best_value = -INF;
    int best_x = -1, best_y = -1;

    for (int i = 0; i < n; i++) {
        int x = candX[i], y = candY[i];

        // make
        board[x][y] = color;
        zobrist_toggle(x, y, color);

        int value;
        int win = check_win(x, y, color);
        if (win == color) {
            // 落子直接成 5,不必再搜下一层
            value = MATE - (64 - depth);   // 越浅赢分越高
        } else {
            if (i == 0) {
                // 主变:全窗口
                value = -negascout(depth - 1, -beta, -alpha, -color);
            } else {
                // zero-window 试探
                value = -negascout(depth - 1, -alpha - 1, -alpha, -color);
                // 试探出框 → 全窗口重搜(fail-soft:用 -value 不用 -beta)
                if (value > alpha && value < beta) {
                    value = -negascout(depth - 1, -beta, -value, -color);
                }
            }
        }

        // unmake
        zobrist_toggle(x, y, color);
        board[x][y] = 0;

        if (ss.timeout) return 0;   // 内层 timeout,不更新 best,不写 TT

        if (value > best_value) {
            best_value = value;
            best_x     = x;
            best_y     = y;
        }
        if (best_value > alpha) alpha = best_value;
        if (alpha >= beta) {
            // β 截断(下个版本会在这里更新 killer 和 history)
            break;
        }
    }

    // ---- 6) 写回 TT ----
    uint8_t flag;
    if      (best_value <= alpha_origin) flag = TT_UPPERBOUND;
    else if (best_value >= beta)         flag = TT_LOWERBOUND;
    else                                 flag = TT_EXACT;
    tt_store(hash, depth, best_value, flag, best_x, best_y);

    return best_value;
}


// =============================================================================
// 第 5 部分:Iterative Deepening
//
// 为什么不直接搜目标深度:
//   1. 时间不可预测:固定深度可能 0.1s 也可能 60s,1s 限时下崩盘
//   2. 浅层的 best_move 进 TT,深层搜索时 hash move 排序质量爆炸式提升
//      ⇒ ID + TT 通常比直接搜更深更快
//   3. 任何时刻都有可用的 best_move(哪怕只搜完了第 3 层)
//
// 时间管理(教学版最简策略):
//   每完成一层后估算下一层耗时 = 本层耗时 × EBF(经验值 4)。
//   如果剩余时间不够,停止。留 10% safety margin。
// =============================================================================

void iterative_deepening(int& best_x, int& best_y, double time_limit_sec) {
    ss.start      = std::chrono::steady_clock::now();
    ss.time_limit = time_limit_sec;
    ss.timeout    = false;
    ss.nodes      = 0;
    tt_clear();
    zobrist_init();

    best_x = -1;
    best_y = -1;

    constexpr int MAX_DEPTH = 64;
    for (int depth = 1; depth <= MAX_DEPTH; depth++) {
        auto layer_start = std::chrono::steady_clock::now();

        int score = negascout(depth, -INF, INF, 1);

        if (ss.timeout) break;   // 这一层没搜完,丢弃

        // 从 TT 拿 root 局面的 best move
        TTEntry root;
        if (tt_probe(zobrist_hash, root) && root.best_x >= 0) {
            best_x = root.best_x;
            best_y = root.best_y;
        }

        auto now = std::chrono::steady_clock::now();
        double layer_time    = std::chrono::duration<double>(now - layer_start).count();
        double total_elapsed = std::chrono::duration<double>(now - ss.start).count();

        // 估计下一层耗时,不够就停(EBF 经验取 4)
        if (total_elapsed + layer_time * 4.0 > time_limit_sec * 0.9) break;

        // 找到必胜/必败也停
        if (std::abs(score) >= MATE - 100) break;
    }
}


// =============================================================================
// 第 6 部分:对外接口 decide()
//
// 与主版本 search 区块的对外接口完全一致:void decide(int& nx, int& ny)
// =============================================================================

void decide(int& new_x, int& new_y) {
    iterative_deepening(new_x, new_y, 1.0);   // 1 秒限时

    // 兜底:IDS 没出结果(极端情况)→ 退化到一层贪心
    if (new_x < 0) {
        int candX[SIZE * SIZE], candY[SIZE * SIZE];
        int n = genCandidates(candX, candY);
        new_x = candX[0]; new_y = candY[0];
        int best = -1;
        for (int i = 0; i < n; i++) {
            int s = scorePosition(candX[i], candY[i]);
            if (s > best) { best = s; new_x = candX[i]; new_y = candY[i]; }
        }
    }
}


// =============================================================================
// 第 7 部分:standalone stub + main(整合到主版本时这部分整体删掉)
// =============================================================================

#ifdef SEARCH_REFERENCE_STANDALONE

// 简化版 evaluator(只为本文件能跑;实际由吴轲凡提供)
int scorePosition(int x, int y) {
    static const int dx[] = {0, 1, 1,  1};
    static const int dy[] = {1, 0, 1, -1};
    int total = 0;
    int my_table[]  = {0, 100, 1000, 10000, 20000, 100000};
    int opp_table[] = {0, 100, 1000, 10000, 20000,  50000};
    for (int d = 0; d < 4; d++) {
        int my = 1, opp = 1;
        for (int k = 1; k < 5; k++) {
            int nx = x + dx[d] * k, ny = y + dy[d] * k;
            if (nx < 0 || nx >= SIZE || ny < 0 || ny >= SIZE) break;
            if (board[nx][ny] == 1) my++; else break;
        }
        for (int k = 1; k < 5; k++) {
            int nx = x - dx[d] * k, ny = y - dy[d] * k;
            if (nx < 0 || nx >= SIZE || ny < 0 || ny >= SIZE) break;
            if (board[nx][ny] == 1) my++; else break;
        }
        for (int k = 1; k < 5; k++) {
            int nx = x + dx[d] * k, ny = y + dy[d] * k;
            if (nx < 0 || nx >= SIZE || ny < 0 || ny >= SIZE) break;
            if (board[nx][ny] == -1) opp++; else break;
        }
        for (int k = 1; k < 5; k++) {
            int nx = x - dx[d] * k, ny = y - dy[d] * k;
            if (nx < 0 || nx >= SIZE || ny < 0 || ny >= SIZE) break;
            if (board[nx][ny] == -1) opp++; else break;
        }
        if (my  > 5) my  = 5;
        if (opp > 5) opp = 5;
        total += my_table[my] + opp_table[opp];
    }
    return total;
}

// 简化版 candidates(只考虑已有棋子周围 2 格;实际由王承琪提供)
int genCandidates(int outX[], int outY[]) {
    bool mark[SIZE][SIZE] = {{false}};
    int  n = 0;
    bool any = false;
    for (int x = 0; x < SIZE; x++)
        for (int y = 0; y < SIZE; y++)
            if (board[x][y] != 0) {
                any = true;
                for (int dx = -2; dx <= 2; dx++)
                    for (int dy = -2; dy <= 2; dy++) {
                        int nx = x + dx, ny = y + dy;
                        if (nx < 0 || nx >= SIZE || ny < 0 || ny >= SIZE) continue;
                        if (board[nx][ny] != 0) continue;
                        if (mark[nx][ny]) continue;
                        mark[nx][ny] = true;
                        outX[n] = nx; outY[n] = ny; n++;
                    }
            }
    if (!any) { outX[0] = SIZE / 2; outY[0] = SIZE / 2; return 1; }
    return n;
}

int main() {
    int nx, ny;

    // 测试 1:空局 → 应该下天元附近
    decide(nx, ny);
    std::printf("[test1] empty board: move=(%d,%d), nodes=%lld\n", nx, ny, ss.nodes);

    // 测试 2:本方三连 → 应该扩成活四 / 冲四
    std::memset(board, 0, sizeof(board));
    board[7][7] = 1; board[7][8] = 1; board[7][9] = 1;
    decide(nx, ny);
    std::printf("[test2] my 3-in-row: move=(%d,%d), nodes=%lld\n", nx, ny, ss.nodes);

    // 测试 3:对方四连 → 必须堵
    std::memset(board, 0, sizeof(board));
    board[7][7] = -1; board[7][8] = -1; board[7][9] = -1; board[7][10] = -1;
    decide(nx, ny);
    std::printf("[test3] opp 4-in-row: move=(%d,%d), nodes=%lld\n", nx, ny, ss.nodes);

    return 0;
}

#endif  // SEARCH_REFERENCE_STANDALONE
