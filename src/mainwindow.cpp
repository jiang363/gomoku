#include "mainwindow.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QStatusBar>
#include <QSplitter>
#include <QVBoxLayout>

#include "boardwidget.h"
#include "chatpanel.h"
#include "controlpanel.h"
#include "gamecontroller.h"
#include "networksession.h"

namespace {
constexpr int kReplayTickMs = 600;      // 回放自动播放：每步 0.6 秒
}

MainWindow::MainWindow(Protocol::Role role, const QString& host, quint16 port,
                       int moveTimeoutSec, QWidget* parent)
    : QMainWindow(parent), role_(role), host_(host), port_(port),
      moveTimeoutSec_(moveTimeoutSec) {

    controller_ = new GameController(this);
    network_ = new NetworkSession(this);

    buildUi();
    connectSignals();

    if (!startNetwork(host, port)) {
        statusBar()->showMessage(QStringLiteral("网络启动失败"));
    }

    refreshUi();
}

void MainWindow::buildUi() {
    setWindowTitle(role_ == Protocol::Role::Server
                       ? QStringLiteral("联机对弈五子棋 —— 服务器端（黑棋）")
                       : QStringLiteral("联机对弈五子棋 —— 客户端（白棋）"));
    resize(980, 680);

    auto* central = new QWidget(this);
    auto* mainLayout = new QHBoxLayout(central);

    boardWidget_ = new BoardWidget(controller_, central);
    mainLayout->addWidget(boardWidget_, 1);

    // 右侧：控制面板 + 聊天面板
    auto* sideLayout = new QVBoxLayout();
    controlPanel_ = new ControlPanel(central);
    chatPanel_ = new ChatPanel(central);
    sideLayout->addWidget(controlPanel_, 0);
    sideLayout->addWidget(chatPanel_, 1);

    auto* sideWidget = new QWidget(central);
    sideWidget->setLayout(sideLayout);
    sideWidget->setFixedWidth(280);
    mainLayout->addWidget(sideWidget);

    setCentralWidget(central);
    statusBar()->showMessage(QStringLiteral("等待连接…"));
}

void MainWindow::connectSignals() {
    // 网络
    connect(network_, &NetworkSession::connected,
            this, &MainWindow::onConnected);
    connect(network_, &NetworkSession::disconnected,
            this, &MainWindow::onDisconnected);
    connect(network_, &NetworkSession::lineReceived,
            this, &MainWindow::onLineReceived);
    connect(network_, &NetworkSession::errorOccurred,
            this, &MainWindow::onNetworkError);

    // 棋盘点击
    connect(boardWidget_, &BoardWidget::cellClicked,
            this, &MainWindow::onCellClicked);

    // 控制面板
    connect(controlPanel_, &ControlPanel::startRequested, this, &MainWindow::onStart);
    connect(controlPanel_, &ControlPanel::undoRequested, this, &MainWindow::onUndo);
    connect(controlPanel_, &ControlPanel::drawRequested, this, &MainWindow::onDraw);
    connect(controlPanel_, &ControlPanel::resignRequested, this, &MainWindow::onResign);
    connect(controlPanel_, &ControlPanel::replayPlay, this, &MainWindow::onReplayPlay);
    connect(controlPanel_, &ControlPanel::replayPrev, this, &MainWindow::onReplayPrev);
    connect(controlPanel_, &ControlPanel::replayNext, this, &MainWindow::onReplayNext);
    connect(controlPanel_, &ControlPanel::replayExit, this, &MainWindow::onReplayExit);

    // 聊天
    connect(chatPanel_, &ChatPanel::sendRequested, this, &MainWindow::onChatSend);

    // 对局状态
    connect(controller_, &GameController::boardChanged,
            this, &MainWindow::refreshUi);
    connect(controller_, &GameController::gameFinished,
            this, &MainWindow::onGameFinished);

    // 超时 / 倒计时 / 回放计时器
    turnTimer_.setSingleShot(true);
    connect(&turnTimer_, &QTimer::timeout, this, &MainWindow::onTurnTimeout);

    countdownTimer_.setInterval(1000);  // 每秒刷新倒计时显示
    connect(&countdownTimer_, &QTimer::timeout, this, &MainWindow::onCountdownTick);

    replayTimer_.setInterval(kReplayTickMs);
    connect(&replayTimer_, &QTimer::timeout, this, &MainWindow::onReplayTick);
}

