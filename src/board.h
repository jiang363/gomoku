#pragma once

#include <array>
#include "protocol.h"

using Protocol::Stone;



// Board —— 棋盘逻辑（纯逻辑，与界面/网络无关，方便单独测试）
// 负责：落子合法性、棋盘存储、五子连珠胜负判断

class Board {
public:
    static constexpr int Size = 15;   // 15×15 标准五子棋棋盘

    Board() { reset(); }

    // 清空棋盘（全部置为 Empty）
    void reset();

    // 行列是否在棋盘范围内（0 <= r,c < Size）
    static bool inRange(int r, int c);

    // 取某格棋子状态
    Stone at(int r, int c) const;

    // 某格是否为空
    bool isEmpty(int r, int c) const;

    // 落子：若位置合法且为空则成功，返回 true；否则 false
    bool place(int r, int c, Stone s);

    // 移除某格棋子（悔棋时使用）
    void remove(int r, int c);

    // 棋盘是否已满（用于和棋判断）
    bool isFull() const;

    // 判断在 (r,c) 落子后是否形成五子连珠（横、竖、两条对角线）
    bool hasFive(int r, int c) const;

private:
    // 从 (r,c) 出发，沿方向 (dr,dc) 统计与 (r,c) 同色的连续棋子数（含自身）
    int countDirection(int r, int c, int dr, int dc) const;

    std::array<std::array<Stone, Size>, Size> grid_;
};
