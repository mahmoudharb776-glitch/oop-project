// main.cpp
// الواجهة بتاعة الكوسول: بتعرض اللوحة، وبتسأل اللاعب اللي عليه الدور، وبتقول للمحرّك
// يعمل النقلة. كل قواعد اللعب في Game و Board، وكل اللي هنا عرض وإدخال بس.
#include <iostream>
#include <memory>
#include <string>

#include "ComputerPlayer.h"
#include "Errors.h"
#include "Game.h"
#include "HumanPlayer.h"
#include "Strategy.h"

namespace {

// بيسأل عن رقم في مدى معين، ولو الإدخال غلط بيشرح ويطلب تاني.
int askNumber(const std::string& prompt, int low, int high) {
    while (true) {
        std::cout << prompt;
        std::string token;
        if (!(std::cin >> token)) {
            throw InputClosedError("Input ended.");
        }
        try {
            const int value = std::stoi(token);
            if (value >= low && value <= high) {
                return value;
            }
        } catch (const std::exception&) {
            // مش رقم: بنكمّل للرسالة اللي تحت
        }
        std::cout << "  ! Please type a number from " << low << " to " << high << "\n";
    }
}

// رقم الصعوبة -> استراتيجية. الكمبيوتر نفسه مش بيتغير.
std::unique_ptr<Strategy> makeStrategy(int difficulty) {
    switch (difficulty) {
        case 1:
            return std::make_unique<RandomStrategy>();
        case 2:
            return std::make_unique<BlockingStrategy>();
        default:
            return std::make_unique<MinimaxStrategy>();
    }
}

// دور واحد: بنسأل اللاعب اللي عليه الدور، ولو نقلته غلط بنشرح ونعيد السؤال.
void playTurn(Game& game) {
    while (game.status() == GameStatus::Playing) {
        Player& player = game.currentPlayer();
        std::cout << "\nTurn: " << player.name() << "\n";
        try {
            const int move = player.chooseMove(game.board());
            game.applyMove(move);
            std::cout << game.board();
            return;
        } catch (const InputClosedError&) {
            throw;   // مفيش إدخال خلاص
        } catch (const GameError& error) {
            std::cout << "  ! " << error.what() << "\n";
        }
    }
}

void printResult(const Game& game) {
    switch (game.status()) {
        case GameStatus::XWins:
            std::cout << game.playerOf('X').name() << " (X) wins!\n";
            break;
        case GameStatus::OWins:
            std::cout << game.playerOf('O').name() << " (O) wins!\n";
            break;
        case GameStatus::Draw:
            std::cout << "Draw, nobody wins this round.\n";
            break;
        case GameStatus::Playing:
            break;
    }
}

void printScore(const Game& game) {
    std::cout << "  Score - X: " << game.winsOf('X') << "  |  O: " << game.winsOf('O')
              << "  |  Draws: " << game.draws() << "\n";
}

}  // namespace

int main() {
    std::cout << "=== Tic-Tac-Toe (X-O) ===\n";
    try {
        std::cout << "1) Player vs Player\n2) Player vs Computer\n";
        const int mode = askNumber("Choose mode: ", 1, 2);

        std::unique_ptr<Player> playerX;
        std::unique_ptr<Player> playerO;

        if (mode == 1) {
            playerX = std::make_unique<HumanPlayer>("Player 1", 'X', std::cin, std::cout);
            playerO = std::make_unique<HumanPlayer>("Player 2", 'O', std::cin, std::cout);
        } else {
            std::cout << "1) Easy (random)\n2) Medium (win or block)\n3) Hard (Minimax)\n";
            const int difficulty = askNumber("Choose computer difficulty: ", 1, 3);
            const int symbolChoice = askNumber("Play as X (1) or O (2)? X moves first: ", 1, 2);
            const char humanSymbol = (symbolChoice == 1) ? 'X' : 'O';
            const char computerSymbol = (humanSymbol == 'X') ? 'O' : 'X';

            // الـ upcast من derived لـ base آمن، وده اللي بيخلي Game تشتغل مع أي نوع لاعب.
            auto human = std::make_unique<HumanPlayer>("You", humanSymbol, std::cin, std::cout);
            auto computer =
                std::make_unique<ComputerPlayer>("Computer", computerSymbol, makeStrategy(difficulty));
            if (humanSymbol == 'X') {
                playerX = std::move(human);
                playerO = std::move(computer);
            } else {
                playerX = std::move(computer);
                playerO = std::move(human);
            }
        }

        Game game(std::move(playerX), std::move(playerO));
        while (true) {
            game.newRound();
            std::cout << "\n--- New round ---\n" << game.board();

            while (game.status() == GameStatus::Playing) {
                playTurn(game);   // دور واحد كل مرة
            }

            printResult(game);
            printScore(game);

            std::cout << "\nPlay another round? (y/n): ";
            std::string answer;
            if (!(std::cin >> answer)) {
                return 0;
            }
            if (answer != "y" && answer != "Y") {
                std::cout << "\nFinal score:\n";
                printScore(game);
                std::cout << "Bye!\n";
                return 0;
            }
        }
    } catch (const InputClosedError&) {
        std::cout << "\nInput ended, closing.\n";
        return 1;
    } catch (const GameError& error) {
        std::cout << "\nError: " << error.what() << "\n";
        return 1;
    }
}
