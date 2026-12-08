#pragma once

#include <QWidget>

// 主页：三张大卡片（创建房间/加入房间/旁观对局）+ AI 设置入口。
class HomeScreen : public QWidget {
    Q_OBJECT
public:
    explicit HomeScreen(QWidget* parent = nullptr);

signals:
    void createRequested();
    void joinRequested();
    void watchRequested();
    void localRequested();
    void aiSettingsRequested();
};
