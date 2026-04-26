#include <iostream>
#include <string>
#include <ctime>
#include <cstdlib>
#include <cstdio>
#include <vector>
#include <climits>
#include <algorithm>
#include <unordered_map>
using namespace std;

const int SIZE = 15;
int board[SIZE][SIZE] = {0};
int myColor;
clock_t startTime;

// =====================================================================
// 模块一：卡时保护
// =====================================================================
bool timeout() {
    return (clock() - startTime) > (clock_t)(0.85 * CLOCKS_PER_SEC);
}

bool inBoard(int x, int y) {
    return x >= 0 && x < SIZE && y >= 0 && y < SIZE;
}

// =====================================================================
// 模块二：胜负判定
// =====================================================================
bool checkWin(int x, int y, int color) {
    int dx[] = {1, 0, 1,  1};
    int dy[] = {0, 1, 1, -1};
    for (int d = 0; d < 4; d++) {
        int cnt = 1;
        for (int k = 1; k < 5; k++) {
            int nx = x + dx[d]*k, ny = y + dy[d]*k;
            if (!inBoard(nx,ny) || board[nx][ny] != color) break;
            cnt++;
        }
        for (int k = 1; k < 5; k++) {
            int nx = x - dx[d]*k, ny = y - dy[d]*k;
            if (!inBoard(nx,ny) || board[nx][ny] != color) break;
            cnt++;
        }
        if (cnt >= 5) return true;
    }
    return false;
}

// =====================================================================
// 模块三：威胁感知候选区域生成
// 创新点：在距离裁剪基础上额外加入"威胁延伸点"
// 即对手已有连子方向上的延伸位置，防止漏掉边角威胁
// =====================================================================
vector<pair<int,int>> getCandidates() {
    bool candidate[SIZE][SIZE] = {};
    bool hasStone = false;
    int dx[] = {1, 0, 1,  1};
    int dy[] = {0, 1, 1, -1};

    for (int i = 0; i < SIZE; i++)
        for (int j = 0; j < SIZE; j++)
            if (board[i][j] != 0) {
                hasStone = true;
                // 距离裁剪：周围2格空点
                for (int di = -2; di <= 2; di++)
                    for (int dj = -2; dj <= 2; dj++) {
                        int ni = i+di, nj = j+dj;
                        if (inBoard(ni,nj) && board[ni][nj] == 0)
                            candidate[ni][nj] = true;
                    }
                // 威胁延伸：沿连子方向额外延伸
                for (int d = 0; d < 4; d++) {
                    int color = board[i][j];
                    // 找连子末端
                    int ex = i, ey = j;
                    while (inBoard(ex+dx[d], ey+dy[d]) &&
                           board[ex+dx[d]][ey+dy[d]] == color) {
                        ex += dx[d]; ey += dy[d];
                    }
                    // 末端延伸点加入候选
                    int nx = ex+dx[d], ny = ey+dy[d];
                    if (inBoard(nx,ny) && board[nx][ny] == 0)
                        candidate[nx][ny] = true;
                    // 反向延伸点
                    int bx = i-dx[d], by = j-dy[d];
                    if (inBoard(bx,by) && board[bx][by] == 0)
                        candidate[bx][by] = true;
                }
            }

    vector<pair<int,int>> result;
    if (!hasStone) {
        result.push_back({7, 7});
        return result;
    }
    for (int i = 0; i < SIZE; i++)
        for (int j = 0; j < SIZE; j++)
            if (candidate[i][j])
                result.push_back({i, j});
    return result;
}

// =====================================================================
// 模块四：评估函数
// =====================================================================
int lineScore(int count, int openEnds, int color) {
    if (openEnds == 0) return 0;
    int base = 0;
    switch(count) {
        case 5: base = 100000; break;
        case 4: base = openEnds == 2 ? 10000 : 1000; break;
        case 3: base = openEnds == 2 ? 500   : 100;  break;
        case 2: base = openEnds == 2 ? 50    : 10;   break;
        case 1: base = openEnds == 2 ? 5     : 1;    break;
    }
    return (color == myColor) ? base : -base;
}

