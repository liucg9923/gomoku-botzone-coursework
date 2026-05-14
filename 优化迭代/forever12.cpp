#include <iostream>
#include <string>
#include <ctime>
#include <cstdlib>
#include <cstdio>
using namespace std;

const int SIZE = 15;
int board[SIZE][SIZE] = {0}; // 本方1，对方-1，空白0


// ============================================================
// region: evaluator        负责人: 吴轲凡
// ------------------------------------------------------------
// 模块职责：给定一个落子位置 (x, y)，返回该位置的评估分数
// 优化方向：
//   - 精确棋型识别：活三、眠三、冲四、活四、双活三、VCF
//   - 区分进攻分与防守分的权重
//   - 考虑棋型组合（双三、四三等组合杀）
// 对外接口：int scorePosition(int x, int y);
// 注意：本区块只能由 A 修改；如需新增辅助函数，请放在本区块内。
// ============================================================

int countInDirection(int x, int y, int dx, int dy, int color)
{
    int Count = 0;
    int nx = x + dx;
    int ny = y + dy;
    while (nx >= 0 && nx < 15 && ny >= 0 && ny < 15 && (board[nx][ny] == color))
    {
        Count++;
        nx += dx;
        ny += dy;
    }
    return Count;
}

// 新增：判断一个点是否在棋盘内且为空
int isEmpty(int x, int y)
{
    return x >= 0 && x < 15 && y >= 0 && y < 15 && board[x][y] == 0;
}

//新增:识别跳活三,跳冲四
bool get7(int x, int y, int dx, int dy, int color, int p[7])
{
    int px[7] = { x - 3 * dx, x - 2 * dx, x - dx, x, x + dx, x + 2 * dx, x + 3 * dx };
    int py[7] = { y - 3 * dy, y - 2 * dy, y - dy, y, y + dy, y + 2 * dy, y + 3 * dy };
    for (int i = 0; i < 7; i++) 
    {
        if (px[i] < 0 || px[i] >= 15) return false;
        if (py[i] < 0 || py[i] >= 15) return false;
    }
    for (int i = 0; i < 7; i++) {
        p[i] = board[px[i]][py[i]];
    }
    p[3] = color;
    return true;
}

bool isJumpLive3(int x, int y, int dx, int dy, int color)
{
    int p[7];
    if (!get7(x, y, dx, dy, color, p)) return false;
    int me = color;
    bool a = (p[0] == 0 && p[1] == me && p[2] == 0 && p[3] == me && p[4] == me && p[5] == 0);
    bool b = (p[1] == 0 && p[2] == me && p[3] == me && p[4] == 0 && p[5] == me && p[6] == 0);
    return a || b;
}

bool isJumpChong4(int x, int y, int dx, int dy, int color)
{
    int p[7];
    if (!get7(x, y, dx, dy, color, p)) return false;
    int me = color;
    int op = -me;
    bool a = (p[0] == op && p[1] == me && p[2] == me && p[3] == me && p[4] == 0 && p[5] == me);
    bool b = (p[1] == me && p[2] == 0 && p[3] == me && p[4] == me && p[5] == me && p[6] == op);
    return a || b;
}

// 新增：精确识别棋型(单子,活二,眠二,活三，眠三，冲四，活四）
// 返回值：0=单子 1=眠二 2=活二 3=眠三 4=活三 5=眠四 6=活四 7=五连
int getPattern(int x, int y, int dx, int dy, int color)
{
    if (isJumpLive3(x, y, dx, dy, color))  return 4;
    if (isJumpChong4(x, y, dx, dy, color)) return 5;
    int forward = countInDirection(x, y, dx, dy, color);
    int backward = countInDirection(x, y, -dx, -dy, color);
    int total = 1 + forward + backward;
    //统计棋子数量
    int forwardx = x + (forward + 1) * dx;
    int forwardy = y + (forward + 1) * dy;
    int backwardx = x - (backward + 1) * dx;
    int backwardy = y - (backward + 1) * dy;
    //求边界下一位棋子坐标
    int forwardempty = isEmpty(forwardx, forwardy);
    int backwardempty = isEmpty(backwardx, backwardy);
    //判断边界下一位棋子性质
    if (total >= 5) return 7;//五连
    if (total == 4) return (forwardempty && backwardempty) ? 6 : 5;//活四\冲四
    if (total == 3) return (forwardempty && backwardempty) ? 4 : 3;//活三\冲三
    if (total == 2) return (forwardempty && backwardempty) ? 2 : 1;//活二\冲二
    return 0;//单子
}

