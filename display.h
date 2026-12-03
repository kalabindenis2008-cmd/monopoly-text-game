#pragma once

// Визуальное отображение поля в консоли: квадратная схема + позиция игрока.
// Рамка только из ASCII-символов, текст UTF-8: одинаково выводится на
// Windows (SetConsoleOutputCP(cp_utf8) уже ставится в main.cpp), Linux, macOS.

#include <iostream>
#include <string>
#include <vector>

#include "board.h"
#include "cell.h"

namespace view {

// Профиль игрока, нужный для отрисовки. main.cpp сам его заполняет,
// поэтому display.h не зависит от определения Player в main.cpp.
struct PlayerView {
    std::string name;
    int position = 0;
    bool bankrupt = false;
};

const int CELL_W = 6;   // ширина содержимого клетки
const int SIDE = 11;    // клеток по стороне (40 клеток по периметру)
const int INNER = (SIDE - 2) * (CELL_W + 1);  // ширина пустой середины схемы

// --- UTF-8: считаем и режем по символам, а не по байтам, иначе рамка «поедет» ---

inline int u8len(const std::string& s) {
    int n = 0;
    for (size_t i = 0; i < s.size(); i++) {
        if ((static_cast<unsigned char>(s[i]) & 0xC0) != 0x80) n++;
    }
    return n;
}

inline std::string u8cut(const std::string& s, int width) {
    std::string out;
    int n = 0;
    for (size_t i = 0; i < s.size(); i++) {
        bool start = (static_cast<unsigned char>(s[i]) & 0xC0) != 0x80;
        if (start) {
            if (n >= width) break;
            n++;
        }
        out += s[i];
    }
    return out;
}

inline std::string fit(const std::string& s, int width) {
    std::string out = u8cut(s, width);
    while (u8len(out) < width) out += ' ';
    return out;
}

// --- индекс клетки (0..39) <-> координаты схемы 11x11 ---
// 0 «Старт» - правый нижний угол, ход по часовой стрелке:
// 10 «Тюрьма» - левый нижний, 20 «Парковка» - левый верхний,
// 30 «Иди в тюрьму» - правый верхний.

inline int xyToCell(int x, int y) {
    if (y == SIDE - 1) return 10 - x;      // нижняя сторона: 10..0
    if (x == 0)        return 20 - y;      // левая сторона: 20..10
    if (y == 0)        return 20 + x;      // верхняя сторона: 20..30
    if (x == SIDE - 1) return 30 + y;      // правая сторона: 30..39
    return -1;                             // середина схемы
}

// --- символы и названия ---

inline char typeChar(const Cell& c) {
    switch (c.type) {
        case CellType::Start:    return 'C';
        case CellType::Street:   return 'Y';
        case CellType::Station:  return 'B';
        case CellType::Utility:  return 'K';
        case CellType::Tax:      return 'H';
        case CellType::Chance:   return '?';
        case CellType::Jail:     return 'T';
        case CellType::GoToJail: return 'X';
        case CellType::Parking:  return 'P';
    }
    return '.';
}

inline std::string typeName(const Cell& c) {
    switch (c.type) {
        case CellType::Start:    return "старт (+200)";
        case CellType::Street:   return "улица";
        case CellType::Station:  return "вокзал";
        case CellType::Utility:  return "коммунальная";
        case CellType::Tax:      return "налог";
        case CellType::Chance:   return "шанс";
        case CellType::Jail:     return "тюрьма";
        case CellType::GoToJail: return "иди в тюрьму";
        case CellType::Parking:  return "парковка";
    }
    return "?";
}

inline std::string groupName(int g) {
    static const char* names[9] = {
        "-", "коричневые", "голубые", "розовые", "оранжевые",
        "красные", "жёлтые", "зелёные", "синие"
    };
    if (g < 1 || g > 8) return "-";
    return names[g];
}

inline bool isBuyable(const Cell& c) {
    return c.type == CellType::Street || c.type == CellType::Station ||
           c.type == CellType::Utility;
}

// Кто стоит на клетке: @ - тот, чей сейчас ход, o - остальные живые игроки.
inline std::string tokens(const std::vector<PlayerView>& players, int cellIdx, int current) {
    std::string out;
    for (size_t i = 0; i < players.size(); i++) {
        if (players[i].bankrupt || players[i].position != cellIdx) continue;
        out += (static_cast<int>(i) == current) ? '@' : 'o';
    }
    return out;
}

// Клетка в схеме: номер, тип, владелец цифрой, жетоны. Например « 4Y.@» -
// клетка 4 (улица, свободна), на ней стоишь ты.
inline std::string cellBody(const Board& board, const std::vector<PlayerView>& players,
                            int idx, int current) {
    if (idx < 0 || idx >= static_cast<int>(board.cells.size())) return fit("", CELL_W);
    const Cell& c = board.cells[idx];
    std::string s = (idx < 10 ? " " : "") + std::to_string(idx);
    s += typeChar(c);
    s += (c.owner >= 0) ? static_cast<char>('0' + c.owner + 1) : '.';
    s += tokens(players, idx, current);
    return fit(s, CELL_W);
}

inline std::string hline() {
    std::string s = "+";
    for (int x = 0; x < SIDE; x++) s += std::string(CELL_W, '-') + "+";
    return s;
}

// --- квадратная схема поля ---

inline void drawBoard(const Board& board, const std::vector<PlayerView>& players,
                      int current, int round, int maxRounds,
                      int currentEvent, int eventRounds, const std::string& eventName) {
    std::cout << "\nИГРОВОЕ ПОЛЕ\n";
    std::cout << "  Клетка: номер + тип + владелец + жетон, например \" 4Y1@\" -\n";
    std::cout << "  клетка 4, улица, владеет игрок 1, на ней стоишь ты (@ - ты,\n";
    std::cout << "  o - другие, . - клетка свободна)\n\n";

    std::cout << "  " << hline() << "\n";
    for (int y = 0; y < SIDE; y++) {
        std::string line = "  |";
        if (y == 0 || y == SIDE - 1) {
            for (int x = 0; x < SIDE; x++)
                line += cellBody(board, players, xyToCell(x, y), current) + "|";
        } else {
            std::string mid;
            if (y == 2)      mid = " КРУГ " + std::to_string(round) + " ИЗ " + std::to_string(maxRounds);
            else if (y == 3) mid = " СОБЫТИЕ: " + (currentEvent >= 0 ? eventName : "нет");
            else if (y == 4 && currentEvent >= 0)
                             mid = " действует ещё " + std::to_string(eventRounds) + " круг.";
            else if (y == 6) mid = " ХОДИТ: " + players[current].name;
            else if (y == 8) mid = " C-старт Y-улица B-вокзал K-коммуналка";
            else if (y == 9) mid = " H-налог ?-шанс T-тюрьма X-иди в тюрьму P-парковка";
            line += cellBody(board, players, xyToCell(0, y), current) + "|";
            line += fit(mid, INNER - 1) + "|";
            line += cellBody(board, players, xyToCell(SIDE - 1, y), current) + "|";
        }
        std::cout << line << "\n";
        std::cout << "  " << hline() << "\n";
    }

    std::cout << "\n  Углы: 0 старт (правый нижний), 10 тюрьма (левый нижний),\n";
    std::cout << "  20 парковка (левый верхний), 30 «Иди в тюрьму» (правый верхний).\n";
    std::cout << "  Обход по часовой стрелке: 0 -> 1 -> ... -> 39 -> 0.\n";
}

// --- подробная позиция: где ты и что вокруг ---

inline void drawPosition(const Board& board, const std::vector<PlayerView>& players,
                         int cellIdx, int current) {
    const Cell& here = board.getCell(cellIdx);

    std::cout << "  Ты на клетке " << cellIdx << ": «" << here.name << "» ("
              << typeName(here) << ")\n";
    if (isBuyable(here)) {
        std::cout << "  Цена " << here.price << ", рента " << here.rent;
        if (here.type == CellType::Street)
            std::cout << ", группа " << here.group << " (" << groupName(here.group) << ")";
        std::cout << ", " << (here.owner < 0 ? "свободна"
                     : (here.owner < static_cast<int>(players.size())
                            ? "владеет " + players[here.owner].name
                            : "владелец неизвестен")) << "\n";
    } else if (here.type == CellType::Tax) {
        std::cout << "  Налог " << here.rent << "\n";
    }

    // куда можно закинуть в ближайших ходах (текущая клетка помечена *)
    std::cout << "  Впереди:";
    for (int d = 0; d <= 3; d++) {
        int idx = ((cellIdx + d) % 40 + 40) % 40;
        const Cell& c = board.getCell(idx);
        std::cout << (d == 0 ? " *" : "   ")
                  << fit(std::to_string(idx) + " " + u8cut(c.name, 11), 14);
    }
    std::cout << "\n";

    // где все игроки (коротко, чтобы строка не расползалась при 4 игроках)
    std::cout << "  Все на поле:";
    for (size_t i = 0; i < players.size(); i++) {
        std::cout << (static_cast<int>(i) == current ? " *[" : "  [")
                  << u8cut(players[i].name, 8);
        if (players[i].bankrupt) {
            std::cout << " банкрот]";
            continue;
        }
        std::cout << " " << players[i].position << "]";
    }
    std::cout << "\n";
}

}  // namespace view
