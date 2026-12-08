#include "gamescreen.h"

#include "../ai/localai.h"
#include "../core/protocol.h"
#include "../net/gamelink.h"
#include "aimodedialog.h"
#include "boardwidget.h"
#include "llmsettingsdialog.h"

#include <QtConcurrent/QtConcurrent>

#include <QFutureWatcher>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QTabWidget>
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

GameScreen::GameScreen(GameLink* link, int myColor, const QString& myName,
                       const QString& oppName, const QString& room,
                       int hostColor, bool allowAI, bool peerJoined, QWidget* parent)
    : QWidget(parent), link_(link), myColor_(myColor), hostColor_(hostColor),
      myName_(myName), oppName_(oppName), room_(room), allowAI_(allowAI),
      peerJoined_(peerJoined) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(16, 12, 16, 10);
    root->setSpacing(8);

    auto* main = new QHBoxLayout;
    main->setSpacing(12);

    board_ = new BoardWidget;
    board_->setPreviewColor(myColor_);
    main->addWidget(board_, 1);

    auto* tabs = new QTabWidget;
    tabs->setFixedWidth(360);

    // ---- 对局信息 Tab ----
    auto* infoTab = new QWidget;
    auto* info = new QVBoxLayout(infoTab);
    info->setContentsMargins(4, 8, 4, 4);
    info->setSpacing(10);

    QVBoxLayout* statusLay;
    info->addWidget(makeCard(&statusLay));
    auto* statusTitle = new QLabel(QStringLiteral("当前状态"));
    statusTitle->setObjectName(QStringLiteral("sub"));
    statusLay->addWidget(statusTitle);
    statusText_ = new QLabel;
    statusText_->setStyleSheet(QStringLiteral("color:#1976D2; font-size:15px; font-weight:bold;"));
    statusLay->addWidget(statusText_);
    statusDetail_ = new QLabel;
    statusDetail_->setObjectName(QStringLiteral("sub"));
    statusLay->addWidget(statusDetail_);

    auto makePlayerCard = [&](int color, QLabel** nameOut, QLabel** tagOut,
                              QLabel** countOut, QPushButton** btnOut) {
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
        *tagOut = new QLabel(QStringLiteral("真人"));
        (*tagOut)->setObjectName(QStringLiteral("tag"));
        row->addWidget(*tagOut);
        row->addStretch();
        *countOut = new QLabel(QStringLiteral("0 手"));
        (*countOut)->setObjectName(QStringLiteral("sub"));
        row->addWidget(*countOut);
        lay->addLayout(row);
        *btnOut = new QPushButton(QStringLiteral("开启 AI 托管"));
        lay->addWidget(*btnOut);
        info->addWidget(card);
    };
    makePlayerCard(1, &blackName_, &blackTag_, &blackCount_, &blackAiBtn_);
    makePlayerCard(2, &whiteName_, &whiteTag_, &whiteCount_, &whiteAiBtn_);

    QVBoxLayout* opsLay;
    info->addWidget(makeCard(&opsLay));
    auto* opsTitle = new QLabel(QStringLiteral("对局操作"));
    opsTitle->setStyleSheet(QStringLiteral("font-weight:bold;"));
    opsLay->addWidget(opsTitle);
    auto* opsRow = new QHBoxLayout;
    undoBtn_ = new QPushButton(QStringLiteral("申请悔棋"));
    drawBtn_ = new QPushButton(QStringLiteral("申请和棋"));
    opsRow->addWidget(undoBtn_);
    opsRow->addWidget(drawBtn_);
    opsLay->addLayout(opsRow);
    resignBtn_ = new QPushButton(QStringLiteral("认输"));
    resignBtn_->setObjectName(QStringLiteral("danger"));
    opsLay->addWidget(resignBtn_);
    auto* leaveBtn = new QPushButton(QStringLiteral("离开房间"));
    leaveBtn->setFlat(true);
    leaveBtn->setStyleSheet(QStringLiteral("color:#5F6368;"));
    opsLay->addWidget(leaveBtn);
    info->addStretch();

    tabs->addTab(infoTab, QStringLiteral("对局信息"));

    // ---- 聊天 Tab ----
    auto* chatTab = new QWidget;
    auto* chatLay = new QVBoxLayout(chatTab);
    chatLay->setContentsMargins(4, 8, 4, 4);
    chatList_ = new QListWidget;
    chatLay->addWidget(chatList_, 1);
    auto* chatRow = new QHBoxLayout;
    chatEdit_ = new QLineEdit;
    chatEdit_->setPlaceholderText(QStringLiteral("输入聊天内容…"));
    auto* sendBtn = new QPushButton(QStringLiteral("发送"));
    sendBtn->setObjectName(QStringLiteral("primary"));
    chatRow->addWidget(chatEdit_, 1);
    chatRow->addWidget(sendBtn);
    chatLay->addLayout(chatRow);
    tabs->addTab(chatTab, QStringLiteral("聊天"));

    main->addWidget(tabs);
    root->addLayout(main, 1);

    // ---- 底部状态栏 ----
    auto* bottom = new QHBoxLayout;
    movesLabel_ = new QLabel(QStringLiteral("已落子 0 手"));
    movesLabel_->setObjectName(QStringLiteral("sub"));
    bottom->addWidget(movesLabel_);
    bottom->addStretch();
    roomLabel_ = new QLabel(QStringLiteral("旁观者 0 人，房间号 %1").arg(room_));
    roomLabel_->setObjectName(QStringLiteral("sub"));
    bottom->addWidget(roomLabel_);
    root->addLayout(bottom);

    // ---- 信号 ----
    connect(board_, &BoardWidget::moveRequested, this, [this](int r, int c) {
        if (!over_ && peerJoined_ && myTurn() && !aiOn_) link_->sendMove(r, c);
    });
    connect(link_, &GameLink::movePlayed, this, &GameScreen::onMovePlayed);
    connect(link_, &GameLink::undoApplied, this, [this](int count) {
        for (int i = 0; i < count && !moves_.isEmpty(); ++i) moves_.removeLast();
        board_->removeLast(count);
        refreshCards();
        refreshTurn();
    });
    connect(link_, &GameLink::chatReceived, this, &GameScreen::appendChat);
    connect(link_, &GameLink::undoRequested, this, [this]() {
        const auto ret = QMessageBox::question(this, QStringLiteral("悔棋申请"),
                                               QStringLiteral("对方申请悔棋，是否同意？"));
        link_->sendUndoResp(ret == QMessageBox::Yes);
    });
    connect(link_, &GameLink::undoRejected, this, [this]() {
        QMessageBox::information(this, QStringLiteral("悔棋"),
                                 QStringLiteral("对方拒绝了悔棋申请。"));
    });
    connect(link_, &GameLink::drawRequested, this, [this]() {
        const auto ret = QMessageBox::question(this, QStringLiteral("和棋申请"),
                                               QStringLiteral("对方申请和棋，是否同意？"));
        link_->sendDrawResp(ret == QMessageBox::Yes);
    });
    connect(link_, &GameLink::drawRejected, this, [this]() {
        QMessageBox::information(this, QStringLiteral("和棋"),
                                 QStringLiteral("对方拒绝了和棋申请。"));
    });
    connect(link_, &GameLink::gameOver, this, &GameScreen::onGameOver);
    connect(link_, &GameLink::watchersChanged, this, [this](int n) {
        roomLabel_->setText(QStringLiteral("旁观者 %1 人，房间号 %2").arg(n).arg(room_));
    });
    connect(link_, &GameLink::peerLeft, this, [this](const QString& text) {
        over_ = true;
        statusText_->setText(text);
        statusDetail_->clear();
        refreshTurn();
        QMessageBox::information(this, QStringLiteral("对局结束"), text);
    });
    connect(link_, &GameLink::errorOccurred, this, [this](const QString& text) {
        statusDetail_->setText(text);
    });

    connect(sendBtn, &QPushButton::clicked, this, [this]() {
        const QString text = chatEdit_->text().trimmed();
        if (text.isEmpty()) return;
        chatEdit_->clear();
        link_->sendChat(text);
    });
    connect(chatEdit_, &QLineEdit::returnPressed, sendBtn, &QPushButton::click);

    connect(undoBtn_, &QPushButton::clicked, this, [this]() {
        link_->sendUndoReq();
        statusDetail_->setText(QStringLiteral("已发送悔棋申请，等待对方确认…"));
    });
    connect(drawBtn_, &QPushButton::clicked, this, [this]() {
        link_->sendDrawReq();
        statusDetail_->setText(QStringLiteral("已发送和棋申请，等待对方确认…"));
    });
    connect(resignBtn_, &QPushButton::clicked, this, [this]() {
        QMessageBox box(QMessageBox::Warning, QStringLiteral("确认认输？"),
                        QStringLiteral("认输后本局立即结束，对方获胜，此操作无法撤销。"),
                        QMessageBox::NoButton, this);
        QPushButton* ok = box.addButton(QStringLiteral("认输"), QMessageBox::AcceptRole);
        ok->setObjectName(QStringLiteral("danger"));
        box.addButton(QStringLiteral("取消"), QMessageBox::RejectRole);
        box.exec();
        if (box.clickedButton() == ok) link_->sendResign();
    });
    connect(leaveBtn, &QPushButton::clicked, this, [this]() {
        emit leaveRequested();
    });

    // AI 托管开关（只有己方颜色的按钮可用）
    QPushButton* myAiBtn = myColor_ == 1 ? blackAiBtn_ : whiteAiBtn_;
    QPushButton* otherAiBtn = myColor_ == 1 ? whiteAiBtn_ : blackAiBtn_;
    otherAiBtn->setVisible(false);
    myAiBtn->setEnabled(allowAI_);
    connect(myAiBtn, &QPushButton::clicked, this, [this, myAiBtn]() {
        if (aiOn_) {
            setAiOn(false);
        } else {
            AiModeDialog dlg(this);
            if (dlg.exec() == QDialog::Accepted) {
                aiMode_ = dlg.selectedMode();
                setAiOn(true);
            }
        }
        Q_UNUSED(myAiBtn);
    });

    refreshCards();
    refreshTurn();
}

