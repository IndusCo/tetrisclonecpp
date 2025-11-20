// tetris.cpp : This file contains the 'main' function. Program execution begins and ends there.
// Ahsan Tariq
// Professor Rawad Habib
// CSC275 - UAT
// 8/30/2025

#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#include <chrono>
#include <random>
#include <conio.h>

#define NOMINMAX
#include <windows.h>

using std::string;
using std::vector;

static const int BOARD_W = 12;
static const int BOARD_H = 22;

static const char EMPTY = ' ';
static const char WALL = '#';

struct Piece {
    char rot[4][4][4];
    char glyph;
};

static Piece makePiece(const vector<string>& s0, char glyph) {
    Piece p{};
    for (int r = 0; r < 4; ++r)
        for (int c = 0; c < 4; ++c)
            p.rot[0][r][c] = s0[r][c];
    for (int k = 1; k < 4; ++k)
        for (int r = 0; r < 4; ++r)
            for (int c = 0; c < 4; ++c)
                p.rot[k][r][c] = p.rot[k - 1][4 - 1 - c][r];
    p.glyph = glyph;
    return p;
}

static vector<Piece> makeAllPieces() {
    vector<Piece> pcs;
    pcs.push_back(makePiece({ "    ","####","    ","    " }, 'I'));
    pcs.push_back(makePiece({ " #  ","### ","    ","    " }, 'T'));
    pcs.push_back(makePiece({ "##  "," ## ","    ","    " }, 'S'));
    pcs.push_back(makePiece({ " ## ","##  ","    ","    " }, 'Z'));
    pcs.push_back(makePiece({ "##  ","##  ","    ","    " }, 'O'));
    pcs.push_back(makePiece({ "#   ","### ","    ","    " }, 'J'));
    pcs.push_back(makePiece({ "  # ","### ","    ","    " }, 'L'));
    return pcs;
}

struct Board {
    int w = BOARD_W;
    int h = BOARD_H;
    vector<char> cells;
    Board() : cells(w* h, EMPTY) {}

    char get(int x, int y) const {
        if (x < 0 || x >= w || y < 0 || y >= h) return WALL;
        return cells[y * w + x];
    }
    void setCell(int x, int y, char ch) {
        if (x < 0 || x >= w || y < 0 || y >= h) return;
        cells[y * w + x] = ch;
    }
    void clearLines(int& linesCleared) {
        for (int y = h - 1; y >= 0; --y) {
            bool full = true;
            for (int x = 0; x < w; ++x) if (get(x, y) == EMPTY) { full = false; break; }
            if (full) {
                for (int yy = y; yy > 0; --yy)
                    for (int x = 0; x < w; ++x)
                        setCell(x, yy, get(x, yy - 1));
                for (int x = 0; x < w; ++x) setCell(x, 0, EMPTY);
                ++linesCleared;
                ++y;
            }
        }
    }
};

struct Active {
    int px = BOARD_W / 2 - 2;
    int py = 0;
    int rot = 0;
    int id = 0;
};

static WORD bgColorForGlyph(char g) {
    switch (g) {
    case 'I': return BACKGROUND_GREEN | BACKGROUND_BLUE | BACKGROUND_INTENSITY;                   // Cyan
    case 'J': return BACKGROUND_BLUE | BACKGROUND_INTENSITY;                                      // Bright Blue
    case 'L': return BACKGROUND_RED | BACKGROUND_GREEN | BACKGROUND_INTENSITY;                   // Bright Yellow
    case 'O': return BACKGROUND_RED | BACKGROUND_GREEN | BACKGROUND_BLUE | BACKGROUND_INTENSITY; // White
    case 'S': return BACKGROUND_GREEN | BACKGROUND_INTENSITY;                                      // Bright Green
    case 'Z': return BACKGROUND_RED | BACKGROUND_INTENSITY;                                      // Bright Red
    case 'T': return BACKGROUND_RED | BACKGROUND_BLUE | BACKGROUND_INTENSITY;                   // Magenta
    default:  return 0;
    }
}

static void setCursorVisible(HANDLE h, bool visible) {
    CONSOLE_CURSOR_INFO ci{};
    ci.dwSize = 25;
    ci.bVisible = visible ? TRUE : FALSE;
    SetConsoleCursorInfo(h, &ci);
}

static bool collides(const Board& b, const vector<Piece>& pcs, const Active& a) {
    const Piece& p = pcs[a.id];
    for (int r = 0; r < 4; ++r)
        for (int c = 0; c < 4; ++c)
            if (p.rot[a.rot][r][c] != ' ') {
                int x = a.px + c;
                int y = a.py + r;
                if (b.get(x, y) != EMPTY) return true;
            }
    return false;
}

