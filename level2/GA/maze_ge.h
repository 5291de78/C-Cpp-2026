#ifndef MAZE_GE_H
#define MAZE_GE_H

#include<iostream>
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include<windows.h>
#pragma comment(lib, "User32.lib")
#include<conio.h>
#include<string>
#include<vector>
#include<queue>
#include<algorithm>
#include<random>
#include<ctime>
#include<limits>
using namespace std;

extern int size_c;
int gcd(int a, int b);

class screen{
    private:
        int cols = 0;
        int lines = 0;
    public:
        static void config_();
        static void greetingg();
        static void greeting_();
};

class AdjacencyList
{
public:
    AdjacencyList(int row = 0, int column = 0);

    void connect(int i, int j);
    void disconnect(int i, int j);

    int row() const;
    int column() const ;

    std::vector<int> &neighbor(int i);
    std::vector<int> &surround(int i);
    const std::vector<int> &neighbor(int i) const;
    const std::vector<int> &surround(int i) const;

private:
    int m_row;
    int m_column;

    std::vector<std::vector<int>> m_index2neighbor;
    std::vector<std::vector<int>> m_index2surround;
};

class DeepFirstSearch
{
public:
    DeepFirstSearch(int row, int column) : m_row(row), m_column(column) {}
    AdjacencyList generate();
private:
    int m_row, m_column;
};

class maze {
private:
    AdjacencyList g;         // 迷宫地图（邻接表）
    int R, C;                // 行、列
    int pr, pc;              // 玩家(e)位置
    int tr, tc;              // 宝藏($)位置
    time_t t0;               // 开始时间
    int score;               // 得分
    int limit;               // 时间限制(秒)
    std::mt19937 rng;

    int leftTime() const ;

public:
    maze(int difficulty);
    bool timeUp() const;
    void move(char key) ;
    bool checkTreasure() ;
    void relocateTreasure() ;
    void draw(bool showPath) const ;
    void gameOver(const string& reason) const ;
};

//============工具函数============================
int g_id(int r, int c, int C);
bool linked(const AdjacencyList& g, int a, int b);
vector<int> bfsPath(const AdjacencyList& g, int start, int goal);
char readKey();

#endif