#include "chatpanel.h"

#include <QHBoxLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QTextEdit>
#include <QVBoxLayout>

ChatPanel::ChatPanel(QWidget* parent) : QWidget(parent) {
    auto* layout = new QVBoxLayout(this);

    display_ = new QTextEdit(this);
    display_->setReadOnly(true);
    display_->setPlaceholderText(QStringLiteral("聊天消息会显示在这里"));
    layout->addWidget(display_, 1);

    auto* inputRow = new QHBoxLayout();
    input_ = new QLineEdit(this);
    input_->setPlaceholderText(QStringLiteral("输入消息…"));
    sendBtn_ = new QPushButton(QStringLiteral("发送"), this);
    inputRow->addWidget(input_, 1);
    inputRow->addWidget(sendBtn_);
    layout->addLayout(inputRow);

    connect(sendBtn_, &QPushButton::clicked, this, &ChatPanel::onSend);
    connect(input_, &QLineEdit::returnPressed, this, &ChatPanel::onSend);
}

void ChatPanel::appendMessage(const QString& who, const QString& text) {
    display_->append(QStringLiteral("<b>%1：</b> %2")
                         .arg(who.toHtmlEscaped(), text.toHtmlEscaped()));
}

void ChatPanel::onSend() {
    QString text = input_->text().trimmed();
    if (text.isEmpty()) {
        return;
    }
    emit sendRequested(text);
    input_->clear();
}
