#pragma once

// 本地程序插件适配层：把应用层棋局（moves 序列，1=黑 2=白交替）
// 转成引擎约定的棋盘（1=人类=对方，2=AI=己方）再调用 GomokuAI::aiMove。

#include "../gomoku_ai.h"

#include <QPair>
#include <QVector>

namespace localai {

// 由落子序列重建应用层棋盘（0=空 1=黑 2=白）。
inline QVector<QVector<int>> boardFromMoves(const QVector<QPair<int, int>>& moves) {
    QVector<QVector<int>> grid(15, QVector<int>(15, 0));
    for (int i = 0; i < moves.size(); ++i)
        grid[moves[i].first][moves[i].second] = (i % 2 == 0) ? 1 : 2;
    return grid;
}

// 应用层棋盘 → 引擎棋盘：己方映射为 2（AI），对方映射为 1（HUMAN）。
inline std::vector<std::vector<int>> toEngineBoard(const QVector<QPair<int, int>>& moves,
                                                   int myColor) {
    std::vector<std::vector<int>> board(15, std::vector<int>(15, 0));
    for (int i = 0; i < moves.size(); ++i) {
        const int appColor = (i % 2 == 0) ? 1 : 2;
        board[moves[i].first][moves[i].second] =
            (appColor == myColor) ? GomokuAI::AI : GomokuAI::HUMAN;
    }
    return board;
}

// 思考级别 → 搜索深度：低=2 中=3 高=4。
inline int depthFromEffort(const QString& effort) {
    if (effort == QLatin1String("low")) return 2;
    if (effort == QLatin1String("high")) return 4;
    return 3;
}

} // namespace localai
