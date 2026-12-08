#pragma once

#include <QPair>
#include <QVector>

// 本地人机对局的纯逻辑控制器（无 UI 依赖，可在 selftest 中直接验证）。
// 棋盘约定：0=空 1=黑 2=白；黑先；15x15 无禁手五连。
class LocalGame {
public:
    void reset();

    int turnColor() const { return moves_.size() % 2 == 0 ? 1 : 2; }
    // 按指定颜色落子；颜色不符回合、越界、占用或已分胜负时返回 false。
    bool place(int r, int c, int color);
    // 撤销最后 count 手（不足则全撤），返回实际撤销数。
    int undo(int count = 2);

    bool checkWin(int r, int c, int color) const;
    int winner() const { return winner_; } // 0 未分胜负 1 黑胜 2 白胜
    bool isFull() const { return moves_.size() >= 15 * 15; }
    int moveCount() const { return moves_.size(); }
    int cell(int r, int c) const { return grid_[r][c]; }
    QVector<QPair<int, int>> moves() const { return moves_; }

private:
    int grid_[15][15]{};
    QVector<QPair<int, int>> moves_;
    int winner_ = 0;
};
