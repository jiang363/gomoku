#pragma once

#include <QWidget>
#include "gamecontroller.h"


// 负责：绘制棋盘线、星位、棋子；响应鼠标点击转换为棋盘坐标；
//       支持回放模式（按链表历史只显示前 N 步）。

class BoardWidget : public QWidget {
    Q_OBJECT
public:
    explicit BoardWidget(GameController* controller, QWidget* parent = nullptr);

    // 进入回放模式：replayPos 表示显示历史中第 0..replayPos 步（-1 = 正常对局）
    void setReplayPosition(int replayPos);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

signals:
    void cellClicked(int row, int col);  // 正常模式下点击棋盘时发出

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    void recalcGeometry();                 // 根据控件尺寸计算格子大小/边距
    QPoint cellToPixel(int r, int c) const; // 格子中心 -> 像素
    bool pixelToCell(const QPoint& p, int& r, int& c) const; // 像素 -> 格子
    void drawStones(QPainter& painter, int lastR, int lastC);

    GameController* controller_;
    int replayPos_ = -1;   // -1 表示正常对局（显示棋盘实时状态）
    int cellSize_ = 40;    // 相邻两条线间距（像素）
    int margin_ = 30;      // 棋盘边缘到控件边界的留白
    QPoint origin_;        // 棋盘左上角（第一条线的交点）像素坐标
};
