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

// 棋盘坐标合法性（0 起始，15x15）。
inline bool validCoord(int r, int c) {
    return r >= 0 && r < 15 && c >= 0 && c < 15;
}

// 从缓冲区中取出下一条合法 JSON 帧。
// 坏帧（空行/解析失败/非对象）直接丢弃并继续向后扫描，不阻塞后续帧；
// 缓冲区中没有完整帧时返回 false。
inline bool takeFrame(QByteArray& buf, QJsonObject& out) {
    for (;;) {
        const int idx = buf.indexOf('\n');
        if (idx < 0) return false;
        const QByteArray line = buf.left(idx);
        buf.remove(0, idx + 1);
        if (line.trimmed().isEmpty()) continue; // 空行：丢弃
        QJsonParseError err{};
        const QJsonDocument doc = QJsonDocument::fromJson(line, &err);
        if (err.error != QJsonParseError::NoError || !doc.isObject()) continue; // 坏帧：丢弃
        out = doc.object();
        return true;
    }
}

} // namespace proto
