#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define SIZE 7
#define MAX_MOVES 256
#define INF 1000000

char board[SIZE][SIZE];
char myColor;
char enemyColor;

typedef struct {
    int sx, sy;
    int ex, ey;
} Move;

typedef struct {
    Move moves[MAX_MOVES];
    int count;
} MoveList;

int dx[8] = {-1,-1,-1,0,0,1,1,1};
int dy[8] = {-1,0,1,-1,1,-1,0,1};

int inside(int x, int y)
{
    return x >= 0 && x < SIZE && y >= 0 && y < SIZE;
}
void readBoard(char *path)
{
    FILE *fp = fopen(path, "r");

    if(fp == NULL)
    {
        exit(1);
    }

    for(int i=0;i<SIZE;i++)
    {
        for(int j=0;j<SIZE;j++)
        {
            fscanf(fp, " %c", &board[i][j]);
        }
    }

    fclose(fp);
}

int countPiecesLine(int x, int y, int dir)
{
    int cnt = 1;

    int nx = x + dx[dir];
    int ny = y + dy[dir];

    while(inside(nx, ny))
    {
        if(board[nx][ny] != '.')
            cnt++;

        nx += dx[dir];
        ny += dy[dir];
    }

    nx = x - dx[dir];
    ny = y - dy[dir];

    while(inside(nx, ny))
    {
        if(board[nx][ny] != '.')
            cnt++;

        nx -= dx[dir];
        ny -= dy[dir];
    }

    return cnt;
}
int legalMove(int sx, int sy, int ex, int ey, char color)
{
    if(!inside(ex, ey))
        return 0;

    if(board[ex][ey] == color)
        return 0;

    int vx = ex - sx;
    int vy = ey - sy;

    int stepx = 0;
    int stepy = 0;

    if(vx != 0)
        stepx = vx / abs(vx);

    if(vy != 0)
        stepy = vy / abs(vy);

    int dir = -1;

    for(int i=0;i<8;i++)
    {
        if(dx[i] == stepx && dy[i] == stepy)
        {
            dir = i;
            break;
        }
    }

    if(dir == -1)
        return 0;

    int dist;

    if(vx != 0)
        dist = abs(vx);
    else
        dist = abs(vy);

    int required = countPiecesLine(sx, sy, dir);

    if(dist != required)
        return 0;

    int cx = sx + stepx;
    int cy = sy + stepy;

    while(cx != ex || cy != ey)
    {
        if(board[cx][cy] != '.' && board[cx][cy] != color)
            return 0;

        cx += stepx;
        cy += stepy;
    }

    return 1;
}
void generateMoves(char color, MoveList *list)
{
    list->count = 0;

    for(int i=0;i<SIZE;i++)
    {
        for(int j=0;j<SIZE;j++)
        {
            if(board[i][j] != color)
                continue;

            for(int d=0;d<8;d++)
            {
                int step = countPiecesLine(i, j, d);

                int nx = i + dx[d] * step;
                int ny = j + dy[d] * step;

                if(legalMove(i, j, nx, ny, color))
                {
                    list->moves[list->count].sx = i;
                    list->moves[list->count].sy = j;
                    list->moves[list->count].ex = nx;
                    list->moves[list->count].ey = ny;
                    list->count++;
                }
            }
        }
    }
}

void doMove(Move m, char backup[SIZE][SIZE])
{
    memcpy(backup, board, sizeof(board));

    char piece = board[m.sx][m.sy];

    board[m.ex][m.ey] = piece;
    board[m.sx][m.sy] = '.';
}

void undoMove(char backup[SIZE][SIZE])
{
    memcpy(board, backup, sizeof(board));
}
void dfs(int x, int y, char color, int visited[SIZE][SIZE], int *count)
{
    visited[x][y] = 1;
    (*count)++;

    for(int d=0;d<8;d++)
    {
        int nx = x + dx[d];
        int ny = y + dy[d];

        if(inside(nx, ny) && !visited[nx][ny] && board[nx][ny] == color)
        {
            dfs(nx, ny, color, visited, count);
        }
    }
}

int largestGroup(char color)
{
    int visited[SIZE][SIZE] = {0};
    int best = 0;

    for(int i=0;i<SIZE;i++)
    {
        for(int j=0;j<SIZE;j++)
        {
            if(board[i][j] == color && !visited[i][j])
            {
                int cnt = 0;
                dfs(i, j, color, visited, &cnt);

                if(cnt > best)
                    best = cnt;
            }
        }
    }

    return best;
}'
int pieceCount(char color)
{
    int cnt = 0;

    for(int i=0;i<SIZE;i++)
    {
        for(int j=0;j<SIZE;j++)
        {
            if(board[i][j] == color)
                cnt++;
        }
    }

    return cnt;
}