bool MainWindow::startNetwork(const QString& host, quint16 port) {
    bool ok = false;
    if (role_ == Protocol::Role::Server) {
        ok = network_->startServer(port);
        statusBar()->showMessage(
            ok ? QStringLiteral("服务器已启动，端口 %1，等待客户端连接…")
                  .arg(network_->serverPort())
               : QStringLiteral("服务器启动失败，端口可能被占用"));
    } else {
        ok = network_->connectToHost(host, port);
        statusBar()->showMessage(
            ok ? QStringLiteral("正在连接 %1:%2…").arg(host).arg(port)
               : QStringLiteral("连接发起失败"));
    }
    return ok;
}

// ---------------------------------------------------------------------------
// 辅助函数
// ---------------------------------------------------------------------------
bool MainWindow::isLocalTurn() const {
    return controller_->gameStarted() && !controller_->gameOver()
        && controller_->currentPlayer() == localStone();
}

Protocol::Stone MainWindow::localStone() const {
    return role_ == Protocol::Role::Server
         ? Protocol::Stone::Black : Protocol::Stone::White;
}

Protocol::Stone MainWindow::opponentStone() const {
    return localStone() == Protocol::Stone::Black
         ? Protocol::Stone::White : Protocol::Stone::Black;
}

QString MainWindow::stoneName(Protocol::Stone s) const {
    if (s == Protocol::Stone::Black) {
        return QStringLiteral("黑棋");
    }
    if (s == Protocol::Stone::White) {
        return QStringLiteral("白棋");
    }
    return QStringLiteral("空");
}

void MainWindow::refreshUi() {
    const bool started = controller_->gameStarted();
    const bool over = controller_->gameOver();

    // 行棋方提示（含倒计时）
    updateTurnLabel();

    // 悔棋按钮：有历史且对局进行中才可用
    controlPanel_->setUndoEnabled(started && !over && controller_->history().size() > 0);

    // 回放按钮：有历史即可回放（回放中退出按钮单独管理）
    bool hasMoves = controller_->history().size() > 0;
    controlPanel_->setReplayEnabled(hasMoves);

    boardWidget_->update();
    updateTurnTimer();
}

void MainWindow::updateTurnTimer() {
    if (isLocalTurn()) {
        // 轮到我方落子：开始超时倒计时
        turnRemaining_ = moveTimeoutSec_;
        turnTimer_.start(moveTimeoutSec_ * 1000);
        countdownTimer_.start();
    } else {
        // 不是我方回合（或未开始/已结束）：停止计时
        turnTimer_.stop();
        countdownTimer_.stop();
        turnRemaining_ = 0;
    }
    updateTurnLabel();
}

void MainWindow::updateTurnLabel() {
    const bool started = controller_->gameStarted();
    const bool over = controller_->gameOver();

    if (!started) {
        controlPanel_->setTurnText(QStringLiteral("未开始"));
    } else if (over) {
        Protocol::Stone w = controller_->winner();
        controlPanel_->setTurnText(w == Protocol::Stone::Empty
                                       ? QStringLiteral("和棋")
                                       : QStringLiteral("对局结束"));
    } else if (isLocalTurn()) {
        controlPanel_->setTurnText(
            QStringLiteral("轮到你（%1）剩余 %2 秒")
                .arg(stoneName(localStone())).arg(turnRemaining_));
    } else {
        controlPanel_->setTurnText(
            QStringLiteral("等待对方（%1）").arg(stoneName(opponentStone())));
    }
}

void MainWindow::onCountdownTick() {
    if (turnRemaining_ > 0) {
        --turnRemaining_;
        updateTurnLabel();
    }
}

