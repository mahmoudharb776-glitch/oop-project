// Game.cpp
#include "Game.h"

#include "Errors.h"

Game::Game(std::unique_ptr<Player> playerX, std::unique_ptr<Player> playerO)
    : playerX_(std::move(playerX)), playerO_(std::move(playerO)) {}

void Game::newRound() {
    board_.reset();
    turn_ = 'X';
    status_ = GameStatus::Playing;
}

const Board& Game::board() const {
    return board_;
}

GameStatus Game::status() const {
    return status_;
}

char Game::currentTurn() const {
    return turn_;
}

Player& Game::playerOf(char symbol) {
    return (symbol == 'X') ? *playerX_ : *playerO_;
}

const Player& Game::playerOf(char symbol) const {
    return (symbol == 'X') ? *playerX_ : *playerO_;
}

Player& Game::currentPlayer() {
    return playerOf(turn_);
}

int Game::winsOf(char symbol) const {
    return (symbol == 'X') ? xWins_ : oWins_;
}

int Game::draws() const {
    return draws_;
}

void Game::applyMove(int cell) {
    if (status_ != GameStatus::Playing) {
        throw GameError("This round is over, start a new round.");
    }
    board_.placeMark(cell, turn_);   // اللوحة هي اللي بترفض الخانة الغلط

    const char winner = board_.winner();
    if (winner == 'X') {
        ++xWins_;
        status_ = GameStatus::XWins;
    } else if (winner == 'O') {
        ++oWins_;
        status_ = GameStatus::OWins;
    } else if (board_.isFull()) {
        ++draws_;
        status_ = GameStatus::Draw;
    } else {
        turn_ = (turn_ == 'X') ? 'O' : 'X';   // الدور يروح للاعب التاني
    }
}
