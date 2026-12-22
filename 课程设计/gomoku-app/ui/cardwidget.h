#pragma once

#include <QFrame>
#include <QMouseEvent>
#include <QStyle>

// 可点击的白色圆角卡片。
class CardWidget : public QFrame {
    Q_OBJECT
public:
    explicit CardWidget(QWidget* parent = nullptr) : QFrame(parent) {
        setObjectName(QStringLiteral("card"));
    }

    void setSelected(bool on) {
        selected_ = on;
        setProperty("selected", on);
        style()->unpolish(this);
        style()->polish(this);
    }
    bool isSelected() const { return selected_; }

signals:
    void clicked();

protected:
    void mouseReleaseEvent(QMouseEvent* e) override {
        if (e->button() == Qt::LeftButton && rect().contains(e->pos())) emit clicked();
        QFrame::mouseReleaseEvent(e);
    }

private:
    bool selected_ = false;
};
