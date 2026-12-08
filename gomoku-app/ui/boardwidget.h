#pragma once

#include <QPair>
#include <QVector>
#include <QWidget>

// 自绘棋盘：木色底、15x15 路、星位、渐变棋子、最后一手红点、悬停预览、获胜连线。
// 坐标 0 起始；颜色 1=黑 2=白。
class BoardWidget : public QWidget {
    Q_OBJECT
public:
    explicit BoardWidget(QWidget* parent = nullptr);

    void clear();
    void placeStone(int row, int col, int color);
    void removeLast(int count); // 撤销最后 count 手（需要历史）
    void setMoves(const QVector<QPair<int, int>>& moves); // 重建整盘
    void setWinLine(const QVector<QPair<int, int>>& line);
    void setReadOnly(bool ro);
    void setPreviewColor(int color);

    QSize sizeHint() const override { return {640, 640}; }
    QSize minimumSizeHint() const override { return {400, 400}; }

signals:
    void moveRequested(int row, int col);

protected:
    void paintEvent(QPaintEvent*) override;
    void mouseMoveEvent(QMouseEvent* e) override;
    void mouseReleaseEvent(QMouseEvent* e) override;
    void leaveEvent(QEvent*) override;

private:
    QPoint toCell(const QPointF& pos) const; // 返回 (row,col)，无效返回 (-1,-1)
    QPointF cellCenter(int row, int col) const;
    double cellSize() const;
    double margin() const;
    void drawStone(QPainter& p, int row, int col, int color, double alpha);

    QVector<QPair<int, int>> history_;
    int grid_[15][15]{};
    bool readOnly_ = true;
    int previewColor_ = 1;
    int hoverR_ = -1, hoverC_ = -1;
    QVector<QPair<int, int>> winLine_;
};
