// tictactoe_single.cpp
// نسخة ملف واحد من مشروع Tic-Tac-Toe: نفس الكلاسات ونفس السلوك بالظبط،
// بس في ملف واحد عشان تلصقها في أي كومبايلر أونلاين وتشغّلها من غير أي إعداد،
// وتقرا التصميم كله من فوق لتحت في مكان واحد.
// واجهة البرنامج (اللي بيطبعه على الشاشة) بالإنجليزي، والكومنتات بالعربي.
//
// البناء: clang++ -std=c++20 -Wall -Wextra -pedantic tictactoe_single.cpp -o tictactoe

#include <algorithm>
#include <array>
#include <iosfwd>
#include <iostream>
#include <istream>
#include <limits>
#include <memory>
#include <ostream>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>


// ===================== الأخطاء =====================
// Errors.h
// كل أخطاء البرنامج بترث من كلاس أساس واحد (GameError)، وده بيخلي أي مكان في
// اللعبة يقدر يمسك نوع الخطأ اللي يهمه، أو يمسك الأساس لو عايز يتعامل مع أي خطأ.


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

// ===================== اللوحة: التعريف =====================
// Board.h
// كلاس اللوحة: بيملك الخلايا التسعة وبس، ومحدش يقدر يعدل فيها غير عن طريقه.
// ده الـ encapsulation في المشروع: الحالة private والوصول كله من دوال بتتحقق الأول.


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

// ===================== اللوحة: التنفيذ =====================
// Board.cpp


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

// ===================== اللاعب المجرد =====================
// Player.h
// الـ abstraction: اللعبة بتتعامل مع أي لاعب من خلال الواجهة دي بس، ومش عارفة
// إذا كان بشري ولا كمبيوتر. أي كلاس جديد يرث من Player لازم ينفّذ chooseMove.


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

// ===================== الاستراتيجيات: التعريف =====================
// Strategy.h
// Strategy pattern: الخوارزمية اللي الكمبيوتر بيختار بيها نقلة بتبقى كلاس لوحده.
// نفس ComputerPlayer بيغيّر مستواه من غير ما يتعدل فيه حرف: ده الـ polymorphism.



class Strategy {
public:
    virtual ~Strategy() = default;

    // me = رمز الكمبيوتر، opponent = رمز الخصم.
    virtual int chooseMove(const Board& board, char me, char opponent) = 0;
    virtual std::string name() const = 0;
};

// Easy: أي خانة فاضية عشوائي.
class RandomStrategy : public Strategy {
public:
    RandomStrategy();

    int chooseMove(const Board& board, char me, char opponent) override;
    std::string name() const override { return "Easy (random)"; }

private:
    std::mt19937 engine_;
};

// Medium: لو يقدر يكسب بيكسب، ولو الخصم هيكسب بيسد عليه، وبعدين مركز/ركن.
class BlockingStrategy : public Strategy {
public:
    int chooseMove(const Board& board, char me, char opponent) override;
    std::string name() const override { return "Medium (win or block)"; }

private:
    static int winningMove(const Board& board, char mark);   // الخانة اللي تكمل خط، أو -1
};

// Hard: Minimax، بيلعب كل الاحتمالات فمستحيل يخسر.
class MinimaxStrategy : public Strategy {
public:
    int chooseMove(const Board& board, char me, char opponent) override;
    std::string name() const override { return "Hard (Minimax)"; }

private:
    // بترجع أحسن نتيجة ممكنة من وضع اللوحة ده للاعب me.
    static int minimax(Board board, char me, char opponent, bool myTurn, int depth);
};

// ===================== الاستراتيجيات: التنفيذ =====================
// Strategy.cpp


RandomStrategy::RandomStrategy() : engine_(std::random_device{}()) {}

int RandomStrategy::chooseMove(const Board& board, char /*me*/, char /*opponent*/) {
    std::vector<int> freeCells;
    for (int cell = 0; cell < Board::kCellCount; ++cell) {
        if (board.isEmpty(cell)) {
            freeCells.push_back(cell);
        }
    }
    // اللعبة مش بتسأل عن نقلة في لوحة مليانة، بس بنرجع آخر خانة احتياطيًا.
    std::uniform_int_distribution<int> pick(0, static_cast<int>(freeCells.size()) - 1);
    return freeCells[static_cast<std::size_t>(pick(engine_))];
}

int BlockingStrategy::winningMove(const Board& board, char mark) {
    // بنجرّب كل خانة فاضية: لو حطينا فيها mark وكسبنا، دي خانة الفوز.
    for (int cell = 0; cell < Board::kCellCount; ++cell) {
        if (!board.isEmpty(cell)) {
            continue;
        }
        Board trial = board;
        trial.placeMark(cell, mark);
        if (trial.winner() == mark) {
            return cell;
        }
    }
    return -1;
}