GameScreen::~GameScreen() {
    // 不等待在途 AI 搜索：序号失效后回调自动丢弃，watcher 随线程结束自行销毁
    ++aiSeq_;
}

void GameScreen::setPeerJoined(const QString& name) {
    peerJoined_ = true;
    oppName_ = name;
    refreshCards();
    refreshTurn();
}

bool GameScreen::myTurn() const {
    return (moves_.size() % 2 == 0 ? 1 : 2) == myColor_;
}

void GameScreen::refreshCards() {
    const QString blackName = myColor_ == 1 ? myName_ : oppName_;
    const QString whiteName = myColor_ == 2 ? myName_ : oppName_;
    const QString blackSuffix = hostColor_ == 1 ? QStringLiteral("（服务端）")
                                                : QStringLiteral("（客户端）");
    const QString whiteSuffix = hostColor_ == 2 ? QStringLiteral("（服务端）")
                                                : QStringLiteral("（客户端）");
    blackName_->setText((blackName.isEmpty() ? QStringLiteral("等待加入") : blackName)
                        + blackSuffix);
    whiteName_->setText((whiteName.isEmpty() ? QStringLiteral("等待加入") : whiteName)
                        + whiteSuffix);
    const int blackMoves = (moves_.size() + 1) / 2;
    const int whiteMoves = moves_.size() / 2;
    blackCount_->setText(QStringLiteral("%1 手").arg(blackMoves));
    whiteCount_->setText(QStringLiteral("%1 手").arg(whiteMoves));

    auto setTag = [this](QLabel* tag, int color) {
        const bool ai = aiOn_ && color == myColor_;
        tag->setText(ai ? QStringLiteral("AI 托管中") : QStringLiteral("真人"));
        tag->setObjectName(ai ? QStringLiteral("tagAI") : QStringLiteral("tag"));
        tag->style()->unpolish(tag);
        tag->style()->polish(tag);
    };
    setTag(blackTag_, 1);
    setTag(whiteTag_, 2);

    QPushButton* myAiBtn = myColor_ == 1 ? blackAiBtn_ : whiteAiBtn_;
    myAiBtn->setText(aiOn_ ? QStringLiteral("关闭 AI 托管")
                           : QStringLiteral("开启 AI 托管"));
    movesLabel_->setText(QStringLiteral("已落子 %1 手").arg(moves_.size()));
}

