#include "hostscreen.h"

#include <QApplication>
#include <QCheckBox>
#include <QClipboard>
#include <QFormLayout>
#include <QIntValidator>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QNetworkInterface>
#include <QPushButton>
#include <QRadioButton>
#include <QSettings>
#include <QVBoxLayout>

static QFrame* card(QVBoxLayout** out, QWidget* parent) {
    auto* c = new QFrame(parent);
    c->setObjectName(QStringLiteral("card"));
    auto* lay = new QVBoxLayout(c);
    lay->setContentsMargins(24, 20, 24, 20);
    lay->setSpacing(12);
    *out = lay;
    return c;
}

HostScreen::HostScreen(QWidget* parent) : QWidget(parent) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(60, 20, 60, 20);
    root->setSpacing(16);

    auto* top = new QHBoxLayout;
    auto* backBtn = new QPushButton(QStringLiteral("←"));
    backBtn->setFixedSize(36, 36);
    top->addWidget(backBtn);
    auto* title = new QLabel(QStringLiteral("创建房间"));
    title->setObjectName(QStringLiteral("h1"));
    top->addWidget(title);
    top->addStretch();
    top->addWidget(new QLabel(QStringLiteral("本机地址")));
    QString localIp = QStringLiteral("127.0.0.1");
    for (const auto& addr : QNetworkInterface::allAddresses()) {
        if (addr.protocol() == QAbstractSocket::IPv4Protocol && !addr.isLoopback()) {
            localIp = addr.toString();
            break;
        }
    }
    auto* ipLabel = new QLabel(localIp);
    ipLabel->setStyleSheet(QStringLiteral("font-weight:bold;"));
    top->addWidget(ipLabel);
    auto* copyBtn = new QPushButton(QStringLiteral("⧉"));
    copyBtn->setFixedSize(32, 32);
    copyBtn->setToolTip(QStringLiteral("复制到剪贴板"));
    top->addWidget(copyBtn);
    connect(copyBtn, &QPushButton::clicked, this, [localIp, copyBtn]() {
        QApplication::clipboard()->setText(localIp);
        copyBtn->setText(QStringLiteral("✓"));
    });
    root->addLayout(top);

    // 基本设置
    QVBoxLayout* basicLay;
    root->addWidget(card(&basicLay, this));
    auto* basicTitle = new QLabel(QStringLiteral("基本设置"));
    basicTitle->setStyleSheet(QStringLiteral("font-size:15px; font-weight:bold;"));
    basicLay->addWidget(basicTitle);
    auto* form = new QFormLayout;
    form->setSpacing(12);
    QSettings st;
    nickEdit_ = new QLineEdit(st.value(QStringLiteral("profile/nickname")).toString());
    nickEdit_->setPlaceholderText(QStringLiteral("输入你的昵称"));
    form->addRow(QStringLiteral("昵称"), nickEdit_);
    auto* portRow = new QHBoxLayout;
    portEdit_ = new QLineEdit(st.value(QStringLiteral("profile/lastPort"),
                                       QStringLiteral("9600")).toString());
    portEdit_->setValidator(new QIntValidator(1, 65535, this));
    portEdit_->setFixedWidth(160);
    portRow->addWidget(portEdit_);
    portRow->addWidget(new QLabel(QStringLiteral("其他玩家通过 本机 IP 加端口 加入")));
    portRow->addStretch();
    form->addRow(QStringLiteral("监听端口"), portRow);
    auto* colorRow = new QHBoxLayout;
    blackRadio_ = new QRadioButton(QStringLiteral("● 黑棋（先手）"));
    whiteRadio_ = new QRadioButton(QStringLiteral("○ 白棋（后手）"));
    blackRadio_->setChecked(true);
    colorRow->addWidget(blackRadio_);
    colorRow->addSpacing(24);
    colorRow->addWidget(whiteRadio_);
    colorRow->addStretch();
    form->addRow(QStringLiteral("本方执棋"), colorRow);
    basicLay->addLayout(form);

    // AI 托管
    QVBoxLayout* aiLay;
    root->addWidget(card(&aiLay, this));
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
    auto* createBtn = new QPushButton(QStringLiteral("创建并开始监听"));
    createBtn->setObjectName(QStringLiteral("primary"));
    btns->addWidget(cancelBtn);
    btns->addWidget(createBtn);
    root->addLayout(btns);

    connect(backBtn, &QPushButton::clicked, this, &HostScreen::backRequested);
    connect(cancelBtn, &QPushButton::clicked, this, &HostScreen::backRequested);
    connect(createBtn, &QPushButton::clicked, this, [this]() {
        const quint16 port = quint16(portEdit_->text().toUShort());
        QSettings st;
        st.setValue(QStringLiteral("profile/nickname"), nickEdit_->text().trimmed());
        st.setValue(QStringLiteral("profile/lastPort"), port);
        emit createRequested(nickEdit_->text().trimmed(), port,
                             blackRadio_->isChecked(), aiCheck_->isChecked());
    });
}
