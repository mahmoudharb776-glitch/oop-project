// Player.h
// الـ abstraction: اللعبة بتتعامل مع أي لاعب من خلال الواجهة دي بس، ومش عارفة
// إذا كان بشري ولا كمبيوتر. أي كلاس جديد يرث من Player لازم ينفّذ chooseMove.
#pragma once

#include <string>

class Board;

class Player {
public:
    explicit Player(char symbol) : symbol_(symbol) {}
    virtual ~Player() = default;   // destructor افتراضي عشان الحذف بالـ base يشتغل صح

    char symbol() const { return symbol_; }

    virtual std::string name() const = 0;             // اسم اللاعب للعرض
    virtual int chooseMove(const Board& board) = 0;   // لازم ترجع رقم خانة فاضية

private:
    char symbol_;
};
