#pragma once

#include <QMainWindow>
#include <QStackedWidget>

class GameClient;
class GameScreen;
class GameServer;
class HomeScreen;
class HostScreen;
class JoinScreen;
class LocalGameScreen;
class WatchConnectScreen;
class WatchScreen;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);

private:
    void showHome();
    void startHost(const QString& nick, quint16 port, bool hostBlack, bool allowAI);
    void startJoin(const QString& nick, const QString& host, quint16 port, bool allowAI);
    void startWatch(const QString& nick, const QString& host, quint16 port);
    void teardown();

    QStackedWidget* stack_;
    HomeScreen* home_;
    HostScreen* hostScreen_;
    JoinScreen* joinScreen_;
    WatchConnectScreen* watchConn_;

    GameServer* server_ = nullptr;
    GameClient* client_ = nullptr;
    GameScreen* game_ = nullptr;
    WatchScreen* watch_ = nullptr;
    LocalGameScreen* localGame_ = nullptr;
    QMetaObject::Connection connFailedConn_;
};
