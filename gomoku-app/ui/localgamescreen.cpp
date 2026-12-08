#include "localgamescreen.h"

#include "../ai/localai.h"
#include "boardwidget.h"

#include <QtConcurrent/QtConcurrent>

#include <QFrame>
#include <QFutureWatcher>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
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

static QString effortText(const QString& effort) {
    if (effort == QLatin1String("low")) return QStringLiteral("低");
    if (effort == QLatin1String("high")) return QStringLiteral("高");
    return QStringLiteral("中");
}

LocalGameScreen::LocalGameScreen(int humanColor, const QString& effort, QWidget* parent)
    : QWidget(parent), humanColor_(humanColor), effort_(effort) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(16, 12, 16, 10);
    root->setSpacing(8);

    auto* main = new QHBoxLayout;
    main->setSpacing(12);

    board_ = new BoardWidget;
    board_->setPreviewColor(humanColor_);
    main->addWidget(board_, 1);

    auto* side = new QVBoxLayout;
    side->setSpacing(10);

    // 当前状态
    QVBoxLayout* statusLay;
    side->addWidget(makeCard(&statusLay));
    auto* statusTitle = new QLabel(QStringLiteral("当前状态"));
    statusTitle->setObjectName(QStringLiteral("sub"));
    statusLay->addWidget(statusTitle);
    statusText_ = new QLabel;
    statusText_->setStyleSheet(QStringLiteral("color:#1976D2; font-size:15px; font-weight:bold;"));
    statusLay->addWidget(statusText_);
    statusDetail_ = new QLabel;
    statusDetail_->setObjectName(QStringLiteral("sub"));
    statusLay->addWidget(statusDetail_);

    // 玩家卡片：人类方 / AI 方
    auto makePlayerCard = [&](int color, bool isHuman, QLabel** nameOut, QLabel** countOut) {
        QVBoxLayout* lay;
        auto* card = makeCard(&lay);
        auto* row = new QHBoxLayout;
        auto* avatar = new QLabel;
        avatar->setFixedSize(28, 28);
        avatar->setStyleSheet(color == 1
            ? QStringLiteral("background:#202124; border-radius:14px;")
            : QStringLiteral("background:#FFFFFF; border:1px solid #DADCE0; border-radius:14px;"));
        row->addWidget(avatar);
        *nameOut = new QLabel;
        (*nameOut)->setStyleSheet(QStringLiteral("font-weight:bold;"));
        row->addWidget(*nameOut);
        auto* tag = new QLabel(isHuman ? QStringLiteral("真人") : QStringLiteral("电脑"));
        tag->setObjectName(isHuman ? QStringLiteral("tag") : QStringLiteral("tagAI"));
        row->addWidget(tag);
        row->addStretch();
        *countOut = new QLabel(QStringLiteral("0 手"));
        (*countOut)->setObjectName(QStringLiteral("sub"));
        row->addWidget(*countOut);
        lay->addLayout(row);
        side->addWidget(card);
    };
    makePlayerCard(humanColor_, true, &humanName_, &humanCount_);
    makePlayerCard(aiColor(), false, &aiName_, &aiCount_);

    // 对局操作
    QVBoxLayout* opsLay;
    side->addWidget(makeCard(&opsLay));
    auto* opsTitle = new QLabel(QStringLiteral("对局操作"));
    opsTitle->setStyleSheet(QStringLiteral("font-weight:bold;"));
    opsLay->addWidget(opsTitle);
    auto* opsRow = new QHBoxLayout;
    undoBtn_ = new QPushButton(QStringLiteral("申请悔棋"));
    restartBtn_ = new QPushButton(QStringLiteral("重新开始"));
    opsRow->addWidget(undoBtn_);
    opsRow->addWidget(restartBtn_);
    opsLay->addLayout(opsRow);
    resignBtn_ = new QPushButton(QStringLiteral("认输"));
    resignBtn_->setObjectName(QStringLiteral("danger"));
    opsLay->addWidget(resignBtn_);
    auto* leaveBtn = new QPushButton(QStringLiteral("离开房间"));
    leaveBtn->setFlat(true);
    leaveBtn->setStyleSheet(QStringLiteral("color:#5F6368;"));
    opsLay->addWidget(leaveBtn);
    side->addStretch();

    main->addLayout(side);
    main->setStretch(1, 0);
    root->addLayout(main, 1);

    // 底部状态栏
    auto* bottom = new QHBoxLayout;
    movesLabel_ = new QLabel(QStringLiteral("已落子 0 手"));
    movesLabel_->setObjectName(QStringLiteral("sub"));
    bottom->addWidget(movesLabel_);
    bottom->addStretch();
    modeLabel_ = new QLabel(QStringLiteral("人机对战 · 难度：%1").arg(effortText(effort_)));
    modeLabel_->setObjectName(QStringLiteral("sub"));
    bottom->addWidget(modeLabel_);
    root->addLayout(bottom);

    // 固定侧栏宽度
    side->setSizeConstraint(QLayout::SetFixedSize);
    side->setContentsMargins(0, 0, 0, 0);
    for (int i = 0; i < side->count(); ++i)
        if (side->itemAt(i)->widget()) side->itemAt(i)->widget()->setFixedWidth(340);

    // ---- 信号 ----
    connect(board_, &BoardWidget::moveRequested, this, [this](int r, int c) {
        if (!over_ && !thinking_ && game_.turnColor() == humanColor_)
            applyMove(r, c, humanColor_);
    });
    connect(undoBtn_, &QPushButton::clicked, this, [this]() {
        if (over_ || thinking_ || game_.moveCount() == 0) return;
        const int n = game_.undo(2);
        board_->removeLast(n);
        refreshCards();
        refreshTurn();
    });
    connect(restartBtn_, &QPushButton::clicked, this, &LocalGameScreen::restart);
    connect(resignBtn_, &QPushButton::clicked, this, [this]() {
        if (over_) return;
        QMessageBox box(QMessageBox::Warning, QStringLiteral("确认认输？"),
                        QStringLiteral("认输后本局立即结束，对方获胜，此操作无法撤销。"),
                        QMessageBox::NoButton, this);
        QPushButton* ok = box.addButton(QStringLiteral("认输"), QMessageBox::AcceptRole);
        ok->setObjectName(QStringLiteral("danger"));
        box.addButton(QStringLiteral("取消"), QMessageBox::RejectRole);
        box.exec();
        if (box.clickedButton() == ok) {
            over_ = true;
            statusText_->setText(QStringLiteral("你认输了，电脑获胜"));
            statusDetail_->clear();
            refreshTurn();
        }
    });
    connect(leaveBtn, &QPushButton::clicked, this, &LocalGameScreen::leaveRequested);

    refreshCards();
    refreshTurn();
}