static void lockPiece(Board& b, const vector<Piece>& pcs, const Active& a) {
    const Piece& p = pcs[a.id];
    for (int r = 0; r < 4; ++r)
        for (int c = 0; c < 4; ++c)
            if (p.rot[a.rot][r][c] != ' ') {
                int x = a.px + c;
                int y = a.py + r;
                if (x >= 0 && x < b.w && y >= 0 && y < b.h)
                    b.setCell(x, y, p.glyph);
            }
}

static int hardDropDistance(const Board& b, const vector<Piece>& pcs, const Active& cur) {
    Active t = cur;
    int d = 0;
    while (true) {
        Active n = t;
        n.py += 1;
        if (collides(b, pcs, n)) break;
        t = n;
        ++d;
    }
    return d;
}

static void drawCellBG(HANDLE hout, WORD bgAttr) {
    SetConsoleTextAttribute(hout, bgAttr);
    std::cout << "  ";
    SetConsoleTextAttribute(hout, FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
}

static void drawFrame(
    HANDLE hout,
    const Board& b,
    const vector<Piece>& pcs,
    const Active& a,
    int nextId,
    int score,
    int lines)
{
    SetConsoleCursorPosition(hout, { 0, 0 });

    // temp board with active
    vector<char> temp = b.cells;
    const Piece& p = pcs[a.id];
    for (int r = 0; r < 4; ++r)
        for (int c = 0; c < 4; ++c)
            if (p.rot[a.rot][r][c] != ' ') {
                int x = a.px + c;
                int y = a.py + r;
                if (x >= 0 && x < b.w && y >= 0 && y < b.h)
                    temp[y * b.w + x] = p.glyph;
            }

    std::cout << "TETRIS   W rotate   A D move   S soft drop   SPACE hard drop   Q quit\n";
    std::cout << "Score: " << score << "   Lines: " << lines << "\n\n";

    const int panelW = 18;
    const int gapW = 4;

    // Preview box config: 6x6 cells inside, each cell prints as two spaces
    const int PV_CELLS = 6;                 // inner grid is 6 by 6
    const int PV_W_CH = PV_CELLS * 2;      // characters across inside the box
    const int PV_H = PV_CELLS;          // rows inside the box
    const int PV_TOP = 1;                 // row of board where the top border is drawn
    const int PV_BOTTOM = PV_TOP + PV_H + 1;// row where bottom border is drawn

    // Center a 4x4 next piece inside the 6x6 area
    const int OFF_X = 1; // left margin in cells
    const int OFF_Y = 1; // top margin in cells

    const Piece& np = pcs[nextId];

    for (int y = 0; y < b.h; ++y) {
        // left panel text
        string panel;
        if (y == 1) panel = "Board " + std::to_string(b.w) + "x" + std::to_string(b.h);
        if (y == 3) panel = "A D move";
        if (y == 4) panel = "W rotate";
        if (y == 5) panel = "S drop";
        if (y == 6) panel = "Space hard";
        if (y == 7) panel = "Q quit";
        if ((int)panel.size() < panelW) panel.append(panelW - panel.size(), ' ');
        std::cout << panel;

        // board left border
        std::cout << "|";

        // board cells
        for (int x = 0; x < b.w; ++x) {
            char ch = temp[y * b.w + x];
            if (ch == EMPTY) std::cout << ". ";
            else             drawCellBG(hout, bgColorForGlyph(ch));
        }

        // board right border
        std::cout << "|";

        // gap to preview
        std::cout << string(gapW, ' ');

        // preview draw for this row
        if (y == PV_TOP) {
            // top border
            std::cout << "+" << string(PV_W_CH, '-') << "+";
        }
        else if (y > PV_TOP && y < PV_BOTTOM) {
            // inner rows
            std::cout << "|";
            int innerY = y - PV_TOP - 1; // 0..PV_H-1
            for (int cx = 0; cx < PV_CELLS; ++cx) {
                bool filled = false;
                // if within centered 4x4
                if (innerY >= OFF_Y && innerY < OFF_Y + 4 &&
                    cx >= OFF_X && cx < OFF_X + 4) {
                    int pr = innerY - OFF_Y;
                    int pc = cx - OFF_X;
                    filled = (np.rot[0][pr][pc] != ' ');
                }
                if (filled) drawCellBG(hout, bgColorForGlyph(np.glyph));
                else        std::cout << "  ";
            }
            std::cout << "|";
        }
        else if (y == PV_BOTTOM) {
            // bottom border
            std::cout << "+" << string(PV_W_CH, '-') << "+";
        }
        else {
            // nothing on this row, but pad to the same width so the right edge looks clean line by line
            std::cout << string(PV_W_CH + 2, ' ');
        }

        std::cout << "\n";
    }

    std::cout << string(panelW, ' ') << "+" << string(b.w * 2, '-') << "+\n";
}

static bool spawnWithQueue(Active& a, int& nextId, const vector<Piece>& pcs, std::mt19937& rng) {
    a.id = nextId;
    a.rot = 0;
    a.px = BOARD_W / 2 - 2;
    a.py = 0;
    std::uniform_int_distribution<int> dist(0, static_cast<int>(pcs.size()) - 1);
    nextId = dist(rng);
    return true;
}

int main() {
    HANDLE hout = GetStdHandle(STD_OUTPUT_HANDLE);
    setCursorVisible(hout, false);

    std::random_device rd;
    std::mt19937 rng(rd());

    Board board;
    vector<Piece> pieces = makeAllPieces();

    std::uniform_int_distribution<int> dist(0, static_cast<int>(pieces.size()) - 1);
    int nextId = dist(rng);

    Active cur;
    spawnWithQueue(cur, nextId, pieces, rng);

    int score = 0;
    int totalLines = 0;

    const int msPerTickStart = 500;
    int msPerTick = msPerTickStart;
    auto lastFall = std::chrono::steady_clock::now();

    bool gameOver = false;

    for (int i = 0; i < 100; ++i) std::cout << "\n";

    while (!gameOver) {
        if (_kbhit()) {
            int ch = _getch();
            if (ch == 'q' || ch == 'Q') break;

            Active trial = cur;

            if (ch == 'a' || ch == 'A') {
                trial.px -= 1;
                if (!collides(board, pieces, trial)) cur = trial;
            }
            else if (ch == 'd' || ch == 'D') {
                trial.px += 1;
                if (!collides(board, pieces, trial)) cur = trial;
            }
            else if (ch == 's' || ch == 'S') {
                trial.py += 1;
                if (!collides(board, pieces, trial)) {
                    cur = trial;
                    score += 1;
                }
            }
            else if (ch == 'w' || ch == 'W') {
                trial.rot = (trial.rot + 1) % 4;
                if (collides(board, pieces, trial)) {
                    trial.px += 1;
                    if (collides(board, pieces, trial)) {
                        trial.px -= 2;
                        if (collides(board, pieces, trial))
                            trial = cur;
                    }
                }
                if (!collides(board, pieces, trial)) cur = trial;
            }
            else if (ch == ' ') {
                int d = hardDropDistance(board, pieces, cur);
                if (d > 0) {
                    cur.py += d;
                    score += 2 * d;
                }
                lockPiece(board, pieces, cur);
                int cleared = 0;
                board.clearLines(cleared);
                if (cleared > 0) {
                    static const int lineScore[5] = { 0, 100, 300, 500, 800 };
                    score += lineScore[cleared];
                    totalLines += cleared;
                    msPerTick = std::max(120, msPerTick - 12 * cleared);
                }
                spawnWithQueue(cur, nextId, pieces, rng);
                if (collides(board, pieces, cur)) gameOver = true;
                lastFall = std::chrono::steady_clock::now();
            }
        }

        auto now = std::chrono::steady_clock::now();
        if (std::chrono::duration_cast<std::chrono::milliseconds>(now - lastFall).count() >= msPerTick) {
            lastFall = now;
            Active fall = cur;
            fall.py += 1;
            if (!collides(board, pieces, fall)) {
                cur = fall;
            }
            else {
                lockPiece(board, pieces, cur);
                int cleared = 0;
                board.clearLines(cleared);
                if (cleared > 0) {
                    static const int lineScore[5] = { 0, 100, 300, 500, 800 };
                    score += lineScore[cleared];
                    totalLines += cleared;
                    msPerTick = std::max(120, msPerTick - 12 * cleared);
                }
                spawnWithQueue(cur, nextId, pieces, rng);
                if (collides(board, pieces, cur)) gameOver = true;
            }
        }

        drawFrame(hout, board, pieces, cur, nextId, score, totalLines);
        Sleep(16);
    }

    setCursorVisible(hout, true);
    std::cout << "\nGame Over\n";
    std::cout << "Final Score: " << score << "\n";
    std::cout << "Lines: " << totalLines << "\n";
    std::cout << "Press any key to exit...";
    _getch();
    return 0;
}
