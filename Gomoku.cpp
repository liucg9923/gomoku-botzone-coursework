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

// ----------------------------------------------------------------
// 【临时占位 · 测试用】局面评估函数
// 真实版本应由 evaluator 区块（吴轲凡）提供，例如:
//     int evaluateBoardForSide(int side);   // side: 1 我方 / -1 对方
//
// 当前 scorePosition() 只评估"空位价值"，不能直接当局面评估用。
// 这里写一个简易版本：扫描已落子，按"同色连子长度"算威胁分。
// 返回值：正数对我方有利，负数对对方有利。
// 待 search 算法跑通后，跟吴轲凡协商把这个函数搬到 evaluator 区块。
// ----------------------------------------------------------------
int evaluateBoard() {
    static const int dx[4] = {0, 1, 1, 1};
    static const int dy[4] = {1, 0, 1, -1};
    static const int weight[6] = {0, 1, 10, 100, 1000, 100000};

    int myScore = 0, oppScore = 0;

    for (int i = 0; i < SIZE; i++) {
        for (int j = 0; j < SIZE; j++) {
            if (board[i][j] == 0) continue;
            int color = board[i][j];

            // 只在每条同色线段的"起点"算（前一格不同色），避免重复计数
            for (int d = 0; d < 4; d++) {
                int px = i - dx[d], py = j - dy[d];
                bool isStart = !(px >= 0 && px < SIZE && py >= 0 && py < SIZE
                                 && board[px][py] == color);
                if (!isStart) continue;

                // 数这条线上有多少连续同色
                int len = 1;
                int nx = i + dx[d], ny = j + dy[d];
                while (nx >= 0 && nx < SIZE && ny >= 0 && ny < SIZE
                       && board[nx][ny] == color) {
                    len++;
                    nx += dx[d];
                    ny += dy[d];
                }

                int w = weight[len > 5 ? 5 : len];
                if (color == 1) myScore += w;
                else oppScore += w;
            }
        }
    }

    return myScore - oppScore;  // 正值 = 我方占优
}

int minimax(int depth, bool isMaxLayer)
{
    // 基线情况：到达搜索深度上限，或者游戏已经结束
    if(depth==0)
    {
        return evaluateBoard() ;
    }
              // 叶子直接返回评估分
    
     int candX[SIZE * SIZE], candY[SIZE * SIZE];
    int n = genCandidates(candX, candY);
    
    if(isMaxLayer) // 我方层：找最大
    {
         int bestScore = -INF;
        for(int i=0;i<n;i++)
        {
            int x=candX[i];
            int y=candY[i];
            board[x][y]=1;
            int score =minimax(depth-1,false);
            board[x][y]=0;
            bestScore=max(bestScore,score);
        }
        return bestScore;
    }                 
       
    else                             // 对方层：找最小
        {
            int worstScore = INF;
            for(int i=0;i<n;i++)
            {
                int x=candX[i];
                int y=candY[i];
                board[x][y]=-1;
                int score = minimax(depth-1,true);
                board[x][y]=0;
                worstScore=min(worstScore,score);
            }
            return worstScore;
        }
}

void decide(int& new_x, int& new_y)
{
    int candX[SIZE * SIZE], candY[SIZE * SIZE];
    int n = genCandidates(candX, candY);

    int best_x = candX[0], best_y = candY[0];
    int bestScore = -INF;

    int maxDepth = 2;

    for(int i=0;i<n;i++)
    {
        int x=candX[i];
        int y=candY[i];
        
        board[x][y]=1;
        
        int score = minimax(maxDepth-1,false);

        board[x][y]=0;
        
        if(bestScore<score)
        {
            best_x=x;
            best_y=y;
            bestScore=score;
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

