// Board.h
// كلاس اللوحة: بيملك الخلايا التسعة وبس، ومحدش يقدر يعدل فيها غير عن طريقه.
// ده الـ encapsulation في المشروع: الحالة private والوصول كله من دوال بتتحقق الأول.
#pragma once

#include <array>
#include <ostream>
#include <string>

class Board {
public:
    static constexpr int kSize = 3;                          // 3x3
    static constexpr int kCellCount = kSize * kSize;         // 9 خلايا

    Board();

    void reset();

    bool inRange(int cell) const;      // هل الرقم بين 0 و 8؟
    bool isEmpty(int cell) const;      // هل الخانة فاضية؟
    bool isFull() const;               // كل الخلايا اتلعبت؟
    char cellAt(int cell) const;       // الرمز اللي في الخانة (' ' لو فاضية)

    // بتحط رمز في خانة. بترمي:
    // InvalidInputError لو الرقم بره اللوحة، و CellOccupiedError لو الخانة مشغولة.
    void placeMark(int cell, char mark);

    // بترجع رمز الفايز ('X' أو 'O')، أو '\0' لو لسه مفيش فايز.
    char winner() const;

    bool isDraw() const;

    // أرقام الخلايا الفاضية كنص، عشان نعرضها للمستخدم في سطر واحد.
    std::string availableCells() const;

private:
    std::array<char, kCellCount> cells_{};
};

// Section 4: الـ operator<< كدالة حرة عشان نطبع اللوحة بـ std::cout << board
std::ostream& operator<<(std::ostream& os, const Board& board);