LocalGameScreen::~LocalGameScreen() {
    // 不等待在途 AI 搜索：序号失效后回调自动丢弃，watcher 随线程结束自行销毁
    ++aiSeq_;
}

void LocalGameScreen::applyMove(int r, int c, int color) {
    if (!game_.place(r, c, color)) return;
    board_->placeStone(r, c, color);
    refreshCards();
    if (game_.winner() != 0) {
        finish(game_.winner());
    } else if (game_.isFull()) {
        finish(0);
    } else {
        refreshTurn();
    }
}

void LocalGameScreen::refreshCards() {
    const int blackMoves = (game_.moveCount() + 1) / 2;
    const int whiteMoves = game_.moveCount() / 2;
    humanName_->setText(humanColor_ == 1 ? QStringLiteral("黑棋（你）")
                                         : QStringLiteral("白棋（你）"));
    aiName_->setText(aiColor() == 1 ? QStringLiteral("黑棋（电脑）")
                                    : QStringLiteral("白棋（电脑）"));
    humanCount_->setText(QStringLiteral("%1 手").arg(humanColor_ == 1 ? blackMoves : whiteMoves));
    aiCount_->setText(QStringLiteral("%1 手").arg(aiColor() == 1 ? blackMoves : whiteMoves));
    movesLabel_->setText(QStringLiteral("已落子 %1 手").arg(game_.moveCount()));
}