void GameScreen::refreshTurn() {
    const bool interactive = !over_ && peerJoined_ && myTurn() && !aiOn_;
    board_->setReadOnly(!interactive);
    undoBtn_->setEnabled(!over_ && peerJoined_ && !moves_.isEmpty());
    drawBtn_->setEnabled(!over_ && peerJoined_);
    resignBtn_->setEnabled(!over_ && peerJoined_);

    if (over_) return;
    if (!peerJoined_) {
        statusText_->setText(QStringLiteral("等待对手加入…"));
        statusDetail_->setText(QStringLiteral("房间号 %1").arg(room_));
        return;
    }
    if (thinking_) {
        statusText_->setText(QStringLiteral("%1思考中").arg(myTurn() ? QStringLiteral("我方")
                                                                     : QStringLiteral("对方")));
        statusDetail_->setText(QStringLiteral("AI 正在计算第 %1 手…").arg(moves_.size() + 1));
        return;
    }
    statusText_->setText(myTurn() ? QStringLiteral("轮到你落子")
                                  : (myColor_ == 1 ? QStringLiteral("白棋思考中")
                                                   : QStringLiteral("黑棋思考中")));
    if (aiOn_)
        statusDetail_->setText(QStringLiteral("AI 托管中"));
    else if (!statusDetail_->text().isEmpty() &&
             !statusDetail_->text().contains(QStringLiteral("申请")))
        statusDetail_->clear();

    if (!over_ && peerJoined_ && aiOn_ && myTurn() && !thinking_) startAi();
}

