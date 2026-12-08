#include "gameserver.h"

#include "../core/protocol.h"

#include <QDateTime>
#include <QJsonArray>
#include <QRandomGenerator>

GameServer::GameServer(QObject* parent) : GameLink(parent) {
    server_ = new QTcpServer(this);
    connect(server_, &QTcpServer::newConnection, this, &GameServer::onNewConnection);
}

GameServer::~GameServer() { stop(); }

bool GameServer::start(quint16 port, bool hostBlack, const QString& hostName) {
    hostBlack_ = hostBlack;
    hostName_ = hostName.isEmpty() ? QStringLiteral("房主") : hostName;
    roomCode_ = makeRoomCode();
    return server_->listen(QHostAddress::Any, port);
}

void GameServer::stop() {
    const auto socks = bufs_.keys();
    for (QTcpSocket* s : socks) s->disconnectFromHost();
    server_->close();
}

quint16 GameServer::actualPort() const { return server_->serverPort(); }

QString GameServer::makeRoomCode() {
    const QString chars = QStringLiteral("ABCDEFGHJKLMNPQRSTUVWXYZ23456789");
    QString code;
    for (int i = 0; i < 4; ++i)
        code += chars.at(QRandomGenerator::global()->bounded(chars.size()));
    return code;
}

void GameServer::sendTo(QTcpSocket* sock, const QJsonObject& obj) {
    if (sock && sock->state() == QAbstractSocket::ConnectedState)
        sock->write(proto::encode(obj));
}

void GameServer::broadcast(const QJsonObject& obj) {
    if (player_) sendTo(player_, obj);
    for (QTcpSocket* s : watchers_) sendTo(s, obj);
}

void GameServer::broadcastWatcherCount() {
    QJsonObject msg{{QStringLiteral("type"), proto::type::Watchers},
                    {QStringLiteral("count"), watchers_.size()}};
    broadcast(msg);
    emit watchersChanged(watchers_.size());
}

QJsonArray GameServer::movesJson() const {
    QJsonArray arr;
    for (const auto& m : moves_) arr.append(QJsonArray{m.first, m.second});
    return arr;
}

QJsonObject GameServer::welcomeMsg(const QString& color) const {
    const QString blackName = hostBlack_ ? hostName_ : playerName_;
    const QString whiteName = hostBlack_ ? playerName_ : hostName_;
    return {{QStringLiteral("type"), proto::type::Welcome},
            {QStringLiteral("color"), color},
            {QStringLiteral("room"), roomCode_},
            {QStringLiteral("blackName"), blackName},
            {QStringLiteral("whiteName"), whiteName},
            {QStringLiteral("blackAI"), false},
            {QStringLiteral("whiteAI"), false},
            {QStringLiteral("moves"), movesJson()},
            {QStringLiteral("watchers"), watchers_.size()}};
}

void GameServer::onNewConnection() {
    while (server_->hasPendingConnections()) {
        QTcpSocket* sock = server_->nextPendingConnection();
        bufs_[sock] = QByteArray();
        connect(sock, &QTcpSocket::readyRead, this, [this, sock]() { onReadyRead(sock); });
        connect(sock, &QTcpSocket::disconnected, this, [this, sock]() { onDisconnected(sock); });
    }
}

void GameServer::onReadyRead(QTcpSocket* sock) {
    bufs_[sock].append(sock->readAll());
    if (bufs_[sock].size() > 64 * 1024) { // 缓冲区超限，断开异常连接
        sock->disconnectFromHost();
        return;
    }
    QJsonObject obj;
    while (proto::takeFrame(bufs_[sock], obj)) handleMessage(sock, obj);
}

void GameServer::onDisconnected(QTcpSocket* sock) {
    bufs_.remove(sock);
    names_.remove(sock);
    if (sock == player_) {
        player_ = nullptr;
        playerName_.clear();
        undoPending_ = false;
        drawPending_ = false;
        if (!over_) {
            over_ = true;
            const QString text = QStringLiteral("对手已断开连接");
            broadcast({{QStringLiteral("type"), proto::type::PeerLeft},
                       {QStringLiteral("text"), text}});
            emit peerLeft(text);
        }
    }
    if (watchers_.removeAll(sock) > 0) broadcastWatcherCount();
    sock->deleteLater();
}