void LocalGameScreen::refreshTurn() {
    const bool myTurn = !over_ && !thinking_ && game_.turnColor() == humanColor_;
    board_->setReadOnly(!myTurn);
    undoBtn_->setEnabled(!over_ && !thinking_ && game_.moveCount() > 0);
    resignBtn_->setEnabled(!over_);

    if (over_) return;
    if (thinking_) {
        statusText_->setText(QStringLiteral("电脑思考中"));
        statusDetail_->setText(QStringLiteral("AI 正在计算第 %1 手…")
                                   .arg(game_.moveCount() + 1));
        return;
    }
    if (game_.turnColor() == humanColor_) {
        statusText_->setText(QStringLiteral("轮到你落子"));
        statusDetail_->clear();
        return;
    }
    statusText_->setText(QStringLiteral("电脑思考中"));
    statusDetail_->clear();
    startAi();
}

void LocalGameScreen::startAi() {
    thinking_ = true;
    aiStartMoves_ = game_.moveCount();
    statusText_->setText(QStringLiteral("电脑思考中"));
    statusDetail_->setText(QStringLiteral("AI 正在计算第 %1 手…")
                               .arg(game_.moveCount() + 1));
    board_->setReadOnly(true);
    const auto board = localai::toEngineBoard(game_.moves(), aiColor());
    const int depth = localai::depthFromEffort(effort_);
    const int seq = ++aiSeq_;
    // watcher 无父对象：页面销毁后回调随 context 断开，搜索结束后 watcher 自行销毁
    auto* watcher = new QFutureWatcher<std::vector<std::vector<int>>>;
    connect(watcher, &QFutureWatcher<std::vector<std::vector<int>>>::finished,
            watcher, &QObject::deleteLater);
    connect(watcher, &QFutureWatcher<std::vector<std::vector<int>>>::finished,
            this, [this, watcher, seq]() {
        const auto result = watcher->result();
        if (seq != aiSeq_) return; // 陈旧结果丢弃（重新开始/离开对局）
        thinking_ = false;
        if (!over_ && game_.moveCount() == aiStartMoves_ && !result.empty()
            && game_.turnColor() == aiColor()) {
            applyMove(result[0][0], result[0][1], aiColor());
        } else {
            refreshTurn();
        }
    });
    watcher->setFuture(QtConcurrent::run([board, depth]() {
        return GomokuAI::aiMove(board, depth);
    }));
}

void LocalGameScreen::computeWinLine(int r, int c, int color) {
    static const int DR[4] = {0, 1, 1, 1};
    static const int DC[4] = {1, 0, 1, -1};
    for (int d = 0; d < 4; ++d) {
        QVector<QPair<int, int>> line{{r, c}};
        for (int s = 1; s < 5; ++s) {
            const int nr = r + DR[d] * s, nc = c + DC[d] * s;
            if (nr < 0 || nr >= 15 || nc < 0 || nc >= 15 || game_.cell(nr, nc) != color) break;
            line.append({nr, nc});
        }
        for (int s = 1; s < 5; ++s) {
            const int nr = r - DR[d] * s, nc = c - DC[d] * s;
            if (nr < 0 || nr >= 15 || nc < 0 || nc >= 15 || game_.cell(nr, nc) != color) break;
            line.prepend({nr, nc});
        }
        if (line.size() >= 5) {
            board_->setWinLine(line);
            return;
        }
    }
}

void LocalGameScreen::finish(int winnerColor) {
    over_ = true;
    QString text;
    if (winnerColor == 0) {
        text = QStringLiteral("平局（棋盘已满）");
    } else {
        const auto last = game_.moves().last();
        computeWinLine(last.first, last.second, winnerColor);
        text = winnerColor == humanColor_ ? QStringLiteral("你赢了！（五子连珠）")
                                          : QStringLiteral("电脑获胜（五子连珠）");
    }
    statusText_->setText(text);
    statusDetail_->clear();
    refreshTurn();
    QMessageBox::information(this, QStringLiteral("对局结束"), text);
}

void LocalGameScreen::restart() {
    ++aiSeq_; // 在途搜索结果作废，不阻塞等待
    thinking_ = false;
    over_ = false;
    game_.reset();
    board_->clear();
    refreshCards();
    refreshTurn(); // 人类执白时此处会触发 AI 先行
}
