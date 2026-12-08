#pragma once

#include <QWidget>

class QCheckBox;
class QLineEdit;
class QRadioButton;

// 创建房间页（服务端）。
class HostScreen : public QWidget {
    Q_OBJECT
public:
    explicit HostScreen(QWidget* parent = nullptr);

signals:
    void backRequested();
    void createRequested(QString nickname, quint16 port, bool hostBlack, bool allowAI);

private:
    QLineEdit* nickEdit_;
    QLineEdit* portEdit_;
    QRadioButton* blackRadio_;
    QRadioButton* whiteRadio_;
    QCheckBox* aiCheck_;
};