void GameServer::handleMessage(QTcpSocket* sock, const QJsonObject& obj) {
    const QString type = obj[QStringLiteral("type")].toString();

    if (type == QLatin1String(proto::type::Join)) {
        if (names_.contains(sock)) return; // 已 join，忽略重复 join
        QString name = obj[QStringLiteral("name")].toString().trimmed();
        if (name.isEmpty()) name = QStringLiteral("玩家");
        names_[sock] = name;
        const QString role = obj[QStringLiteral("role")].toString();
        if (role == QLatin1String("player") && !player_ && !playerEverJoined_ && !over_) {
            player_ = sock;
            playerName_ = name;
            playerEverJoined_ = true;
            sendTo(sock, welcomeMsg(playerColor() == 1 ? QStringLiteral("black")
                                                       : QStringLiteral("white")));
            emit peerJoined(name);
        } else {
            watchers_.append(sock);
            sendTo(sock, welcomeMsg(QStringLiteral("watcher")));
            broadcastWatcherCount();
        }
        return;
    }

    if (!names_.contains(sock)) return; // 未 join 的消息忽略

    if (type == QLatin1String(proto::type::Move)) {
        if (sock != player_ || over_) return;
        const int r = obj[QStringLiteral("row")].toInt(-1);
        const int c = obj[QStringLiteral("col")].toInt(-1);
        if (!proto::validCoord(r, c) || grid_[r][c] != 0) {
            sendTo(sock, {{QStringLiteral("type"), proto::type::Error},
                          {QStringLiteral("text"), QStringLiteral("非法落子位置")}});
            return;
        }
        if (turnColor() != playerColor()) {
            sendTo(sock, {{QStringLiteral("type"), proto::type::Error},
                          {QStringLiteral("text"), QStringLiteral("还没轮到你落子")}});
            return;
        }
        applyMove(r, c, playerColor());
    } else if (type == QLatin1String(proto::type::Chat)) {
        QString text = obj[QStringLiteral("text")].toString().trimmed();
        if (text.isEmpty()) return;
        if (text.size() > 500) text = text.left(500); // 截断超长文本
        const QString name = names_.value(sock);
        const QString time = QDateTime::currentDateTime().toString(QStringLiteral("HH:mm"));
        broadcast({{QStringLiteral("type"), proto::type::Chat},
                   {QStringLiteral("name"), name},
                   {QStringLiteral("text"), text},
                   {QStringLiteral("time"), time}});
        emit chatReceived(name, text, time);
    } else if (type == QLatin1String(proto::type::UndoReq)) {
        if (sock == player_ && !over_ && !moves_.isEmpty() && !undoPending_) {
            undoPending_ = true; // 转发给房主，等待房主响应
            emit undoRequested();
        }
    } else if (type == QLatin1String(proto::type::UndoResp)) {
        // 仅当服务端确实转发过悔棋申请（房主发起、待玩家响应）时才接受
        if (sock != player_ || over_ || !undoPending_) return;
        undoPending_ = false;
        if (obj[QStringLiteral("accept")].toBool()) applyUndo();
        else emit undoRejected();
    } else if (type == QLatin1String(proto::type::DrawReq)) {
        if (sock == player_ && !over_ && !drawPending_) {
            drawPending_ = true;
            emit drawRequested();
        }
    } else if (type == QLatin1String(proto::type::DrawResp)) {
        if (sock != player_ || over_ || !drawPending_) return;
        drawPending_ = false;
        if (obj[QStringLiteral("accept")].toBool())
            finishGame(QStringLiteral("draw"), QStringLiteral("draw_agreed"));
        else
            emit drawRejected();
    } else if (type == QLatin1String(proto::type::Resign)) {
        if (sock == player_ && !over_)
            finishGame(hostBlack_ ? QStringLiteral("black_win") : QStringLiteral("white_win"),
                       QStringLiteral("resign"));
    }
}

// ---------- 房主本地操作 ----------

void GameServer::sendMove(int r, int c) {
    if (!player_ || over_) return;
    if (!proto::validCoord(r, c) || grid_[r][c] != 0) return;
    if (turnColor() != hostColor()) return;
    applyMove(r, c, hostColor());
}

