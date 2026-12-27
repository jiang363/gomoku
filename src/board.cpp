#include "board.h"

void Board::reset() {
    // 嵌套循环初始化棋盘
    for (int r = 0; r < Size; ++r) {
        for (int c = 0; c < Size; ++c) {
            grid_[r][c] = Stone::Empty;
        }
    }
}

bool Board::inRange(int r, int c) {
    return r >= 0 && r < Size && c >= 0 && c < Size;
}

Stone Board::at(int r, int c) const {
    return grid_[r][c];
}

bool Board::isEmpty(int r, int c) const {
    return grid_[r][c] == Stone::Empty;
}

bool Board::place(int r, int c, Stone s) {
    if (!inRange(r, c) || !isEmpty(r, c)) {
        return false;
    }
    grid_[r][c] = s;
    return true;
}

void Board::remove(int r, int c) {
    if (inRange(r, c)) {
        grid_[r][c] = Stone::Empty;
    }
}

bool Board::isFull() const {
    for (int r = 0; r < Size; ++r) {
        for (int c = 0; c < Size; ++c) {
            if (grid_[r][c] == Stone::Empty) {
                return false;
            }
        }
    }
    return true;
}

int Board::countDirection(int r, int c, int dr, int dc) const {
    Stone s = grid_[r][c];
    int count = 0;
    int rr = r, cc = c;
    // 沿 (dr,dc) 正向数
    while (inRange(rr, cc) && grid_[rr][cc] == s) {
        ++count;
        rr += dr;
        cc += dc;
    }
    return count;
}

bool Board::hasFive(int r, int c) const {
    if (!inRange(r, c) || grid_[r][c] == Stone::Empty) {
        return false;
    }
    // 四个方向：水平、垂直、主对角线、副对角线
    const int dirs[4][2] = { {0, 1}, {1, 0}, {1, 1}, {1, -1} };
    for (int d = 0; d < 4; ++d) {
        int dr = dirs[d][0], dc = dirs[d][1];
        // 正向 + 反向，再减去重复计算的自身
        int count = countDirection(r, c, dr, dc)
                  + countDirection(r, c, -dr, -dc) - 1;
        if (count >= 5) {
            return true;
        }
    }
    return false;
}
