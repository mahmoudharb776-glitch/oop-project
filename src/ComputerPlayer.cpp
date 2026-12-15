// ComputerPlayer.cpp
#include "ComputerPlayer.h"

#include "Board.h"
#include "Errors.h"

ComputerPlayer::ComputerPlayer(std::string label, char symbol, std::unique_ptr<Strategy> strategy)
    : Player(symbol), label_(std::move(label)), strategy_(std::move(strategy)) {}

std::string ComputerPlayer::name() const {
    return label_ + " - " + strategy_->name();
}

int ComputerPlayer::chooseMove(const Board& board) {
    const char opponent = (symbol() == 'X') ? 'O' : 'X';
    const int move = strategy_->chooseMove(board, symbol(), opponent);
    // حماية بسيطة: لو استراتيجية رجّعت خانة غلط، نفشل بوضوح بدل ما نفسد اللوحة.
    if (!board.isEmpty(move)) {
        throw GameError("The strategy returned an illegal move.");
    }
    return move;
}
