#pragma once

#include <QObject>

// 对局链路抽象：房主侧由 GameServer 本地直调实现，客户端侧由 GameClient 走 socket 实现。
// 颜色编码：1=黑 2=白。
class GameLink : public QObject {
    Q_OBJECT
public:
    using QObject::QObject;

    virtual void sendMove(int row, int col) = 0;
    virtual void sendChat(const QString& text) = 0;
    virtual void sendUndoReq() = 0;
    virtual void sendUndoResp(bool accept) = 0;
    virtual void sendDrawReq() = 0;
    virtual void sendDrawResp(bool accept) = 0;
    virtual void sendResign() = 0;

signals:
    void movePlayed(int row, int col, int color);
    void undoApplied(int count);
    void chatReceived(QString name, QString text, QString time);
    void undoRequested();
    void undoRejected();
    void drawRequested();
    void drawRejected();
    void gameOver(QString result, QString reason);
    void watchersChanged(int count);
    void peerLeft(QString text);
    void errorOccurred(QString text);
};
