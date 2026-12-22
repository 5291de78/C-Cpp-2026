#include "watchscreen.h"

#include "../net/gameclient.h"
#include "boardwidget.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QVBoxLayout>

static QFrame* makeCard(QVBoxLayout** out) {
    auto* c = new QFrame;
    c->setObjectName(QStringLiteral("card"));
    auto* lay = new QVBoxLayout(c);
    lay->setContentsMargins(16, 14, 16, 14);
    lay->setSpacing(8);
    *out = lay;
    return c;
}

WatchScreen::WatchScreen(GameClient* client, QWidget* parent)
    : QWidget(parent), client_(client) {
    auto* root = new QHBoxLayout(this);
    root->setContentsMargins(16, 12, 16, 10);
    root->setSpacing(12);

    board_ = new BoardWidget;
    board_->setReadOnly(true);
    root->addWidget(board_, 1);

    auto* side = new QVBoxLayout;
    side->setSpacing(10);

    // 正在进行的对局
    QVBoxLayout* infoLay;
    side->addWidget(makeCard(&infoLay));
    auto* infoTop = new QHBoxLayout;
    auto* infoTitle = new QLabel(QStringLiteral("正在进行的对局"));
    infoTitle->setStyleSheet(QStringLiteral("font-weight:bold;"));
    infoTop->addWidget(infoTitle);
    infoTop->addStretch();
    auto* syncLabel = new QLabel(QStringLiteral("● 实时同步"));
    syncLabel->setStyleSheet(QStringLiteral("color:#1E8E3E;"));
    infoTop->addWidget(syncLabel);
    infoLay->addLayout(infoTop);

    blackLabel_ = new QLabel;
    whiteLabel_ = new QLabel;
    infoLay->addWidget(blackLabel_);
    infoLay->addWidget(whiteLabel_);
    statusText_ = new QLabel;
    statusText_->setStyleSheet(QStringLiteral("color:#1976D2;"));
    infoLay->addWidget(statusText_);

    // 观众聊天室
    QVBoxLayout* chatCardLay;
    auto* chatCard = makeCard(&chatCardLay);
    auto* chatTop = new QHBoxLayout;
    auto* chatTitle = new QLabel(QStringLiteral("观众聊天室"));
    chatTitle->setStyleSheet(QStringLiteral("font-weight:bold;"));
    chatTop->addWidget(chatTitle);
    chatTop->addStretch();
    onlineLabel_ = new QLabel;
    onlineLabel_->setObjectName(QStringLiteral("sub"));
    chatTop->addWidget(onlineLabel_);
    chatCardLay->addLayout(chatTop);
    chatList_ = new QListWidget;
    chatCardLay->addWidget(chatList_, 1);
    auto* chatRow = new QHBoxLayout;
    chatEdit_ = new QLineEdit;
    chatEdit_->setPlaceholderText(QStringLiteral("输入聊天内容…"));
    auto* sendBtn = new QPushButton(QStringLiteral("发送"));
    sendBtn->setObjectName(QStringLiteral("primary"));
    chatRow->addWidget(chatEdit_, 1);
    chatRow->addWidget(sendBtn);
    chatCardLay->addLayout(chatRow);
    side->addWidget(chatCard, 1);

    auto* hint = new QLabel(QStringLiteral("旁观者仅可观看与聊天，无法参与落子。"));
    hint->setObjectName(QStringLiteral("sub"));
    hint->setAlignment(Qt::AlignCenter);
    side->addWidget(hint);
    auto* leaveBtn = new QPushButton(QStringLiteral("离开房间"));
    leaveBtn->setFlat(true);
    leaveBtn->setStyleSheet(QStringLiteral("color:#5F6368;"));
    side->addWidget(leaveBtn);
    connect(leaveBtn, &QPushButton::clicked, this, &WatchScreen::leaveRequested);
    root->addLayout(side);
    side->setContentsMargins(0, 0, 0, 0);
    root->setStretch(0, 1);

    // 初始状态
    board_->setMoves(client_->initialMoves);
    moveCount_ = client_->initialMoves.size();
    onlineLabel_->setText(QStringLiteral("%1 人在线").arg(client_->watchers));
    blackLabel_->setText(QStringLiteral("黑棋  %1").arg(client_->blackName));
    whiteLabel_->setText(QStringLiteral("白棋  %1").arg(client_->whiteName));
    statusText_->setText(QStringLiteral("等待落子"));

    auto refreshCounts = [this]() {
        blackLabel_->setText(QStringLiteral("黑棋  %1    %2 手")
                                 .arg(client_->blackName).arg((moveCount_ + 1) / 2));
        whiteLabel_->setText(QStringLiteral("白棋  %1    %2 手")
                                 .arg(client_->whiteName).arg(moveCount_ / 2));
        if (moveCount_ > 0) {
            statusText_->setText(moveCount_ % 2 == 0
                                     ? QStringLiteral("等待黑棋落子")
                                     : QStringLiteral("等待白棋落子"));
        }
    };
    refreshCounts();

    connect(client_, &GameClient::movePlayed, this, [this, refreshCounts](int r, int c, int color) {
        board_->placeStone(r, c, color);
        ++moveCount_;
        refreshCounts();
    });
    connect(client_, &GameClient::undoApplied, this, [this, refreshCounts](int count) {
        board_->removeLast(count);
        moveCount_ -= count;
        refreshCounts();
    });
    connect(client_, &GameClient::chatReceived, this,
            [this](const QString& name, const QString& text, const QString& time) {
                chatList_->addItem(QStringLiteral("%1  %2\n%3").arg(name, time, text));
                chatList_->scrollToBottom();
            });
    connect(client_, &GameClient::gameOver, this,
            [this](const QString& result, const QString& reason) {
                Q_UNUSED(reason);
                statusText_->setText(result == QLatin1String("draw")
                                         ? QStringLiteral("对局结束：平局")
                                         : result == QLatin1String("black_win")
                                               ? QStringLiteral("对局结束：黑棋获胜")
                                               : QStringLiteral("对局结束：白棋获胜"));
            });
    connect(client_, &GameClient::watchersChanged, this, [this](int n) {
        onlineLabel_->setText(QStringLiteral("%1 人在线").arg(n));
    });
    connect(client_, &GameClient::peerLeft, this, [this](const QString& text) {
        statusText_->setText(text);
    });
    connect(client_, &GameClient::socketClosed, this, [this]() {
        statusText_->setText(QStringLiteral("连接已断开"));
    });

    connect(sendBtn, &QPushButton::clicked, this, [this]() {
        const QString text = chatEdit_->text().trimmed();
        if (text.isEmpty()) return;
        chatEdit_->clear();
        client_->sendChat(text);
    });
    connect(chatEdit_, &QLineEdit::returnPressed, sendBtn, &QPushButton::click);
}
