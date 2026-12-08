#include "gameclient.h"

#include "../core/protocol.h"

#include <QJsonArray>

GameClient::GameClient(QObject* parent) : GameLink(parent), sock_(new QTcpSocket(this)) {
    connect(sock_, &QTcpSocket::readyRead, this, &GameClient::onReadyRead);
    connect(sock_, &QTcpSocket::connected, this, [this]() {
        write({{QStringLiteral("type"), proto::type::Join},
               {QStringLiteral("name"), name_},
               {QStringLiteral("role"), role_}});
        emit socketConnected();
    });
    connect(sock_, &QTcpSocket::disconnected, this, &GameClient::socketClosed);
    connect(sock_, &QTcpSocket::errorOccurred, this, [this](QAbstractSocket::SocketError) {
        emit connectFailed(sock_->errorString());
    });
}

void GameClient::connectToServer(const QString& host, quint16 port,
                                 const QString& name, const QString& role) {
    name_ = name;
    role_ = role;
    sock_->connectToHost(host, port);
}

void GameClient::close() { sock_->disconnectFromHost(); }

void GameClient::write(const QJsonObject& obj) {
    if (sock_->state() == QAbstractSocket::ConnectedState)
        sock_->write(proto::encode(obj));
}

void GameClient::sendMove(int row, int col) {
    write({{QStringLiteral("type"), proto::type::Move},
           {QStringLiteral("row"), row},
           {QStringLiteral("col"), col}});
}

void GameClient::sendChat(const QString& text) {
    write({{QStringLiteral("type"), proto::type::Chat},
           {QStringLiteral("text"), text}});
}

void GameClient::sendUndoReq() {
    write({{QStringLiteral("type"), proto::type::UndoReq}});
}

void GameClient::sendUndoResp(bool accept) {
    write({{QStringLiteral("type"), proto::type::UndoResp},
           {QStringLiteral("accept"), accept}});
}

void GameClient::sendDrawReq() {
    write({{QStringLiteral("type"), proto::type::DrawReq}});
}

void GameClient::sendDrawResp(bool accept) {
    write({{QStringLiteral("type"), proto::type::DrawResp},
           {QStringLiteral("accept"), accept}});
}

void GameClient::sendResign() {
    write({{QStringLiteral("type"), proto::type::Resign}});
}

void GameClient::onReadyRead() {
    buf_.append(sock_->readAll());
    if (buf_.size() > 64 * 1024) { // 缓冲区超限，断开异常连接
        sock_->disconnectFromHost();
        return;
    }
    QJsonObject obj;
    while (proto::takeFrame(buf_, obj)) handle(obj);
}

void GameClient::handle(const QJsonObject& obj) {
    const QString type = obj[QStringLiteral("type")].toString();

    if (type == QLatin1String(proto::type::Welcome)) {
        color = obj[QStringLiteral("color")].toString();
        room = obj[QStringLiteral("room")].toString();
        blackName = obj[QStringLiteral("blackName")].toString();
        whiteName = obj[QStringLiteral("whiteName")].toString();
        blackAI = obj[QStringLiteral("blackAI")].toBool();
        whiteAI = obj[QStringLiteral("whiteAI")].toBool();
        watchers = obj[QStringLiteral("watchers")].toInt();
        initialMoves.clear();
        for (const auto& v : obj[QStringLiteral("moves")].toArray()) {
            const QJsonArray m = v.toArray();
            if (m.size() == 2) initialMoves.append({m[0].toInt(), m[1].toInt()});
        }
        emit welcomeReceived();
    } else if (type == QLatin1String(proto::type::Move)) {
        const int r = obj[QStringLiteral("row")].toInt(-1);
        const int c = obj[QStringLiteral("col")].toInt(-1);
        if (!proto::validCoord(r, c)) return; // 丢弃越界坐标，防御恶意服务端
        const int by = obj[QStringLiteral("by")].toString() == QLatin1String("black") ? 1 : 2;
        emit movePlayed(r, c, by);
    } else if (type == QLatin1String(proto::type::Chat)) {
        emit chatReceived(obj[QStringLiteral("name")].toString(),
                          obj[QStringLiteral("text")].toString(),
                          obj[QStringLiteral("time")].toString());
    } else if (type == QLatin1String(proto::type::UndoReq)) {
        emit undoRequested();
    } else if (type == QLatin1String(proto::type::Undo)) {
        emit undoApplied(obj[QStringLiteral("count")].toInt());
    } else if (type == QLatin1String(proto::type::UndoResp)) {
        if (!obj[QStringLiteral("accept")].toBool()) emit undoRejected();
    } else if (type == QLatin1String(proto::type::DrawReq)) {
        emit drawRequested();
    } else if (type == QLatin1String(proto::type::DrawResp)) {
        if (!obj[QStringLiteral("accept")].toBool()) emit drawRejected();
    } else if (type == QLatin1String(proto::type::GameOver)) {
        emit gameOver(obj[QStringLiteral("result")].toString(),
                      obj[QStringLiteral("reason")].toString());
    } else if (type == QLatin1String(proto::type::Watchers)) {
        watchers = obj[QStringLiteral("count")].toInt();
        emit watchersChanged(watchers);
    } else if (type == QLatin1String(proto::type::PeerLeft)) {
        emit peerLeft(obj[QStringLiteral("text")].toString());
    } else if (type == QLatin1String(proto::type::Error)) {
        emit errorOccurred(obj[QStringLiteral("text")].toString());
    }
}