int BlockingStrategy::chooseMove(const Board& board, char me, char opponent) {
    const int winNow = winningMove(board, me);
    if (winNow != -1) {
        return winNow;
    }
    const int block = winningMove(board, opponent);
    if (block != -1) {
        return block;
    }
    constexpr int kCenter = 4;
    if (board.isEmpty(kCenter)) {
        return kCenter;
    }
    for (int corner : {0, 2, 6, 8}) {
        if (board.isEmpty(corner)) {
            return corner;
        }
    }
    for (int cell = 0; cell < Board::kCellCount; ++cell) {
        if (board.isEmpty(cell)) {
            return cell;
        }
    }
    return kCenter;   // مش هيحصل: اللعبة بتوقف قبل ما اللوحة تخلص
}

int MinimaxStrategy::minimax(Board board, char me, char opponent, bool myTurn, int depth) {
    const char won = board.winner();
    // النتيجة بتخصم الـ depth عشان يكسب بسرعة ويخسر بعد أطول وقت ممكن.
    if (won == me) {
        return 10 - depth;
    }
    if (won == opponent) {
        return depth - 10;
    }
    if (board.isFull()) {
        return 0;
    }

    int best = myTurn ? std::numeric_limits<int>::min() : std::numeric_limits<int>::max();
    for (int cell = 0; cell < Board::kCellCount; ++cell) {
        if (!board.isEmpty(cell)) {
            continue;
        }
        Board next = board;   // نسخة عشان الشجرة متأثرش على اللوحة الأصلية
        next.placeMark(cell, myTurn ? me : opponent);
        const int value = minimax(next, me, opponent, !myTurn, depth + 1);
        best = myTurn ? std::max(best, value) : std::min(best, value);
    }
    return best;
}

int MinimaxStrategy::chooseMove(const Board& board, char me, char opponent) {
    int bestCell = -1;
    int bestValue = std::numeric_limits<int>::min();
    for (int cell = 0; cell < Board::kCellCount; ++cell) {
        if (!board.isEmpty(cell)) {
            continue;
        }
        Board next = board;
        next.placeMark(cell, me);
        const int value = minimax(next, me, opponent, false, 1);
        if (value > bestValue) {
            bestValue = value;
            bestCell = cell;
        }
    }
    return bestCell;
}

// ===================== اللاعب البشري: التعريف =====================
// HumanPlayer.h
// اللاعب البشري: بيقرأ النقلة من المستخدم. بناخد الـ stream كـ reference عشان
// نقدر نجرب اللعبة في الـ tests بإدخال جاهز بدل الكيبورد.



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

// ===================== اللاعب البشري: التنفيذ =====================
// HumanPlayer.cpp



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

// ===================== الكمبيوتر: التعريف =====================
// ComputerPlayer.h
// الكمبيوتر بيملك استراتيجية (Strategy) وبيسلّمها اختيار النقلة.
// تغيير الصعوبة = تغيير الاستراتيجية، من غير أي تعديل في الكلاس ده.



class ComputerPlayer : public Player {
public:
    ComputerPlayer(std::string label, char symbol, std::unique_ptr<Strategy> strategy);

    std::string name() const override;
    int chooseMove(const Board& board) override;

private:
    std::string label_;
    std::unique_ptr<Strategy> strategy_;
};

// ===================== الكمبيوتر: التنفيذ =====================
// ComputerPlayer.cpp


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

// ===================== المحرّك: التعريف =====================
// Game.h
// المحرّك: بيملك اللوحة واللاعبين والنتيجة، وبيكشف واجهة دور بدور.
// المحرّك مش بيعرف حاجة عن الشاشة: مفيش cout ولا cin ولا حلقة قراءة هنا،
// فالكوسول والـ GUI بيقودوا نفس المحرّك من غير أي تغيير فيه.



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

// ===================== المحرّك: التنفيذ =====================
// Game.cpp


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

// ===================== واجهة الكوسول =====================
// main.cpp
// الواجهة بتاعة الكوسول: بتعرض اللوحة، وبتسأل اللاعب اللي عليه الدور، وبتقول للمحرّك
// يعمل النقلة. كل قواعد اللعب في Game و Board، وكل اللي هنا عرض وإدخال بس.


