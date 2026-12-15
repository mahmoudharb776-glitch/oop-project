# render_uml.py — بيرسم UML class diagram للعبة Tic-Tac-Toe على PNG.
# شغّله بـ: python3 render_uml.py  (محتاج Pillow بس)
from PIL import Image, ImageDraw, ImageFont

FONT_DIR = "/usr/share/fonts/truetype/dejavu/"
title_font = ImageFont.truetype(FONT_DIR + "DejaVuSans-Bold.ttf", 15)
body_font = ImageFont.truetype(FONT_DIR + "DejaVuSans.ttf", 13)
abstract_font = ImageFont.truetype(FONT_DIR + "DejaVuSans-BoldOblique.ttf", 15)

INK = (40, 56, 72)
HEADER = {"class": (238, 243, 248), "abstract": (219, 230, 240), "error": (250, 240, 240)}
PAD, LINE_H, HEADER_H = 10, 19, 26

W, H = 1960, 900
img = Image.new("RGB", (W, H), "white")
draw = ImageDraw.Draw(img)

boxes = {}


def draw_class(key, title, attrs, x, y, kind="class"):
    font = abstract_font if kind == "abstract" else title_font
    width = draw.textbbox((0, 0), title, font=font)[2] + 2 * PAD
    for line in attrs:
        width = max(width, draw.textbbox((0, 0), line, font=body_font)[2] + 2 * PAD)
    height = HEADER_H + (len(attrs) * LINE_H) + (6 if attrs else 4)
    draw.rectangle([x, y, x + width, y + height], fill=HEADER[kind], outline=INK, width=2)
    draw.text((x + PAD, y + 5), title, font=font, fill=INK)
    if attrs:
        draw.line([x, y + HEADER_H, x + width, y + HEADER_H], fill=INK, width=1)
        for i, line in enumerate(attrs):
            draw.text((x + PAD, y + HEADER_H + 3 + i * LINE_H), line, font=body_font, fill=INK)
    boxes[key] = (x, y, x + width, y + height)
    return boxes[key]


def triangle(points, fill="white"):
    draw.polygon(points, fill=fill, outline=INK)


