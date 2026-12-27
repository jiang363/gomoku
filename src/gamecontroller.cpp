#include "gamecontroller.h"

GameController::GameController(QObject* parent) : QObject(parent) {}

void GameController::startGame() {
    reset();
    started_ = true;
    over_ = false;
    current_ = Protocol::Stone::Black;  // 服务器端执黑，先行
    winner_ = Protocol::Stone::Empty;
    emit boardChanged();
}

GameController::Result GameController::placeMove(int row, int col) {
    if (!started_) {
        return Result::NotStarted;
    }
    if (over_) {
        return Result::GameOver;
    }
    if (!Board::inRange(row, col)) {
        return Result::Invalid;
    }
    if (!board_.isEmpty(row, col)) {
        return Result::Occupied;
    }

    // 在棋盘上落子，并追加到回放链表
    board_.place(row, col, current_);
    history_.append(row, col, current_);

    // 判断是否五子连珠获胜
    if (board_.hasFive(row, col)) {
        over_ = true;
        winner_ = current_;
        emit boardChanged();
        emit gameFinished(winner_);
        return Result::Win;
    }

    // 判断是否棋盘已满（和棋）
    if (board_.isFull()) {
        over_ = true;
        winner_ = Protocol::Stone::Empty;
        emit boardChanged();
        emit gameFinished(winner_);
        return Result::Full;
    }

    // 交换行棋方：黑<->白
    current_ = (current_ == Protocol::Stone::Black)
             ? Protocol::Stone::White
             : Protocol::Stone::Black;

    emit boardChanged();
    return Result::Ok;
}

bool GameController::undoLastMove() {
    const MoveNode* last = history_.tail();
    if (!last) {
        return false;
    }
    // 从链表删除最后一步，并清掉棋盘上对应棋子
    board_.remove(last->row, last->col);
    history_.removeLast();

    // 行棋权交还对方（即被撤销这一步的那一方）
    current_ = last->stone;

    // 若对局因这一步结束，悔棋后重新激活对局
    if (over_) {
        over_ = false;
        winner_ = Protocol::Stone::Empty;
    }

    emit boardChanged();
    return true;
}

void GameController::declareWinner(Protocol::Stone winner) {
    if (!started_) {
        return;
    }
    over_ = true;
    winner_ = winner;
    emit boardChanged();
    emit gameFinished(winner_);
}

void GameController::declareDraw() {
    if (!started_) {
        return;
    }
    over_ = true;
    winner_ = Protocol::Stone::Empty;
    emit boardChanged();
    emit gameFinished(winner_);
}

void GameController::reset() {
    board_.reset();
    history_.clear();
    started_ = false;
    over_ = false;
    current_ = Protocol::Stone::Black;
    winner_ = Protocol::Stone::Empty;
    emit boardChanged();
}

bool GameController::lastMove(int& row, int& col) const {
    const MoveNode* last = history_.tail();
    if (!last) {
        return false;
    }
    row = last->row;
    col = last->col;
    return true;
}
