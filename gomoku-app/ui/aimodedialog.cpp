#include "aimodedialog.h"

#include "cardwidget.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

AiModeDialog::AiModeDialog(QWidget* parent) : QDialog(parent) {
    setWindowTitle(QStringLiteral("开启 AI 托管"));
    setMinimumWidth(420);
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(24, 20, 24, 20);
    root->setSpacing(14);

    auto* title = new QLabel(QStringLiteral("开启 AI 托管"));
    title->setStyleSheet(QStringLiteral("font-size:16px; font-weight:bold;"));
    root->addWidget(title);
    auto* desc = new QLabel(QStringLiteral("选择由谁代为本方落子，对局中可随时关闭。"));
    desc->setObjectName(QStringLiteral("sub"));
    root->addWidget(desc);

    auto makeOption = [this](const QString& icon, const QString& name,
                             const QString& text, int mode) {
        auto* card = new CardWidget(this);
        card->setCursor(Qt::PointingHandCursor);
        auto* lay = new QHBoxLayout(card);
        lay->setContentsMargins(16, 14, 16, 14);
        auto* iconLabel = new QLabel(icon);
        iconLabel->setStyleSheet(QStringLiteral("font-size:22px;"));
        lay->addWidget(iconLabel);
        auto* textLay = new QVBoxLayout;
        auto* nameLabel = new QLabel(name);
        nameLabel->setStyleSheet(QStringLiteral("font-weight:bold;"));
        auto* descLabel = new QLabel(text);
        descLabel->setObjectName(QStringLiteral("sub"));
        descLabel->setWordWrap(true);
        textLay->addWidget(nameLabel);
        textLay->addWidget(descLabel);
        lay->addLayout(textLay);
        lay->addStretch();
        connect(card, &CardWidget::clicked, this, [this, mode]() {
            mode_ = mode;
            accept();
        });
        return card;
    };

    root->addWidget(makeOption(QStringLiteral("🧩"), QStringLiteral("本地程序插件"),
                               QStringLiteral("本机运行的算法程序，如决策树、Minimax、神经网络"),
                               Local));
    root->addWidget(makeOption(QStringLiteral("🤖"), QStringLiteral("大模型"),
                               QStringLiteral("调用 OpenAI 兼容协议的模型，参数在 AI 设置中配置"),
                               Llm));

    auto* cancelBtn = new QPushButton(QStringLiteral("取消"));
    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
    auto* btnRow = new QHBoxLayout;
    btnRow->addStretch();
    btnRow->addWidget(cancelBtn);
    root->addLayout(btnRow);
}