//新增:识别点当前最强棋形等级
int detectThreatLevel(int x, int y, int color)
{
    if (!isEmpty(x, y)) return -1; //若非空返回-1
    int maxLevel = 0;
    int dx[4] = { 0, 1, 1, 1 };
    int dy[4] = { 1, 0, 1, -1 };
    for (int d = 0; d < 4; d++)
    {
        int level = getPattern(x, y, dx[d], dy[d], color);
        if (level > maxLevel)maxLevel = level;
    }
    return maxLevel;
}

int scorePosition(int x, int y)
{
    int dx[4] = { 0, 1, 1, 1 };
    int dy[4] = { 1, 0, 1, -1 };

    int totalScore = 0;
    int myScore[8] = { 1, 10, 50, 150, 900, 900,90000,100000 };
    int oppScore[8] = { 1, 5, 25, 80, 800, 900,90000,100000 };
    //0=单子 1=眠二 2=活二 3=眠三 4=活三 5=眠四 6=活四 7=五连
    if (board[x][y] != 0) return 0;
    //非空再判分
    int my_live3 = 0, my_mian4 = 0, my_live4 = 0;
    int opp_live3 = 0, opp_mian4 = 0, opp_live4 = 0;
    //记录组合
    for (int d = 0; d < 4; d++)
    {
        int patMe = getPattern(x, y, dx[d], dy[d], 1);
        totalScore += myScore[patMe];
        if (patMe == 4) my_live3++;
        if (patMe == 5) my_mian4++;
        if (patMe == 6) my_live4++;

        int patOpp = getPattern(x, y, dx[d], dy[d], -1);
        totalScore += oppScore[patOpp];
        if (patOpp == 4) opp_live3++;
        if (patOpp == 5) opp_mian4++;
        if (patOpp == 6) opp_live4++;
    }

    if (my_live4 >= 2)totalScore += 99900;//双活四/VCF
    if (my_mian4 >= 2)totalScore += 90000;// 双冲四
    if (my_live3 >= 1 && my_mian4 >= 1)totalScore += 80000;// 四三胜
    if (my_live3 >= 2)totalScore += 80000;// 双活三/VCT
    //组合进攻
    if (opp_live4 >= 2)totalScore += 99900;//双活四/VCF
    if (opp_mian4 >= 2)totalScore += 90000;// 双冲四
    if (opp_live3 >= 1 && opp_mian4 >= 1)totalScore += 80000;// 四三胜
    if (opp_live3 >= 2)totalScore += 80000;// 双活三/VCT
    //组合防守
    return totalScore;
}

//新增:整盘棋优劣评估,返回当前局面分数(正数则优,负数则劣)
int evaluateBoardForSide(int side)
{
    bool visited[SIZE][SIZE][4] = { false };
    int myScore = 0;
    int oppScore = 0;
    int dx[4] = { 0, 1, 1, 1 };
    int dy[4] = { 1, 0, 1, -1 };
    int my[8] = { 1, 10, 50, 150, 900, 900,90000,100000 };
    int opp[8] = { 1, 5, 25, 80, 800, 900,90000,100000 };
    for (int x = 0; x < 15; x++)
    {
        for (int y = 0; y < 15; y++)
        {
            if (board[x][y] == 0)continue;
            int color = board[x][y];
            for (int d = 0; d < 4; d++)
            {
                if (visited[x][y][d]) continue;
                int pattern = getPattern(x, y, dx[d], dy[d], color);
                // FIX: 按棋子颜色分类（不是按 side），保证对称性
                if (color == 1) myScore += my[pattern];
                else            oppScore += opp[pattern];
                int nx = x, ny = y;
                while (nx >= 0 && nx < 15 && ny >= 0 && ny < 15 && board[nx][ny] == color) {
                    visited[nx][ny][d] = true;
                    nx += dx[d];
                    ny += dy[d];
                }
            }
        }
    }
    // FIX: 乘以 side 让 side=1 / side=-1 返回相反符号
    return (myScore - oppScore) * side;
}

