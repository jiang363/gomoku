# 联机对弈五子棋（课题4）

基于 **C++ / Qt 6** 的网络五子棋对弈程序。服务器端执黑棋，客户端执白棋，
支持网络对弈、自动判胜、悔棋、和棋、认输、游戏回放（链表实现）、互发消息、
断线检测、落子超时处理等功能。

## 环境要求

- macOS（Apple 芯片）+ Homebrew
- Qt 6（含 Widgets、Network），已通过 `brew install qt` 安装
- CMake ≥ 3.16
- 编译器：Apple clang（支持 C++17）

## 编译

```bash
cd gomoku
cmake -S . -B build -DCMAKE_PREFIX_PATH=/opt/homebrew
cmake --build build -j
```

## 运行

```bash
./build/gomoku
```

启动后弹出设置对话框：

- **服务器（执黑棋）**：选择"服务器"，点击确定即开始监听端口，等待客户端连接
- **客户端（执白棋）**：选择"客户端"，填入服务器 IP（本机测试填 `127.0.0.1`），点击确定

> 本机自测：开两个终端，分别运行两次程序，一个当服务器、一个当客户端连 127.0.0.1。

## 操作说明

| 按钮 | 功能 |
|---|---|
| 开始 | 开始/重开一局（黑棋先行） |
| 悔棋 | 向对方发起悔棋请求 |
| 和棋 | 向对方发起和棋请求 |
| 认输 | 直接判负，对方获胜 |
| 落子超时 | 轮到你时右侧会倒计时，超时自动判负（秒数在启动对话框里设置） |
| ◀ 上一步 / 下一步 ▶ | 逐步回放对局 |
| 自动播放 | 从头自动播放整盘对局 |
| 退出回放 | 返回实时棋盘 |

## 网络协议

所有消息为一行文本，换行分隔（见 `src/protocol.h`）：

- `MOVE r c` / `START` / `HELLO name`
- `UNDO_REQ/ACCEPT/REJECT`、`DRAW_REQ/ACCEPT/REJECT`、`RESIGN`
- `CHAT text`
- `PING` / `PONG`（心跳，用于断线检测）

## 目录结构

```
├── CMakeLists.txt       工程构建脚本
├── README.md
├── resources/           资源文件
│   ├── resources.qrc        Qt 资源清单
│   └── icons/app_icon.png   程序图标
├── ui-design/           UI 设计文件
│   ├── UI设计说明.md        界面结构、控件、配色、交互说明
│   └── 界面布局图.txt        布局图
└── src/
    ├── main.cpp            入口 + 启动对话框
    ├── protocol.h          协议与枚举定义
    ├── board.h/.cpp        棋盘逻辑（落子、五连珠判胜）
    ├── movelist.h/.cpp     手写链表（回放记录）
    ├── gamecontroller.h/.cpp 对局状态机
    ├── networksession.h/.cpp TCP 通信 + 心跳
    ├── boardwidget.h/.cpp  棋盘绘制（QPainter）
    ├── controlpanel.h/.cpp 游戏控制面板
    ├── chatpanel.h/.cpp    聊天面板
    └── mainwindow.h/.cpp   主窗体调度
```