// ---------------------------------------------------------------------------
// 网络事件
// ---------------------------------------------------------------------------
void MainWindow::onConnected() {
    statusBar()->showMessage(QStringLiteral("已连接，对方地址 %1")
                                 .arg(network_->peerAddress()));
    chatPanel_->appendMessage(QStringLiteral("系统"),
                              QStringLiteral("连接已建立"));
    // 通报身份，便于"获取客户端信息"
    QString name = role_ == Protocol::Role::Server
                 ? QStringLiteral("服务器玩家") : QStringLiteral("客户端玩家");
    network_->sendLine(Protocol::helloMsg(name));
}

void MainWindow::onDisconnected() {
    turnTimer_.stop();
    countdownTimer_.stop();
    exitReplay();
    statusBar()->showMessage(QStringLiteral("连接已断开"));
    chatPanel_->appendMessage(QStringLiteral("系统"),
                              QStringLiteral("对方已断开连接"));
    controlPanel_->setStatus(QStringLiteral("对方已断开连接"));
}

void MainWindow::onNetworkError(const QString& msg) {
    statusBar()->showMessage(QStringLiteral("网络错误：%1").arg(msg));
}

// ---------------------------------------------------------------------------
// 界面交互
// ---------------------------------------------------------------------------
void MainWindow::onStart() {
    if (!network_->isConnected()) {
        QMessageBox::information(this, QStringLiteral("提示"),
                                 QStringLiteral("尚未建立网络连接，无法开始对局。"));
        return;
    }
    exitReplay();
    controller_->startGame();               // 本端开始（黑棋先行）
    network_->sendLine(Protocol::Start);    // 通知对方同时开始
    controlPanel_->setStatus(QStringLiteral("对局开始，黑棋（服务器端）先行"));
    chatPanel_->appendMessage(QStringLiteral("系统"), QStringLiteral("新对局开始"));
}

void MainWindow::onCellClicked(int row, int col) {
    if (replayPos_ >= 0) {
        return; // 回放中不落子
    }
    if (!network_->isConnected()) {
        controlPanel_->setStatus(QStringLiteral("尚未连接，无法落子"));
        return;
    }
    if (!controller_->gameStarted()) {
        controlPanel_->setStatus(QStringLiteral("请先点击“开始”"));
        return;
    }
    if (controller_->gameOver()) {
        controlPanel_->setStatus(QStringLiteral("对局已结束"));
        return;
    }
    if (!isLocalTurn()) {
        controlPanel_->setStatus(QStringLiteral("还没轮到你"));
        return;
    }

    auto result = controller_->placeMove(row, col);
    switch (result) {
    case GameController::Result::Ok:
    case GameController::Result::Win:
    case GameController::Result::Full:
        network_->sendLine(Protocol::moveMsg(row, col)); // 同步给对手
        break;
    case GameController::Result::Occupied:
        controlPanel_->setStatus(QStringLiteral("该位置已有棋子"));
        break;
    case GameController::Result::Invalid:
        controlPanel_->setStatus(QStringLiteral("位置非法"));
        break;
    case GameController::Result::OutOfTurn:
        controlPanel_->setStatus(QStringLiteral("还没轮到你"));
        break;
    default:
        break;
    }
}

void MainWindow::onUndo() {
    if (replayPos_ >= 0) {
        return;
    }
    if (!controller_->gameStarted() || controller_->gameOver()
        || controller_->history().empty()) {
        controlPanel_->setStatus(QStringLiteral("当前无法悔棋"));
        return;
    }
    network_->sendLine(Protocol::UndoReq);
    controlPanel_->setStatus(QStringLiteral("已发送悔棋请求，等待对方同意…"));
}

void MainWindow::onDraw() {
    if (!controller_->gameStarted() || controller_->gameOver()) {
        controlPanel_->setStatus(QStringLiteral("当前无法和棋"));
        return;
    }
    network_->sendLine(Protocol::DrawReq);
    controlPanel_->setStatus(QStringLiteral("已发送和棋请求，等待对方同意…"));
}