void GameServer::sendChat(const QString& text) {
    const QString trimmed = text.trimmed();
    if (trimmed.isEmpty()) return;
    const QString time = QDateTime::currentDateTime().toString(QStringLiteral("HH:mm"));
    broadcast({{QStringLiteral("type"), proto::type::Chat},
               {QStringLiteral("name"), hostName_},
               {QStringLiteral("text"), trimmed},
               {QStringLiteral("time"), time}});
    emit chatReceived(hostName_, trimmed, time);
}

void GameServer::sendUndoReq() {
    if (player_ && !over_ && !moves_.isEmpty() && !undoPending_) {
        undoPending_ = true;
        sendTo(player_, {{QStringLiteral("type"), proto::type::UndoReq}});
    }
}

void GameServer::sendUndoResp(bool accept) {
    if (over_ || !undoPending_) return;
    undoPending_ = false;
    if (accept) applyUndo();
    else if (player_)
        sendTo(player_, {{QStringLiteral("type"), proto::type::UndoResp},
                         {QStringLiteral("accept"), false}});
}

void GameServer::sendDrawReq() {
    if (player_ && !over_ && !drawPending_) {
        drawPending_ = true;
        sendTo(player_, {{QStringLiteral("type"), proto::type::DrawReq}});
    }
}

void GameServer::sendDrawResp(bool accept) {
    if (over_ || !drawPending_) return;
    drawPending_ = false;
    if (accept) {
        finishGame(QStringLiteral("draw"), QStringLiteral("draw_agreed"));
    } else if (player_) {
        sendTo(player_, {{QStringLiteral("type"), proto::type::DrawResp},
                         {QStringLiteral("accept"), false}});
    }
}

void GameServer::sendResign() {
    if (over_ || !player_) return;
    finishGame(playerColor() == 1 ? QStringLiteral("black_win") : QStringLiteral("white_win"),
               QStringLiteral("resign"));
}

// ---------- 权威棋局 ----------

void GameServer::applyMove(int r, int c, int color) {
    grid_[r][c] = color;
    moves_.append({r, c});
    broadcast({{QStringLiteral("type"), proto::type::Move},
               {QStringLiteral("row"), r},
               {QStringLiteral("col"), c},
               {QStringLiteral("by"), color == 1 ? QStringLiteral("black")
                                                 : QStringLiteral("white")}});
    emit movePlayed(r, c, color);
    if (checkWin(r, c, color)) {
        finishGame(color == 1 ? QStringLiteral("black_win") : QStringLiteral("white_win"),
                   QStringLiteral("five"));
    } else if (moves_.size() >= 15 * 15) {
        finishGame(QStringLiteral("draw"), QStringLiteral("board_full"));
    }
}

void GameServer::applyUndo() {
    if (moves_.isEmpty()) return;
    const int n = qMin(2, int(moves_.size()));
    for (int i = 0; i < n; ++i) {
        const auto m = moves_.takeLast();
        grid_[m.first][m.second] = 0;
    }
    broadcast({{QStringLiteral("type"), proto::type::Undo},
               {QStringLiteral("count"), n}});
    emit undoApplied(n);
}

void GameServer::finishGame(const QString& result, const QString& reason) {
    if (over_) return;
    over_ = true;
    undoPending_ = false;
    drawPending_ = false;
    broadcast({{QStringLiteral("type"), proto::type::GameOver},
               {QStringLiteral("result"), result},
               {QStringLiteral("reason"), reason}});
    emit gameOver(result, reason);
}

bool GameServer::checkWin(int r, int c, int color) const {
    static const int DR[4] = {0, 1, 1, 1};
    static const int DC[4] = {1, 0, 1, -1};
    for (int d = 0; d < 4; ++d) {
        int len = 1;
        for (int s = 1; s < 5; ++s) {
            const int nr = r + DR[d] * s, nc = c + DC[d] * s;
            if (nr < 0 || nr >= 15 || nc < 0 || nc >= 15 || grid_[nr][nc] != color) break;
            ++len;
        }
        for (int s = 1; s < 5; ++s) {
            const int nr = r - DR[d] * s, nc = c - DC[d] * s;
            if (nr < 0 || nr >= 15 || nc < 0 || nc >= 15 || grid_[nr][nc] != color) break;
            ++len;
        }
        if (len >= 5) return true;
    }
    return false;
}
