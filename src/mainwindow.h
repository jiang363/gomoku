#pragma once

#include <QMainWindow>
#include <QTimer>

#include "protocol.h"

class GameController;
class NetworkSession;
class BoardWidget;
class ControlPanel;
class ChatPanel;

// ============================================================================
// MainWindow —— 主窗体
// 组装棋盘窗体、游戏控制窗体、消息窗体三大子窗体，并负责把
// 网络消息、鼠标落子、控制按钮、对局状态机串起来（整体调度中心）。
// ============================================================================
class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    MainWindow(Protocol::Role role, const QString& host, quint16 port,
               int moveTimeoutSec, QWidget* parent = nullptr);

private slots:
    // 网络事件
    void onConnected();
    void onDisconnected();
    void onLineReceived(const QString& line);
    void onNetworkError(const QString& msg);

    // 界面交互
    void onCellClicked(int row, int col);
    void onStart();
    void onUndo();
    void onDraw();
    void onResign();
    void onChatSend(const QString& text);

    // 回放
    void onReplayPlay();
    void onReplayPrev();
    void onReplayNext();
    void onReplayExit();
    void onReplayTick();

    // 对局状态
    void onGameFinished(Protocol::Stone winner);

    // 落子超时
    void onTurnTimeout();
    void onCountdownTick();

private:
    // 初始化：搭界面 + 连接信号 + 启动网络
    void buildUi();
    void connectSignals();
    bool startNetwork(const QString& host, quint16 port);

    // 辅助
    bool isLocalTurn() const;
    Protocol::Stone localStone() const;
    Protocol::Stone opponentStone() const;
    void refreshUi();
    void updateTurnTimer();
    void updateTurnLabel();
    QString stoneName(Protocol::Stone s) const;
    void enterReplay();
    void exitReplay();

    Protocol::Role role_;
    QString host_;
    quint16 port_;

    GameController* controller_ = nullptr;
    NetworkSession* network_ = nullptr;
    BoardWidget* boardWidget_ = nullptr;
    ControlPanel* controlPanel_ = nullptr;
    ChatPanel* chatPanel_ = nullptr;

    QTimer turnTimer_;      // 落子超时计时器（单次触发）
    QTimer countdownTimer_; // 倒计时刷新（每秒）
    QTimer replayTimer_;    // 回放自动播放计时器
    int replayPos_ = -1;    // -1 = 非回放模式
    int moveTimeoutSec_ = 30;  // 落子超时秒数
    int turnRemaining_ = 0;     // 当前回合剩余秒数
};
