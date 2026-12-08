#include "gomoku_ai.h"

#include <algorithm>
#include <cassert>
#include <iostream>

// ---------- 基础 ----------

GomokuAI::GomokuAI(int size, int depth, int breadth)
    : n_(size), depth_(depth), breadth_(breadth),
      board_(size, std::vector<int>(size, EMPTY)) {}

void GomokuAI::reset() {
    board_.assign(n_, std::vector<int>(n_, EMPTY));
}

const std::vector<std::vector<int>>& GomokuAI::board() const {
    return board_;
}

std::vector<std::vector<int>> GomokuAI::play(
    const std::vector<std::vector<int>>& humanMove) {
    if (!humanMove.empty()) {
        if (humanMove[0].size() != 2) return {};
        int r = humanMove[0][0], c = humanMove[0][1];
        if (!inside(r, c) || board_[r][c] != EMPTY) return {};
        board_[r][c] = HUMAN;
        if (isWin(r, c, HUMAN)) return {};
    }

    auto [r, c] = searchBest();
    if (r < 0) return {};
    board_[r][c] = AI;
    return {{r, c}};
}

std::vector<std::vector<int>> GomokuAI::aiMove(
    const std::vector<std::vector<int>>& board, int depth) {
    const int n = static_cast<int>(board.size());
    if (n == 0) return {};
    for (const auto& row : board) {
        if (static_cast<int>(row.size()) != n) return {};
    }
    GomokuAI ai(n, depth);
    ai.board_ = board;
    auto [r, c] = ai.searchBest();
    if (r < 0) return {};
    return {{r, c}};
}

bool GomokuAI::inside(int r, int c) const {
    return r >= 0 && r < n_ && c >= 0 && c < n_;
}

int GomokuAI::countDir(int r, int c, int dr, int dc, int p) const {
    int k = 0;
    r += dr;
    c += dc;
    while (inside(r, c) && board_[r][c] == p) {
        ++k;
        r += dr;
        c += dc;
    }
    return k;
}

bool GomokuAI::isWin(int r, int c, int p) const {
    for (int d = 0; d < 4; ++d) {
        int len = 1 + countDir(r, c, DR[d], DC[d], p)
                    + countDir(r, c, -DR[d], -DC[d], p);
        if (len >= 5) return true;
    }
    return false;
}

// ---------- 评估 ----------

long long GomokuAI::shapeScore(int len, int openEnds) {
    if (len >= 5) return WIN;
    if (openEnds == 0) return 0;
    switch (len) {
        case 4: return openEnds == 2 ? 1000000 : 100000;  // 活四 / 冲四
        case 3: return openEnds == 2 ? 50000 : 5000;      // 活三 / 眠三
        case 2: return openEnds == 2 ? 1000 : 100;        // 活二 / 眠二
        case 1: return openEnds == 2 ? 50 : 10;
        default: return 0;
    }
}

long long GomokuAI::pointScore(int r, int c, int p) const {
    long long score = 0;
    for (int d = 0; d < 4; ++d) {
        int a = countDir(r, c, DR[d], DC[d], p);
        int b = countDir(r, c, -DR[d], -DC[d], p);
        int len = 1 + a + b;
        int openEnds = 0;
        int r1 = r + (a + 1) * DR[d], c1 = c + (a + 1) * DC[d];
        int r2 = r - (b + 1) * DR[d], c2 = c - (b + 1) * DC[d];
        if (inside(r1, c1) && board_[r1][c1] == EMPTY) ++openEnds;
        if (inside(r2, c2) && board_[r2][c2] == EMPTY) ++openEnds;
        score += shapeScore(len, openEnds);
    }
    return score;
}

long long GomokuAI::sideScore(int p) const {
    long long score = 0;
    for (int r = 0; r < n_; ++r) {
        for (int c = 0; c < n_; ++c) {
            if (board_[r][c] != p) continue;
            for (int d = 0; d < 4; ++d) {
                int pr = r - DR[d], pc = c - DC[d];
                if (inside(pr, pc) && board_[pr][pc] == p) continue;
                int len = 1 + countDir(r, c, DR[d], DC[d], p);
                int openEnds = 0;
                if (inside(pr, pc) && board_[pr][pc] == EMPTY) ++openEnds;
                int er = r + len * DR[d], ec = c + len * DC[d];
                if (inside(er, ec) && board_[er][ec] == EMPTY) ++openEnds;
                score += shapeScore(len, openEnds);
            }
        }
    }
    return score;
}

long long GomokuAI::evaluate(int p) const {
    return sideScore(p) - sideScore(3 - p);
}

// ---------- 搜索 ----------

