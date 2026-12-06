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

void LlmPlayer::cancel() { cancelled_ = true; }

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
    // 取回复中第一组 1-15 范围内的两个数字作为行列。
    static const QRegularExpression re(QStringLiteral("(\\d{1,2})[^\\d]+(\\d{1,2})"));
    const QRegularExpressionMatch m = re.match(content);
    if (!m.hasMatch()) return false;
    const int r = m.captured(1).toInt();
    const int c = m.captured(2).toInt();
    if (r < 1 || r > 15 || c < 1 || c > 15) return false;
    for (const auto& mv : moves_)
        if (mv.first == r - 1 && mv.second == c - 1) return false; // 已有棋子
    row = r - 1;
    col = c - 1;
    return true;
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
    QNetworkReply* reply = nam_->post(req, QJsonDocument(body).toJson(QJsonDocument::Compact));
    connect(reply, &QNetworkReply::finished, this, [this, reply]() { onReply(reply); });
}

void LlmPlayer::onReply(QNetworkReply* reply) {
    reply->deleteLater();
    if (cancelled_) return;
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
