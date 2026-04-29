#include <iostream>
#include <string>
#include <ctime>
#include <cstdlib>
#include <cstdio>
using namespace std;

const int SIZE = 15;
int board[SIZE][SIZE] = { 0 }; // 本方1，对方-1，空白0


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

// 新增：精确识别棋型(单子,活二,眠二,活三，眠三，冲四，活四）
// 返回值：0=单子 1=眠二 2=活二 3=眠三 4=活三 5=眠四 6=活四 7=五连
int getPattern(int x, int y, int dx, int dy, int color)
{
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

int scorePosition(int x, int y)
{
    int dx[4] = { 0, 1, 1, 1 };
    int dy[4] = { 1, 0, 1, -1 };

    int totalScore = 0;
    int myScore[8] = { 1, 5, 30, 90, 900, 900,90000,100000 };
    int oppScore[8] = { 1, 4, 25, 80, 800, 900,90000,100000 };
    //0=单子 1=眠二 2=活二 3=眠三 4=活三 5=眠四 6=活四 7=五连
    if (board[x][y] != 0) return 0;
    //非空再判分
    int my_live3 = 0,my_mian4 = 0, my_live4 = 0;
    int opp_live3 = 0,opp_mian4 = 0, opp_live4 = 0;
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
    if (my_live3>=1 && my_mian4>=1)totalScore += 80000;// 四三胜
    if (my_live3 >= 2)totalScore += 80000;// 双活三/VCT
    //组合进攻
    if (opp_live4 >= 2)totalScore += 99900;//双活四/VCF
    if (opp_mian4 >= 2)totalScore += 90000;// 双冲四
    if (opp_live3 >= 1 && opp_mian4 >= 1)totalScore += 80000;// 四三胜
    if (opp_live3 >= 2)totalScore += 80000;// 双活三/VCT
    //组合防守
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

int main()
{
    int x, y, n;
    // 恢复目前的棋盘信息
    cin >> n;
    for (int i = 0; i < n - 1; i++) {
        cin >> x >> y;
        if (x != -1) board[x][y] = -1; // 对方
        cin >> x >> y;
        if (x != -1) board[x][y] = 1; // 我方
    }
    cin >> x >> y;
    if (x != -1) board[x][y] = -1;     // 对方最近一步

    int new_x, new_y;
    if (x == -1 && n == 1) {
        // 我方先手第一步：默认下天元
        new_x = 7;
        new_y = 7;
    }
    else if (x != -1 && n == 1) {
        // 我方后手第一步：一手交换决策点（默认换手）
        new_x = -1;
        new_y = -1;
    }
    else {
        // 调用搜索模块决策
        decide(new_x, new_y);
    }

    // 向平台输出决策结果
    printf("%d %d\n", new_x, new_y);
    return 0;
}

// ============================================================
// end region: main_strategy
// ============================================================
