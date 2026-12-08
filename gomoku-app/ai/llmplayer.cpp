#include "llmplayer.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRegularExpression>

LlmPlayer::LlmPlayer(QObject* parent) : QObject(parent), nam_(new QNetworkAccessManager(this)) {}

void LlmPlayer::requestMove(const QVector<QPair<int, int>>& moves, int myColor,
                            const Config& cfg) {
    moves_ = moves;
    myColor_ = myColor;
    cfg_ = cfg;
    attempt_ = 0;
    cancelled_ = false;
    sendRequest();
}

void LlmPlayer::cancel() {
    cancelled_ = true;
    ++requestId_; // 使在途回复失效
    if (current_) {
        disconnect(current_, nullptr, this, nullptr);
        current_->abort();
        current_->deleteLater();
        current_ = nullptr;
    }
}

QString LlmPlayer::boardText() const {
    // 0=空 1=黑 2=白，行列号 1-15
    int grid[15][15]{};
    for (int i = 0; i < moves_.size(); ++i)
        grid[moves_[i].first][moves_[i].second] = (i % 2 == 0) ? 1 : 2;
    QString out = QStringLiteral("   ");
    for (int c = 1; c <= 15; ++c) out += QStringLiteral("%1 ").arg(c, 2);
    out += QLatin1Char('\n');
    for (int r = 0; r < 15; ++r) {
        out += QStringLiteral("%1 ").arg(r + 1, 2);
        for (int c = 0; c < 15; ++c) out += QStringLiteral("%1  ").arg(grid[r][c]);
        out += QLatin1Char('\n');
    }
    return out;
}

bool LlmPlayer::parseMove(const QString& content, int& row, int& col) const {
    auto acceptable = [this](int r, int c) {
        if (r < 1 || r > 15 || c < 1 || c > 15) return false;
        for (const auto& mv : moves_)
            if (mv.first == r - 1 && mv.second == c - 1) return false; // 已有棋子
        return true;
    };
    // 优先匹配“行 X 列 Y”格式
    static const QRegularExpression rowColRe(
        QStringLiteral("行[^\\d]{0,6}(\\d{1,2})[^\\d]{0,8}列[^\\d]{0,6}(\\d{1,2})"));
    const QRegularExpressionMatch rc = rowColRe.match(content);
    if (rc.hasMatch() && acceptable(rc.captured(1).toInt(), rc.captured(2).toInt())) {
        row = rc.captured(1).toInt() - 1;
        col = rc.captured(2).toInt() - 1;
        return true;
    }
    // 否则取回复中最后一组两个数字（模型常在结尾给结论）
    static const QRegularExpression re(QStringLiteral("(\\d{1,2})[^\\d]+(\\d{1,2})"));
    QRegularExpressionMatchIterator it = re.globalMatch(content);
    QList<QPair<int, int>> pairs;
    while (it.hasNext()) {
        const QRegularExpressionMatch m = it.next();
        pairs.append({m.captured(1).toInt(), m.captured(2).toInt()});
    }
    for (int i = pairs.size() - 1; i >= 0; --i) {
        if (acceptable(pairs[i].first, pairs[i].second)) {
            row = pairs[i].first - 1;
            col = pairs[i].second - 1;
            return true;
        }
    }
    return false;
}

void LlmPlayer::sendRequest() {
    ++attempt_;
    const QString myName = myColor_ == 1 ? QStringLiteral("黑棋(1)") : QStringLiteral("白棋(2)");
    QString user = QStringLiteral(
        "这是一盘五子棋的当前棋盘，15x15，0=空位，1=黑棋，2=白棋，行号和列号都是1到15。\n"
        "%1\n你执%2，轮到你了。请只回复你要落子的位置，格式为：行 列（例如：8 8）。"
        "必须选择空位（值为0的交叉点）。")
                       .arg(boardText(), myName);
    if (attempt_ > 1)
        user += QStringLiteral("\n注意：你上一次的回复不合法，请务必只回复两个1到15之间的数字（行和列），且对应空位。");

    QJsonObject msg{{QStringLiteral("role"), QStringLiteral("user")},
                    {QStringLiteral("content"), user}};
    QJsonObject body{
        {QStringLiteral("model"), cfg_.model},
        {QStringLiteral("messages"), QJsonArray{msg}},
        {QStringLiteral("temperature"), 0.2},
    };
    if (cfg_.deepThink)
        body.insert(QStringLiteral("reasoning_effort"), cfg_.effort);

    QString base = cfg_.baseUrl.trimmed();
    while (base.endsWith(QLatin1Char('/'))) base.chop(1);
    QNetworkRequest req(QUrl(base + QStringLiteral("/chat/completions")));
    req.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    req.setRawHeader("Authorization", "Bearer " + cfg_.apiKey.toUtf8());
    req.setTransferTimeout(30000); // 30 秒超时
    QNetworkReply* reply = nam_->post(req, QJsonDocument(body).toJson(QJsonDocument::Compact));
    current_ = reply;
    const int id = ++requestId_;
    connect(reply, &QNetworkReply::finished, this, [this, reply, id]() { onReply(reply, id); });
}

void LlmPlayer::onReply(QNetworkReply* reply, int requestId) {
    reply->deleteLater();
    if (reply == current_) current_ = nullptr;
    if (cancelled_ || requestId != requestId_) return; // 陈旧回复直接丢弃
    if (reply->error() != QNetworkReply::NoError) {
        emit failed(QStringLiteral("大模型请求失败：%1").arg(reply->errorString()));
        return;
    }
    const QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
    const QString content = doc[QStringLiteral("choices")].toArray()
                                .first().toObject()[QStringLiteral("message")].toObject()
                                [QStringLiteral("content")].toString();
    int r = -1, c = -1;
    if (parseMove(content, r, c)) {
        emit moveReady(r, c);
    } else if (attempt_ < 2) {
        sendRequest(); // 非法回复，重试一次
    } else {
        emit failed(QStringLiteral("大模型回复无法解析为合法落子：%1").arg(content.left(100)));
    }
}
