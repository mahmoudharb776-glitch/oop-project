// HumanPlayer.cpp
#include "HumanPlayer.h"

#include <istream>
#include <ostream>

#include "Board.h"
#include "Errors.h"

HumanPlayer::HumanPlayer(std::string name, char symbol, std::istream& in, std::ostream& out)
    : Player(symbol), name_(std::move(name)), in_(in), out_(out) {}

int HumanPlayer::chooseMove(const Board& board) {
    out_ << name_ << " (" << symbol() << "), free cells: " << board.availableCells() << "\n"
         << "Enter cell number: ";

    // بنقرا string الأول: لو المستخدم كتب حروف مش هنبوّظ حالة std::cin.
    std::string token;
    if (!(in_ >> token)) {
        throw InputClosedError("Input ended before the game finished.");
    }

    int number = 0;
    try {
        std::size_t used = 0;
        number = std::stoi(token, &used);
        if (used != token.size()) {
            throw std::invalid_argument("trailing characters after the number");
        }
    } catch (const std::exception&) {
        throw InvalidInputError("Please type a number from 1 to 9, not \"" + token + "\".");
    }

    const int cell = number - 1;
    if (cell < 0 || cell >= Board::kCellCount) {
        throw InvalidInputError("The number must be from 1 to 9.");
    }
    if (!board.isEmpty(cell)) {
        throw CellOccupiedError("Cell " + std::to_string(number) + " is already taken.");
    }
    return cell;
}