// ============================================================
// end region: evaluator
// ============================================================



// ============================================================
// region: candidates       负责人: 王承琪
// ------------------------------------------------------------
// 模块职责：返回当前需要考虑的候选落子位置列表
// 优化方向：
//   - 只搜索已有棋子周围 2 格内的空位（搜索空间可从 225 降到 30 左右）
//   - 候选点按价值粗排序，提高 alpha-beta 剪枝效率
//   - 增量维护候选集（每下一子只更新受影响的格子）
// 对外接口：int genCandidates(int outX[], int outY[]);  返回候选数量
// 默认实现：遍历整个棋盘，返回所有空位（性能差但功能正确）。
// ============================================================
//5.14消除编译警告

//候选点结构体 
// 5.14typedef struct 改为 struct
struct Value {
    int x;
    int y;
    int score;
};

// 搜索已有棋子周围2格的空位，并按分数排序
//5.14在 genCandidates 内部，把 SCORE 调用改成 scorePosition
int genCandidates(int outX[], int outY[]) {
    int cnt = 0;
    bool added[SIZE][SIZE] = {};
    Value candidates[SIZE * SIZE];

    for (int i = 0; i < SIZE; i++) {
        for (int j = 0; j < SIZE; j++) {
            if (board[i][j] != 0) {
                for (int dx = -2; dx <= 2; dx++) {
                    for (int dy = -2; dy <= 2; dy++) {
                        if (dx == 0 && dy == 0)
                            continue;
                        int x = i + dx;
                        int y = j + dy;
                        if (x >= 0 && x < SIZE && y >= 0 && y < SIZE
                            && board[x][y] == 0 && !added[x][y])
                        {
                            added[x][y] = true;
                            candidates[cnt].x = x;
                            candidates[cnt].y = y;
                            candidates[cnt].score = scorePosition(x, y);
                            cnt++;
                        }
                    }
                }
            }
        }
    }

   //5.14  选择排序：N=20~50 时比 qsort 更快
    for (int i = 0; i < cnt - 1; i++) {
        int best = i;
        for (int j = i + 1; j < cnt; j++)
            if (candidates[j].score > candidates[best].score)
                best = j;
        if (best != i) {
            Value tmp = candidates[i];
            candidates[i] = candidates[best];
            candidates[best] = tmp;
        }
    }

    // 输出结果
    for (int i = 0; i < cnt; i++) {
        outX[i] = candidates[i].x;
        outY[i] = candidates[i].y;
    }

    return cnt;
}


// ============================================================
// end region: candidates
// ============================================================



// ============================================================
// region: search           负责人: 刘承庚
// ------------------------------------------------------------
// 模块职责：基于当前棋盘，决定本方应该下哪
// 优化方向：
//   - 极小极大搜索 + alpha-beta 剪枝
//   - 迭代加深，配合卡时（见 main_strategy 区块）
//   - 置换表 / Killer Move
//   - 搜索时调用 evaluator 的 scorePosition 评估、调用 candidates 取走法
// 对外接口：void decide(int& new_x, int& new_y);
// 默认实现：一层贪心，选评分最高的候选位置。
// ============================================================
#define INF 0x3f3f3f3f
#define WIN_SCORE 1000000

// forever12 = forever9 (PV-first + Killer + History) + 复活 Transposition Table
//
// 复活动机:
// - forever2/3 的 TT 失败假设: evaluator 饱和场景下 TT 命中"过早 cutoff", 选错走法
// - 现在 forever9 已经有 PV+Killer+History 三件套, search 序更稳, TT entry 质量更高
// - 若 TT 仍负收益, 证明假设成立 → 评估饱和是真实瓶颈, 算法层面已封顶
// - 若 TT 正收益, 是真正的新进展
//
// TT 设计:
// - 64-bit Zobrist hash, 每 (位置, 颜色) 一个随机 ull, 增量 toggle
// - sidedHash(side): side=-1 时 XOR zobrist_side (forever3 修复)
// - TT 大小 2^20 = 1M entries (24MB)
// - 三种 flag: EXACT / LOWER / UPPER
// - 每次 decide 清空 TT (不跨决策)
//
// 参考: Zobrist (1970); Plaat (1996); Chess Programming Wiki TT side-to-move

