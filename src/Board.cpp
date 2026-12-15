// Board.cpp
#include "Board.h"

#include "Errors.h"

namespace {
// خطوط الفوز التمانية: 3 صفوف، 3 أعمدة، وقطرين.
constexpr int kLines[8][3] = {
    {0, 1, 2}, {3, 4, 5}, {6, 7, 8},
    {0, 3, 6}, {1, 4, 7}, {2, 5, 8},
    {0, 4, 8}, {2, 4, 6},
};
}  // namespace

Board::Board() {
    reset();
}

void Board::reset() {
    cells_.fill(' ');
}

bool Board::inRange(int cell) const {
    return cell >= 0 && cell < kCellCount;
}

bool Board::isEmpty(int cell) const {
    return inRange(cell) && cells_[static_cast<std::size_t>(cell)] == ' ';
}

bool Board::isFull() const {
    for (char cell : cells_) {
        if (cell == ' ') {
            return false;
        }
    }
    return true;
}

char Board::cellAt(int cell) const {
    if (!inRange(cell)) {
        throw InvalidInputError("Cell number is outside the board.");
    }
    return cells_[static_cast<std::size_t>(cell)];
}

void Board::placeMark(int cell, char mark) {
    // التحقق هنا مش في الـ UI: أي حد بيحاول يحط رمز لازم يعدي من الشروط دي.
    if (!inRange(cell)) {
        throw InvalidInputError("Cell number must be from 1 to 9.");
    }
    if (!isEmpty(cell)) {
        throw CellOccupiedError("That cell is already taken, pick another one.");
    }
    cells_[static_cast<std::size_t>(cell)] = mark;
}

char Board::winner() const {
    for (const auto& line : kLines) {
        const char first = cells_[static_cast<std::size_t>(line[0])];
        if (first != ' ' && first == cells_[static_cast<std::size_t>(line[1])] &&
            first == cells_[static_cast<std::size_t>(line[2])]) {
            return first;
        }
    }
    return '\0';
}

bool Board::isDraw() const {
    return winner() == '\0' && isFull();
}

std::string Board::availableCells() const {
    std::string result;
    for (int cell = 0; cell < kCellCount; ++cell) {
        if (isEmpty(cell)) {
            if (!result.empty()) {
                result += ", ";
            }
            result += std::to_string(cell + 1);
        }
    }
    return result;
}

std::ostream& operator<<(std::ostream& os, const Board& board) {
    // الخانة الفاضية بنطبع رقمها، فاللاعب يعرف يكتب إيه من غير شرح زيادة.
    os << '\n';
    for (int row = 0; row < Board::kSize; ++row) {
        os << "   ";
        for (int col = 0; col < Board::kSize; ++col) {
            const int cell = row * Board::kSize + col;
            const char shown = board.isEmpty(cell) ? static_cast<char>('1' + cell) : board.cellAt(cell);
            os << ' ' << shown << ' ';
            if (col < Board::kSize - 1) {
                os << '|';
            }
        }
        os << '\n';
        if (row < Board::kSize - 1) {
            os << "  ---+---+---\n";
        }
    }
    os << '\n';
    return os;
}
