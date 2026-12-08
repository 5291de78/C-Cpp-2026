#include "localsetupdialog.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QRadioButton>
#include <QVBoxLayout>

LocalSetupDialog::LocalSetupDialog(QWidget* parent) : QDialog(parent) {
    setWindowTitle(QStringLiteral("人机对战"));
    setMinimumWidth(420);
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(24, 20, 24, 20);
    root->setSpacing(14);

    auto* title = new QLabel(QStringLiteral("人机对战"));
    title->setStyleSheet(QStringLiteral("font-size:16px; font-weight:bold;"));
    root->addWidget(title);
    auto* desc = new QLabel(QStringLiteral("与本地 AI 对弈，无需联网。"));
    desc->setObjectName(QStringLiteral("sub"));
    root->addWidget(desc);

    auto* colorCard = new QFrame;
    colorCard->setObjectName(QStringLiteral("card"));
    auto* colorLay = new QVBoxLayout(colorCard);
    colorLay->setContentsMargins(16, 14, 16, 14);
    auto* colorTitle = new QLabel(QStringLiteral("本方执棋"));
    colorTitle->setStyleSheet(QStringLiteral("font-weight:bold;"));
    colorLay->addWidget(colorTitle);
    auto* colorRow = new QHBoxLayout;
    blackRadio_ = new QRadioButton(QStringLiteral("● 黑棋（先手）"));
    whiteRadio_ = new QRadioButton(QStringLiteral("○ 白棋（后手）"));
    blackRadio_->setChecked(true);
    colorRow->addWidget(blackRadio_);
    colorRow->addSpacing(24);
    colorRow->addWidget(whiteRadio_);
    colorRow->addStretch();
    colorLay->addLayout(colorRow);
    root->addWidget(colorCard);

    auto* diffCard = new QFrame;
    diffCard->setObjectName(QStringLiteral("card"));
    auto* diffLay = new QVBoxLayout(diffCard);
    diffLay->setContentsMargins(16, 14, 16, 14);
    auto* diffTitle = new QLabel(QStringLiteral("难度"));
    diffTitle->setStyleSheet(QStringLiteral("font-weight:bold;"));
    diffLay->addWidget(diffTitle);
    auto* diffRow = new QHBoxLayout;
    easyRadio_ = new QRadioButton(QStringLiteral("低"));
    midRadio_ = new QRadioButton(QStringLiteral("中"));
    hardRadio_ = new QRadioButton(QStringLiteral("高"));
    midRadio_->setChecked(true);
    diffRow->addWidget(easyRadio_);
    diffRow->addWidget(midRadio_);
    diffRow->addWidget(hardRadio_);
    diffRow->addStretch();
    diffLay->addLayout(diffRow);
    auto* diffHint = new QLabel(QStringLiteral("难度对应 AI 搜索深度：低=2，中=3，高=4"));
    diffHint->setObjectName(QStringLiteral("sub"));
    diffLay->addWidget(diffHint);
    root->addWidget(diffCard);

    auto* btns = new QHBoxLayout;
    btns->addStretch();
    auto* cancelBtn = new QPushButton(QStringLiteral("取消"));
    auto* okBtn = new QPushButton(QStringLiteral("开始对局"));
    okBtn->setObjectName(QStringLiteral("primary"));
    btns->addWidget(cancelBtn);
    btns->addWidget(okBtn);
    root->addLayout(btns);

    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
    connect(okBtn, &QPushButton::clicked, this, &QDialog::accept);
}

int LocalSetupDialog::humanColor() const { return blackRadio_->isChecked() ? 1 : 2; }

QString LocalSetupDialog::effort() const {
    if (easyRadio_->isChecked()) return QStringLiteral("low");
    if (hardRadio_->isChecked()) return QStringLiteral("high");
    return QStringLiteral("medium");
}
