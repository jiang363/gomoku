#pragma once

#include <QObject>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTimer>

#include "protocol.h"

// ============================================================================
// NetworkSession —— TCP 网络通信（Socket 编程，对应课程"Socket网络编程"）
// 封装了服务器端（监听并接受一个客户端）和客户端（主动连接）两种角色，
// 上层通过信号 connected/disconnected/lineReceived 收发按行组织的文本消息。
// 同时内置 PING/PONG 心跳，实现"网络状态测试 / 检测对方断线"。
// ============================================================================
class NetworkSession : public QObject {
    Q_OBJECT
public:
    explicit NetworkSession(QObject* parent = nullptr);
    ~NetworkSession() override;

    // 作为服务器监听端口（成功返回 true）
    bool startServer(quint16 port);
    // 作为客户端连接服务器（成功发起返回 true，结果通过信号通知）
    bool connectToHost(const QString& host, quint16 port);
    // 主动断开
    void disconnectFromPeer();

    bool isConnected() const;
    quint16 serverPort() const;      // 服务器实际监听端口（自动分配时有用）
    QString peerAddress() const;     // 对方地址（用于"获取客户端信息"）

    // 发送一行消息（自动追加换行）
    void sendLine(const QString& line);

signals:
    void connected();                       // 连接建立
    void disconnected();                    // 连接断开（含心跳超时）
    void lineReceived(const QString& line); // 收到一行消息（不含 PING/PONG）
    void errorOccurred(const QString& msg); // 出错信息

private slots:
    void onNewConnection();
    void onReadyRead();
    void onDisconnected();
    void onSocketError(QAbstractSocket::SocketError e);
    void onPingTimeout();      // 发 PING
    void onPongTimeout();      // 长时间无 PONG，判定断线

private:
    void setupSocket(QTcpSocket* s);
    void processBuffer();

    Protocol::Role role_ = Protocol::Role::Server;
    QTcpServer* server_ = nullptr;
    QTcpSocket* socket_ = nullptr;
    QByteArray buffer_;        // 接收缓冲区（可能粘包/半包）

    QTimer pingTimer_;         // 周期发 PING
    QTimer pongTimer_;         // 等待 PONG 的超时计时器
};
