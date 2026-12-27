#pragma once

#include <QString>

// ============================================================================
// 网络通信协议 & 全局枚举定义
//
// 所有消息均为一行文本，以换行符 '\n' 分隔，字段之间用空格分隔：
//   MOVE r c          落子（r、c 为 0~14 的棋盘行列号）
//   UNDO_REQ          请求悔棋
//   UNDO_ACCEPT       同意悔棋
//   UNDO_REJECT       拒绝悔棋
//   DRAW_REQ          请求和棋
//   DRAW_ACCEPT       同意和棋
//   DRAW_REJECT       拒绝和棋
//   RESIGN            认输
//   CHAT <任意文本>   聊天消息
//   START             开始 / 重开一局
//   HELLO <名字>      建立连接后通报身份（用于"获取客户端信息"）
//   PING / PONG       心跳探测（用于"网络状态测试 / 检测对方断线"）
// ============================================================================

namespace Protocol {

// 枚举：格子 / 棋子状态 —— 满足课程"枚举"技术点
enum class Stone {
    Empty = 0,  // 无棋子
    Black = 1,  // 黑棋（服务器端）
    White = 2   // 白棋（客户端）
};

// 枚举：本程序在网络中的角色 —— 满足课程"枚举"技术点
enum class Role {
    Server,  // 服务器端：持黑棋
    Client   // 客户端：持白棋
};

// ---- 消息命令字符串 ----
inline const QString Move      = QStringLiteral("MOVE");
inline const QString UndoReq   = QStringLiteral("UNDO_REQ");
inline const QString UndoAccept= QStringLiteral("UNDO_ACCEPT");
inline const QString UndoReject= QStringLiteral("UNDO_REJECT");
inline const QString DrawReq   = QStringLiteral("DRAW_REQ");
inline const QString DrawAccept= QStringLiteral("DRAW_ACCEPT");
inline const QString DrawReject= QStringLiteral("DRAW_REJECT");
inline const QString Resign    = QStringLiteral("RESIGN");
inline const QString Chat      = QStringLiteral("CHAT");
inline const QString Start     = QStringLiteral("START");
inline const QString Hello     = QStringLiteral("HELLO");
inline const QString Ping      = QStringLiteral("PING");
inline const QString Pong      = QStringLiteral("PONG");

// 便捷构造消息
inline QString moveMsg(int row, int col) {
    return Move + QStringLiteral(" %1 %2").arg(row).arg(col);
}
inline QString chatMsg(const QString& text) {
    return Chat + QStringLiteral(" ") + text;
}
inline QString helloMsg(const QString& name) {
    return Hello + QStringLiteral(" ") + name;
}

} // namespace Protocol
