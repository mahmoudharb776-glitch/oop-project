// Strategy.h
// Strategy pattern: الخوارزمية اللي الكمبيوتر بيختار بيها نقلة بتبقى كلاس لوحده.
// نفس ComputerPlayer بيغيّر مستواه من غير ما يتعدل فيه حرف: ده الـ polymorphism.
#pragma once

#include <random>
#include <string>

#include "Board.h"

class Strategy {
public:
    virtual ~Strategy() = default;

    // me = رمز الكمبيوتر، opponent = رمز الخصم.
    virtual int chooseMove(const Board& board, char me, char opponent) = 0;
    virtual std::string name() const = 0;
};

// Easy: أي خانة فاضية عشوائي.
class RandomStrategy : public Strategy {
public:
    RandomStrategy();

    int chooseMove(const Board& board, char me, char opponent) override;
    std::string name() const override { return "Easy (random)"; }

private:
    std::mt19937 engine_;
};

// Medium: لو يقدر يكسب بيكسب، ولو الخصم هيكسب بيسد عليه، وبعدين مركز/ركن.
class BlockingStrategy : public Strategy {
public:
    int chooseMove(const Board& board, char me, char opponent) override;
    std::string name() const override { return "Medium (win or block)"; }

private:
    static int winningMove(const Board& board, char mark);   // الخانة اللي تكمل خط، أو -1
};

// Hard: Minimax، بيلعب كل الاحتمالات فمستحيل يخسر.
class MinimaxStrategy : public Strategy {
public:
    int chooseMove(const Board& board, char me, char opponent) override;
    std::string name() const override { return "Hard (Minimax)"; }

private:
    // بترجع أحسن نتيجة ممكنة من وضع اللوحة ده للاعب me.
    static int minimax(Board board, char me, char opponent, bool myTurn, int depth);
};
