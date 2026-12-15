// Game.h
// المحرّك: بيملك اللوحة واللاعبين والنتيجة، وبيكشف واجهة دور بدور.
// المحرّك مش بيعرف حاجة عن الشاشة: مفيش cout ولا cin ولا حلقة قراءة هنا،
// فالكوسول والـ GUI بيقودوا نفس المحرّك من غير أي تغيير فيه.
#pragma once

#include <memory>

#include "Board.h"
#include "Player.h"

// حالة الجولة: شغالة، أو خلصت بفايز أو تعادل.
enum class GameStatus { Playing, XWins, OWins, Draw };

class Game {
public:
    Game(std::unique_ptr<Player> playerX, std::unique_ptr<Player> playerO);

    void newRound();                  // جولة جديدة: اللوحة بتترجع فاضية و X بيبدأ
    const Board& board() const;
    GameStatus status() const;
    char currentTurn() const;         // 'X' أو 'O'
    Player& currentPlayer();
    Player& playerOf(char symbol);
    const Player& playerOf(char symbol) const;

    // بتنفّذ نقلة اللاعب الحالي. بترمي GameError لو الخانة غلط أو الجولة خلصت،
    // ولو النقلة دي ختمت الجولة بتحدّث النتيجة وتغيّر الحالة.
    void applyMove(int cell);

    int winsOf(char symbol) const;
    int draws() const;

private:
    std::unique_ptr<Player> playerX_;
    std::unique_ptr<Player> playerO_;
    Board board_;
    char turn_ = 'X';
    GameStatus status_ = GameStatus::Playing;
    int xWins_ = 0;
    int oWins_ = 0;
    int draws_ = 0;
};
