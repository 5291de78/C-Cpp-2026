#include "watchconnectscreen.h"

#include <QFormLayout>
#include <QIntValidator>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSettings>
#include <QVBoxLayout>

WatchConnectScreen::WatchConnectScreen(QWidget* parent) : QWidget(parent) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(60, 20, 60, 20);
    root->setSpacing(16);

    auto* top = new QHBoxLayout;
    auto* backBtn = new QPushButton(QStringLiteral("←"));
    backBtn->setFixedSize(36, 36);
    top->addWidget(backBtn);
    auto* title = new QLabel(QStringLiteral("旁观对局"));
    title->setObjectName(QStringLiteral("h1"));
    top->addWidget(title);
    top->addStretch();
    statusLabel_ = new QLabel(QStringLiteral("● 未连接"));
    statusLabel_->setObjectName(QStringLiteral("tag"));
    top->addWidget(statusLabel_);
    root->addLayout(top);

    auto* card = new QFrame;
    card->setObjectName(QStringLiteral("card"));
    auto* lay = new QVBoxLayout(card);
    lay->setContentsMargins(24, 20, 24, 20);
    lay->setSpacing(12);
    auto* cardTitle = new QLabel(QStringLiteral("连接服务端"));
    cardTitle->setStyleSheet(QStringLiteral("font-size:15px; font-weight:bold;"));
    lay->addWidget(cardTitle);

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
    addrRow->addWidget(hostEdit_);
    addrRow->addWidget(new QLabel(QStringLiteral("端口")));
    addrRow->addWidget(portEdit_);
    addrRow->addStretch();
    form->addRow(QStringLiteral("服务端地址"), addrRow);
    lay->addLayout(form);
    auto* hint = new QLabel(QStringLiteral("旁观者仅可观看与聊天，无法参与落子。"));
    hint->setObjectName(QStringLiteral("sub"));
    lay->addWidget(hint);
    root->addWidget(card);

    root->addStretch();

    auto* btns = new QHBoxLayout;
    btns->addStretch();
    auto* cancelBtn = new QPushButton(QStringLiteral("取消"));
    connBtn_ = new QPushButton(QStringLiteral("连接并旁观"));
    connBtn_->setObjectName(QStringLiteral("primary"));
    btns->addWidget(cancelBtn);
    btns->addWidget(connBtn_);
    root->addLayout(btns);

    connect(backBtn, &QPushButton::clicked, this, &WatchConnectScreen::backRequested);
    connect(cancelBtn, &QPushButton::clicked, this, &WatchConnectScreen::backRequested);
    connect(connBtn_, &QPushButton::clicked, this, [this]() {
        QSettings st;
        st.setValue(QStringLiteral("profile/nickname"), nickEdit_->text().trimmed());
        st.setValue(QStringLiteral("profile/lastHost"), hostEdit_->text().trimmed());
        st.setValue(QStringLiteral("profile/lastPort"), portEdit_->text());
        setConnecting(true);
        emit connectRequested(nickEdit_->text().trimmed(), hostEdit_->text().trimmed(),
                              quint16(portEdit_->text().toUShort()));
    });
}

void WatchConnectScreen::setConnecting(bool on) {
    connBtn_->setEnabled(!on);
    statusLabel_->setText(on ? QStringLiteral("● 连接中…") : QStringLiteral("● 未连接"));
}
