#pragma once

// 网络协议：TCP 上以换行分隔的 JSON 帧（JSON Lines）。
// 棋盘坐标一律 0 起始；应用层棋盘约定 0=空 1=黑 2=白。

#include <QJsonDocument>
#include <QJsonObject>

namespace proto {

namespace type {
constexpr const char* Join = "join";
constexpr const char* Welcome = "welcome";
constexpr const char* Move = "move";
constexpr const char* Chat = "chat";
constexpr const char* UndoReq = "undo_req";
constexpr const char* UndoResp = "undo_resp";
constexpr const char* Undo = "undo";
constexpr const char* DrawReq = "draw_req";
constexpr const char* DrawResp = "draw_resp";
constexpr const char* Resign = "resign";
constexpr const char* GameOver = "game_over";
constexpr const char* Watchers = "watchers";
constexpr const char* PeerLeft = "peer_left";
constexpr const char* Error = "error";
} // namespace type

inline QByteArray encode(const QJsonObject& obj) {
    return QJsonDocument(obj).toJson(QJsonDocument::Compact) + '\n';
}

// 从缓冲区中取出一条完整 JSON 帧；没有完整帧时返回 false。
inline bool takeFrame(QByteArray& buf, QJsonObject& out) {
    int idx = buf.indexOf('\n');
    if (idx < 0) return false;
    QByteArray line = buf.left(idx);
    buf.remove(0, idx + 1);
    if (line.trimmed().isEmpty()) return false;
    QJsonParseError err{};
    QJsonDocument doc = QJsonDocument::fromJson(line, &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject()) return false;
    out = doc.object();
    return true;
}

} // namespace proto
