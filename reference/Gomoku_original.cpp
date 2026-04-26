#include <iostream>
#include <string>
#include <ctime>
#include <cstdlib>
#include <cstdio>
using namespace std;

const int SIZE = 15;
int board[SIZE][SIZE] = {0}; // 本方1，对方-1，空白0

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
    // 4 个方向
    int dx[4] = {0, 1, 1, 1};
    int dy[4] = {1, 0, 1, -1};

    int totalScore = 0;
    // 分数权重机制：
    int myScore[6] = {0, 100, 1000, 10000, 20000, 100000};
    int oppScore[6] = {0, 100, 1000, 10000, 20000, 50000};

    for (int d = 0; d < 4; d++)
    {
        // ---- 算进攻（我方连子）----
        int myLine = 1 + countInDirection(x, y, dx[d], dy[d], 1) + countInDirection(x, y, -dx[d], -dy[d], 1);
        // TODO: 把 myLine 转成一个分数，累加到 totalScore
        if (myLine >= 5)
            myLine = 5;
        totalScore += myScore[myLine];
        // ---- 算防守（对方连子）----
        int oppLine = 1 + countInDirection(x, y, dx[d], dy[d], -1) + countInDirection(x, y, -dx[d], -dy[d], -1);
        // TODO: 把 oppLine 转成一个分数，累加到 totalScore
        if (oppLine >= 5)
            oppLine = 5;
        totalScore += oppScore[oppLine];
    }

    return totalScore;
}

int main()
{
    int x, y, n;
    // 恢复目前的棋盘信息
    cin >> n;
    for (int i = 0; i < n - 1; i++)
    {
        cin >> x >> y;
        if (x != -1)
            board[x][y] = -1; // 对方
        cin >> x >> y;
        if (x != -1)
            board[x][y] = 1; // 我方
    }
    cin >> x >> y;
    if (x != -1)
        board[x][y] = -1; // 对方

    // 此时board[][]里存储的就是当前棋盘的所有棋子信息,x和y存的是对方最近一步下的棋

    /************************************************************************************/
    /***********在下面填充你的代码，决策结果（本方将落子的位置）存入new_x和new_y中****************/
    // 下面仅为随机策略的示例代码，可删除
    int new_x, new_y;
    if (x == -1 && n == 1)
    {
        new_x = 7;
        new_y = 7;
    }
    else if (x != -1 && n == 1)
    {
        new_x = -1;
        new_y = -1;
    }
    else
    {
        int best_x = 1;
        int best_y = 1;
        int curScore = 0;
        int maxScore = -1;
        for (int i = 0; i < SIZE; i++)
        {
            for (int j = 0; j < SIZE; j++)
            {
                if(board[i][j]!=0)continue;
                curScore = scorePosition(i, j);
                if (curScore > maxScore)
                {
                    maxScore = curScore;
                    best_x = i;
                    best_y = j;
                }
            }
        }
        new_x = best_x;
        new_y = best_y;
    }

    /***********在上方填充你的代码，决策结果（本方将落子的位置）存入new_x和new_y中****************/
    /************************************************************************************/

    // 向平台输出决策结果
    printf("%d %d\n", new_x, new_y);
    return 0;
}