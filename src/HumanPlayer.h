// HumanPlayer.h
// اللاعب البشري: بيقرأ النقلة من المستخدم. بناخد الـ stream كـ reference عشان
// نقدر نجرب اللعبة في الـ tests بإدخال جاهز بدل الكيبورد.
#pragma once

#include <iosfwd>
#include <string>

#include "Player.h"

class HumanPlayer : public Player {
public:
    HumanPlayer(std::string name, char symbol, std::istream& in, std::ostream& out);

    std::string name() const override { return name_; }
    int chooseMove(const Board& board) override;

private:
    std::string name_;
    std::istream& in_;
    std::ostream& out_;
};
