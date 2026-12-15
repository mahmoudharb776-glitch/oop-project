// gui_main.cpp
// واجهة ويندوز (Win32 API) لنفس المحرّك. المحرّك Game مش عارف إن فيه نافذة أصلاً:
// هنا بس بنرسم اللوحة، وبنحوّل كليك الماوس لرقم خانة، وبنطلب من المحرّك ينفّذ النقلة.
// مفيش أي مكتبة خارجية: windows.h بس اللي بيجي مع llvm-mingw.
//
// الرسم كله بـ GDI عادي، وبيرسم على صورة في الذاكرة الأول (double buffering)
// وبعدين ينسخها للشاشة مرة واحدة، عشان مفيش وميض ولا رفة.

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>

#include <memory>
#include <string>

#include "ComputerPlayer.h"
#include "Errors.h"
#include "Game.h"
#include "Player.h"
#include "Strategy.h"

namespace {

// ===== المقاسات =====
constexpr int kCellSize = 120;                             // حجم الخانة بالبكسل
constexpr int kBoardPixels = kCellSize * Board::kSize;     // 360
constexpr int kMargin = 24;
constexpr int kStatusHeight = 122;
constexpr int kWindowWidth = kBoardPixels + kMargin * 2;   // 408

// شريط الأزرار تحت الحالة: صفّين، بارتفاع ثابت
constexpr int kButtonHeight = 32;
constexpr int kButtonGap = 8;
constexpr int kButtonsTop = kMargin + kBoardPixels + kStatusHeight + 10;
// الصفّين على قد عرض اللوحة بالظبط: New Game أعرض شوية، والصعوبة التلاتة متساويين
constexpr int kNewGameWidth = 96;
constexpr int kDifficultyWidth = (kBoardPixels - kNewGameWidth - 3 * kButtonGap) / 3;   // 80
constexpr int kRowTwoWidth = (kBoardPixels - kButtonGap) / 2;                          // 176
constexpr int kWindowHeight = kButtonsTop + kButtonHeight * 2 + kButtonGap + kMargin;

// ===== الألوان =====
constexpr COLORREF kBackground = RGB(238, 243, 253);     // خلفية بلمسة أزرق فاتح
constexpr COLORREF kBoardFill = RGB(255, 255, 255);      // اللوحة نفسها أفتح من الخلفية
constexpr COLORREF kGridLine = RGB(186, 204, 232);       // خطوط بميل أزرق
constexpr COLORREF kBoardBorder = RGB(96, 125, 175);
constexpr COLORREF kMarkX = RGB(37, 99, 235);
constexpr COLORREF kMarkO = RGB(219, 39, 119);
constexpr COLORREF kWinTint = RGB(255, 236, 189);        // تظليل فوز دافي
constexpr COLORREF kTextMain = RGB(30, 41, 90);
constexpr COLORREF kTextDim = RGB(84, 104, 150);
constexpr COLORREF kHoverFill = RGB(222, 235, 255);

// ألوان الأزرار: كل زرار له لونه، والمقفول بيبقى درجة فاتحة من نفس اللون
// (مفيش رمادي في النافذة خالص).
constexpr COLORREF kBtnNew = RGB(37, 99, 235);       // New Game أزرق
constexpr COLORREF kBtnEasy = RGB(22, 163, 74);      // Easy أخضر
constexpr COLORREF kBtnMedium = RGB(217, 119, 6);    // Medium عنبري
constexpr COLORREF kBtnHard = RGB(220, 38, 38);      // Hard أحمر
constexpr COLORREF kBtnMode = RGB(124, 58, 237);     // تبديل الوضع بنفسجي
constexpr COLORREF kBtnReset = RGB(219, 39, 119);    // Reset وردي

// لاعب بيلعب بالماوس. المحرّك بيشوفه Player عادي زي أي لاعب تاني،
// لكن الـ GUI هو اللي بيبعت النقلة، فالدالة دي مش بتتنادى من هنا.
class ClickPlayer : public Player {
public:
    ClickPlayer(std::string name, char symbol) : Player(symbol), name_(std::move(name)) {}

    std::string name() const override { return name_; }

