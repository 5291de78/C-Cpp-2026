#pragma once

#include <QFutureWatcher>
#include <QWidget>

#include "../ai/llmplayer.h"

class BoardWidget;
class GameLink;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;

// 对局页：房主与客户端共用，通过 GameLink 与后端交互。
class GameScreen : public QWidget {
    Q_OBJECT
public:
    // myColor: 1=黑 2=白；hostColor: 哪一方是服务端（用于卡片标签）。
    GameScreen(GameLink* link, int myColor, const QString& myName,
               const QString& oppName, const QString& room,
               int hostColor, bool allowAI, bool peerJoined,
               QWidget* parent = nullptr);
    ~GameScreen() override;

    void setPeerJoined(const QString& name);
    void appendChat(const QString& name, const QString& text, const QString& time);

signals:
    void leaveRequested();

private:
    void onMovePlayed(int r, int c, int color);
    void onGameOver(const QString& result, const QString& reason);
    void refreshTurn();
    void refreshCards();
    void setAiOn(bool on);
    void startAi();
    void computeWinLine(int r, int c, int color);
    QString turnText() const;
    bool myTurn() const;

    GameLink* link_; // 不拥有
    int myColor_;
    int hostColor_;
    QString myName_, oppName_, room_;
    bool allowAI_;
    bool peerJoined_;
    bool over_ = false;
    bool aiOn_ = false;
    int aiMode_ = 0; // 0 关 1 本地 2 大模型
    bool thinking_ = false;
    int aiStartMoves_ = 0;
    QVector<QPair<int, int>> moves_;

    BoardWidget* board_;
    QLabel* statusText_;
    QLabel* statusDetail_;
    QLabel* blackName_;
    QLabel* whiteName_;
    QLabel* blackTag_;
    QLabel* whiteTag_;
    QLabel* blackCount_;
    QLabel* whiteCount_;
    QPushButton* blackAiBtn_;
    QPushButton* whiteAiBtn_;
    QLabel* movesLabel_;
    QLabel* roomLabel_;
    QListWidget* chatList_;
    QLineEdit* chatEdit_;
    QPushButton* undoBtn_;
    QPushButton* drawBtn_;
    QPushButton* resignBtn_;

    QFutureWatcher<std::vector<std::vector<int>>>* watcher_;
    LlmPlayer* llm_ = nullptr;
};
