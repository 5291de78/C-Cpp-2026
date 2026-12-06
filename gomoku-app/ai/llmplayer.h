#pragma once

#include <QNetworkAccessManager>
#include <QObject>
#include <QPair>
#include <QVector>

// 大模型托管：OpenAI 兼容协议（POST {baseUrl}/chat/completions）。
class LlmPlayer : public QObject {
    Q_OBJECT
public:
    struct Config {
        QString baseUrl;
        QString apiKey;
        QString model;
        bool deepThink = false;
        QString effort = QStringLiteral("medium"); // low / medium / high
    };

    explicit LlmPlayer(QObject* parent = nullptr);

    // moves 为应用层落子序列（黑先交替），myColor 1=黑 2=白。
    void requestMove(const QVector<QPair<int, int>>& moves, int myColor, const Config& cfg);
    void cancel();

signals:
    void moveReady(int row, int col); // 0 起始
    void failed(QString error);

private:
    void sendRequest();
    void onReply(QNetworkReply* reply);
    QString boardText() const;
    bool parseMove(const QString& content, int& row, int& col) const;

    QNetworkAccessManager* nam_;
    QVector<QPair<int, int>> moves_;
    int myColor_ = 1;
    Config cfg_;
    int attempt_ = 0;
    bool cancelled_ = false;
};
