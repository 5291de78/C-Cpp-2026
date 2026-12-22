#include "boardwidget.h"

#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>

BoardWidget::BoardWidget(QWidget* parent) : QWidget(parent) {
    setMouseTracking(true);
    memset(grid_, 0, sizeof(grid_));
}

void BoardWidget::clear() {
    memset(grid_, 0, sizeof(grid_));
    history_.clear();
    winLine_.clear();
    hoverR_ = hoverC_ = -1;
    update();
}

void BoardWidget::placeStone(int row, int col, int color) {
    if (row < 0 || row >= 15 || col < 0 || col >= 15) return;
    grid_[row][col] = color;
    history_.append({row, col});
    update();
}

void BoardWidget::removeLast(int count) {
    for (int i = 0; i < count && !history_.isEmpty(); ++i) {
        const auto m = history_.takeLast();
        grid_[m.first][m.second] = 0;
    }
    winLine_.clear();
    update();
}

void BoardWidget::setMoves(const QVector<QPair<int, int>>& moves) {
    clear();
    for (int i = 0; i < moves.size(); ++i)
        placeStone(moves[i].first, moves[i].second, (i % 2 == 0) ? 1 : 2);
}

void BoardWidget::setWinLine(const QVector<QPair<int, int>>& line) {
    winLine_ = line;
    update();
}

void BoardWidget::setReadOnly(bool ro) {
    readOnly_ = ro;
    if (ro) hoverR_ = hoverC_ = -1;
    update();
}

void BoardWidget::setPreviewColor(int color) { previewColor_ = color; }

double BoardWidget::margin() const { return cellSize() * 0.9; }

double BoardWidget::cellSize() const {
    return qMin(width(), height()) / 15.8;
}

QPointF BoardWidget::cellCenter(int row, int col) const {
    const double m = margin(), cs = cellSize();
    const double ox = (width() - (m * 2 + cs * 14)) / 2.0;
    const double oy = (height() - (m * 2 + cs * 14)) / 2.0;
    return {ox + m + col * cs, oy + m + row * cs};
}

QPoint BoardWidget::toCell(const QPointF& pos) const {
    const double m = margin(), cs = cellSize();
    const double ox = (width() - (m * 2 + cs * 14)) / 2.0;
    const double oy = (height() - (m * 2 + cs * 14)) / 2.0;
    const int col = qRound((pos.x() - ox - m) / cs);
    const int row = qRound((pos.y() - oy - m) / cs);
    if (row < 0 || row >= 15 || col < 0 || col >= 15) return {-1, -1};
    const QPointF center = cellCenter(row, col);
    if (qAbs(pos.x() - center.x()) > cs * 0.5 || qAbs(pos.y() - center.y()) > cs * 0.5)
        return {-1, -1};
    return {row, col};
}

void BoardWidget::drawStone(QPainter& p, int row, int col, int color, double alpha) {
    const QPointF c = cellCenter(row, col);
    const double r = cellSize() * 0.42;
    QRadialGradient g(c + QPointF(-r * 0.3, -r * 0.3), r * 1.4);
    if (color == 1) {
        g.setColorAt(0, QColor(120, 120, 120));
        g.setColorAt(1, QColor(10, 10, 10));
    } else {
        g.setColorAt(0, QColor(255, 255, 255));
        g.setColorAt(1, QColor(190, 190, 190));
    }
    p.save();
    p.setOpacity(alpha);
    p.setBrush(g);
    p.setPen(QPen(color == 1 ? QColor(30, 30, 30) : QColor(150, 150, 150), 1));
    p.drawEllipse(c, r, r);
    p.restore();
}

void BoardWidget::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    // 木色底
    p.fillRect(rect(), QColor(0xE3, 0xB7, 0x6B));
    const QPointF tl = cellCenter(0, 0);
    const QPointF br = cellCenter(14, 14);
    p.fillRect(QRectF(tl, br).adjusted(-margin() * 0.6, -margin() * 0.6,
                                       margin() * 0.6, margin() * 0.6),
               QColor(0xEC, 0xC8, 0x83));

    // 网格线
    p.setPen(QPen(QColor(90, 60, 20), 1));
    for (int i = 0; i < 15; ++i) {
        p.drawLine(cellCenter(i, 0), cellCenter(i, 14));
        p.drawLine(cellCenter(0, i), cellCenter(14, i));
    }
    p.setPen(QPen(QColor(90, 60, 20), 2));
    p.drawRect(QRectF(tl, br));

    // 星位：行列 {3,7,11} 的 9 个交叉点
    p.setBrush(QColor(90, 60, 20));
    p.setPen(Qt::NoPen);
    for (int r : {3, 7, 11})
        for (int c : {3, 7, 11})
            p.drawEllipse(cellCenter(r, c), cellSize() * 0.08, cellSize() * 0.08);

    // 棋子
    for (int r = 0; r < 15; ++r)
        for (int c = 0; c < 15; ++c)
            if (grid_[r][c] != 0) drawStone(p, r, c, grid_[r][c], 1.0);

    // 悬停预览
    if (!readOnly_ && hoverR_ >= 0 && grid_[hoverR_][hoverC_] == 0)
        drawStone(p, hoverR_, hoverC_, previewColor_, 0.45);

    // 最后一手红点
    if (!history_.isEmpty()) {
        const auto m = history_.last();
        p.setBrush(QColor(0xD9, 0x30, 0x25));
        p.setPen(Qt::NoPen);
        p.drawEllipse(cellCenter(m.first, m.second), cellSize() * 0.1, cellSize() * 0.1);
    }

    // 获胜五子连线
    if (winLine_.size() >= 2) {
        p.setPen(QPen(QColor(0xD9, 0x30, 0x25), qMax(3.0, cellSize() * 0.08),
                      Qt::SolidLine, Qt::RoundCap));
        p.drawLine(cellCenter(winLine_.first().first, winLine_.first().second),
                   cellCenter(winLine_.last().first, winLine_.last().second));
    }
}

void BoardWidget::mouseMoveEvent(QMouseEvent* e) {
    if (readOnly_) return;
    const QPoint cell = toCell(e->position());
    const int r = cell.x(), c = cell.y();
    if (r != hoverR_ || c != hoverC_) {
        hoverR_ = r;
        hoverC_ = c;
        setCursor(r >= 0 && grid_[r][c] == 0 ? Qt::PointingHandCursor : Qt::ArrowCursor);
        update();
    }
}

void BoardWidget::mouseReleaseEvent(QMouseEvent* e) {
    if (readOnly_ || e->button() != Qt::LeftButton) return;
    const QPoint cell = toCell(e->position());
    if (cell.x() >= 0 && grid_[cell.x()][cell.y()] == 0)
        emit moveRequested(cell.x(), cell.y());
}

void BoardWidget::leaveEvent(QEvent*) {
    hoverR_ = hoverC_ = -1;
    unsetCursor();
    update();
}
