#include "localgame.h"

#include <cstring>

void LocalGame::reset() {
    memset(grid_, 0, sizeof(grid_));
    moves_.clear();
    winner_ = 0;
}

bool LocalGame::place(int r, int c, int color) {
    if (winner_ != 0) return false;
    if (color != turnColor()) return false;
    if (r < 0 || r >= 15 || c < 0 || c >= 15 || grid_[r][c] != 0) return false;
    grid_[r][c] = color;
    moves_.append({r, c});
    if (checkWin(r, c, color)) winner_ = color;
    return true;
}

int LocalGame::undo(int count) {
    const int n = qMin(count, int(moves_.size()));
    for (int i = 0; i < n; ++i) {
        const auto m = moves_.takeLast();
        grid_[m.first][m.second] = 0;
    }
    winner_ = 0;
    return n;
}

bool LocalGame::checkWin(int r, int c, int color) const {
    static const int DR[4] = {0, 1, 1, 1};
    static const int DC[4] = {1, 0, 1, -1};
    for (int d = 0; d < 4; ++d) {
        int len = 1;
        for (int s = 1; s < 5; ++s) {
            const int nr = r + DR[d] * s, nc = c + DC[d] * s;
            if (nr < 0 || nr >= 15 || nc < 0 || nc >= 15 || grid_[nr][nc] != color) break;
            ++len;
        }
        for (int s = 1; s < 5; ++s) {
            const int nr = r - DR[d] * s, nc = c - DC[d] * s;
            if (nr < 0 || nr >= 15 || nc < 0 || nc >= 15 || grid_[nr][nc] != color) break;
            ++len;
        }
        if (len >= 5) return true;
    }
    return false;
}