void MainWindow::onResign() {
    if (!controller_->gameStarted() || controller_->gameOver()) {
        controlPanel_->setStatus(QStringLiteral("当前无法认输"));
        return;
    }
    controller_->declareWinner(opponentStone());  // 对方获胜
    network_->sendLine(Protocol::Resign);
    chatPanel_->appendMessage(QStringLiteral("系统"), QStringLiteral("你已认输"));
}

void MainWindow::onChatSend(const QString& text) {
    if (!network_->isConnected()) {
        controlPanel_->setStatus(QStringLiteral("尚未连接，无法发送消息"));
        return;
    }
    network_->sendLine(Protocol::chatMsg(text));
    chatPanel_->appendMessage(QStringLiteral("我"), text);
}

// ---------------------------------------------------------------------------
// 对局状态
// ---------------------------------------------------------------------------
void MainWindow::onGameFinished(Protocol::Stone winner) {
    turnTimer_.stop();
    countdownTimer_.stop();
    if (winner == Protocol::Stone::Empty) {
        controlPanel_->setStatus(QStringLiteral("本局和棋"));
    } else if (winner == localStone()) {
        controlPanel_->setStatus(QStringLiteral("你获胜了！"));
    } else {
        controlPanel_->setStatus(QStringLiteral("对方获胜"));
    }
}

// ---------------------------------------------------------------------------
// 落子超时
// ---------------------------------------------------------------------------
void MainWindow::onTurnTimeout() {
    if (!isLocalTurn()) {
        return;
    }
    controller_->declareWinner(opponentStone()); // 超时判负
    network_->sendLine(Protocol::Resign);
    chatPanel_->appendMessage(QStringLiteral("系统"),
                              QStringLiteral("你落子超时，判负"));
}

// ---------------------------------------------------------------------------
// 回放
// ---------------------------------------------------------------------------
void MainWindow::enterReplay() {
    int n = controller_->history().size();
    if (n == 0) {
        controlPanel_->setStatus(QStringLiteral("暂无对局记录可回放"));
        return;
    }
    replayPos_ = n - 1;                    // 从最后一手开始
    boardWidget_->setReplayPosition(replayPos_);
    controlPanel_->setStatus(QStringLiteral("回放中：显示到第 %1 手").arg(n));
}

void MainWindow::exitReplay() {
    replayTimer_.stop();
    replayPos_ = -1;
    boardWidget_->setReplayPosition(-1);
    controlPanel_->setReplayEnabled(controller_->history().size() > 0);
}

void MainWindow::onReplayPlay() {
    if (controller_->history().empty()) {
        controlPanel_->setStatus(QStringLiteral("暂无对局记录可回放"));
        return;
    }
    replayPos_ = 0;
    boardWidget_->setReplayPosition(replayPos_);
    replayTimer_.start();
    controlPanel_->setStatus(QStringLiteral("回放自动播放中…"));
}

void MainWindow::onReplayPrev() {
    int n = controller_->history().size();
    if (n == 0) {
        controlPanel_->setStatus(QStringLiteral("暂无对局记录可回放"));
        return;
    }
    if (replayPos_ < 0) {
        replayPos_ = n - 1;   // 未在回放则先进入回放
    } else if (replayPos_ > 0) {
        --replayPos_;
    }
    replayTimer_.stop();
    boardWidget_->setReplayPosition(replayPos_);
    controlPanel_->setStatus(QStringLiteral("回放中：第 %1 / %2 手")
                                 .arg(replayPos_ + 1).arg(n));
}

void MainWindow::onReplayNext() {
    int n = controller_->history().size();
    if (n == 0) {
        controlPanel_->setStatus(QStringLiteral("暂无对局记录可回放"));
        return;
    }
    if (replayPos_ < 0) {
        replayPos_ = 0;
    } else if (replayPos_ < n - 1) {
        ++replayPos_;
    }
    replayTimer_.stop();
    boardWidget_->setReplayPosition(replayPos_);
    controlPanel_->setStatus(QStringLiteral("回放中：第 %1 / %2 手")
                                 .arg(replayPos_ + 1).arg(n));
}

