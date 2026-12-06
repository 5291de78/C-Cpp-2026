#ifndef GOMOKU_AI_H
#define GOMOKU_AI_H

#include <limits>
#include <utility>
#include <vector>

// 五子棋 AI：Minimax + Alpha-Beta 剪枝 + 候选点裁剪 + 棋型评估
// 约定：坐标从 0 开始；棋盘值 0=空，1=人类，2=AI；默认 15x15；无禁手。
class GomokuAI {
public:
    static constexpr int EMPTY = 0;
    static constexpr int HUMAN = 1;
    static constexpr int AI = 2;

    explicit GomokuAI(int size = 15, int depth = 3, int breadth = 10);

    void reset();
    const std::vector<std::vector<int>>& board() const;

    // 有状态对局接口：传入人类刚下的一步 {{r, c}}，返回 AI 的一步 {{r, c}}。
    // 传空向量表示人类不落子（例如 AI 先手）。输入非法或已分胜负时返回 {}。
    std::vector<std::vector<int>> play(const std::vector<std::vector<int>>& humanMove);

    // 无状态接口：传入完整棋盘，返回 AI 推荐落子 {{r, c}}，不修改入参。
    static std::vector<std::vector<int>> aiMove(
        const std::vector<std::vector<int>>& board, int depth = 3);

private:
    static constexpr long long INF = std::numeric_limits<long long>::max() / 4;
    static constexpr long long WIN = 100000000LL;
    static constexpr int DR[4] = {0, 1, 1, 1};
    static constexpr int DC[4] = {1, 0, 1, -1};

    int n_;
    int depth_;    // 搜索深度：3 表示 AI、人类、AI 共三层
    int breadth_;  // 每层最多展开多少个候选点
    std::vector<std::vector<int>> board_;

    bool inside(int r, int c) const;

    // 从 (r,c) 沿 (dr,dc) 统计连续 p 棋子数，不含 (r,c) 本身。
    int countDir(int r, int c, int dr, int dc, int p) const;
    bool isWin(int r, int c, int p) const;

    static long long shapeScore(int len, int openEnds);

    // 计算 (r,c) 处已有 p 棋子时，四个方向棋型得分之和。
    long long pointScore(int r, int c, int p) const;

    // 从 p 的视角评估整盘：只从每个连续段的段头统计一次，避免重复。
    long long sideScore(int p) const;
    long long evaluate(int p) const;

    // 只保留已有棋子周围两格内的空点，并按“进攻分 + 防守分”排序。
    std::vector<std::pair<int, int>> candidates(int p, int limit);

    long long negamax(int depth, long long alpha, long long beta, int p);
    std::pair<int, int> searchBest();
};

#endif
