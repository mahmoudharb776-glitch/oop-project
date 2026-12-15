// Strategy.cpp
#include "Strategy.h"

#include <algorithm>
#include <limits>
#include <vector>

RandomStrategy::RandomStrategy() : engine_(std::random_device{}()) {}

int RandomStrategy::chooseMove(const Board& board, char /*me*/, char /*opponent*/) {
    std::vector<int> freeCells;
    for (int cell = 0; cell < Board::kCellCount; ++cell) {
        if (board.isEmpty(cell)) {
            freeCells.push_back(cell);
        }
    }
    // اللعبة مش بتسأل عن نقلة في لوحة مليانة، بس بنرجع آخر خانة احتياطيًا.
    std::uniform_int_distribution<int> pick(0, static_cast<int>(freeCells.size()) - 1);
    return freeCells[static_cast<std::size_t>(pick(engine_))];
}

int BlockingStrategy::winningMove(const Board& board, char mark) {
    // بنجرّب كل خانة فاضية: لو حطينا فيها mark وكسبنا، دي خانة الفوز.
    for (int cell = 0; cell < Board::kCellCount; ++cell) {
        if (!board.isEmpty(cell)) {
            continue;
        }
        Board trial = board;
        trial.placeMark(cell, mark);
        if (trial.winner() == mark) {
            return cell;
        }
    }
    return -1;
}

int BlockingStrategy::chooseMove(const Board& board, char me, char opponent) {
    const int winNow = winningMove(board, me);
    if (winNow != -1) {
        return winNow;
    }
    const int block = winningMove(board, opponent);
    if (block != -1) {
        return block;
    }
    constexpr int kCenter = 4;
    if (board.isEmpty(kCenter)) {
        return kCenter;
    }
    for (int corner : {0, 2, 6, 8}) {
        if (board.isEmpty(corner)) {
            return corner;
        }
    }
    for (int cell = 0; cell < Board::kCellCount; ++cell) {
        if (board.isEmpty(cell)) {
            return cell;
        }
    }
    return kCenter;   // مش هيحصل: اللعبة بتوقف قبل ما اللوحة تخلص
}

int MinimaxStrategy::minimax(Board board, char me, char opponent, bool myTurn, int depth) {
    const char won = board.winner();
    // النتيجة بتخصم الـ depth عشان يكسب بسرعة ويخسر بعد أطول وقت ممكن.
    if (won == me) {
        return 10 - depth;
    }
    if (won == opponent) {
        return depth - 10;
    }
    if (board.isFull()) {
        return 0;
    }

    int best = myTurn ? std::numeric_limits<int>::min() : std::numeric_limits<int>::max();
    for (int cell = 0; cell < Board::kCellCount; ++cell) {
        if (!board.isEmpty(cell)) {
            continue;
        }
        Board next = board;   // نسخة عشان الشجرة متأثرش على اللوحة الأصلية
        next.placeMark(cell, myTurn ? me : opponent);
        const int value = minimax(next, me, opponent, !myTurn, depth + 1);
        best = myTurn ? std::max(best, value) : std::min(best, value);
    }
    return best;
}

int MinimaxStrategy::chooseMove(const Board& board, char me, char opponent) {
    int bestCell = -1;
    int bestValue = std::numeric_limits<int>::min();
    for (int cell = 0; cell < Board::kCellCount; ++cell) {
        if (!board.isEmpty(cell)) {
            continue;
        }
        Board next = board;
        next.placeMark(cell, me);
        const int value = minimax(next, me, opponent, false, 1);
        if (value > bestValue) {
            bestValue = value;
            bestCell = cell;
        }
    }
    return bestCell;
}
