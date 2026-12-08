#include "joinscreen.h"

#include <QCheckBox>
#include <QFormLayout>
#include <QIntValidator>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSettings>
#include <QTcpSocket>
#include <QTimer>
#include <QVBoxLayout>

static QFrame* makeCard(QVBoxLayout** out, QWidget* parent) {
    auto* c = new QFrame(parent);
    c->setObjectName(QStringLiteral("card"));
    auto* lay = new QVBoxLayout(c);
    lay->setContentsMargins(24, 20, 24, 20);
    lay->setSpacing(12);
    *out = lay;
    return c;
}

JoinScreen::JoinScreen(QWidget* parent) : QWidget(parent) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(60, 20, 60, 20);
    root->setSpacing(16);

    auto* top = new QHBoxLayout;
    auto* backBtn = new QPushButton(QStringLiteral("←"));
    backBtn->setFixedSize(36, 36);
    top->addWidget(backBtn);
    auto* title = new QLabel(QStringLiteral("加入房间"));
    title->setObjectName(QStringLiteral("h1"));
    top->addWidget(title);
    top->addStretch();
    statusLabel_ = new QLabel(QStringLiteral("● 未连接"));
    statusLabel_->setObjectName(QStringLiteral("tag"));
    top->addWidget(statusLabel_);
    root->addLayout(top);

    // 连接服务器
    QVBoxLayout* connLay;
    root->addWidget(makeCard(&connLay, this));
    auto* connTitle = new QLabel(QStringLiteral("连接服务器"));
    connTitle->setStyleSheet(QStringLiteral("font-size:15px; font-weight:bold;"));
    connLay->addWidget(connTitle);
    auto* form = new QFormLayout;
    form->setSpacing(12);
    QSettings st;
    nickEdit_ = new QLineEdit(st.value(QStringLiteral("profile/nickname")).toString());
    nickEdit_->setPlaceholderText(QStringLiteral("输入你的昵称"));
    form->addRow(QStringLiteral("昵称"), nickEdit_);
    auto* addrRow = new QHBoxLayout;
    hostEdit_ = new QLineEdit(st.value(QStringLiteral("profile/lastHost")).toString());
    hostEdit_->setPlaceholderText(QStringLiteral("192.168.x.x"));
    portEdit_ = new QLineEdit(st.value(QStringLiteral("profile/lastPort"),
                                       QStringLiteral("9600")).toString());
    portEdit_->setValidator(new QIntValidator(1, 65535, this));
    portEdit_->setFixedWidth(100);
    auto* testBtn = new QPushButton(QStringLiteral("测试连接"));
    addrRow->addWidget(hostEdit_);
    addrRow->addWidget(new QLabel(QStringLiteral("端口")));
    addrRow->addWidget(portEdit_);
    addrRow->addWidget(testBtn);
    addrRow->addStretch();
    form->addRow(QStringLiteral("服务器地址"), addrRow);
    connLay->addLayout(form);
    auto* hint = new QLabel(QStringLiteral("请输入创建房间一方（服务端）的本机地址与监听端口。"));
    hint->setObjectName(QStringLiteral("sub"));
    connLay->addWidget(hint);

    // 对局设置
    QVBoxLayout* gameLay;
    root->addWidget(makeCard(&gameLay, this));
    auto* gameTitle = new QLabel(QStringLiteral("对局设置"));
    gameTitle->setStyleSheet(QStringLiteral("font-size:15px; font-weight:bold;"));
    gameLay->addWidget(gameTitle);
    auto* colorRow = new QHBoxLayout;
    colorRow->addWidget(new QLabel(QStringLiteral("本方执棋")));
    colorRow->addWidget(new QLabel(QStringLiteral("由服务端分配（连接后告知）")));
    colorRow->addStretch();
    gameLay->addLayout(colorRow);

    // AI 托管
    QVBoxLayout* aiLay;
    root->addWidget(makeCard(&aiLay, this));
    auto* aiTitle = new QLabel(QStringLiteral("AI 托管"));
    aiTitle->setStyleSheet(QStringLiteral("font-size:15px; font-weight:bold;"));
    aiLay->addWidget(aiTitle);
    auto* aiRow = new QHBoxLayout;
    aiRow->addWidget(new QLabel(QStringLiteral("允许 AI 托管")));
    aiCheck_ = new QCheckBox;
    aiCheck_->setChecked(true);
    aiRow->addWidget(aiCheck_);
    aiRow->addWidget(new QLabel(
        QStringLiteral("开启后允许 AI 代为落子（支持 OpenAI 兼容协议的大模型和本地程序插件）")));
    aiRow->addStretch();
    aiLay->addLayout(aiRow);

    root->addStretch();

    auto* btns = new QHBoxLayout;
    btns->addStretch();
    auto* cancelBtn = new QPushButton(QStringLiteral("取消"));
    auto* joinBtn = new QPushButton(QStringLiteral("加入房间"));
    joinBtn->setObjectName(QStringLiteral("primary"));
    btns->addWidget(cancelBtn);
    btns->addWidget(joinBtn);
    root->addLayout(btns);

    connect(backBtn, &QPushButton::clicked, this, &JoinScreen::backRequested);
    connect(cancelBtn, &QPushButton::clicked, this, &JoinScreen::backRequested);

    connect(testBtn, &QPushButton::clicked, this, [this]() {
        statusLabel_->setText(QStringLiteral("● 连接中…"));
        auto* sock = new QTcpSocket(this);
        auto* timer = new QTimer(this);
        timer->setSingleShot(true);
        connect(timer, &QTimer::timeout, this, [this, sock]() {
            statusLabel_->setText(QStringLiteral("● 未连接"));
            sock->abort();
            sock->deleteLater();
        });
        connect(sock, &QTcpSocket::connected, this, [this, sock, timer]() {
            timer->stop();
            statusLabel_->setText(QStringLiteral("● 已连接"));
            sock->disconnectFromHost();
            sock->deleteLater();
        });
        connect(sock, &QTcpSocket::errorOccurred, this, [this, sock, timer]() {
            timer->stop();
            statusLabel_->setText(QStringLiteral("● 未连接"));
            sock->deleteLater();
        });
        timer->start(3000);
        sock->connectToHost(hostEdit_->text().trimmed(),
                            quint16(portEdit_->text().toUShort()));
    });

    connect(joinBtn, &QPushButton::clicked, this, [this]() {
        QSettings st;
        st.setValue(QStringLiteral("profile/nickname"), nickEdit_->text().trimmed());
        st.setValue(QStringLiteral("profile/lastHost"), hostEdit_->text().trimmed());
        st.setValue(QStringLiteral("profile/lastPort"), portEdit_->text());
        emit joinRequested(nickEdit_->text().trimmed(), hostEdit_->text().trimmed(),
                           quint16(portEdit_->text().toUShort()), aiCheck_->isChecked());
    });
}
