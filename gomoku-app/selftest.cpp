#include "selftest.h"

#include "ai/localai.h"
#include "core/localgame.h"
#include "net/gameclient.h"
#include "net/gameserver.h"

#include <QCoreApplication>
#include <QDebug>
#include <QTimer>

SelfTest::SelfTest(QObject* parent) : QObject(parent) {}

void SelfTest::fail(const QString& why) {
    if (done_) return;
    done_ = true;
    QTextStream out(stderr);
    out << "SELFTEST FAIL: " << why << "\n";
    QCoreApplication::exit(1);
}

void SelfTest::pass() {
    if (done_) return;
    done_ = true;
    QTextStream out(stdout);
    out << "SELFTEST PASS\n";
    QCoreApplication::exit(0);
}

void SelfTest::start() {
    QTimer::singleShot(20000, this, [this]() { fail(QStringLiteral("超时")); });

    server_ = new GameServer(this);
    if (!server_->start(0, /*hostBlack=*/true, QStringLiteral("主机")))
        return fail(QStringLiteral("服务端监听失败"));
    const quint16 port = server_->actualPort();

    client_ = new GameClient(this);
    watcher_ = new GameClient(this);

    // ---- 通用信号记录 ----
    connect(client_, &GameClient::connectFailed, this,
            [this](const QString& e) { fail(QStringLiteral("客户端连接失败：") + e); });
    connect(watcher_, &GameClient::connectFailed, this,
            [this](const QString& e) { fail(QStringLiteral("旁观者连接失败：") + e); });

    connect(client_, &GameClient::movePlayed, this, [this](int r, int c, int color) {
        if (clientMoves_.isEmpty()) return fail(QStringLiteral("客户端收到意外落子"));
        const Expect e = clientMoves_.takeFirst();
        if (e.r != r || e.c != c || e.color != color)
            fail(QStringLiteral("客户端落子不符：期望(%1,%2,%3) 实际(%4,%5,%6)")
                     .arg(e.r).arg(e.c).arg(e.color).arg(r).arg(c).arg(color));
    });
    connect(watcher_, &GameClient::movePlayed, this, [this](int r, int c, int color) {
        if (watcherMoves_.isEmpty()) return fail(QStringLiteral("旁观者收到意外落子"));
        const Expect e = watcherMoves_.takeFirst();
        if (e.r != r || e.c != c || e.color != color)
            fail(QStringLiteral("旁观者落子不符"));
    });

    auto chatCheck = [](QVector<QPair<QString, QString>>& queue, const QString& name,
                        const QString& text, const QString& who, SelfTest* self) {
        if (queue.isEmpty()) {
            self->fail(who + QStringLiteral("收到意外聊天"));
            return;
        }
        const auto e = queue.takeFirst();
        if (e.first != name || e.second != text)
            self->fail(who + QStringLiteral("聊天不符"));
    };
    connect(server_, &GameServer::chatReceived, this,
            [this, chatCheck](const QString& n, const QString& t, const QString&) {
                chatCheck(serverChat_, n, t, QStringLiteral("服务端"), this);
            });
    connect(client_, &GameClient::chatReceived, this,
            [this, chatCheck](const QString& n, const QString& t, const QString&) {
                chatCheck(clientChat_, n, t, QStringLiteral("客户端"), this);
            });
    connect(watcher_, &GameClient::chatReceived, this,
            [this, chatCheck](const QString& n, const QString& t, const QString&) {
                chatCheck(watcherChat_, n, t, QStringLiteral("旁观者"), this);
            });

    connect(client_, &GameClient::undoApplied, this, [this](int n) { clientUndo_ += n; });
    connect(watcher_, &GameClient::undoApplied, this, [this](int n) { watcherUndo_ += n; });
    connect(server_, &GameServer::undoApplied, this, [this](int n) { serverUndo_ += n; });
    connect(server_, &GameServer::undoRequested, this, &SelfTest::onUndoRequested);

    connect(client_, &GameClient::gameOver, this,
            [this](const QString& r, const QString& reason) {
                if (reason != QLatin1String("five")) fail(QStringLiteral("客户端胜负原因错误"));
                clientGameOver_ = r;
            });
    connect(server_, &GameServer::gameOver, this,
            [this](const QString& r, const QString&) { serverGameOver_ = r; });
    connect(watcher_, &GameClient::gameOver, this,
            [this](const QString& r, const QString&) { watcherGameOver_ = r; });
    connect(client_, &GameClient::errorOccurred, this,
            [this](const QString& e) { clientError_ = e; });
    connect(server_, &GameServer::watchersChanged, this,
            [this](int n) { watcherCountSeen_ = n; });

    // ---- 阶段 1：客户端加入 ----
    connect(client_, &GameClient::welcomeReceived, this, [this]() {
        if (client_->color != QLatin1String("white"))
            return fail(QStringLiteral("客户端应分到白棋，实际：") + client_->color);
        if (client_->blackName != QStringLiteral("主机") ||
            client_->whiteName != QStringLiteral("客户端")) {
            QTextStream err(stderr);
            err << "debug blackName=[" << client_->blackName << "] whiteName=["
                << client_->whiteName << "]\n";
            return fail(QStringLiteral("welcome 名称错误"));
        }
        if (client_->room.length() != 4) return fail(QStringLiteral("房间号长度错误"));

        // 阶段 2：旁观者加入
        connect(watcher_, &GameClient::welcomeReceived, this, [this]() {
            if (watcher_->color != QLatin1String("watcher"))
                return fail(QStringLiteral("旁观者颜色错误"));
            // 阶段 3：聊天（服务端自己发的聊天也会本地回放，故服务端期望两条；
            // 两条消息错开时序保证顺序确定）
            serverChat_.append({QStringLiteral("客户端"), QStringLiteral("你好")});
            serverChat_.append({QStringLiteral("主机"), QStringLiteral("欢迎")});
            clientChat_.append({QStringLiteral("客户端"), QStringLiteral("你好")});
            clientChat_.append({QStringLiteral("主机"), QStringLiteral("欢迎")});
            watcherChat_.append({QStringLiteral("客户端"), QStringLiteral("你好")});
            watcherChat_.append({QStringLiteral("主机"), QStringLiteral("欢迎")});
            client_->sendChat(QStringLiteral("你好"));
            QTimer::singleShot(150, this,
                               [this]() { server_->sendChat(QStringLiteral("欢迎")); });
            // 阶段 4：前 4 手
            scheduleMoves();
            QTimer::singleShot(1500, this, &SelfTest::checkPoint1);
        });
        watcher_->connectToServer(QStringLiteral("127.0.0.1"), server_->actualPort(),
                                  QStringLiteral("观众甲"), QStringLiteral("watcher"));
    });
    client_->connectToServer(QStringLiteral("127.0.0.1"), port, QStringLiteral("客户端"),
                             QStringLiteral("player"));
}

