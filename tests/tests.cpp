// tests/tests.cpp
// اختبارات بـ assert من غير أي مكتبة خارجية: لو أي شرط فشل البرنامج بيقف
// وبقولنا رقم السطر. بنشغل الملف ده بعد كل تعديل.
#include <cassert>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "Board.h"
#include "ComputerPlayer.h"
#include "Errors.h"
#include "Game.h"
#include "HumanPlayer.h"
#include "Strategy.h"

namespace {

// لاعب مبرمج مسبقًا بيرجع نقلات جاهزة بالترتيب.
// وجوده دليل إن Game فعلاً بتشتغل مع أي نوع Player من غير ما تعرفه.
class ScriptedPlayer : public Player {
public:
    ScriptedPlayer(std::string name, char symbol, std::vector<int> moves)
        : Player(symbol), name_(std::move(name)), moves_(std::move(moves)) {}

    std::string name() const override { return name_; }

    int chooseMove(const Board&) override {
        const int move = moves_.at(next_);
        ++next_;
        return move;
    }

private:
    std::string name_;
    std::vector<int> moves_;
    std::size_t next_ = 0;
};

void playOut(Strategy& xStrategy, Strategy& oStrategy, Board& board) {
    char turn = 'X';
    while (board.winner() == '\0' && !board.isFull()) {
        Strategy& strategy = (turn == 'X') ? xStrategy : oStrategy;
        const char other = (turn == 'X') ? 'O' : 'X';
        board.placeMark(strategy.chooseMove(board, turn, other), turn);
        turn = other;
    }
}

void testBoardBasics() {
    Board board;
    assert(board.isEmpty(0));
    assert(!board.isFull());
    assert(board.availableCells() == "1, 2, 3, 4, 5, 6, 7, 8, 9");

    board.placeMark(0, 'X');
    assert(board.cellAt(0) == 'X');
    assert(!board.isEmpty(0));

    bool threw = false;
    try {
        board.placeMark(0, 'O');
    } catch (const CellOccupiedError&) {
        threw = true;
    }
    assert(threw);

    threw = false;
    try {
        board.placeMark(9, 'O');
    } catch (const InvalidInputError&) {
        threw = true;
    }
    assert(threw);

    board.reset();
    assert(board.isEmpty(0));
    assert(board.winner() == '\0');
}

void testWinnerAndDraw() {
    {   // صف
        Board board;
        board.placeMark(0, 'X');
        board.placeMark(1, 'X');
        board.placeMark(2, 'X');
        assert(board.winner() == 'X');
    }
    {   // عمود
        Board board;
        board.placeMark(1, 'O');
        board.placeMark(4, 'O');
        board.placeMark(7, 'O');
        assert(board.winner() == 'O');
    }
    {   // قطر
        Board board;
        board.placeMark(0, 'X');
        board.placeMark(4, 'X');
        board.placeMark(8, 'X');
        assert(board.winner() == 'X');
    }
    {   // قطر تاني
        Board board;
        board.placeMark(2, 'O');
        board.placeMark(4, 'O');
        board.placeMark(6, 'O');
        assert(board.winner() == 'O');
    }
    {   // تعادل: مفيش خط كامل
        Board board;
        const std::string layout = "XOXXOOOXX";
        for (int cell = 0; cell < Board::kCellCount; ++cell) {
            board.placeMark(cell, layout[static_cast<std::size_t>(cell)]);
        }
        assert(board.winner() == '\0');
        assert(board.isFull());
        assert(board.isDraw());
    }
}

void testRandomStrategyIsLegal() {
    Board board;
    board.placeMark(4, 'X');
    RandomStrategy random;
    for (int i = 0; i < 200; ++i) {
        assert(board.isEmpty(random.chooseMove(board, 'O', 'X')));
    }
}

void testBlockingStrategy() {
    BlockingStrategy medium;
    {   // بيكسب لو يقدر
        Board board;
        board.placeMark(3, 'O');
        board.placeMark(4, 'O');
        board.placeMark(0, 'X');
        board.placeMark(1, 'X');
        assert(medium.chooseMove(board, 'O', 'X') == 5);
    }
    {   // بيسد على الخصم
        Board board;
        board.placeMark(0, 'X');
        board.placeMark(1, 'X');
        board.placeMark(4, 'O');
        assert(medium.chooseMove(board, 'O', 'X') == 2);
    }
}

void testMinimaxNeverLoses() {
    MinimaxStrategy hard;
    RandomStrategy random;

    for (int game = 0; game < 30; ++game) {
        Board board;
        playOut(random, hard, board);   // الكمبيوتر O ضد X عشوائي
        assert(board.winner() != 'X');
    }
    for (int game = 0; game < 30; ++game) {
        Board board;
        playOut(hard, random, board);   // الكمبيوتر X ضد O عشوائي
        assert(board.winner() != 'O');
    }
    {   // بياخد الفوز الفوري
        Board board;
        board.placeMark(0, 'O');
        board.placeMark(1, 'O');
        board.placeMark(4, 'X');
        assert(hard.chooseMove(board, 'O', 'X') == 2);
    }
    {   // بيسد الخصم
        Board board;
        board.placeMark(0, 'X');
        board.placeMark(1, 'X');
        board.placeMark(4, 'O');
        assert(hard.chooseMove(board, 'O', 'X') == 2);
    }
}

void testHumanPlayerValidation() {
    std::istringstream input("abc\n5\n0\n1\n");
    std::ostringstream output;
    HumanPlayer human("انت", 'X', input, output);
    Board board;

    bool threw = false;
    try {
        human.chooseMove(board);   // "abc"
    } catch (const InvalidInputError&) {
        threw = true;
    }
    assert(threw);
    assert(human.chooseMove(board) == 4);   // "5" -> الخانة 4

    threw = false;
    try {
        human.chooseMove(board);   // "0"
    } catch (const InvalidInputError&) {
        threw = true;
    }
    assert(threw);
    assert(human.chooseMove(board) == 0);   // "1"

    board.placeMark(4, 'O');
    std::istringstream taken("5\n");
    std::ostringstream quiet;
    HumanPlayer human2("انت", 'X', taken, quiet);
    threw = false;
    try {
        human2.chooseMove(board);
    } catch (const CellOccupiedError&) {
        threw = true;
    }
    assert(threw);

    std::istringstream empty("");
    std::ostringstream quiet2;
    HumanPlayer human3("انت", 'X', empty, quiet2);
    threw = false;
    try {
        human3.chooseMove(board);
    } catch (const InputClosedError&) {
        threw = true;
    }
    assert(threw);
}

void testGameEngine() {
    auto x = std::make_unique<ScriptedPlayer>("Scripted X", 'X', std::vector<int>{0, 1, 2});
    auto o = std::make_unique<ScriptedPlayer>("Scripted O", 'O', std::vector<int>{3, 4});
    Game game(std::move(x), std::move(o));

    game.newRound();
    assert(game.status() == GameStatus::Playing);
    assert(game.currentTurn() == 'X');
    assert(game.currentPlayer().name() == "Scripted X");   // المحرّك بيشتغل مع أي Player

    // X بيلعب 0، O بيرد 3، X بيلعب 1، O بيرد 4، X بيلعب 2 ويكسب
    for (int cell : {0, 3, 1, 4, 2}) {
        game.applyMove(cell);
    }
    assert(game.status() == GameStatus::XWins);
    assert(game.winsOf('X') == 1);
    assert(game.winsOf('O') == 0);

    // مفيش نقلة بعد ما الجولة تخلص
    bool threw = false;
    try {
        game.applyMove(5);
    } catch (const GameError&) {
        threw = true;
    }
    assert(threw);

    // جولة تعادل، والنتيجة بتتجمّع عبر الجولات
    game.newRound();
    assert(game.status() == GameStatus::Playing);
    for (int cell : {0, 1, 2, 4, 3, 5, 7, 6, 8}) {
        game.applyMove(cell);
    }
    assert(game.status() == GameStatus::Draw);
    assert(game.draws() == 1);
    assert(game.winsOf('X') == 1);
    assert(game.winsOf('O') == 0);
}

}  // namespace

int main() {
    testBoardBasics();
    testWinnerAndDraw();
    testRandomStrategyIsLegal();
    testBlockingStrategy();
    testMinimaxNeverLoses();
    testHumanPlayerValidation();
    testGameEngine();
    std::cout << "All tests passed (7 groups).\n";
    return 0;
}
