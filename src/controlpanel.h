#pragma once

#include <QWidget>

class QPushButton;
class QLabel;

// ============================================================================
// ControlPanel —— 游戏控制窗体
// 提供：开始、悔棋、和棋、认输，以及游戏回放控制按钮；显示对局状态。
// ============================================================================
class ControlPanel : public QWidget {
    Q_OBJECT
public:
    explicit ControlPanel(QWidget* parent = nullptr);

    void setStatus(const QString& text);   // 状态提示（如"黑棋获胜"）
    void setTurnText(const QString& text); // 行棋方提示
    void setUndoEnabled(bool enabled);     // 悔棋按钮是否可用
    void setReplayEnabled(bool enabled);   // 回放按钮是否可用

signals:
    void startRequested();  // 开始 / 重开
    void undoRequested();   // 悔棋
    void drawRequested();   // 和棋
    void resignRequested(); // 认输
    void replayPlay();      // 自动播放回放
    void replayPrev();      // 回放上一步
    void replayNext();      // 回放下一步
    void replayExit();      // 退出回放

private:
    QPushButton* startBtn_;
    QPushButton* undoBtn_;
    QPushButton* drawBtn_;
    QPushButton* resignBtn_;
    QPushButton* replayPrevBtn_;
    QPushButton* replayNextBtn_;
    QPushButton* replayPlayBtn_;
    QPushButton* replayExitBtn_;
    QLabel* turnLabel_;
    QLabel* statusLabel_;
};
