#include "controlpanel.h"

#include <QGridLayout>
#include <QGroupBox>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

ControlPanel::ControlPanel(QWidget* parent) : QWidget(parent) {
    auto* mainLayout = new QVBoxLayout(this);

    // ---- 游戏控制按钮 ----
    auto* ctrlGroup = new QGroupBox(QStringLiteral("游戏控制"), this);
    auto* ctrlLayout = new QGridLayout(ctrlGroup);

    startBtn_ = new QPushButton(QStringLiteral("开始"), ctrlGroup);
    undoBtn_  = new QPushButton(QStringLiteral("悔棋"), ctrlGroup);
    drawBtn_  = new QPushButton(QStringLiteral("和棋"), ctrlGroup);
    resignBtn_= new QPushButton(QStringLiteral("认输"), ctrlGroup);

    ctrlLayout->addWidget(startBtn_, 0, 0);
    ctrlLayout->addWidget(undoBtn_, 0, 1);
    ctrlLayout->addWidget(drawBtn_, 1, 0);
    ctrlLayout->addWidget(resignBtn_, 1, 1);
    mainLayout->addWidget(ctrlGroup);

    // ---- 游戏回放按钮 ----
    auto* replayGroup = new QGroupBox(QStringLiteral("游戏回放"), this);
    auto* replayLayout = new QGridLayout(replayGroup);

    replayPrevBtn_ = new QPushButton(QStringLiteral("◀ 上一步"), replayGroup);
    replayNextBtn_ = new QPushButton(QStringLiteral("下一步 ▶"), replayGroup);
    replayPlayBtn_ = new QPushButton(QStringLiteral("自动播放"), replayGroup);
    replayExitBtn_ = new QPushButton(QStringLiteral("退出回放"), replayGroup);

    replayLayout->addWidget(replayPrevBtn_, 0, 0);
    replayLayout->addWidget(replayNextBtn_, 0, 1);
    replayLayout->addWidget(replayPlayBtn_, 1, 0);
    replayLayout->addWidget(replayExitBtn_, 1, 1);
    mainLayout->addWidget(replayGroup);

    // ---- 状态显示 ----
    turnLabel_ = new QLabel(QStringLiteral("未开始"), this);
    turnLabel_->setStyleSheet(QStringLiteral("font-weight: bold; font-size: 14px;"));
    statusLabel_ = new QLabel(QStringLiteral("请先开始游戏"), this);
    statusLabel_->setWordWrap(true);
    mainLayout->addWidget(turnLabel_);
    mainLayout->addWidget(statusLabel_);
    mainLayout->addStretch(1);

    // ---- 信号转发 ----
    connect(startBtn_, &QPushButton::clicked, this, &ControlPanel::startRequested);
    connect(undoBtn_, &QPushButton::clicked, this, &ControlPanel::undoRequested);
    connect(drawBtn_, &QPushButton::clicked, this, &ControlPanel::drawRequested);
    connect(resignBtn_, &QPushButton::clicked, this, &ControlPanel::resignRequested);
    connect(replayPlayBtn_, &QPushButton::clicked, this, &ControlPanel::replayPlay);
    connect(replayPrevBtn_, &QPushButton::clicked, this, &ControlPanel::replayPrev);
    connect(replayNextBtn_, &QPushButton::clicked, this, &ControlPanel::replayNext);
    connect(replayExitBtn_, &QPushButton::clicked, this, &ControlPanel::replayExit);

    setReplayEnabled(false);
}

void ControlPanel::setStatus(const QString& text) {
    statusLabel_->setText(text);
}

void ControlPanel::setTurnText(const QString& text) {
    turnLabel_->setText(text);
}

void ControlPanel::setUndoEnabled(bool enabled) {
    undoBtn_->setEnabled(enabled);
}

void ControlPanel::setReplayEnabled(bool enabled) {
    replayPrevBtn_->setEnabled(enabled);
    replayNextBtn_->setEnabled(enabled);
    replayPlayBtn_->setEnabled(enabled);
    replayExitBtn_->setEnabled(enabled);
}
