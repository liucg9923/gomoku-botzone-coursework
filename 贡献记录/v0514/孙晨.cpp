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

int scorePosition(int x, int y)
{
    int dx[4] = {0, 1, 1, 1};
    int dy[4] = {1, 0, 1, -1};

    int totalScore = 0;
    int myScore[6]  = {0, 100, 1000, 10000, 20000, 100000};
    int oppScore[6] = {0, 100, 1000, 10000, 20000,  50000};

    for (int d = 0; d < 4; d++)
    {
        int myLine = 1
            + countInDirection(x, y,  dx[d],  dy[d], 1)
            + countInDirection(x, y, -dx[d], -dy[d], 1);
        if (myLine >= 5) myLine = 5;
        totalScore += myScore[myLine];

        int oppLine = 1
            + countInDirection(x, y,  dx[d],  dy[d], -1)
            + countInDirection(x, y, -dx[d], -dy[d], -1);
        if (oppLine >= 5) oppLine = 5;
        totalScore += oppScore[oppLine];
    }

    return totalScore;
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

int genCandidates(int outX[], int outY[])
{
    int cnt = 0;
    for (int i = 0; i < SIZE; i++) {
        for (int j = 0; j < SIZE; j++) {
            if (board[i][j] == 0) {
                outX[cnt] = i;
                outY[cnt] = j;
                cnt++;
            }
        }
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

void decide(int& new_x, int& new_y)
{
    int candX[SIZE * SIZE], candY[SIZE * SIZE];
    int n = genCandidates(candX, candY);

    int best_x = candX[0], best_y = candY[0];
    int maxScore = -1;
    for (int i = 0; i < n; i++) {
        int s = scorePosition(candX[i], candY[i]);
        if (s > maxScore) {
            maxScore = s;
            best_x = candX[i];
            best_y = candY[i];
        }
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

