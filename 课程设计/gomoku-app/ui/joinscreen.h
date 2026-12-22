#pragma once

#include <QWidget>

class QCheckBox;
class QLabel;
class QLineEdit;

// 加入房间页（客户端）。
class JoinScreen : public QWidget {
    Q_OBJECT
public:
    explicit JoinScreen(QWidget* parent = nullptr);

signals:
    void backRequested();
    void joinRequested(QString nickname, QString host, quint16 port, bool allowAI);

private:
    QLineEdit* nickEdit_;
    QLineEdit* hostEdit_;
    QLineEdit* portEdit_;
    QLabel* statusLabel_;
    QCheckBox* aiCheck_;
};
