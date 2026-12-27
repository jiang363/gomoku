#include "boardwidget.h"

#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <cmath>

BoardWidget::BoardWidget(GameController* controller, QWidget* parent)
    : QWidget(parent), controller_(controller) {
    setMouseTracking(false);
}

void BoardWidget::setReplayPosition(int replayPos) {
    replayPos_ = replayPos;
    update();
}

QSize BoardWidget::sizeHint() const {
    return QSize(640, 640);
}

QSize BoardWidget::minimumSizeHint() const {
    return QSize(400, 400);
}

void BoardWidget::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    recalcGeometry();
}

void BoardWidget::recalcGeometry() {
    // 让棋盘占满控件并保持正方形：取宽高较小者
    int side = qMin(width(), height());
    cellSize_ = qMax(1, (side - 2 * margin_) / (Board::Size - 1));
    int boardPx = cellSize_ * (Board::Size - 1);
    origin_ = QPoint((width() - boardPx) / 2, (height() - boardPx) / 2);
}

QPoint BoardWidget::cellToPixel(int r, int c) const {
    return QPoint(origin_.x() + c * cellSize_,
                  origin_.y() + r * cellSize_);
}

bool BoardWidget::pixelToCell(const QPoint& p, int& r, int& c) const {
    double cc = double(p.x() - origin_.x()) / cellSize_;
    double rr = double(p.y() - origin_.y()) / cellSize_;
    c = int(std::lround(cc));
    r = int(std::lround(rr));
    if (!Board::inRange(r, c)) {
        return false;
    }
    // 距离校验：点击位置须靠近格子中心
    QPoint center = cellToPixel(r, c);
    QPoint d = p - center;
    if (std::abs(d.x()) > cellSize_ * 0.45 || std::abs(d.y()) > cellSize_ * 0.45) {
        return false;
    }
    return true;
}

void BoardWidget::mousePressEvent(QMouseEvent* event) {
    if (event->button() != Qt::LeftButton) {
        return;
    }
    if (replayPos_ >= 0) {
        return; // 回放模式下不接受落子
    }
    int r, c;
    if (pixelToCell(event->pos(), r, c)) {
        emit cellClicked(r, c);
    }
}

void BoardWidget::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    // 背景
    painter.fillRect(rect(), QColor(222, 179, 122));  // 木色

    // 棋盘线
    QPen linePen(QColor(0, 0, 0), 1);
    painter.setPen(linePen);
    for (int i = 0; i < Board::Size; ++i) {
        QPoint h0 = cellToPixel(i, 0);
        QPoint h1 = cellToPixel(i, Board::Size - 1);
        painter.drawLine(h0, h1);                 // 横线
        QPoint v0 = cellToPixel(0, i);
        QPoint v1 = cellToPixel(Board::Size - 1, i);
        painter.drawLine(v0, v1);                 // 竖线
    }

    // 星位（天元 + 四角星）
    painter.setBrush(QColor(0, 0, 0));
    painter.setPen(Qt::NoPen);
    const int stars[5][2] = { {7, 7}, {3, 3}, {3, 11}, {11, 3}, {11, 11} };
    for (auto& s : stars) {
        QPoint p = cellToPixel(s[0], s[1]);
        painter.drawEllipse(p, 4, 4);
    }

    // 棋子
    int lastR = -1, lastC = -1;
    controller_->lastMove(lastR, lastC);
    drawStones(painter, lastR, lastC);
}

void BoardWidget::drawStones(QPainter& painter, int lastR, int lastC) {
    if (replayPos_ >= 0) {
        // 回放模式：只显示历史中前 replayPos_+1 步
        for (int i = 0; i <= replayPos_; ++i) {
            const MoveNode* n = controller_->history().at(i);
            if (!n) {
                break;
            }
            QPoint p = cellToPixel(n->row, n->col);
            bool last = (i == replayPos_);
            // 黑棋/白棋
            QColor fill = (n->stone == Protocol::Stone::Black)
                        ? QColor(20, 20, 20) : QColor(245, 245, 245);
            painter.setPen(QPen(QColor(60, 60, 60), 1));
            painter.setBrush(fill);
            painter.drawEllipse(p, cellSize_ / 2 - 2, cellSize_ / 2 - 2);
            if (last) {
                painter.setBrush(QColor(220, 40, 40));
                painter.setPen(Qt::NoPen);
                painter.drawEllipse(p, 3, 3); // 红点标记最后一步
            }
        }
        return;
    }

    // 正常模式：直接读棋盘
    for (int r = 0; r < Board::Size; ++r) {
        for (int c = 0; c < Board::Size; ++c) {
            Stone s = controller_->board().at(r, c);
            if (s == Stone::Empty) {
                continue;
            }
            QPoint p = cellToPixel(r, c);
            QColor fill = (s == Protocol::Stone::Black)
                        ? QColor(20, 20, 20) : QColor(245, 245, 245);
            painter.setPen(QPen(QColor(60, 60, 60), 1));
            painter.setBrush(fill);
            painter.drawEllipse(p, cellSize_ / 2 - 2, cellSize_ / 2 - 2);
        }
    }

    // 高亮最后一步
    if (lastR >= 0) {
        painter.setBrush(QColor(220, 40, 40));
        painter.setPen(Qt::NoPen);
        painter.drawEllipse(cellToPixel(lastR, lastC), 3, 3);
    }
}
