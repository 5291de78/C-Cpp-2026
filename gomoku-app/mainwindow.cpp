#include "mainwindow.h"

#include "net/gameclient.h"
#include "net/gameserver.h"
#include "ui/gamescreen.h"
#include "ui/homescreen.h"
#include "ui/hostscreen.h"
#include "ui/joinscreen.h"
#include "ui/llmsettingsdialog.h"
#include "ui/localgamescreen.h"
#include "ui/localsetupdialog.h"
#include "ui/watchconnectscreen.h"
#include "ui/watchscreen.h"

#include <QMessageBox>

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle(QStringLiteral("五子棋"));
    stack_ = new QStackedWidget(this);
    setCentralWidget(stack_);

    home_ = new HomeScreen;
    hostScreen_ = new HostScreen;
    joinScreen_ = new JoinScreen;
    watchConn_ = new WatchConnectScreen;
    stack_->addWidget(home_);
    stack_->addWidget(hostScreen_);
    stack_->addWidget(joinScreen_);
    stack_->addWidget(watchConn_);

    connect(home_, &HomeScreen::createRequested, this, [this]() {
        resize(960, 760);
        stack_->setCurrentWidget(hostScreen_);
    });
    connect(home_, &HomeScreen::joinRequested, this, [this]() {
        resize(960, 760);
        stack_->setCurrentWidget(joinScreen_);
    });
    connect(home_, &HomeScreen::watchRequested, this, [this]() {
        watchConn_->setConnecting(false); // 复位连接按钮状态
        resize(960, 760);
        stack_->setCurrentWidget(watchConn_);
    });
    connect(home_, &HomeScreen::aiSettingsRequested, this, [this]() {
        LlmSettingsDialog dlg(this);
        dlg.exec();
    });
    connect(home_, &HomeScreen::localRequested, this, [this]() {
        LocalSetupDialog dlg(this);
        if (dlg.exec() != QDialog::Accepted) return;
        teardown();
        localGame_ = new LocalGameScreen(dlg.humanColor(), dlg.effort());
        connect(localGame_, &LocalGameScreen::leaveRequested, this, &MainWindow::showHome);
        stack_->addWidget(localGame_);
        stack_->setCurrentWidget(localGame_);
        setWindowTitle(QStringLiteral("五子棋  人机对战"));
        resize(1200, 800);
    });

    connect(hostScreen_, &HostScreen::backRequested, this, &MainWindow::showHome);
    connect(joinScreen_, &JoinScreen::backRequested, this, &MainWindow::showHome);
    connect(watchConn_, &WatchConnectScreen::backRequested, this, [this]() {
        watchConn_->setConnecting(false);
        showHome();
    });

    connect(hostScreen_, &HostScreen::createRequested, this, &MainWindow::startHost);
    connect(joinScreen_, &JoinScreen::joinRequested, this, &MainWindow::startJoin);
    connect(watchConn_, &WatchConnectScreen::connectRequested, this, &MainWindow::startWatch);

    resize(960, 760);
}

void MainWindow::showHome() {
    teardown();
    setWindowTitle(QStringLiteral("五子棋"));
    resize(960, 760);
    stack_->setCurrentWidget(home_);
}

void MainWindow::teardown() {
    // 一律 deleteLater：teardown 可能在页面按钮 clicked / socket 信号发射栈内被调用，
    // 同步 delete 会删除正在发射信号的对象（UAF）。置空后不再访问这些对象。
    if (game_) {
        stack_->removeWidget(game_);
        game_->deleteLater();
        game_ = nullptr;
    }
    if (watch_) {
        stack_->removeWidget(watch_);
        watch_->deleteLater();
        watch_ = nullptr;
    }
    if (localGame_) {
        stack_->removeWidget(localGame_);
        localGame_->deleteLater();
        localGame_ = nullptr;
    }
    if (server_) {
        server_->stop();
        server_->deleteLater();
        server_ = nullptr;
    }
    if (client_) {
        client_->close();
        client_->deleteLater();
        client_ = nullptr;
    }
}