    int chooseMove(const Board&) override {
        throw GameError("In the GUI, moves arrive from mouse clicks.");
    }

private:
    std::string name_;
};

// كل حالة النافذة في مكان واحد، وبنخزنها في الـ window user data.
struct AppState {
    std::unique_ptr<Game> game;
    ComputerPlayer* computer = nullptr;   // مؤشر غير مالك: Game هي اللي بتملكه
    int difficulty = 2;                   // 1 Easy, 2 Medium, 3 Hard
    char humanSymbol = 'X';
    bool vsComputer = true;               // الافتراضي زي ما هو
    int hoverCell = -1;
    bool trackingMouse = false;
    HFONT fontBig = nullptr;
    HFONT fontBody = nullptr;
    HFONT fontSmall = nullptr;
    HWND hNewGame = nullptr;
    HWND hEasy = nullptr;
    HWND hMedium = nullptr;
    HWND hHard = nullptr;
    HWND hMode = nullptr;
    HWND hReset = nullptr;
    HFONT fontBold = nullptr;
    HWND hoverButton = nullptr;   // الزر اللي الماوس عليه دلوقتي (nullptr = مفيش)
};

// ===== هندسة اللوحة =====
RECT cellRect(int cell) {
    const int col = cell % Board::kSize;
    const int row = cell / Board::kSize;
    const int left = kMargin + col * kCellSize;
    const int top = kMargin + row * kCellSize;
    return RECT{left, top, left + kCellSize, top + kCellSize};
}

int cellFromPoint(int x, int y) {
    if (x < kMargin || y < kMargin) {
        return -1;
    }
    const int col = (x - kMargin) / kCellSize;
    const int row = (y - kMargin) / kCellSize;
    if (col < 0 || col >= Board::kSize || row < 0 || row >= Board::kSize) {
        return -1;
    }
    return row * Board::kSize + col;
}

// خطوط الفوز التمانية. المحرّك مش بيعرض الخلايا الفايزة، فبنحسبها هنا للعرض بس.
bool winningCells(const Board& board, int cells[3]) {
    const char winner = board.winner();
    if (winner == '\0') {
        return false;
    }
    static const int lines[8][3] = {
        {0, 1, 2}, {3, 4, 5}, {6, 7, 8},
        {0, 3, 6}, {1, 4, 7}, {2, 5, 8},
        {0, 4, 8}, {2, 4, 6},
    };
    for (const auto& line : lines) {
        if (board.cellAt(line[0]) == winner && board.cellAt(line[1]) == winner &&
            board.cellAt(line[2]) == winner) {
            cells[0] = line[0];
            cells[1] = line[1];
            cells[2] = line[2];
            return true;
        }
    }
    return false;
}

void fillSolid(HDC dc, const RECT& rect, COLORREF color) {
    HBRUSH brush = CreateSolidBrush(color);
    FillRect(dc, &rect, brush);
    DeleteObject(brush);
}

void drawLine(HDC dc, int x1, int y1, int x2, int y2, COLORREF color, int width) {
    HPEN pen = CreatePen(PS_SOLID, width, color);
    const HGDIOBJ oldPen = SelectObject(dc, pen);
    MoveToEx(dc, x1, y1, nullptr);
    LineTo(dc, x2, y2);
    SelectObject(dc, oldPen);
    DeleteObject(pen);
}

// X خطين، و O دايرة. الرسم هندسي عشان مفيش اعتماد على أي خط أو ترميز.
void drawMark(HDC dc, int cell, char mark) {
    const RECT rect = cellRect(cell);
    const int pad = 26;
    const COLORREF color = (mark == 'X') ? kMarkX : kMarkO;
    const int thickness = 9;

    if (mark == 'X') {
        drawLine(dc, rect.left + pad, rect.top + pad, rect.right - pad, rect.bottom - pad, color, thickness);
        drawLine(dc, rect.right - pad, rect.top + pad, rect.left + pad, rect.bottom - pad, color, thickness);
    } else {
        HPEN pen = CreatePen(PS_SOLID, thickness, color);
        const HGDIOBJ oldPen = SelectObject(dc, pen);
        const HGDIOBJ oldBrush = SelectObject(dc, GetStockObject(NULL_BRUSH));
        Ellipse(dc, rect.left + pad, rect.top + pad, rect.right - pad, rect.bottom - pad);
        SelectObject(dc, oldBrush);
        SelectObject(dc, oldPen);
        DeleteObject(pen);
    }
}

HFONT makeFont(int pixelHeight, int weight) {
    return CreateFontA(-pixelHeight, 0, 0, 0, weight, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                       OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                       DEFAULT_PITCH | FF_SWISS, "Segoe UI");
}

std::string difficultyName(int difficulty) {
    switch (difficulty) {
        case 1:
            return "Easy";
        case 2:
            return "Medium";
        default:
            return "Hard";
    }
}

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

void computerMoveIfNeeded(AppState& state);   // تصريح مسبق: startNewGame بتناديها

// جولة جديدة. في وضع الكمبيوتر: لاعب بشري + كمبيوتر. في وضع لاعب ضد لاعب:
// اتنين بشريين والكمبيوتر مش موجود خالص.
void startNewGame(AppState& state) {
    state.computer = nullptr;
    state.hoverCell = -1;
    std::unique_ptr<Player> playerX;
    std::unique_ptr<Player> playerO;

    if (state.vsComputer) {
        auto human = std::make_unique<ClickPlayer>("You", state.humanSymbol);
        const char computerSymbol = (state.humanSymbol == 'X') ? 'O' : 'X';
        auto computer =
            std::make_unique<ComputerPlayer>("Computer", computerSymbol, makeStrategy(state.difficulty));
        state.computer = computer.get();

        if (state.humanSymbol == 'X') {
            playerX = std::move(human);
            playerO = std::move(computer);
        } else {
            playerX = std::move(computer);
            playerO = std::move(human);
        }
    } else {
        // اتنين على نفس الجهاز: X و O، والكليك بيلعب لصاحب الدور.
        playerX = std::make_unique<ClickPlayer>("Player 1", 'X');
        playerO = std::make_unique<ClickPlayer>("Player 2", 'O');
    }

    state.game = std::make_unique<Game>(std::move(playerX), std::move(playerO));
    state.game->newRound();
    // لو الكمبيوتر هو اللي بيبدأ (انت اخترت O) يلعب على طول، وإلا اللعبة هتقف مستنية.
    computerMoveIfNeeded(state);
}

void computerMoveIfNeeded(AppState& state) {
    if (!state.game || !state.computer) {
        return;
    }
    if (state.game->status() != GameStatus::Playing) {
        return;
    }
    if (state.game->currentTurn() == state.humanSymbol) {
        return;
    }
    try {
        const int move = state.computer->chooseMove(state.game->board());
        state.game->applyMove(move);
    } catch (const GameError& error) {
        MessageBoxA(nullptr, error.what(), "Computer error", MB_OK | MB_ICONERROR);
    }
}

void handleClick(AppState& state, int x, int y) {
    if (!state.game || state.game->status() != GameStatus::Playing) {
        return;
    }
    if (state.vsComputer && state.game->currentTurn() != state.humanSymbol) {
        return;   // في وضع الكمبيوتر: مش دورك
    }
    const int cell = cellFromPoint(x, y);
    if (cell < 0) {
        return;
    }
    try {
        state.game->applyMove(cell);
    } catch (const GameError&) {
        return;   // خانة مشغولة: بنتجاهل الكليك
    }
    state.hoverCell = -1;
    computerMoveIfNeeded(state);
}

// ===== نصوص سطر الحالة =====
std::string primaryStatus(const AppState& state) {
    const Game& game = *state.game;
    if (state.vsComputer) {
        switch (game.status()) {
            case GameStatus::XWins:
                return (state.humanSymbol == 'X') ? "You win!" : "Computer wins.";
            case GameStatus::OWins:
                return (state.humanSymbol == 'O') ? "You win!" : "Computer wins.";
            case GameStatus::Draw:
                return "Draw.";
            case GameStatus::Playing:
                return (game.currentTurn() == state.humanSymbol) ? "Your turn" : "Computer's turn";
        }
    } else {
        switch (game.status()) {
            case GameStatus::XWins:
                return "Player 1 (X) wins!";
            case GameStatus::OWins:
                return "Player 2 (O) wins!";
            case GameStatus::Draw:
                return "Draw.";
            case GameStatus::Playing:
                return game.playerOf(game.currentTurn()).name() + " (" + game.currentTurn() + ") to play";
        }
    }
    return "";
}

std::string scoreLine(const AppState& state) {
    const Game& game = *state.game;
    std::string text = "Score   ";
    if (state.vsComputer) {
        const char computerSymbol = (state.humanSymbol == 'X') ? 'O' : 'X';
        text += "You " + std::to_string(game.winsOf(state.humanSymbol));
        text += "   Computer " + std::to_string(game.winsOf(computerSymbol));
    } else {
        text += "X " + std::to_string(game.winsOf('X'));
        text += "   O " + std::to_string(game.winsOf('O'));
    }
    text += "   Draws " + std::to_string(game.draws());
    return text;
}

std::string modeLine(const AppState& state) {
    if (state.vsComputer) {
        return "Mode: You vs Computer    Difficulty: " + difficultyName(state.difficulty);
    }
    return "Mode: Player vs Player (two humans)";
}

std::string keysLine() {
    return "Keys: N new   P mode   1/2/3 difficulty   X/O side";
}

// ===== الأزرار =====
// أزرار ويندوز حقيقية (BUTTON child windows) بدل مستطيلات مرسومة:
// بتشتغل مع الكيبورد والماوس من غير كود زيادة، وشكلها طبيعي على أي ويندوز.
constexpr int kIdNewGame = 1001;
constexpr int kIdEasy = 1002;
constexpr int kIdMedium = 1003;
constexpr int kIdHard = 1004;
constexpr int kIdMode = 1005;
constexpr int kIdReset = 1006;

LRESULT CALLBACK buttonProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
WNDPROC g_buttonProc = nullptr;   // إجراء كلاس BUTTON الأصلي، بنرجّع له في الآخر

HWND makeButton(HWND parent, HINSTANCE instance, int id, const char* text, int x, int y, int width) {
    HWND button = CreateWindowA("BUTTON", text, WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, x, y, width,
                                kButtonHeight, parent, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
                                instance, nullptr);
    return button;
}

void createButtons(AppState& state, HWND hwnd, HINSTANCE instance) {
    const int rowOne = kButtonsTop;
    const int rowTwo = kButtonsTop + kButtonHeight + kButtonGap;

    // كل الأزرار بنرسمها بنفسنا (BS_OWNERDRAW) عشان تبقى ملوّنة ومستديرة الشكل.
    const int diffStart = kMargin + kNewGameWidth + kButtonGap;
    const int diffStep = kDifficultyWidth + kButtonGap;
    state.hNewGame = makeButton(hwnd, instance, kIdNewGame, "New Game", kMargin, rowOne, kNewGameWidth);
    state.hEasy = makeButton(hwnd, instance, kIdEasy, "Easy", diffStart, rowOne, kDifficultyWidth);
    state.hMedium = makeButton(hwnd, instance, kIdMedium, "Medium", diffStart + diffStep, rowOne, kDifficultyWidth);
    state.hHard = makeButton(hwnd, instance, kIdHard, "Hard", diffStart + diffStep * 2, rowOne, kDifficultyWidth);
    state.hMode = makeButton(hwnd, instance, kIdMode, "Switch to PvP", kMargin, rowTwo, kRowTwoWidth);
    state.hReset = makeButton(hwnd, instance, kIdReset, "Reset Score", kMargin + kRowTwoWidth + kButtonGap,
                              rowTwo, kRowTwoWidth);

    HWND buttons[] = {state.hNewGame, state.hEasy, state.hMedium, state.hHard, state.hMode, state.hReset};
    for (HWND button : buttons) {
        if (button == nullptr) {
            continue;
        }
        if (state.fontBold != nullptr) {
            SendMessageA(button, WM_SETFONT, reinterpret_cast<WPARAM>(state.fontBold), TRUE);
        }
        // subclassing: عشان نعرف امتى الماوس دخل الزر وخرج منه (زر BUTTON مش بيقول لنا).
        WNDPROC previous = reinterpret_cast<WNDPROC>(
            SetWindowLongPtrA(button, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(buttonProc)));
        if (g_buttonProc == nullptr) {
            g_buttonProc = previous;   // كل الأزرار بتشترك في نفس إجراء الكلاس
        }
    }
}

// بيخلي الأزرار تقول الحقيقة: الصعوبة النشطة متعلّمة، وأزرار الصعوبة متقفلة في وضع اللاعبين.
void updateButtons(AppState& state) {
    if (state.hMode != nullptr) {
        SetWindowTextA(state.hMode, state.vsComputer ? "Switch to PvP" : "Switch to Computer");
    }
    if (state.hEasy != nullptr) {
        SetWindowTextA(state.hEasy, state.difficulty == 1 ? "* Easy" : "Easy");
        SetWindowTextA(state.hMedium, state.difficulty == 2 ? "* Medium" : "Medium");
        SetWindowTextA(state.hHard, state.difficulty == 3 ? "* Hard" : "Hard");
    }
    // في وضع لاعب ضد لاعب مفيش كمبيوتر، فالصعوبة مش ليها معنى: بنقفلها بدل ما تكدب.
    const BOOL enableDifficulty = state.vsComputer ? TRUE : FALSE;
    EnableWindow(state.hEasy, enableDifficulty);
    EnableWindow(state.hMedium, enableDifficulty);
    EnableWindow(state.hHard, enableDifficulty);

    // زر owner-draw مش بيعيد رسم نفسه لما النص يتغير، فبنطلب منه كده.
    HWND buttons[] = {state.hNewGame, state.hEasy, state.hMedium, state.hHard, state.hMode, state.hReset};
    for (HWND button : buttons) {
        if (button != nullptr) {
            InvalidateRect(button, nullptr, TRUE);
        }
    }
}

// ===== رسم الأزرار =====
// مزج لونين بنسبة: percent = قد إيه من الأول (0..100).
COLORREF blend(COLORREF from, COLORREF to, int percent) {
    const auto mix = [percent](int a, int b) {
        const int value = a + (b - a) * percent / 100;
        return static_cast<BYTE>(value < 0 ? 0 : (value > 255 ? 255 : value));
    };
    return RGB(mix(GetRValue(from), GetRValue(to)), mix(GetGValue(from), GetGValue(to)),
               mix(GetBValue(from), GetBValue(to)));
}

// درجة فاتحة من نفس اللون (بتمزج مع الأبيض) — بديل الرمادي للمقفول وغير النشط.
COLORREF tint(COLORREF color, int percentWhite) {
    return blend(color, RGB(255, 255, 255), percentWhite);
}

// بنرسم الزر بنفسنا: مستطيل مستدير بلون، ونص في النص، ولون أفتح لما الماوس عليه.
void drawButton(const AppState& state, const DRAWITEMSTRUCT& item) {
    const int id = static_cast<int>(item.CtlID);
    const RECT rect = item.rcItem;

    fillSolid(item.hDC, rect, kBackground);   // ورا الأركان المستديرة

    char label[64] = {0};
    GetWindowTextA(item.hwndItem, label, sizeof(label));

    const COLORREF white = RGB(255, 255, 255);
    COLORREF hue = kBtnNew;          // اللون الأساسي للزر
    bool pale = false;               // فاتح = غير نشط أو مقفول

    switch (id) {
        case kIdNewGame:
            hue = kBtnNew;
            break;
        case kIdEasy:
            hue = kBtnEasy;
            pale = !(state.vsComputer && state.difficulty == 1);
            break;
        case kIdMedium:
            hue = kBtnMedium;
            pale = !(state.vsComputer && state.difficulty == 2);
            break;
        case kIdHard:
            hue = kBtnHard;
            pale = !(state.vsComputer && state.difficulty == 3);
            break;
        case kIdMode:
            hue = kBtnMode;
            break;
        case kIdReset:
            hue = kBtnReset;
            break;
        default:
            break;
    }

    // النشط: لونه كامل ونص أبيض. غير النشط: درجة فاتحة من نفس اللون والنص بدرجته.
    const bool disabled = (item.itemState & ODS_DISABLED) != 0;
    COLORREF fill = pale ? tint(hue, disabled ? 88 : 76) : hue;
    COLORREF text = pale ? blend(hue, RGB(0, 0, 0), 12) : white;

    if (!disabled) {
        if (state.hoverButton == item.hwndItem) {
            fill = blend(fill, white, pale ? 30 : 16);   // hover: أفتح من لونه
        }
        if ((item.itemState & ODS_SELECTED) != 0) {
            fill = blend(fill, RGB(0, 0, 0), 16);        // مضغوط: أغمق من لونه
        }
    }

    HPEN pen = CreatePen(PS_SOLID, 1, blend(fill, RGB(0, 0, 0), 28));
    HBRUSH brush = CreateSolidBrush(fill);
    const HGDIOBJ oldPen = SelectObject(item.hDC, pen);
    const HGDIOBJ oldBrush = SelectObject(item.hDC, brush);
    RoundRect(item.hDC, rect.left, rect.top, rect.right, rect.bottom, 12, 12);
    SelectObject(item.hDC, oldBrush);
    SelectObject(item.hDC, oldPen);
    DeleteObject(brush);
    DeleteObject(pen);

    SetBkMode(item.hDC, TRANSPARENT);
    SetTextColor(item.hDC, text);
    const HGDIOBJ oldFont = SelectObject(item.hDC, state.fontBold);
    RECT textRect = rect;
    DrawTextA(item.hDC, label, -1, &textRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    SelectObject(item.hDC, oldFont);
}

// زر BUTTON مش بيبعت WM_MOUSEMOVE للأب، فبنستقبل الرسالة هنا ونعلّم الأب بالزر اللي تحت الماوس.
LRESULT CALLBACK buttonProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    HWND parent = GetParent(hwnd);
    auto* state = reinterpret_cast<AppState*>(GetWindowLongPtrA(parent, GWLP_USERDATA));

    if (state != nullptr) {
        if (message == WM_MOUSEMOVE) {
            if (state->hoverButton != hwnd) {
                if (state->hoverButton != nullptr) {
                    InvalidateRect(state->hoverButton, nullptr, TRUE);   // نشيل التظليل من الزر القديم
                }
                state->hoverButton = hwnd;
                InvalidateRect(hwnd, nullptr, TRUE);
            }
            TRACKMOUSEEVENT track{};
            track.cbSize = sizeof(TRACKMOUSEEVENT);
            track.dwFlags = TME_LEAVE;
            track.hwndTrack = hwnd;
            TrackMouseEvent(&track);
        } else if (message == WM_MOUSELEAVE) {
            if (state->hoverButton == hwnd) {
                state->hoverButton = nullptr;
                InvalidateRect(hwnd, nullptr, TRUE);
            }
        }
    }
    return CallWindowProcA(g_buttonProc, hwnd, message, wParam, lParam);
}

// ===== الرسم =====
void paintWindow(AppState& state, HWND hwnd, HDC target) {
    RECT client{};
    GetClientRect(hwnd, &client);

    // Double buffering: بنرسم على صورة في الذاكرة وبعدين ننسخها مرة واحدة.
    HDC memory = CreateCompatibleDC(target);
    HBITMAP bitmap = CreateCompatibleBitmap(target, client.right, client.bottom);
    const HGDIOBJ oldBitmap = SelectObject(memory, bitmap);

    fillSolid(memory, client, kBackground);

    // مساحة اللوحة: مستطيل أبيض حوالين الشبكة
    RECT boardArea{kMargin - 10, kMargin - 10, kMargin + kBoardPixels + 10, kMargin + kBoardPixels + 10};
    fillSolid(memory, boardArea, kBoardFill);

    if (state.game) {
        const Board& board = state.game->board();

        // تظليل الخانة اللي تحت الماوس (لو اللعب شغال والخانة فاضية)
        if (state.hoverCell >= 0 && state.game->status() == GameStatus::Playing &&
            board.isEmpty(state.hoverCell)) {
            RECT hover = cellRect(state.hoverCell);
            fillSolid(memory, hover, kHoverFill);
        }

        // تظليل خط الفوز
        int winCells[3] = {-1, -1, -1};
        const bool hasWin = winningCells(board, winCells);
        if (hasWin) {
            for (int i = 0; i < 3; ++i) {
                RECT cell = cellRect(winCells[i]);
                fillSolid(memory, cell, kWinTint);
            }
        }

        // الخطوط الداخلية رقيقة، والإطار الخارجي أتخن
        for (int i = 1; i < Board::kSize; ++i) {
            const int offset = kMargin + i * kCellSize;
            drawLine(memory, offset, kMargin, offset, kMargin + kBoardPixels, kGridLine, 2);
            drawLine(memory, kMargin, offset, kMargin + kBoardPixels, offset, kGridLine, 2);
        }
        HPEN borderPen = CreatePen(PS_SOLID, 3, kBoardBorder);
        const HGDIOBJ oldPen = SelectObject(memory, borderPen);
        const HGDIOBJ oldBrush = SelectObject(memory, GetStockObject(NULL_BRUSH));
        Rectangle(memory, kMargin, kMargin, kMargin + kBoardPixels, kMargin + kBoardPixels);
        SelectObject(memory, oldBrush);
        SelectObject(memory, oldPen);
        DeleteObject(borderPen);

        // خط الفوز الذهبي بيتحط تحت الرموز عشان الرموز تفضل واضحة
        if (hasWin) {
            const RECT first = cellRect(winCells[0]);
            const RECT last = cellRect(winCells[2]);
            drawLine(memory, (first.left + first.right) / 2, (first.top + first.bottom) / 2,
                     (last.left + last.right) / 2, (last.top + last.bottom) / 2, RGB(234, 179, 8), 7);
        }

        for (int cell = 0; cell < Board::kCellCount; ++cell) {
            if (!board.isEmpty(cell)) {
                drawMark(memory, cell, board.cellAt(cell));
            }
        }

        // سطر الحالة: النتيجة أو الدور، وبعده النقاط، وبعده الوضع والصعوبة، وبعده المفاتيح
        const int textLeft = kMargin;
        const int textTop = kMargin + kBoardPixels + 16;
        SetBkMode(memory, TRANSPARENT);

        RECT lineOne{textLeft, textTop, client.right - kMargin, textTop + 30};
        SelectObject(memory, state.fontBig);
        SetTextColor(memory, kTextMain);
        DrawTextA(memory, primaryStatus(state).c_str(), -1, &lineOne, DT_LEFT | DT_SINGLELINE | DT_VCENTER);

        RECT lineTwo{textLeft, textTop + 30, client.right - kMargin, textTop + 54};
        SelectObject(memory, state.fontBody);
        SetTextColor(memory, kTextMain);
        DrawTextA(memory, scoreLine(state).c_str(), -1, &lineTwo, DT_LEFT | DT_SINGLELINE | DT_VCENTER);

        RECT lineThree{textLeft, textTop + 56, client.right - kMargin, textTop + 78};
        SelectObject(memory, state.fontSmall);
        SetTextColor(memory, kTextDim);
        DrawTextA(memory, modeLine(state).c_str(), -1, &lineThree, DT_LEFT | DT_SINGLELINE | DT_VCENTER);

        RECT lineFour{textLeft, textTop + 80, client.right - kMargin, textTop + 102};
        SetTextColor(memory, kTextDim);
        DrawTextA(memory, keysLine().c_str(), -1, &lineFour, DT_LEFT | DT_SINGLELINE | DT_VCENTER);
    }

    // بننسخ الجزء اللي فوق الأزرار بس: الأزرار نوافذ ليها رسمها الخاص،
    // والمنطقة حواليهم بنملأها هنا عشان مفيش بقايا رسم.
    BitBlt(target, 0, 0, client.right, kButtonsTop - 4, memory, 0, 0, SRCCOPY);
    RECT lowerArea{0, kButtonsTop - 4, client.right, client.bottom};
    fillSolid(target, lowerArea, kBackground);

    SelectObject(memory, oldBitmap);
    DeleteObject(bitmap);
    DeleteDC(memory);
}

LRESULT CALLBACK windowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    auto* state = reinterpret_cast<AppState*>(GetWindowLongPtrA(hwnd, GWLP_USERDATA));

