#pragma once

#include "gamelink.h"

#include <QPair>
#include <QTcpSocket>
#include <QVector>

// 客户端：加入房间（role=player）与旁观（role=watcher）共用。
class GameClient : public GameLink {
    Q_OBJECT
public:
    explicit GameClient(QObject* parent = nullptr);

    void connectToServer(const QString& host, quint16 port,
                         const QString& name, const QString& role);
    void close();

    void sendMove(int row, int col) override;
    void sendChat(const QString& text) override;
    void sendUndoReq() override;
    void sendUndoResp(bool accept) override;
    void sendDrawReq() override;
    void sendDrawResp(bool accept) override;
    void sendResign() override;

    // welcome 解析结果
    QString color;      // "black" / "white" / "watcher"
    QString room;
    QString blackName, whiteName;
    bool blackAI = false, whiteAI = false;
    int watchers = 0;
    QVector<QPair<int, int>> initialMoves;

signals:
    void socketConnected();
    void welcomeReceived();
    void connectFailed(QString error);
    void socketClosed();

private:
    void onReadyRead();
    void handle(const QJsonObject& obj);
    void write(const QJsonObject& obj);

    QTcpSocket* sock_;
    QByteArray buf_;
    QString name_, role_;
};
