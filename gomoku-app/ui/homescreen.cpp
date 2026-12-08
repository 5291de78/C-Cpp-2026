#include "homescreen.h"

#include "cardwidget.h"

#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>

static CardWidget* makeMenuCard(const QString& icon, const QString& title,
                                const QString& desc, const QString& tag) {
    auto* card = new CardWidget;
    card->setCursor(Qt::PointingHandCursor);
    auto* lay = new QVBoxLayout(card);
    lay->setContentsMargins(20, 20, 20, 20);
    lay->setSpacing(10);
    auto* iconLabel = new QLabel(icon);
    iconLabel->setStyleSheet(QStringLiteral("font-size:26px; background:#E8F0FE; "
                                            "border-radius:8px; padding:8px;"));
    iconLabel->setFixedSize(48, 48);
    iconLabel->setAlignment(Qt::AlignCenter);
    lay->addWidget(iconLabel);
    auto* titleLabel = new QLabel(title);
    titleLabel->setStyleSheet(QStringLiteral("font-size:16px; font-weight:bold;"));
    lay->addWidget(titleLabel);
    auto* descLabel = new QLabel(desc);
    descLabel->setObjectName(QStringLiteral("sub"));
    descLabel->setWordWrap(true);
    lay->addWidget(descLabel);
    lay->addStretch();
    auto* bottom = new QHBoxLayout;
    auto* tagLabel = new QLabel(tag);
    tagLabel->setObjectName(QStringLiteral("tag"));
    bottom->addWidget(tagLabel);
    bottom->addStretch();
    auto* arrow = new QLabel(QStringLiteral("→"));
    arrow->setStyleSheet(QStringLiteral("font-size:16px; color:#5F6368;"));
    bottom->addWidget(arrow);
    lay->addLayout(bottom);
    return card;
}

HomeScreen::HomeScreen(QWidget* parent) : QWidget(parent) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(60, 30, 60, 20);
    root->setSpacing(16);

    root->addStretch();
    auto* logo = new QLabel(QStringLiteral("⚫⚪"));
    logo->setAlignment(Qt::AlignCenter);
    logo->setStyleSheet(QStringLiteral("font-size:40px;"));
    root->addWidget(logo);
    auto* title = new QLabel(QStringLiteral("五子棋"));
    title->setAlignment(Qt::AlignCenter);
    title->setStyleSheet(QStringLiteral("font-size:28px; font-weight:bold;"));
    root->addWidget(title);
    auto* sub = new QLabel(QStringLiteral("联机对局、AI 托管、旁观聊天，局域网和公网都能玩"));
    sub->setAlignment(Qt::AlignCenter);
    sub->setObjectName(QStringLiteral("sub"));
    root->addWidget(sub);
    root->addSpacing(20);

    auto* cards = new QGridLayout;
    cards->setSpacing(16);
    auto* createCard = makeMenuCard(QStringLiteral("🖥"), QStringLiteral("创建房间"),
                                    QStringLiteral("作为服务端监听端口，等待客户端加入后开始对局"),
                                    QStringLiteral("服务端"));
    auto* joinCard = makeMenuCard(QStringLiteral("➡"), QStringLiteral("加入房间"),
                                  QStringLiteral("输入服务端地址，作为客户端加入已有房间对局"),
                                  QStringLiteral("客户端"));
    auto* watchCard = makeMenuCard(QStringLiteral("👁"), QStringLiteral("旁观对局"),
                                   QStringLiteral("观看正在进行的对局，并在聊天室与其他观众交流"),
                                   QStringLiteral("只读观看"));
    auto* localCard = makeMenuCard(QStringLiteral("🤖"), QStringLiteral("人机对战"),
                                   QStringLiteral("与本地 AI 对弈，无需联网，支持难度选择"),
                                   QStringLiteral("本地对局"));
    cards->addWidget(createCard, 0, 0);
    cards->addWidget(joinCard, 0, 1);
    cards->addWidget(watchCard, 1, 0);
    cards->addWidget(localCard, 1, 1);
    root->addLayout(cards);

    auto* aiCard = new CardWidget;
    aiCard->setCursor(Qt::PointingHandCursor);
    auto* aiLay = new QHBoxLayout(aiCard);
    aiLay->setContentsMargins(20, 12, 20, 12);
    auto* gear = new QLabel(QStringLiteral("⚙"));
    gear->setStyleSheet(QStringLiteral("font-size:20px; background:#F1F3F4; border-radius:8px; padding:6px;"));
    gear->setFixedSize(40, 40);
    gear->setAlignment(Qt::AlignCenter);
    aiLay->addWidget(gear);
    auto* aiText = new QVBoxLayout;
    auto* aiTitle = new QLabel(QStringLiteral("AI 设置"));
    aiTitle->setStyleSheet(QStringLiteral("font-size:14px; font-weight:bold;"));
    auto* aiDesc = new QLabel(QStringLiteral("可使用自己编程实现的 AI 人机，或自定义模型（OpenAI 兼容协议）托管"));
    aiDesc->setObjectName(QStringLiteral("sub"));
    aiText->addWidget(aiTitle);
    aiText->addWidget(aiDesc);
    aiLay->addLayout(aiText);
    aiLay->addStretch();
    aiLay->addWidget(new QLabel(QStringLiteral("›")));
    root->addWidget(aiCard);

    root->addStretch();
    auto* version = new QLabel(QStringLiteral("五子棋 v1.0"));
    version->setAlignment(Qt::AlignCenter);
    version->setObjectName(QStringLiteral("sub"));
    root->addWidget(version);

    connect(createCard, &CardWidget::clicked, this, &HomeScreen::createRequested);
    connect(joinCard, &CardWidget::clicked, this, &HomeScreen::joinRequested);
    connect(watchCard, &CardWidget::clicked, this, &HomeScreen::watchRequested);
    connect(localCard, &CardWidget::clicked, this, &HomeScreen::localRequested);
    connect(aiCard, &CardWidget::clicked, this, &HomeScreen::aiSettingsRequested);
}