// forever9 基础参考: Schaeffer (1989) The History Heuristic and Alpha-Beta Search Enhancements
const double TIME_BUDGET = 0.60;
clock_t g_searchStart;
inline bool timeUp() {
    return (double)(clock() - g_searchStart) / CLOCKS_PER_SEC > TIME_BUDGET;
}

// ============================================================
// forever12: Zobrist hashing + Transposition Table
// ============================================================
unsigned long long zobrist[SIZE][SIZE][2];   // [x][y][color: 0=本方+1, 1=对方-1]
unsigned long long zobrist_side;             // 轮到对方时 XOR
unsigned long long g_hash = 0;

inline int colorIdx(int c) { return c == 1 ? 0 : 1; }

void initZobrist() {
    static bool init = false;
    if (init) return; init = true;
    srand(20260517);
    for (int x = 0; x < SIZE; x++)
        for (int y = 0; y < SIZE; y++)
            for (int c = 0; c < 2; c++) {
                unsigned long long h = 0;
                for (int k = 0; k < 4; k++) h = (h << 16) ^ (unsigned long long)(rand() & 0xFFFF);
                zobrist[x][y][c] = h;
            }
    unsigned long long h = 0;
    for (int k = 0; k < 4; k++) h = (h << 16) ^ (unsigned long long)(rand() & 0xFFFF);
    zobrist_side = h;
}

void recomputeHash() {
    g_hash = 0;
    for (int x = 0; x < SIZE; x++)
        for (int y = 0; y < SIZE; y++)
            if (board[x][y] != 0)
                g_hash ^= zobrist[x][y][colorIdx(board[x][y])];
}

inline void hashToggle(int x, int y, int color) {
    g_hash ^= zobrist[x][y][colorIdx(color)];
}

inline unsigned long long sidedHash(int side) {
    return side == 1 ? g_hash : (g_hash ^ zobrist_side);
}

const int TT_SIZE = 1 << 20;
const int TT_MASK = TT_SIZE - 1;
struct TTEntry {
    unsigned long long key;
    int score;
    int depth;
    unsigned char flag;   // 0=空 1=EXACT 2=LOWER 3=UPPER
};
TTEntry tt[TT_SIZE];

void clearTT() {
    for (int i = 0; i < TT_SIZE; i++) tt[i].flag = 0;
}

bool ttProbe(unsigned long long key, int depth, int alpha, int beta, int& outScore) {
    TTEntry& e = tt[key & TT_MASK];
    if (e.flag == 0 || e.key != key) return false;
    if (e.depth < depth) return false;
    if (e.flag == 1) { outScore = e.score; return true; }
    if (e.flag == 2 && e.score >= beta)  { outScore = e.score; return true; }
    if (e.flag == 3 && e.score <= alpha) { outScore = e.score; return true; }
    return false;
}

void ttStore(unsigned long long key, int depth, int score, int origAlpha, int beta) {
    TTEntry& e = tt[key & TT_MASK];
    e.key = key; e.score = score; e.depth = depth;
    if (score <= origAlpha)      e.flag = 3;
    else if (score >= beta)      e.flag = 2;
    else                          e.flag = 1;
}

// forever8: Killer Move 表
// killer[d][0], killer[d][1] 是深度 d 最近两个引发 β-cutoff 的走法
const int KILLER_MAX_DEPTH = 16;
int killer_x[KILLER_MAX_DEPTH + 1][2];
int killer_y[KILLER_MAX_DEPTH + 1][2];

// forever9: History Heuristic 表
// history[x][y] 累积该位置历史上引发的 β-cutoff 价值
int history[SIZE][SIZE];

inline void resetKillers() {
    for (int d = 0; d <= KILLER_MAX_DEPTH; d++) {
        killer_x[d][0] = killer_y[d][0] = -1;
        killer_x[d][1] = killer_y[d][1] = -1;
    }
}

inline void resetHistory() {
    for (int x = 0; x < SIZE; x++)
        for (int y = 0; y < SIZE; y++)
            history[x][y] = 0;
}

