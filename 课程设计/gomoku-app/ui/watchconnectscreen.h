#pragma once

#include <QWidget>

class QLabel;
class QLineEdit;
class QPushButton;

// 旁观连接页：输入服务端地址、端口、昵称后连接。
class WatchConnectScreen : public QWidget {
    Q_OBJECT
public:
    explicit WatchConnectScreen(QWidget* parent = nullptr);

    void setConnecting(bool on); // connecting 状态

signals:
    void backRequested();
    void connectRequested(QString nickname, QString host, quint16 port);

private:
    QLineEdit* nickEdit_;
    QLineEdit* hostEdit_;
    QLineEdit* portEdit_;
    QLabel* statusLabel_;
    QPushButton* connBtn_;
};
