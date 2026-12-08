#pragma once

#include "gamelink.h"

#include <QHash>
#include <QList>
#include <QPair>
#include <QTcpServer>
#include <QTcpSocket>
#include <QVector>

// 服务端：房主 App 内嵌，维护权威棋局（无禁手，五连即胜）。
class GameServer : public GameLink {
    Q_OBJECT
public:
    explicit GameServer(QObject* parent = nullptr);
    ~GameServer() override;

    // port=0 时由系统分配空闲端口。hostBlack 表示房主执黑。
    bool start(quint16 port, bool hostBlack, const QString& hostName);
    void stop();

    quint16 actualPort() const;
    QString roomCode() const { return roomCode_; }
    bool hostIsBlack() const { return hostBlack_; }
    int moveCount() const { return moves_.size(); }
    QVector<QPair<int, int>> moves() const { return moves_; }
    int cell(int r, int c) const { return grid_[r][c]; }
    bool isOver() const { return over_; }

    // 房主本地操作（GameLink 接口，直接进入权威逻辑）
    void sendMove(int row, int col) override;
    void sendChat(const QString& text) override;
    void sendUndoReq() override;
    void sendUndoResp(bool accept) override;
    void sendDrawReq() override;
    void sendDrawResp(bool accept) override;
    void sendResign() override;

signals:
    void peerJoined(QString name);

private:
    void onNewConnection();
    void onReadyRead(QTcpSocket* sock);
    void onDisconnected(QTcpSocket* sock);
    void handleMessage(QTcpSocket* sock, const QJsonObject& obj);

    void applyMove(int r, int c, int color);
    void applyUndo();
    void finishGame(const QString& result, const QString& reason);
    bool checkWin(int r, int c, int color) const;
    int turnColor() const { return moves_.size() % 2 == 0 ? 1 : 2; }
    int playerColor() const { return hostBlack_ ? 2 : 1; }
    int hostColor() const { return hostBlack_ ? 1 : 2; }

    void sendTo(QTcpSocket* sock, const QJsonObject& obj);
    void broadcast(const QJsonObject& obj);
    void broadcastWatcherCount();
    QJsonObject welcomeMsg(const QString& color) const;
    QJsonArray movesJson() const;
    static QString makeRoomCode();

    QTcpServer* server_ = nullptr;
    QTcpSocket* player_ = nullptr;
    QString playerName_;
    bool playerEverJoined_ = false;
    QList<QTcpSocket*> watchers_;
    QHash<QTcpSocket*, QByteArray> bufs_;
    QHash<QTcpSocket*, QString> names_;
    QVector<QPair<int, int>> moves_;
    int grid_[15][15]{};
    bool hostBlack_ = true;
    QString hostName_;
    bool over_ = false;
    bool undoPending_ = false; // 有待决的悔棋申请（已转发、尚未响应）
    bool drawPending_ = false; // 有待决的和棋申请
    QString roomCode_;
};