void GameScreen::onMovePlayed(int r, int c, int color) {
    if (!proto::validCoord(r, c)) return; // 防御：丢弃越界坐标
    moves_.append({r, c});
    board_->placeStone(r, c, color);
    refreshCards();
    refreshTurn();
}

void GameScreen::computeWinLine(int r, int c, int color) {
    if (!proto::validCoord(r, c)) return;
    static const int DR[4] = {0, 1, 1, 1};
    static const int DC[4] = {1, 0, 1, -1};
    int grid[15][15]{};
    for (int i = 0; i < moves_.size(); ++i) {
        if (!proto::validCoord(moves_[i].first, moves_[i].second)) continue;
        grid[moves_[i].first][moves_[i].second] = (i % 2 == 0) ? 1 : 2;
    }
    for (int d = 0; d < 4; ++d) {
        QVector<QPair<int, int>> line{{r, c}};
        for (int s = 1; s < 5; ++s) {
            const int nr = r + DR[d] * s, nc = c + DC[d] * s;
            if (nr < 0 || nr >= 15 || nc < 0 || nc >= 15 || grid[nr][nc] != color) break;
            line.append({nr, nc});
        }
        for (int s = 1; s < 5; ++s) {
            const int nr = r - DR[d] * s, nc = c - DC[d] * s;
            if (nr < 0 || nr >= 15 || nc < 0 || nc >= 15 || grid[nr][nc] != color) break;
            line.prepend({nr, nc});
        }
        if (line.size() >= 5) {
            board_->setWinLine(line);
            return;
        }
    }
}

