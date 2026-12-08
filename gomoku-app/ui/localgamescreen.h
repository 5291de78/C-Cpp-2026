#pragma once

#include <QFutureWatcher>
#include <QWidget>

#include "../core/localgame.h"

class BoardWidget;
class QLabel;
class QPushButton;

// 人机对战对局页（本地对弈，无需联网）。复用 BoardWidget 与全局卡片样式。
class LocalGameScreen : public QWidget {
    Q_OBJECT
public:
    // humanColor: 1=黑（先手） 2=白（后手）；effort: low/medium/high。
    LocalGameScreen(int humanColor, const QString& effort, QWidget* parent = nullptr);
    ~LocalGameScreen() override;

signals:
    void leaveRequested();

private:
    int aiColor() const { return 3 - humanColor_; }
    void applyMove(int r, int c, int color);
    void refreshTurn();
    void refreshCards();
    void startAi();
    void finish(int winnerColor); // 0=平局
    void computeWinLine(int r, int c, int color);
    void restart();

    LocalGame game_;
    int humanColor_;
    QString effort_;
    bool over_ = false;
    bool thinking_ = false;
    int aiStartMoves_ = 0;

    BoardWidget* board_;
    QLabel* statusText_;
    QLabel* statusDetail_;
    QLabel* humanName_;
    QLabel* aiName_;
    QLabel* humanCount_;
    QLabel* aiCount_;
    QLabel* movesLabel_;
    QLabel* modeLabel_;
    QPushButton* undoBtn_;
    QPushButton* resignBtn_;
    QPushButton* restartBtn_;

    QFutureWatcher<std::vector<std::vector<int>>>* watcher_;
};
