#pragma once

#include <QWidget>

class QTextEdit;
class QLineEdit;
class QPushButton;

// ============================================================================
// ChatPanel —— 消息窗体（对应课程"消息模块"）
// 允许对弈双方互发文字消息。
// ============================================================================
class ChatPanel : public QWidget {
    Q_OBJECT
public:
    explicit ChatPanel(QWidget* parent = nullptr);

    // 追加一条消息；who 表示说话人（如"我"、"对方"）
    void appendMessage(const QString& who, const QString& text);

signals:
    void sendRequested(const QString& text);  // 点击发送

private slots:
    void onSend();

private:
    QTextEdit* display_;
    QLineEdit* input_;
    QPushButton* sendBtn_;
};