void SelfTest::scheduleMoves() {
    // 黑（房主）白（客户端）交替，最终黑在 7 列 7-11 行连成五子
    const QVector<QPair<int, int>> seq = {
        {7, 7}, {7, 8}, {8, 7}, {8, 8},   // 前 4 手（悔棋撤掉后 2 手）
        {8, 7}, {8, 8}, {9, 7}, {9, 8}, {10, 7}, {10, 8}, {11, 7},
    };
    for (int i = 0; i < seq.size(); ++i) {
        const int color = i % 2 == 0 ? 1 : 2;
        clientMoves_.append({seq[i].first, seq[i].second, color});
        watcherMoves_.append({seq[i].first, seq[i].second, color});
    }
    // 前 4 手（撤销后重下 2 手，客户端会再收到一次 {8,7},{8,8}）
    QTimer::singleShot(100, this, [this]() { server_->sendMove(7, 7); });
    QTimer::singleShot(200, this, [this]() { client_->sendMove(7, 8); });
    QTimer::singleShot(300, this, [this]() { server_->sendMove(8, 7); });
    QTimer::singleShot(400, this, [this]() { client_->sendMove(8, 8); });
}

void SelfTest::checkPoint1() {
    if (server_->moveCount() != 4) return fail(QStringLiteral("前 4 手未完成"));
    if (!serverChat_.isEmpty() || !clientChat_.isEmpty() || !watcherChat_.isEmpty())
        return fail(QStringLiteral("聊天未全部送达"));
    if (watcherCountSeen_ != 1) return fail(QStringLiteral("旁观人数通知错误"));

    // 阶段 5：客户端申请悔棋，房主同意
    client_->sendUndoReq();
    QTimer::singleShot(500, this, &SelfTest::checkPoint2);
}