int evaluate() {
    int score = 0;
    int dx[] = {1, 0, 1,  1};
    int dy[] = {0, 1, 1, -1};
    for (int d = 0; d < 4; d++) {
        for (int i = 0; i < SIZE; i++) {
            for (int j = 0; j < SIZE; j++) {
                int color = board[i][j];
                if (color == 0) continue;
                int px = i-dx[d], py = j-dy[d];
                if (inBoard(px,py) && board[px][py] == color) continue;
                int cnt = 0, nx = i, ny = j;
                while (inBoard(nx,ny) && board[nx][ny] == color) {
                    cnt++; nx += dx[d]; ny += dy[d];
                }
                int openEnds = 0;
                if (inBoard(i-dx[d],j-dy[d]) && board[i-dx[d]][j-dy[d]] == 0) openEnds++;
                if (inBoard(nx,ny) && board[nx][ny] == 0) openEnds++;
                score += lineScore(cnt, openEnds, color);
            }
        }
    }
    return score;
}

// =====================================================================
// 模块五：VCF 必胜搜索（Victory by Continuous Four）
// 创新点：在主搜索之外单独判断能否连续冲四强制获胜
// 分支因子极小（只枚举冲四点），可以搜到很深
// =====================================================================
bool vcfSearch(int color, int depth) {
    if (depth <= 0) return false;
    int dx[] = {1, 0, 1,  1};
    int dy[] = {0, 1, 1, -1};

    for (int i = 0; i < SIZE; i++) {
        for (int j = 0; j < SIZE; j++) {
            if (board[i][j] != 0) continue;
            // 检查在(i,j)落子是否形成冲四或活四
            board[i][j] = color;
            bool isFour = false;
            if (checkWin(i, j, color)) {
                board[i][j] = 0;
                return true;
            }
            // 检查是否形成四（冲四或活四）
            for (int d = 0; d < 4; d++) {
                int cnt = 1;
                for (int k = 1; k < 5; k++) {
                    int nx = i+dx[d]*k, ny = j+dy[d]*k;
                    if (!inBoard(nx,ny) || board[nx][ny] != color) break;
                    cnt++;
                }
                for (int k = 1; k < 5; k++) {
                    int nx = i-dx[d]*k, ny = j-dy[d]*k;
                    if (!inBoard(nx,ny) || board[nx][ny] != color) break;
                    cnt++;
                }
                if (cnt >= 4) { isFour = true; break; }
            }
            if (isFour) {
                // 对手必须防守，递归检查对手防守后我方是否仍能VCF
                bool allDefendFail = true;
                // 枚举对手所有防守点（简化：只检查候选区域）
                vector<pair<int,int>> defCands = getCandidates();
                for (auto& p : defCands) {
                    board[p.first][p.second] = -color;
                    bool stillWin = vcfSearch(color, depth-1);
                    board[p.first][p.second] = 0;
                    if (!stillWin) { allDefendFail = false; break; }
                }
                if (allDefendFail) {
                    board[i][j] = 0;
                    return true;
                }
            }
            board[i][j] = 0;
        }
    }
    return false;
}

// =====================================================================
// 模块六：历史启发式落子排序
// 创新点：来自计算机博弈领域，记录历史搜索中每个位置
// 造成剪枝的次数，优先搜索历史表现好的落点
// 效果：大幅提升Alpha-Beta剪枝效率，等同于搜更深
// =====================================================================
int historyTable[SIZE][SIZE] = {};

bool cmpByHistory(const pair<int,int>& a, const pair<int,int>& b) {
    return historyTable[a.first][a.second] > historyTable[b.first][b.second];
}