    switch (message) {
        case WM_CREATE: {
            auto* created = reinterpret_cast<AppState*>(
                reinterpret_cast<CREATESTRUCTA*>(lParam)->lpCreateParams);
            SetWindowLongPtrA(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(created));

            created->fontBig = makeFont(22, FW_SEMIBOLD);
            created->fontBody = makeFont(15, FW_NORMAL);
            created->fontSmall = makeFont(13, FW_NORMAL);
            created->fontBold = makeFont(14, FW_BOLD);
            createButtons(*created, hwnd, reinterpret_cast<CREATESTRUCTA*>(lParam)->hInstance);
            startNewGame(*created);
            updateButtons(*created);
            return 0;
        }
        case WM_COMMAND: {
            if (!state || HIWORD(wParam) != BN_CLICKED) {
                break;
            }
            switch (LOWORD(wParam)) {
                case kIdNewGame:
                    if (state->game) {
                        state->game->newRound();   // جولة جديدة والنتيجة بتفضل
                        computerMoveIfNeeded(*state);
                    }
                    break;
                case kIdEasy:
                case kIdMedium:
                case kIdHard:
                    if (state->vsComputer) {
                        state->difficulty = static_cast<int>(LOWORD(wParam)) - kIdEasy + 1;
                        startNewGame(*state);   // تغيير الصعوبة بيبدأ مباراة جديدة
                    }
                    break;
                case kIdMode:
                    state->vsComputer = !state->vsComputer;
                    startNewGame(*state);
                    break;
                case kIdReset:
                    startNewGame(*state);   // مباراة جديدة من غير نقاط
                    break;
                default:
                    break;
            }
            updateButtons(*state);
            InvalidateRect(hwnd, nullptr, TRUE);
            return 0;
        }
        case WM_DRAWITEM: {
            const auto* item = reinterpret_cast<const DRAWITEMSTRUCT*>(lParam);
            if (state != nullptr && item != nullptr && item->CtlType == ODT_BUTTON) {
                drawButton(*state, *item);
                return TRUE;
            }
            break;
        }
        case WM_PAINT: {
            PAINTSTRUCT paintStruct{};
            HDC dc = BeginPaint(hwnd, &paintStruct);
            if (state) {
                paintWindow(*state, hwnd, dc);
            }
            EndPaint(hwnd, &paintStruct);
            return 0;
        }
        case WM_MOUSEMOVE: {
            if (!state || !state->game) {
                return 0;
            }
            if (!state->trackingMouse) {
                TRACKMOUSEEVENT track{};
                track.cbSize = sizeof(TRACKMOUSEEVENT);
                track.dwFlags = TME_LEAVE;
                track.hwndTrack = hwnd;
                TrackMouseEvent(&track);
                state->trackingMouse = true;
            }
            const int cell = cellFromPoint(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            const int hover = (cell >= 0 && state->game->status() == GameStatus::Playing &&
                               state->game->board().isEmpty(cell))
                                  ? cell
                                  : -1;
            if (hover != state->hoverCell) {
                state->hoverCell = hover;
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            return 0;
        }
        case WM_MOUSELEAVE: {
            if (state) {
                state->trackingMouse = false;
                if (state->hoverCell != -1) {
                    state->hoverCell = -1;
                    InvalidateRect(hwnd, nullptr, FALSE);
                }
            }
            return 0;
        }
        case WM_LBUTTONDOWN: {
            if (state) {
                handleClick(*state, GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
                InvalidateRect(hwnd, nullptr, TRUE);
            }
            return 0;
        }
        case WM_KEYDOWN: {
            if (!state) {
                return 0;
            }
            switch (wParam) {
                case 'N':
                    if (state->game) {
                        state->game->newRound();
                        computerMoveIfNeeded(*state);
                    }
                    break;
                case 'P':
                    state->vsComputer = !state->vsComputer;
                    startNewGame(*state);
                    break;
                case '1':
                case '2':
                case '3':
                    if (state->vsComputer) {
                        state->difficulty = static_cast<int>(wParam - '0');
                        startNewGame(*state);
                    }
                    break;
                case 'X':
                case 'O':
                    if (state->vsComputer) {
                        state->humanSymbol = (wParam == 'X') ? 'X' : 'O';
                        startNewGame(*state);
                    }
                    break;
                default:
                    break;
            }
            updateButtons(*state);
            InvalidateRect(hwnd, nullptr, TRUE);
            return 0;
        }
        case WM_ERASEBKGND:
            return 1;   // بنرسم الخلفية بنفسنا في WM_PAINT
        case WM_DESTROY:
            if (state) {
                DeleteObject(state->fontBig);
                DeleteObject(state->fontBody);
                DeleteObject(state->fontSmall);
                DeleteObject(state->fontBold);
            }
            PostQuitMessage(0);
            return 0;
        default:
            break;
    }
    return DefWindowProcA(hwnd, message, wParam, lParam);
}

}  // namespace

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int showCommand) {
    const char* className = "TicTacToeWindow";
    WNDCLASSA windowClass{};
    windowClass.lpfnWndProc = windowProc;
    windowClass.hInstance = instance;
    windowClass.lpszClassName = className;
    windowClass.hCursor = LoadCursorA(nullptr, IDC_ARROW);
    windowClass.hbrBackground = nullptr;   // بنرسم الخلفية بنفسنا

    if (!RegisterClassA(&windowClass)) {
        MessageBoxA(nullptr, "RegisterClassA failed.", "Tic-Tac-Toe", MB_OK | MB_ICONERROR);
        return 1;
    }

    // مقاس ثابت: بنحسب مقاس النافذة اللي جواه مقاس اللوحة + الحالة + الأزرار
    RECT frame{0, 0, kWindowWidth, kWindowHeight};
    const DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    AdjustWindowRect(&frame, style, FALSE);

    AppState state;   // عايش طول عمر الرسائل
    HWND hwnd = CreateWindowA(className, "Tic-Tac-Toe", style, CW_USEDEFAULT, CW_USEDEFAULT,
                              frame.right - frame.left, frame.bottom - frame.top, nullptr, nullptr,
                              instance, &state);
    if (!hwnd) {
        MessageBoxA(nullptr, "CreateWindowA failed.", "Tic-Tac-Toe", MB_OK | MB_ICONERROR);
        return 1;
    }

    ShowWindow(hwnd, showCommand);
    UpdateWindow(hwnd);

    MSG message{};
    while (GetMessageA(&message, nullptr, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageA(&message);
    }
    return static_cast<int>(message.wParam);
}
