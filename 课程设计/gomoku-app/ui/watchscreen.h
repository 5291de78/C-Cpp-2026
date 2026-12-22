#pragma once

#include <QWidget>

class BoardWidget;
class GameClient;
class QLabel;
class QLineEdit;
class QListWidget;

// 旁观对局页：只读棋盘 + 对局信息 + 观众聊天室。
class WatchScreen : public QWidget {
    Q_OBJECT
public:
    WatchScreen(GameClient* client, QWidget* parent = nullptr);

signals:
    void leaveRequested();

private:
    GameClient* client_; // 不拥有
    BoardWidget* board_;
    QLabel* statusText_;
    QLabel* onlineLabel_;
    QLabel* blackLabel_;
    QLabel* whiteLabel_;
    QListWidget* chatList_;
    QLineEdit* chatEdit_;
    int moveCount_ = 0;
};