void MainWindow::startHost(const QString& nick, quint16 port, bool hostBlack, bool allowAI) {
    teardown();
    server_ = new GameServer(this);
    if (!server_->start(port, hostBlack, nick)) {
        QMessageBox::warning(this, QStringLiteral("创建房间"),
                             QStringLiteral("端口 %1 监听失败，请更换端口。").arg(port));
        delete server_;
        server_ = nullptr;
        return;
    }
    const int myColor = hostBlack ? 1 : 2;
    game_ = new GameScreen(server_, myColor, nick, QString(), server_->roomCode(),
                           hostBlack ? 1 : 2, allowAI, false);
    connect(server_, &GameServer::peerJoined, game_, &GameScreen::setPeerJoined);
    connect(game_, &GameScreen::leaveRequested, this, &MainWindow::showHome);
    stack_->addWidget(game_);
    stack_->setCurrentWidget(game_);
    setWindowTitle(QStringLiteral("五子棋  房间 %1").arg(server_->roomCode()));
    resize(1200, 800);
}

void MainWindow::startJoin(const QString& nick, const QString& host, quint16 port,
                           bool allowAI) {
    teardown();
    client_ = new GameClient(this);
    connFailedConn_ = connect(client_, &GameClient::connectFailed, this,
                              [this](const QString& err) {
        QMessageBox::warning(this, QStringLiteral("加入房间"),
                             QStringLiteral("连接失败：%1").arg(err));
        teardown();
        stack_->setCurrentWidget(joinScreen_);
    });
    connect(client_, &GameClient::welcomeReceived, this, [this, nick, allowAI]() {
        disconnect(connFailedConn_); // 对局中 socket 错误只走 socketClosed 路径
        // 房间已有棋手时服务端会按旁观分配：转入旁观界面
        if (client_->color == QLatin1String("watcher")) {
            QMessageBox::information(this, QStringLiteral("加入房间"),
                                     QStringLiteral("房间已有对局双方，已以旁观身份进入。"));
            watch_ = new WatchScreen(client_);
            connect(watch_, &WatchScreen::leaveRequested, this, &MainWindow::showHome);
            stack_->addWidget(watch_);
            stack_->setCurrentWidget(watch_);
            setWindowTitle(QStringLiteral("五子棋  旁观模式  房间 %1").arg(client_->room));
            resize(1200, 800);
            return;
        }
        const int myColor = client_->color == QLatin1String("black") ? 1 : 2;
        const QString oppName = myColor == 1 ? client_->whiteName : client_->blackName;
        const int hostColor = myColor == 1 ? 2 : 1;
        game_ = new GameScreen(client_, myColor, nick, oppName, client_->room,
                               hostColor, allowAI, true);
        connect(game_, &GameScreen::leaveRequested, this, &MainWindow::showHome);
        connect(client_, &GameClient::socketClosed, game_, [this]() {
            if (stack_->currentWidget() == game_) {
                QMessageBox::information(this, QStringLiteral("连接断开"),
                                         QStringLiteral("与服务端的连接已断开。"));
                showHome();
            }
        });
        stack_->addWidget(game_);
        stack_->setCurrentWidget(game_);
        setWindowTitle(QStringLiteral("五子棋  房间 %1").arg(client_->room));
        resize(1200, 800);
    });
    client_->connectToServer(host, port, nick, QStringLiteral("player"));
}

void MainWindow::startWatch(const QString& nick, const QString& host, quint16 port) {
    teardown();
    client_ = new GameClient(this);
    connFailedConn_ = connect(client_, &GameClient::connectFailed, this,
                              [this](const QString& err) {
        watchConn_->setConnecting(false);
        QMessageBox::warning(this, QStringLiteral("旁观对局"),
                             QStringLiteral("连接失败：%1").arg(err));
        teardown();
        stack_->setCurrentWidget(watchConn_);
    });
    connect(client_, &GameClient::welcomeReceived, this, [this]() {
        disconnect(connFailedConn_);
        watch_ = new WatchScreen(client_);
        connect(watch_, &WatchScreen::leaveRequested, this, &MainWindow::showHome);
        stack_->addWidget(watch_);
        stack_->setCurrentWidget(watch_);
        setWindowTitle(QStringLiteral("五子棋  旁观模式  房间 %1").arg(client_->room));
        resize(1200, 800);
    });
    client_->connectToServer(host, port, nick, QStringLiteral("watcher"));
}