// 只保留已有棋子周围两格内的空点，并按“进攻分 + 防守分”排序。
// 注意：Windows.h 会把 near/far 定义成宏，局部变量名刻意避开。
std::vector<std::pair<int, int>> GomokuAI::candidates(int p, int limit) {
    std::vector<std::vector<bool>> nearMask(n_, std::vector<bool>(n_, false));
    bool anyPiece = false;
    for (int r = 0; r < n_; ++r) {
        for (int c = 0; c < n_; ++c) {
            if (board_[r][c] == EMPTY) continue;
            anyPiece = true;
            for (int dr = -2; dr <= 2; ++dr) {
                for (int dc = -2; dc <= 2; ++dc) {
                    int nr = r + dr, nc = c + dc;
                    if (inside(nr, nc) && board_[nr][nc] == EMPTY) {
                        nearMask[nr][nc] = true;
                    }
                }
            }
        }
    }
    if (!anyPiece) return {{n_ / 2, n_ / 2}};

    struct Move {
        long long score;
        int r, c;
    };
    std::vector<Move> moves;
    for (int r = 0; r < n_; ++r) {
        for (int c = 0; c < n_; ++c) {
            if (!nearMask[r][c]) continue;
            board_[r][c] = p;
            long long attack = pointScore(r, c, p);
            board_[r][c] = 3 - p;
            long long defend = pointScore(r, c, 3 - p);
            board_[r][c] = EMPTY;
            moves.push_back({attack * 10 + defend * 9, r, c});
        }
    }
    std::sort(moves.begin(), moves.end(), [](const Move& a, const Move& b) {
        return a.score > b.score;
    });
    if (static_cast<int>(moves.size()) > limit) moves.resize(limit);

    std::vector<std::pair<int, int>> result;
    result.reserve(moves.size());
    for (const auto& m : moves) result.push_back({m.r, m.c});
    return result;
}

long long GomokuAI::negamax(int depth, long long alpha, long long beta, int p) {
    if (depth <= 0) return evaluate(p);
    auto moves = candidates(p, breadth_);
    if (moves.empty()) return 0;

    long long best = -INF;
    for (auto [r, c] : moves) {
        board_[r][c] = p;
        long long value;
        if (isWin(r, c, p)) {
            value = WIN + depth;  // 深度越大分越高，偏好更快获胜
        } else {
            value = -negamax(depth - 1, -beta, -alpha, 3 - p);
        }
        board_[r][c] = EMPTY;

        best = std::max(best, value);
        alpha = std::max(alpha, best);
        if (alpha >= beta) break;
    }
    return best;
}

std::pair<int, int> GomokuAI::searchBest() {
    auto all = candidates(AI, n_ * n_);

    // 1. AI 能直接连五，立即获胜。
    for (auto [r, c] : all) {
        board_[r][c] = AI;
        bool win = isWin(r, c, AI);
        board_[r][c] = EMPTY;
        if (win) return {r, c};
    }

    // 2. 人类下一步能连五，优先封堵。
    for (auto [r, c] : all) {
        board_[r][c] = HUMAN;
        bool win = isWin(r, c, HUMAN);
        board_[r][c] = EMPTY;
        if (win) return {r, c};
    }

    // 3. Alpha-Beta 深度搜索。
    auto moves = candidates(AI, breadth_);
    if (moves.empty()) return {-1, -1};

    long long best = -INF;
    std::pair<int, int> bestMove = moves.front();
    for (auto [r, c] : moves) {
        board_[r][c] = AI;
        long long value = isWin(r, c, AI)
            ? WIN + depth_
            : -negamax(depth_ - 1, -INF, INF, HUMAN);
        board_[r][c] = EMPTY;
        if (value > best) {
            best = value;
            bestMove = {r, c};
        }
    }
    return bestMove;
}

// ---------- 独立自测 ----------
// 编译方式：g++ -DGOMOKU_AI_STANDALONE gomoku_ai.cpp -o ai_test.exe
#ifdef GOMOKU_AI_STANDALONE
int main() {
    // 示例 1：有状态对局，AI 自动维护内部棋盘。
    GomokuAI ai;
    auto reply = ai.play({{7, 7}});
    std::cout << "Human: (7,7), AI: (" << reply[0][0] << ',' << reply[0][1] << ")\n";

    // 示例 2：无状态调用，人类已有四连，AI 必须封堵一端。
    std::vector<std::vector<int>> board(15, std::vector<int>(15, 0));
    board[7][7] = board[7][8] = board[7][9] = board[7][10] = 1;
    auto move = GomokuAI::aiMove(board);
    std::cout << "Block: (" << move[0][0] << ',' << move[0][1] << ")\n";
    assert(move[0][0] == 7 && (move[0][1] == 6 || move[0][1] == 11));

    // 示例 3：AI 已有四连，应直接连五获胜。
    std::vector<std::vector<int>> winBoard(15, std::vector<int>(15, 0));
    winBoard[3][3] = winBoard[4][4] = winBoard[5][5] = winBoard[6][6] = 2;
    auto winMove = GomokuAI::aiMove(winBoard);
    std::cout << "Win: (" << winMove[0][0] << ',' << winMove[0][1] << ")\n";
    assert((winMove[0][0] == 2 && winMove[0][1] == 2)
           || (winMove[0][0] == 7 && winMove[0][1] == 7));

    return 0;
}
#endif
