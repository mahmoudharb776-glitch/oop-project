// ComputerPlayer.h
// الكمبيوتر بيملك استراتيجية (Strategy) وبيسلّمها اختيار النقلة.
// تغيير الصعوبة = تغيير الاستراتيجية، من غير أي تعديل في الكلاس ده.
#pragma once

#include <memory>
#include <string>

#include "Player.h"
#include "Strategy.h"

class ComputerPlayer : public Player {
public:
    ComputerPlayer(std::string label, char symbol, std::unique_ptr<Strategy> strategy);

    std::string name() const override;
    int chooseMove(const Board& board) override;

private:
    std::string label_;
    std::unique_ptr<Strategy> strategy_;
};
