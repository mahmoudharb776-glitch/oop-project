// Errors.h
// كل أخطاء البرنامج بترث من كلاس أساس واحد (GameError)، وده بيخلي أي مكان في
// اللعبة يقدر يمسك نوع الخطأ اللي يهمه، أو يمسك الأساس لو عايز يتعامل مع أي خطأ.
#pragma once

#include <stdexcept>
#include <string>

class GameError : public std::runtime_error {
public:
    explicit GameError(const std::string& message) : std::runtime_error(message) {}
};

// المستخدم كتب حاجة مش رقم، أو رقم بره لوحة اللعب.
class InvalidInputError : public GameError {
public:
    explicit InvalidInputError(const std::string& message) : GameError(message) {}
};

// اللاعب اختار خانة فيها رمز بالفعل.
class CellOccupiedError : public GameError {
public:
    explicit CellOccupiedError(const std::string& message) : GameError(message) {}
};

// الإدخال خلص (EOF) قبل ما اللعبة تخلص، زي ما بيحصل لو المستخدم قفل التيرمنال.
class InputClosedError : public GameError {
public:
    explicit InputClosedError(const std::string& message) : GameError(message) {}
};