inline void updateKiller(int depth, int x, int y) {
    if (depth < 0 || depth > KILLER_MAX_DEPTH) return;
    // 已经是第一个 killer 则不动
    if (killer_x[depth][0] == x && killer_y[depth][0] == y) return;
    // 把旧 killer[0] 挤到 killer[1], 新 killer 占 killer[0]
    killer_x[depth][1] = killer_x[depth][0];
    killer_y[depth][1] = killer_y[depth][0];
    killer_x[depth][0] = x;
    killer_y[depth][0] = y;
}

inline void updateHistory(int depth, int x, int y) {
    // depth² 加权: 越深的 cutoff 越有价值 (因为更难拿到, 信息含量更高)
    history[x][y] += depth * depth;
}

int negamax(int depth, int alpha, int beta, int side)
{
    // 时间到了立即返回当前评估（不再展开新节点）
    if (timeUp()) return evaluateBoardForSide(side);
    if (depth == 0) return evaluateBoardForSide(side);

    // forever12: TT probe (sidedHash 区分轮次)
    int origAlpha = alpha;
    int ttScore;
    if (ttProbe(sidedHash(side), depth, alpha, beta, ttScore)) return ttScore;

    int candX[SIZE * SIZE], candY[SIZE * SIZE];
    int n = genCandidates(candX, candY);
    if (n == 0) return evaluateBoardForSide(side);

    // forever8: 把 killer 走法 (若在候选内) 重排到 order 首部
    int orderX[SIZE * SIZE], orderY[SIZE * SIZE];
    int m = 0;
    int safeDepth = (depth >= 0 && depth <= KILLER_MAX_DEPTH) ? depth : 0;
    for (int k = 0; k < 2; k++) {
        int kx = killer_x[safeDepth][k], ky = killer_y[safeDepth][k];
        if (kx < 0) continue;
        // 验证 killer 仍在当前候选列表中
        for (int i = 0; i < n; i++) {
            if (candX[i] == kx && candY[i] == ky) {
                // 检查没在 order 里 (避免 killer[0]==killer[1] 时重复)
                bool dup = false;
                for (int j = 0; j < m; j++) {
                    if (orderX[j] == kx && orderY[j] == ky) { dup = true; break; }
                }
                if (!dup) { orderX[m] = kx; orderY[m] = ky; m++; }
                break;
            }
        }
    }
    // 把剩余候选追加。forever9: 这部分按 history 降序排
    // 先收集非 killer 的 candidates 到临时数组, 再按 history 排序
    int restX[SIZE * SIZE], restY[SIZE * SIZE], restCnt = 0;
    for (int i = 0; i < n; i++) {
        bool isKiller = false;
        for (int j = 0; j < m; j++) {
            if (orderX[j] == candX[i] && orderY[j] == candY[i]) { isKiller = true; break; }
        }
        if (!isKiller) { restX[restCnt] = candX[i]; restY[restCnt] = candY[i]; restCnt++; }
    }
    // forever9: 按 history 降序选择排序 (selection sort: N=20~40 时比快排快)
    // 注意: 同分时保持 genCandidates 的原顺序 (即 scorePosition 顺序), 满足"双重排序"
    for (int i = 0; i < restCnt - 1; i++) {
        int best = i;
        for (int j = i + 1; j < restCnt; j++) {
            if (history[restX[j]][restY[j]] > history[restX[best]][restY[best]]) {
                best = j;
            }
        }
        if (best != i) {
            int tx = restX[i], ty = restY[i];
            restX[i] = restX[best]; restY[i] = restY[best];
            restX[best] = tx; restY[best] = ty;
        }
    }
    // 把排好序的非 killer 走法追加到 order
    for (int i = 0; i < restCnt; i++) {
        orderX[m] = restX[i]; orderY[m] = restY[i]; m++;
    }

    int bestScore = -INF;
    for (int i = 0; i < m; i++) {
        if (timeUp()) break;   // 内层也检查，更敏感

        int x = orderX[i], y = orderY[i];
        board[x][y] = side;
        hashToggle(x, y, side);   // forever12: 增量 hash

        // 终局快速返回：当前落子即五连
        if (detectThreatLevel(x, y, side) == 7) {
            board[x][y] = 0;
            hashToggle(x, y, side);
            return WIN_SCORE - (16 - depth);
        }

        int score = -negamax(depth - 1, -beta, -alpha, -side);
        board[x][y] = 0;
        hashToggle(x, y, side);

        if (score > bestScore) bestScore = score;
        if (bestScore > alpha) alpha = bestScore;
        if (alpha >= beta) {
            // forever8: 引发 β-cutoff 的走法是好的 killer 候选
            updateKiller(depth, x, y);
            // forever9: 同样累积到 history table
            updateHistory(depth, x, y);
            break;
        }
    }
    // forever12: TT store
    ttStore(sidedHash(side), depth, bestScore, origAlpha, beta);
    return bestScore;
}

