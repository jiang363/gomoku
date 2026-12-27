#include "networksession.h"

#include <QHostAddress>

namespace {
constexpr int kPingIntervalMs = 5000;   // 每 5 秒发一次 PING
constexpr int kPongTimeoutMs  = 15000;  // 15 秒无 PONG 判定断线
}

NetworkSession::NetworkSession(QObject* parent) : QObject(parent) {
    pingTimer_.setInterval(kPingIntervalMs);
    connect(&pingTimer_, &QTimer::timeout, this, &NetworkSession::onPingTimeout);

    pongTimer_.setSingleShot(true);
    pongTimer_.setInterval(kPongTimeoutMs);
    connect(&pongTimer_, &QTimer::timeout, this, &NetworkSession::onPongTimeout);
}

NetworkSession::~NetworkSession() {
    if (socket_) {
        socket_->abort();
        socket_->deleteLater();
    }
    if (server_) {
        server_->close();
        server_->deleteLater();
    }
}

bool NetworkSession::startServer(quint16 port) {
    role_ = Protocol::Role::Server;
    server_ = new QTcpServer(this);
    connect(server_, &QTcpServer::newConnection,
            this, &NetworkSession::onNewConnection);
    // QHostAddress::Any：监听所有网卡，便于局域网联机
    return server_->listen(QHostAddress::Any, port);
}

bool NetworkSession::connectToHost(const QString& host, quint16 port) {
    role_ = Protocol::Role::Client;
    socket_ = new QTcpSocket(this);
    setupSocket(socket_);
    socket_->connectToHost(host, port);
    return true;
}

void NetworkSession::disconnectFromPeer() {
    if (socket_) {
        socket_->disconnectFromHost();
    }
}

bool NetworkSession::isConnected() const {
    return socket_ && socket_->state() == QAbstractSocket::ConnectedState;
}

quint16 NetworkSession::serverPort() const {
    return server_ ? server_->serverPort() : 0;
}

QString NetworkSession::peerAddress() const {
    return socket_ ? socket_->peerAddress().toString() : QString();
}

void NetworkSession::sendLine(const QString& line) {
    if (isConnected()) {
        socket_->write(line.toUtf8());
        socket_->write("\n");
        socket_->flush();
    }
}

void NetworkSession::onNewConnection() {
    if (!server_) {
        return;
    }
    socket_ = server_->nextPendingConnection();
    setupSocket(socket_);
    // 服务器只服务一个对局，接受后停止监听
    server_->close();
    emit connected();
}

void NetworkSession::setupSocket(QTcpSocket* s) {
    connect(s, &QTcpSocket::readyRead, this, &NetworkSession::onReadyRead);
    connect(s, &QTcpSocket::disconnected, this, &NetworkSession::onDisconnected);
    connect(s, &QAbstractSocket::errorOccurred,
            this, &NetworkSession::onSocketError);
}

void NetworkSession::onReadyRead() {
    buffer_.append(socket_->readAll());
    processBuffer();
}

void NetworkSession::processBuffer() {
    int idx;
    while ((idx = buffer_.indexOf('\n')) != -1) {
        QByteArray line = buffer_.left(idx).trimmed();
        buffer_.remove(0, idx + 1);
        if (line.isEmpty()) {
            continue;
        }
        QString text = QString::fromUtf8(line);

        // 心跳处理（内部消化，不上抛给界面）
        if (text == Protocol::Ping) {
            sendLine(Protocol::Pong);
            continue;
        }
        if (text == Protocol::Pong) {
            pongTimer_.stop();
            continue;
        }

        emit lineReceived(text);
    }
}

void NetworkSession::onDisconnected() {
    pingTimer_.stop();
    pongTimer_.stop();
    emit disconnected();
}

void NetworkSession::onSocketError(QAbstractSocket::SocketError e) {
    Q_UNUSED(e);
    if (socket_) {
        emit errorOccurred(socket_->errorString());
    }
}

void NetworkSession::onPingTimeout() {
    if (isConnected()) {
        sendLine(Protocol::Ping);
        if (!pongTimer_.isActive()) {
            pongTimer_.start();
        }
    }
}

void NetworkSession::onPongTimeout() {
    // 长时间未收到 PONG，主动断开（触发 disconnected 信号）
    if (socket_) {
        socket_->abort();
    }
}