void GameScreen::onGameOver(const QString& result, const QString& reason) {
    over_ = true;
    QString text;
    if (result == QLatin1String("draw")) {
        text = reason == QLatin1String("draw_agreed") ? QStringLiteral("平局（双方同意和棋）")
                                                      : QStringLiteral("平局（棋盘已满）");
    } else {
        const bool blackWin = result == QLatin1String("black_win");
        const QString winner = blackWin ? QStringLiteral("黑棋获胜") : QStringLiteral("白棋获胜");
        if (reason == QLatin1String("five")) {
            text = winner + QStringLiteral("（五子连珠）");
            if (!moves_.isEmpty())
                computeWinLine(moves_.last().first, moves_.last().second, blackWin ? 1 : 2);
        } else {
            const bool iWon = (blackWin ? 1 : 2) == myColor_;
            text = winner + (iWon ? QStringLiteral("（对方认输）")
                                  : QStringLiteral("（我方认输）"));
        }
    }
    statusText_->setText(text);
    statusDetail_->clear();
    refreshTurn();
    QMessageBox::information(this, QStringLiteral("对局结束"), text);
}

void GameScreen::setAiOn(bool on) {
    aiOn_ = on;
    if (!on) {
        thinking_ = false;
        ++aiSeq_; // 使在途搜索结果作废，不阻塞等待
        if (llm_) llm_->cancel();
    }
    refreshCards();
    refreshTurn();
}

void GameScreen::startAi() {
    thinking_ = true;
    aiStartMoves_ = moves_.size();
    statusDetail_->setText(QStringLiteral("AI 正在计算第 %1 手…").arg(moves_.size() + 1));
    if (aiMode_ == AiModeDialog::Llm) {
        const LlmPlayer::Config cfg = LlmSettingsDialog::currentConfig();
        if (cfg.baseUrl.isEmpty() || cfg.model.isEmpty()) {
            QMessageBox::warning(this, QStringLiteral("AI 托管"),
                                 QStringLiteral("大模型未配置，请先在主页“AI 设置”中配置。"));
            setAiOn(false);
            return;
        }
        if (!llm_) {
            llm_ = new LlmPlayer(this);
            connect(llm_, &LlmPlayer::moveReady, this, [this](int r, int c) {
                thinking_ = false;
                if (aiOn_ && !over_ && moves_.size() == aiStartMoves_)
                    link_->sendMove(r, c);
                else
                    refreshTurn();
            });
            connect(llm_, &LlmPlayer::failed, this, [this](const QString& err) {
                thinking_ = false;
                QMessageBox::warning(this, QStringLiteral("AI 托管"), err);
                setAiOn(false);
            });
        }
        llm_->requestMove(moves_, myColor_, cfg);
        return;
    }
    // 本地程序插件：异步调用引擎（固定深度 3，与 LLM 思考级别解耦）
    const auto board = localai::toEngineBoard(moves_, myColor_);
    const int seq = ++aiSeq_;
    // watcher 无父对象：页面销毁后回调随 context 断开，搜索结束后 watcher 自行销毁
    auto* watcher = new QFutureWatcher<std::vector<std::vector<int>>>;
    connect(watcher, &QFutureWatcher<std::vector<std::vector<int>>>::finished,
            watcher, &QObject::deleteLater);
    connect(watcher, &QFutureWatcher<std::vector<std::vector<int>>>::finished,
            this, [this, watcher, seq]() {
        const auto result = watcher->result();
        if (seq != aiSeq_) return; // 陈旧结果丢弃
        thinking_ = false;
        if (aiOn_ && !over_ && moves_.size() == aiStartMoves_ && !result.empty()
            && proto::validCoord(result[0][0], result[0][1])) {
            link_->sendMove(result[0][0], result[0][1]);
        } else {
            refreshTurn();
        }
    });
    watcher->setFuture(QtConcurrent::run([board]() {
        return GomokuAI::aiMove(board, 3);
    }));
}

void GameScreen::appendChat(const QString& name, const QString& text, const QString& time) {
    chatList_->addItem(QStringLiteral("%1  %2\n%3").arg(name, time, text));
    chatList_->scrollToBottom();
}