void decide(int& new_x, int& new_y)
{
    g_searchStart = clock();
    resetKillers();   // forever8: 每次决策前清空 killer 表, 防止跨回合残留
    resetHistory();   // forever9: 同样清空 history table
    // forever12: 初始化 Zobrist + 清空 TT + 重算 hash
    initZobrist();
    recomputeHash();
    clearTT();

    int candX[SIZE * SIZE], candY[SIZE * SIZE];
    int n = genCandidates(candX, candY);
    if (n == 0) { new_x = 7; new_y = 7; return; }

    // 兜底：第一个候选作为默认值，避免万一时间用尽都没确定 best
    int best_x = candX[0], best_y = candY[0];

    // forever7: PV-first 排序用的临时数组 (复用 candX/candY 的 n 个元素)
    // 第一次 ID 迭代时 pv_x=-1, 表示没有 PV, 按 genCandidates 原顺序搜。
    int pv_x = -1, pv_y = -1;
    int orderX[SIZE * SIZE], orderY[SIZE * SIZE];

    // 迭代加深：从 depth=2 起搜，每完整搜完一层就更新 best
    // 上限 14 层（实战不可能搜这么深，做兜底）
    const int MAX_DEPTH = 14;
    for (int depth = 2; depth <= MAX_DEPTH; depth++) {
        if (timeUp()) break;

        // forever7: 用 PV-first 顺序填 order 数组
        // - 若 pv 有效, 放 order[0], 其余按 genCandidates 原顺序往后排
        // - 若没有 pv (第一轮 ID), 等价于原顺序
        int m = 0;
        if (pv_x >= 0) {
            orderX[m] = pv_x; orderY[m] = pv_y; m++;
        }
        for (int i = 0; i < n; i++) {
            if (candX[i] == pv_x && candY[i] == pv_y) continue;
            orderX[m] = candX[i];
            orderY[m] = candY[i];
            m++;
        }

        int currentBest = -INF;
        int currentBestX = best_x, currentBestY = best_y;
        int alpha = -INF, beta = INF;
        bool completedThisDepth = true;

        for (int i = 0; i < m; i++) {
            if (timeUp()) { completedThisDepth = false; break; }

            int x = orderX[i], y = orderY[i];
            board[x][y] = 1;
            hashToggle(x, y, 1);   // forever12: 增量 hash

            int score;
            if (detectThreatLevel(x, y, 1) == 7) {
                // 顶层就找到必胜，立即采用并退出整个搜索
                board[x][y] = 0;
                hashToggle(x, y, 1);
                new_x = x; new_y = y;
                return;
            }
            score = -negamax(depth - 1, -beta, -alpha, -1);
            board[x][y] = 0;
            hashToggle(x, y, 1);

            if (score > currentBest) {
                currentBest = score;
                currentBestX = x;
                currentBestY = y;
                if (currentBest > alpha) alpha = currentBest;
            }
        }

        // 这一层完整搜完才更新 best（被时间打断的"半层"结果不可信）
        if (completedThisDepth && !timeUp()) {
            best_x = currentBestX;
            best_y = currentBestY;
            // forever7: 把这一层的 best 作为下一层的 PV head
            pv_x = currentBestX;
            pv_y = currentBestY;
        }

        // 找到必胜变化，无需继续深搜
        if (currentBest >= WIN_SCORE - 1000) break;
    }

    new_x = best_x;
    new_y = best_y;
}