def arrow(points, head="triangle", dashed=False, label=None, label_pos=None):
    for i in range(len(points) - 1):
        if dashed:
            x1, y1 = points[i]
            x2, y2 = points[i + 1]
            total = max(abs(x2 - x1), abs(y2 - y1))
            steps = int(total // 8) + 1
            for s in range(steps):
                t0, t1 = s / steps, (s + 0.5) / steps
                draw.line([(x1 + (x2 - x1) * t0, y1 + (y2 - y1) * t0),
                           (x1 + (x2 - x1) * t1, y1 + (y2 - y1) * t1)], fill=INK, width=2)
        else:
            draw.line([points[i], points[i + 1]], fill=INK, width=2)
    (x1, y1), (x2, y2) = points[-2], points[-1]
    dx, dy = x2 - x1, y2 - y1
    length = max((dx * dx + dy * dy) ** 0.5, 1)
    ux, uy = dx / length, dy / length
    size = 11
    tip = (x2, y2)
    left = (x2 - ux * size - uy * size * 0.6, y2 - uy * size + ux * size * 0.6)
    right = (x2 - ux * size + uy * size * 0.6, y2 - uy * size - ux * size * 0.6)
    if head == "triangle":
        triangle([tip, left, right])
    elif head == "diamond":
        mid1 = (x2 - ux * 14 - uy * 7, y2 - uy * 14 + ux * 7)
        mid2 = (x2 - ux * 14 + uy * 7, y2 - uy * 14 - ux * 7)
        back = (x2 - ux * 28, y2 - uy * 28)
        draw.polygon([tip, mid1, back, mid2], fill="white", outline=INK)
    if label and label_pos:
        draw.text(label_pos, label, font=body_font, fill=INK)


# ---------- الكلاسات ----------
draw_class("Player", "Player", [
    "- symbol_ : char", "+ symbol() : char", "+ name() : string  \u00abpure virtual\u00bb",
    "+ chooseMove(board) : int  \u00abpure virtual\u00bb", "+ ~Player() \u00abvirtual\u00bb"], 60, 40, "abstract")
draw_class("HumanPlayer", "HumanPlayer", [
    "- name_ : string", "- in_ : istream&", "- out_ : ostream&",
    "+ name() : string", "+ chooseMove(board) : int"], 60, 300)
draw_class("ComputerPlayer", "ComputerPlayer", [
    "- label_ : string", "- strategy_ : unique_ptr<Strategy>",
    "+ name() : string", "+ chooseMove(board) : int"], 60, 500)

draw_class("Game", "Game", [
    "- board_ : Board", "- playerX_ : unique_ptr<Player>", "- playerO_ : unique_ptr<Player>",
    "- xWins_ / oWins_ / draws_ : int", "+ playRound() : void", "+ playMatch() : void",
    "+ winsOf(symbol) : int", "+ draws() : int"], 620, 40)
draw_class("Board", "Board", [
    "- cells_ : array<char, 9>", "+ reset() : void", "+ isEmpty(cell) : bool",
    "+ isFull() : bool", "+ cellAt(cell) : char", "+ placeMark(cell, mark) : void",
    "+ winner() : char", "+ isDraw() : bool", "+ availableCells() : string"], 620, 340)

draw_class("Strategy", "Strategy", [
    "+ chooseMove(board, me, opponent) : int  \u00abpure virtual\u00bb",
    "+ name() : string  \u00abpure virtual\u00bb"], 1120, 40, "abstract")
draw_class("RandomStrategy", "RandomStrategy", [
    "- engine_ : mt19937", "+ chooseMove(...) : int"], 1010, 250)
draw_class("BlockingStrategy", "BlockingStrategy", [
    "- winningMove(board, mark) : int  \u00abstatic\u00bb", "+ chooseMove(...) : int"], 1270, 250)
draw_class("MinimaxStrategy", "MinimaxStrategy", [
    "- minimax(board, me, opponent, myTurn, depth) : int", "+ chooseMove(...) : int"], 1560, 250)

draw_class("GameError", "GameError : std::runtime_error", [], 620, 700, "error")
draw_class("InvalidInputError", "InvalidInputError", [], 620, 780, "error")
draw_class("CellOccupiedError", "CellOccupiedError", [], 830, 780, "error")
draw_class("InputClosedError", "InputClosedError", [], 1040, 780, "error")


def top(box):
    return ((box[0] + box[2]) // 2, box[1])


def bottom(box):
    return ((box[0] + box[2]) // 2, box[3])


# ---------- العلاقات ----------
def bottom_point(box, x):
    """نقطة على الحد السفلي للكلاس الأب، جوّه حدوده."""
    x = max(box[0] + 25, min(x, box[2] - 25))
    return (x, box[3])


p, h, c = boxes["Player"], boxes["HumanPlayer"], boxes["ComputerPlayer"]
g, b, s = boxes["Game"], boxes["Board"], boxes["Strategy"]

# HumanPlayer و ComputerPlayer بيرثوا من Player
arrow([top(h), bottom_point(p, top(h)[0])])
arrow([(c[0], c[1] + 40), (c[0] - 35, c[1] + 40), (c[0] - 35, p[1] + 80),
       (p[0], p[1] + 80)])

# Game بيملك اللاعبين (composition) وبيملك اللوحة
arrow([(p[2], g[1] + 115), (g[0], g[1] + 115)], head="diamond", dashed=True,
      label=" 2 ", label_pos=((p[2] + g[0]) // 2 - 10, g[1] + 88))
arrow([(b[0] + 160, b[1]), (g[0] + 160, g[3])], head="diamond",
      label=" 1 ", label_pos=(g[0] + 172, (g[3] + b[1]) // 2 - 10))

# ComputerPlayer بيملك الاستراتيجية (aggregation)
arrow([(s[0], s[3]), (1000, s[3]), (1000, c[1] + 60), (c[2], c[1] + 60)], head="diamond",
      dashed=True, label=" owns ", label_pos=(1010, s[3] - 20))

# الاستراتيجيات التلاتة بترث من Strategy
for key in ("RandomStrategy", "BlockingStrategy", "MinimaxStrategy"):
    box = boxes[key]
    arrow([top(box), bottom_point(s, top(box)[0])])

# أخطاء اللعبة بترث من GameError
for key in ("InvalidInputError", "CellOccupiedError", "InputClosedError"):
    box = boxes[key]
    arrow([top(box), bottom_point(boxes["GameError"], top(box)[0])])

draw.text((60, H - 45), "Tic-Tac-Toe - UML class diagram (C++20, console)", font=title_font, fill=INK)
img.save("tictactoe.png")
print("saved tictactoe.png", img.size)