void SelfTest::onUndoRequested() {
    // 房主同意悔棋
    QTimer::singleShot(50, this, [this]() { server_->sendUndoResp(true); });
}

void SelfTest::checkPoint2() {
    if (clientUndo_ != 2 || watcherUndo_ != 2 || serverUndo_ != 2)
        return fail(QStringLiteral("悔棋撤销数错误 c=%1 w=%2 s=%3")
                        .arg(clientUndo_).arg(watcherUndo_).arg(serverUndo_));
    if (server_->moveCount() != 2) return fail(QStringLiteral("悔棋后手数错误"));

    // 客户端在房主回合落子，应收到错误
    client_->sendMove(7, 7);

    // 阶段 6：本地 AI 适配验证（黑方视角，当前轮到黑）
    aiVerify();

    // 阶段 7：继续下完（撤销的 2 手重下，然后黑连胜）
    QTimer::singleShot(300, this, [this]() { server_->sendMove(8, 7); });
    QTimer::singleShot(400, this, [this]() { client_->sendMove(8, 8); });
    QTimer::singleShot(500, this, [this]() { server_->sendMove(9, 7); });
    QTimer::singleShot(600, this, [this]() { client_->sendMove(9, 8); });
    QTimer::singleShot(700, this, [this]() { server_->sendMove(10, 7); });
    QTimer::singleShot(800, this, [this]() { client_->sendMove(10, 8); });
    QTimer::singleShot(900, this, [this]() { server_->sendMove(11, 7); });
    QTimer::singleShot(1800, this, &SelfTest::finalCheck);
}

void SelfTest::aiVerify() {
    // 棋盘：黑(7,7) 白(7,8)。黑方视角调用本地 AI 插件。
    const auto engineBoard = localai::toEngineBoard(server_->moves(), /*myColor=*/1);
    const auto result = GomokuAI::aiMove(engineBoard, 2);
    if (result.empty()) return fail(QStringLiteral("AI 返回空"));
    const int r = result[0][0], c = result[0][1];
    if (r < 0 || r >= 15 || c < 0 || c >= 15) return fail(QStringLiteral("AI 落子越界"));
    if (server_->cell(r, c) != 0) return fail(QStringLiteral("AI 落子在已占用位置"));
    // 封堵验证：白方四连，AI（白方视角）必须直接获胜/黑方视角必须封堵
    auto board2 = localai::toEngineBoard({{3, 3}, {7, 7}, {4, 4}, {7, 8},
                                          {5, 5}, {7, 9}, {6, 6}, {7, 10}},
                                         /*myColor=*/1);
    // 黑已在 (3,3)-(6,6) 四连，黑方 AI 应直接落在 (2,2) 或 (7,7) 获胜
    const auto win = GomokuAI::aiMove(board2, 2);
    if (win.empty()) return fail(QStringLiteral("AI 必胜局面返回空"));
    const int wr = win[0][0], wc = win[0][1];
    if (!((wr == 2 && wc == 2) || (wr == 7 && wc == 7)))
        return fail(QStringLiteral("AI 未抓住必胜点"));
}