// ============================================================
// end region: search
// ============================================================



// ============================================================
// region: main_strategy    负责人: 孙晨
// ------------------------------------------------------------
// 模块职责：IO 交互、开局策略、一手交换决策、卡时控制
// 优化方向：
//   - 开局库（前几步走经典开局，如花月、浦月）
//   - 一手交换决策（黑棋第一手后，白棋判断是否换手）
//   - 卡时机制：通过 clock() 监控，接近 0.95s 立即返回当前最优解
//     （配合 search 区块的迭代加深）
// 注意：本区块负责 main 函数与策略层；search 的内部实现归 B 管。
// ============================================================


clock_t startTime;

// 超时判断（0.95秒）
bool isTimeout() {
    return (double)(clock() - startTime) / CLOCKS_PER_SEC > 0.95;
}

// 优势点判断
bool isAdvantagePoint(int x, int y) {
    return (x >= 6 && x <= 8) && (y >= 6 && y <= 8);
}

// FIX (整合者临时调整): 吴轲凡 evaluator 已实现 detectThreatLevel，
// 这里删除孙晨自己的重复实现，避免重定义编译错误。
// PAT 枚举值同步到吴轲凡的（PAT_FIVE=7, PAT_LIVE_FOUR=6）。
#define PAT_FIVE        7   // 五连（吴轲凡 getPattern 返回 7）
#define PAT_LIVE_FOUR   6   // 活四（吴轲凡 getPattern 返回 6）
// detectThreatLevel 由 evaluator 区块（吴轲凡）提供，这里不再重复定义

// 判断决胜点，威胁点
bool fastCheck(int &outX, int &outY) {
     // 最高优先级：自己五连 > 对手五连 > 自己活四 > 对手活四
    int bestLevel = 0;
    int bestX = -1, bestY = -1;
    // 只遍历一次棋盘
    for (int i = 0; i < 15; ++i)
    {
        for (int j = 0; j < 15; ++j)
        {
            if (board[i][j] != 0) continue;
            // 我方威胁
            int me = detectThreatLevel(i, j, 1);
            // 对方威胁
            int op = detectThreatLevel(i, j, -1);
            // 自己五连：最高
            if (me == PAT_FIVE)
            {
                bestLevel = PAT_FIVE;
                bestX = i; bestY = j;
            }
            // 对手五连：第二
            else if (op == PAT_FIVE && bestLevel < PAT_FIVE)
            {
                bestLevel = PAT_FIVE;
                bestX = i; bestY = j;
            }
            // 自己活四：第三
            else if (me == PAT_LIVE_FOUR && bestLevel < PAT_LIVE_FOUR)
            {
                bestLevel = PAT_LIVE_FOUR;
                bestX = i; bestY = j;
            }
            // 对手活四：第四
            else if (op == PAT_LIVE_FOUR && bestLevel < PAT_LIVE_FOUR)
            {
                bestLevel = PAT_LIVE_FOUR;
                bestX = i; bestY = j;
            }
        }
    }
    if (bestLevel != 0)
    {
        outX = bestX;
        outY = bestY;
        return true;
    }
    return false;
}
int main()
{
    startTime = clock();

    int x, y, n;
    cin >> n;
    for (int i = 0; i < n-1; i++) {
        cin >> x >> y; if (x!=-1) board[x][y] = -1;
        cin >> x >> y; if (x!=-1) board[x][y] = 1;
    }
    cin >> x >> y;
    if (x != -1) board[x][y] = -1;

    int new_x, new_y;

    // 1. 先手第一步
    if (x == -1 && n == 1) {
        new_x = 3; new_y = 7;
    }

    // 2. 一手交换
    else if (x != -1 && n == 1) {
        if (isAdvantagePoint(x,y)) {
            new_x = -1; new_y = -1;
        } else {
            decide(new_x, new_y);
        }
    }

    // 3. 中盘 → 先做【前置急救检查】！！！
    else {
        //添加先后判断
        if (!fastCheck(new_x, new_y)) {
            decide(new_x, new_y);
        }
    }

    printf("%d %d\n", new_x, new_y);
    return 0;
}

// ============================================================
// end region: main_strategy
// ============================================================

