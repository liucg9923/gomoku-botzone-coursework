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

int main()
{
    int x, y, n;
    // 恢复目前的棋盘信息
    cin >> n;
    for (int i = 0; i < n - 1; i++) {
        cin >> x >> y;
        if (x != -1) board[x][y] = -1; // 对方
        cin >> x >> y;
        if (x != -1) board[x][y] =  1; // 我方
    }
    cin >> x >> y;
    if (x != -1) board[x][y] = -1;     // 对方最近一步

    int new_x, new_y;
    if (x == -1 && n == 1) {
        // 我方先手第一步：默认下天元
        new_x = 7;
        new_y = 7;
    } else if (x != -1 && n == 1) {
        // 我方后手第一步：一手交换决策点（默认换手）
        new_x = -1;
        new_y = -1;
    } else {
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