namespace {

// بيسأل عن رقم في مدى معين، ولو الإدخال غلط بيشرح ويطلب تاني.
int askNumber(const std::string& prompt, int low, int high) {
    while (true) {
        std::cout << prompt;
        std::string token;
        if (!(std::cin >> token)) {
            throw InputClosedError("Input ended.");
        }
        try {
            const int value = std::stoi(token);
            if (value >= low && value <= high) {
                return value;
            }
        } catch (const std::exception&) {
            // مش رقم: بنكمّل للرسالة اللي تحت
        }
        std::cout << "  ! Please type a number from " << low << " to " << high << "\n";
    }
}

// رقم الصعوبة -> استراتيجية. الكمبيوتر نفسه مش بيتغير.
std::unique_ptr<Strategy> makeStrategy(int difficulty) {
    switch (difficulty) {
        case 1:
            return std::make_unique<RandomStrategy>();
        case 2:
            return std::make_unique<BlockingStrategy>();
        default:
            return std::make_unique<MinimaxStrategy>();
    }
}

// دور واحد: بنسأل اللاعب اللي عليه الدور، ولو نقلته غلط بنشرح ونعيد السؤال.
void playTurn(Game& game) {
    while (game.status() == GameStatus::Playing) {
        Player& player = game.currentPlayer();
        std::cout << "\nTurn: " << player.name() << "\n";
        try {
            const int move = player.chooseMove(game.board());
            game.applyMove(move);
            std::cout << game.board();
            return;
        } catch (const InputClosedError&) {
            throw;   // مفيش إدخال خلاص
        } catch (const GameError& error) {
            std::cout << "  ! " << error.what() << "\n";
        }
    }
}

void printResult(const Game& game) {
    switch (game.status()) {
        case GameStatus::XWins:
            std::cout << game.playerOf('X').name() << " (X) wins!\n";
            break;
        case GameStatus::OWins:
            std::cout << game.playerOf('O').name() << " (O) wins!\n";
            break;
        case GameStatus::Draw:
            std::cout << "Draw, nobody wins this round.\n";
            break;
        case GameStatus::Playing:
            break;
    }
}

void printScore(const Game& game) {
    std::cout << "  Score - X: " << game.winsOf('X') << "  |  O: " << game.winsOf('O')
              << "  |  Draws: " << game.draws() << "\n";
}

}  // namespace

int main() {
    std::cout << "=== Tic-Tac-Toe (X-O) ===\n";
    try {
        std::cout << "1) Player vs Player\n2) Player vs Computer\n";
        const int mode = askNumber("Choose mode: ", 1, 2);

        std::unique_ptr<Player> playerX;
        std::unique_ptr<Player> playerO;

        if (mode == 1) {
            playerX = std::make_unique<HumanPlayer>("Player 1", 'X', std::cin, std::cout);
            playerO = std::make_unique<HumanPlayer>("Player 2", 'O', std::cin, std::cout);
        } else {
            std::cout << "1) Easy (random)\n2) Medium (win or block)\n3) Hard (Minimax)\n";
            const int difficulty = askNumber("Choose computer difficulty: ", 1, 3);
            const int symbolChoice = askNumber("Play as X (1) or O (2)? X moves first: ", 1, 2);
            const char humanSymbol = (symbolChoice == 1) ? 'X' : 'O';
            const char computerSymbol = (humanSymbol == 'X') ? 'O' : 'X';

            // الـ upcast من derived لـ base آمن، وده اللي بيخلي Game تشتغل مع أي نوع لاعب.
            auto human = std::make_unique<HumanPlayer>("You", humanSymbol, std::cin, std::cout);
            auto computer =
                std::make_unique<ComputerPlayer>("Computer", computerSymbol, makeStrategy(difficulty));
            if (humanSymbol == 'X') {
                playerX = std::move(human);
                playerO = std::move(computer);
            } else {
                playerX = std::move(computer);
                playerO = std::move(human);
            }
        }

        Game game(std::move(playerX), std::move(playerO));
        while (true) {
            game.newRound();
            std::cout << "\n--- New round ---\n" << game.board();

            while (game.status() == GameStatus::Playing) {
                playTurn(game);   // دور واحد كل مرة
            }

            printResult(game);
            printScore(game);

            std::cout << "\nPlay another round? (y/n): ";
            std::string answer;
            if (!(std::cin >> answer)) {
                return 0;
            }
            if (answer != "y" && answer != "Y") {
                std::cout << "\nFinal score:\n";
                printScore(game);
                std::cout << "Bye!\n";
                return 0;
            }
        }
    } catch (const InputClosedError&) {
        std::cout << "\nInput ended, closing.\n";
        return 1;
    } catch (const GameError& error) {
        std::cout << "\nError: " << error.what() << "\n";
        return 1;
    }
}