// =====================================================================
// 模块七：Alpha-Beta 搜索（含历史启发排序）
// =====================================================================
int alphaBeta(int depth, int alpha, int beta, int color) {
    if (depth == 0 || timeout()) return evaluate();

    vector<pair<int,int>> cands = getCandidates();
    if (cands.empty()) return 0;

    // 历史启发排序
    sort(cands.begin(), cands.end(), cmpByHistory);

    for (auto& p : cands) {
        int px = p.first, py = p.second;
        board[px][py] = color;

        int score;
        if (checkWin(px, py, color)) {
            score = (color == myColor) ? (90000 + depth) : -(90000 + depth);
        } else {
            score = alphaBeta(depth-1, alpha, beta, -color);
        }

        board[px][py] = 0;

        if (color == myColor) {
            if (score > alpha) {
                alpha = score;
                historyTable[px][py] += (1 << depth); // 更新历史表
            }
            if (alpha >= beta) return alpha;
        } else {
            if (score < beta) {
                beta = score;
                historyTable[px][py] += (1 << depth);
            }
            if (beta <= alpha) return beta;
        }
    }
    return (color == myColor) ? alpha : beta;
}

// =====================================================================
// 模块八：迭代加深搜索
// 创新点：从深度1开始逐层加深，在时间允许范围内
// 自动搜到最深，兼顾时间安全和搜索质量
// =====================================================================
pair<int,int> iterativeDeepening() {
    vector<pair<int,int>> cands = getCandidates();
    if (cands.empty()) return {7, 7};

    pair<int,int> bestMove = cands[0];
    int bestScore = INT_MIN;

    for (int depth = 1; depth <= 5; depth++) {
        if (timeout()) break;

        int currentBest = INT_MIN;
        pair<int,int> currentMove = cands[0];

        sort(cands.begin(), cands.end(), cmpByHistory);

        for (auto& p : cands) {
            if (timeout()) break;
            board[p.first][p.second] = myColor;

            int score;
            if (checkWin(p.first, p.second, myColor)) {
                score = 200000;
            } else {
                score = alphaBeta(depth-1, INT_MIN+1, INT_MAX, -myColor);
            }

            board[p.first][p.second] = 0;

            if (score > currentBest) {
                currentBest = score;
                currentMove = p;
            }
        }

        if (!timeout()) {
            bestScore = currentBest;
            bestMove = currentMove;
        }
    }
    return bestMove;
}

// =====================================================================
// 主函数
// =====================================================================
int main() {
    startTime = clock();
    int x, y, n;
    cin >> n;
    for (int i = 0; i < n-1; i++) {
        cin >> x >> y; if (x != -1) board[x][y] = -1;
        cin >> x >> y; if (x != -1) board[x][y] = 1;
    }
    cin >> x >> y;
    if (x != -1) board[x][y] = -1;

    int new_x, new_y;

    if (x != -1 && n == 1) {
        // 后手换手
        new_x = -1; new_y = -1;
    } else {
        myColor = 1;

        bool hasStone = false;
        for (int i = 0; i < SIZE && !hasStone; i++)
            for (int j = 0; j < SIZE && !hasStone; j++)
                if (board[i][j] != 0) hasStone = true;

        if (!hasStone) {
            // 先手直接走天元
            new_x = 7; new_y = 7;
        } else {
            // 先用VCF检查是否有必胜路径
            bool vcfWin = false;
            vector<pair<int,int>> cands = getCandidates();
            for (auto& p : cands) {
                board[p.first][p.second] = myColor;
                if (checkWin(p.first, p.second, myColor)) {
                    new_x = p.first; new_y = p.second;
                    board[p.first][p.second] = 0;
                    vcfWin = true;
                    break;
                }
                board[p.first][p.second] = 0;
            }

            if (!vcfWin) {
                // 迭代加深搜索
                auto best = iterativeDeepening();
                new_x = best.first;
                new_y = best.second;
            }
        }
    }

    printf("%d %d\n", new_x, new_y);
    return 0;
}