void MainWindow::onReplayExit() {
    exitReplay();
    controlPanel_->setStatus(QStringLiteral("已退出回放"));
}

void MainWindow::onReplayTick() {
    int n = controller_->history().size();
    if (replayPos_ < n - 1) {
        ++replayPos_;
        boardWidget_->setReplayPosition(replayPos_);
    } else {
        replayTimer_.stop(); // 播放完毕
        controlPanel_->setStatus(QStringLiteral("回放播放完毕"));
    }
}

// ---------------------------------------------------------------------------
// 网络消息分发（对应课程"消息处理"技术点）
// ---------------------------------------------------------------------------
void MainWindow::onLineReceived(const QString& line) {
    const QStringList parts = line.split(' ', Qt::SkipEmptyParts);
    if (parts.isEmpty()) {
        return;
    }
    const QString cmd = parts[0];

    if (cmd == Protocol::Move && parts.size() == 3) {
        int r = parts[1].toInt();
        int c = parts[2].toInt();
        controller_->placeMove(r, c);   // 双方棋盘状态保持一致

    } else if (cmd == Protocol::Start) {
        exitReplay();
        controller_->startGame();
        controlPanel_->setStatus(QStringLiteral("对方开始了新对局"));
        chatPanel_->appendMessage(QStringLiteral("系统"),
                                  QStringLiteral("对方开始了新对局"));

    } else if (cmd == Protocol::Hello && parts.size() >= 2) {
        chatPanel_->appendMessage(QStringLiteral("系统"),
                                  QStringLiteral("对方身份：%1").arg(parts.mid(1).join(' ')));

    } else if (cmd == Protocol::Chat && parts.size() >= 2) {
        chatPanel_->appendMessage(QStringLiteral("对方"), parts.mid(1).join(' '));

    } else if (cmd == Protocol::UndoReq) {
        auto ret = QMessageBox::question(
            this, QStringLiteral("悔棋请求"),
            QStringLiteral("对方请求悔棋，是否同意？"),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::Yes);
        if (ret == QMessageBox::Yes) {
            controller_->undoLastMove();
            network_->sendLine(Protocol::UndoAccept);
            chatPanel_->appendMessage(QStringLiteral("系统"),
                                      QStringLiteral("你同意了对方的悔棋"));
        } else {
            network_->sendLine(Protocol::UndoReject);
        }

    } else if (cmd == Protocol::UndoAccept) {
        controller_->undoLastMove();
        controlPanel_->setStatus(QStringLiteral("对方同意悔棋"));
        chatPanel_->appendMessage(QStringLiteral("系统"),
                                  QStringLiteral("对方同意悔棋"));

    } else if (cmd == Protocol::UndoReject) {
        controlPanel_->setStatus(QStringLiteral("对方拒绝悔棋"));
        chatPanel_->appendMessage(QStringLiteral("系统"),
                                  QStringLiteral("对方拒绝悔棋"));

    } else if (cmd == Protocol::DrawReq) {
        auto ret = QMessageBox::question(
            this, QStringLiteral("和棋请求"),
            QStringLiteral("对方请求和棋，是否同意？"),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::Yes);
        if (ret == QMessageBox::Yes) {
            controller_->declareDraw();
            network_->sendLine(Protocol::DrawAccept);
            chatPanel_->appendMessage(QStringLiteral("系统"),
                                      QStringLiteral("你同意了和棋"));
        } else {
            network_->sendLine(Protocol::DrawReject);
        }

    } else if (cmd == Protocol::DrawAccept) {
        controller_->declareDraw();
        controlPanel_->setStatus(QStringLiteral("对方同意和棋"));

    } else if (cmd == Protocol::DrawReject) {
        controlPanel_->setStatus(QStringLiteral("对方拒绝和棋"));

    } else if (cmd == Protocol::Resign) {
        controller_->declareWinner(localStone());  // 对方认输，本端获胜
        chatPanel_->appendMessage(QStringLiteral("系统"),
                                  QStringLiteral("对方认输"));
    }
}