void SelfTest::localGameVerify() {
    // 1) 轮流落子与非法落子校验
    LocalGame g;
    if (!g.place(7, 7, 1)) return fail(QStringLiteral("本地对局首手无效应能落子"));
    if (g.place(0, 0, 1)) return fail(QStringLiteral("本地对局轮到白棋时接受了黑棋落子"));
    if (g.place(7, 7, 2)) return fail(QStringLiteral("本地对局接受了占用点落子"));

    // 2) 人类黑、AI 白：黑 1 手后 AI 经适配层自动应答一手
    const auto eb = localai::toEngineBoard(g.moves(), /*myColor=*/2);
    const auto mv = GomokuAI::aiMove(eb, 2);
    if (mv.empty()) return fail(QStringLiteral("人机模式 AI 应答为空"));
    if (!g.place(mv[0][0], mv[0][1], 2))
        return fail(QStringLiteral("人机模式 AI 落子被本地规则拒绝"));
    if (!g.place(1, 1, 1)) return fail(QStringLiteral("本地对局黑棋第三手失败"));

    // 3) 悔棋：3 手撤 2 手，轮到白棋；再撤则只剩 1 手可撤
    if (g.undo(2) != 2 || g.moveCount() != 1)
        return fail(QStringLiteral("本地悔棋撤两手失败"));
    if (g.turnColor() != 2) return fail(QStringLiteral("本地悔棋后回合错误"));
    if (g.undo(2) != 1 || g.moveCount() != 0 || g.turnColor() != 1)
        return fail(QStringLiteral("本地单手悔棋失败"));

    // 4) 五连判胜：黑在 7 列 7-11 行连五，白散落在 0 行
    LocalGame g2;
    const int script[][3] = {{7, 7, 1}, {0, 0, 2}, {8, 7, 1}, {0, 1, 2}, {9, 7, 1},
                             {0, 2, 2}, {10, 7, 1}, {0, 3, 2}, {11, 7, 1}};
    for (const auto& s : script)
        if (!g2.place(s[0], s[1], s[2]))
            return fail(QStringLiteral("本地脚本落子失败"));
    if (g2.winner() != 1) return fail(QStringLiteral("本地五连判胜失败"));
    if (g2.place(14, 14, 2)) return fail(QStringLiteral("终局后仍能落子"));

    // 5) 人类执白时 AI（黑）先行：空盘轮到黑，AI 应落天元附近且被接受
    LocalGame g3;
    if (g3.turnColor() != 1) return fail(QStringLiteral("本地对局应黑棋先行"));
    const auto eb3 = localai::toEngineBoard(g3.moves(), /*myColor=*/1);
    const auto first = GomokuAI::aiMove(eb3, 2);
    if (first.empty() || !g3.place(first[0][0], first[0][1], 1))
        return fail(QStringLiteral("AI 执黑先行落子失败"));
    if (g3.turnColor() != 2) return fail(QStringLiteral("AI 先行后应轮到白棋"));
}

void SelfTest::finalCheck() {
    if (clientError_.isEmpty()) return fail(QStringLiteral("非法落子未收到错误提示"));
    if (clientGameOver_ != QLatin1String("black_win"))
        return fail(QStringLiteral("客户端未收到黑胜，实际：") + clientGameOver_);
    if (serverGameOver_ != QLatin1String("black_win"))
        return fail(QStringLiteral("服务端未判黑胜，实际：") + serverGameOver_);
    if (watcherGameOver_ != QLatin1String("black_win"))
        return fail(QStringLiteral("旁观者未收到黑胜"));
    if (!clientMoves_.isEmpty() || !watcherMoves_.isEmpty())
        return fail(QStringLiteral("落子消息未全部送达，剩余 c=%1 w=%2")
                        .arg(clientMoves_.size()).arg(watcherMoves_.size()));
    if (server_->moveCount() != 9)
        return fail(QStringLiteral("最终手数应为 9，实际 %1").arg(server_->moveCount()));
    localGameVerify();
    if (done_) return;
    pass();
}