int centerScore(char color)
{
    int score = 0;

    for(int i=0;i<SIZE;i++)
    {
        for(int j=0;j<SIZE;j++)
        {
            if(board[i][j] == color)
            {
                score -= abs(i - 3);
                score -= abs(j - 3);
            }
        }
    }

    return score;
}
int evaluate()
{
    int myPieces = pieceCount(myColor);
    int enemyPieces = pieceCount(enemyColor);

    int myGroup = largestGroup(myColor);
    int enemyGroup = largestGroup(enemyColor);

    // 勝利判斷
    if(myGroup == myPieces)
        return 100000;

    if(enemyGroup == enemyPieces)
        return -100000;

    MoveList myMoves;
    MoveList enemyMoves;

    generateMoves(myColor, &myMoves);
    generateMoves(enemyColor, &enemyMoves);

    int score = 0;

    // 群聚（最重要）
    score += myGroup * 800;
    score -= enemyGroup * 800;

    // 吃子
    score += (myPieces - enemyPieces) * 250;

    // 中心控制
    score += centerScore(myColor) * 20;
    score -= centerScore(enemyColor) * 20;

    // 機動性
    score += myMoves.count * 15;
    score -= enemyMoves.count * 15;

    // 孤棋懲罰
    score -= isolatedPenalty(myColor);
    score += isolatedPenalty(enemyColor);

    return score;
}
int moveScore(Move m)
{
    int score = 0;

    // 吃子優先
    if(board[m.ex][m.ey] == enemyColor)
        score += 1000;

    // 靠近中心
    score -= abs(m.ex - 3) * 10;
    score -= abs(m.ey - 3) * 10;

    return score;
}
void sortMoves(MoveList *list)
{
    for(int i=0;i<list->count;i++)
    {
        for(int j=i+1;j<list->count;j++)
        {
            if(moveScore(list->moves[j]) >
               moveScore(list->moves[i]))
            {
                Move temp = list->moves[i];
                list->moves[i] = list->moves[j];
                list->moves[j] = temp;
            }
        }
    }
}

int minimax(int depth, int maximizing, int alpha, int beta)
{
    if(depth == 0)
    {
        return evaluate();
    }

    MoveList list;

    if(maximizing)
    {
        generateMoves(myColor, &list);
        sortMoves(&list);
        
        int best = -INF;

        for(int i=0;i<list.count;i++)
        {
            char backup[SIZE][SIZE];

            doMove(list.moves[i], backup);

            int val = minimax(depth - 1, 0, alpha, beta);

            undoMove(backup);

            if(val > best)
                best = val;

            if(best > alpha)
                alpha = best;

            if(beta <= alpha)
                break;
        }

        return best;
    }
    else
    {
        generateMoves(enemyColor, &list);
        sortMoves(&list);
        int best = INF;

        for(int i=0;i<list.count;i++)
        {
            char backup[SIZE][SIZE];

            doMove(list.moves[i], backup);

            int val = minimax(depth - 1, 1, alpha, beta);

            undoMove(backup);

            if(val < best)
                best = val;

            if(best < beta)
                beta = best;

            if(beta <= alpha)
                break;
        }

        return best;
    }
}

Move bestMove()
{
    MoveList list;
    generateMoves(myColor, &list);
    sortMoves(&list);
    int bestScore = -INF;
    Move ans = list.moves[0];

    for(int i=0;i<list.count;i++)
    {
        char backup[SIZE][SIZE];

        doMove(list.moves[i], backup);

        int val = minimax(3, 0, -INF, INF);

        undoMove(backup);

        if(val > bestScore)
        {
            bestScore = val;
            ans = list.moves[i];
        }
    }

    return ans;
}

void writeStep(char *path, Move m)
{
    FILE *fp = fopen(path, "a");

    if(fp == NULL)
        return;

    int step = 1;

    FILE *readfp = fopen(path, "r");

    if(readfp)
    {
        char line[256];

        while(fgets(line, sizeof(line), readfp))
        {
            step++;
        }

        fclose(readfp);
    }

    int r1 = 7 - m.sx;
    int r2 = 7 - m.ex;

    fprintf(fp,
            "%d\t%s\t%c%d\t%c%d\n",
            step,
            myColor == 'X' ? "black" : "white",
            'A' + m.sy,
            r1,
            'A' + m.ey,
            r2);

    fclose(fp);
}

int main(int argc, char *argv[])
{
    if(argc < 5)
        return 0;

    char *gameStatus = argv[3];
    char *stepLog = argv[4];

    if(strcmp(argv[2], "player1") == 0)
    {
        myColor = 'X';
        enemyColor = 'O';
    }
    else
    {
        myColor = 'O';
        enemyColor = 'X';
    }

    readBoard(gameStatus);

    Move m = bestMove();

    writeStep(stepLog, m);

    return 0;
}




















