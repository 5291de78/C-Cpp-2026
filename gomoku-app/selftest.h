#pragma once

#include <QObject>
#include <QVector>

class GameClient;
class GameServer;

// --selftest：进程内启动 GameServer + GameClient 经 loopback 完成全流程验证。
class SelfTest : public QObject {
    Q_OBJECT
public:
    explicit SelfTest(QObject* parent = nullptr);

public slots:
    void start();

private:
    struct Expect {
        int r, c, color;
    };
    void fail(const QString& why);
    void pass();
    void scheduleMoves();
    void checkPoint0(); // 奇数手悔棋 + 伪造响应忽略
    void checkPoint1(); // 前 4 手完成
    void onUndoRequested();
    void checkPoint2(); // 悔棋完成
    void aiVerify();
    void localGameVerify(); // 人机模式纯逻辑：轮流落子/悔棋/五连判胜
    void protocolVerify();  // takeFrame 坏帧 / validCoord
    void finalCheck();

    GameServer* server_ = nullptr;
    GameClient* client_ = nullptr;
    GameClient* watcher_ = nullptr;
    bool done_ = false;

    QVector<Expect> clientMoves_, watcherMoves_;
    QVector<QPair<QString, QString>> serverChat_, clientChat_, watcherChat_;
    int clientUndo_ = 0, watcherUndo_ = 0, serverUndo_ = 0;
    QString clientGameOver_, serverGameOver_, watcherGameOver_;
    QString clientError_;
    int watcherCountSeen_ = -1;
};
