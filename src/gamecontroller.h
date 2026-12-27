#pragma once

#include <QObject>
#include "board.h"
#include "movelist.h"

// ============================================================================
// GameController —— 对局状态机
// 负责：轮次切换、落子、胜负判断、悔棋、和棋/认输的结果管理、历史记录。
// 它持有 Board（棋盘）和 MoveList（回放链表），并发出信号通知界面刷新。
// ============================================================================
class GameController : public QObject {
    Q_OBJECT
public:
    // 落子操作的返回结果
    enum class Result {
        Ok,         // 成功
        NotStarted, // 游戏尚未开始
        GameOver,   // 对局已结束
        OutOfTurn,  // 还没轮到当前玩家
        Occupied,   // 该位置已有棋子
        Invalid,    // 位置非法
        Win,        // 落子后获胜
        Full        // 落子后棋盘满（和棋）
    };

    explicit GameController(QObject* parent = nullptr);

    void startGame();                  // 新开一局，黑棋（服务器端）先行
    Result placeMove(int row, int col); // 当前玩家落子
    bool undoLastMove();               // 悔棋：撤销最近一步，返回是否成功
    void declareWinner(Protocol::Stone winner); // 外部判定胜负（认输/超时）
    void declareDraw();                // 外部判定和棋
    void reset();                      // 清空棋盘与历史

    Protocol::Stone currentPlayer() const { return current_; }
    Protocol::Stone winner() const { return winner_; }   // Empty 表示未分胜负（含和棋）
    bool gameStarted() const { return started_; }
    bool gameOver() const { return over_; }

    const Board& board() const { return board_; }
    const MoveList& history() const { return history_; }

    // 最近一步（用于界面高亮），无历史时返回 false
    bool lastMove(int& row, int& col) const;

signals:
    void boardChanged();                    // 棋盘/历史变化，通知重绘
    void gameFinished(Protocol::Stone winner); // 对局结束（winner 为 Empty 表示和棋）

private:
    Board board_;
    MoveList history_;
    bool started_ = false;
    bool over_ = false;
    Protocol::Stone current_ = Protocol::Stone::Black;   // 黑棋先行
    Protocol::Stone winner_ = Protocol::Stone::Empty;
};
