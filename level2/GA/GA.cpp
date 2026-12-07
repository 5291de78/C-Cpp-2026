#include "maze_ge.h"
#include <iostream>
#include <ctime>

using namespace std;

int size_c = 0;

int main() {
    screen::greeting_();     // 1. 欢迎 
    screen::config_();       // 2. 难度
    system("cls");

    maze game(size_c);       // 3. 生成迷宫

    while (true) {
        game.draw(false);                    // 4. 每帧重画
        if (game.timeUp()) {                 // 5. 超时判负
            game.gameOver("TIME UP!");
            break;
        }
        char key = readKey();                
        if (key == 'X' || key == 'x') {      
            game.gameOver("Game ended by player.");
            break;
        }
        if (key == 'E' || key == 'e') {      
            game.draw(true);
            readKey();
            continue;
        }
        game.move(key);                      // 9. 移动
        if (game.checkTreasure()) {          // 10. 到达出口：显示玩家赢得了游戏
            game.draw(false);                // 画面定格在玩家站上出口的一刻
            cout << "YOU WIN! 玩家赢得了游戏！\n";
            readKey();                       // 按任意键继续下一轮
            game.relocateTreasure();
        }
    }
    return 0;
}

