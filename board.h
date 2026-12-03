#pragma once
#include "cell.h"
#include <vector>
#include <climits>

struct Board {
    std::vector<Cell> cells = {
        {"Старт", CellType::Start, 0, 200, 0},
        {"Заводская", CellType::Street, 60, 10, 1},
        {"Шанс", CellType::Chance, 0, 0, 0},
        {"Складская", CellType::Street, 60, 10, 1},
        {"Подоходный налог", CellType::Tax, 0, 200, 0},
        {"Вокзал 1", CellType::Station, 200, 25, 0},
        {"Парковая", CellType::Street, 100, 15, 2},
        {"Шанс", CellType::Chance, 0, 0, 0},
        {"Лесная", CellType::Street, 100, 15, 2},
        {"Речная", CellType::Street, 120, 20, 2},
        {"Тюрьма", CellType::Jail, 0, 0, 0},
        {"Садовая", CellType::Street, 140, 20, 3},
        {"Электростанция", CellType::Utility, 150, 0, 0},
        {"Школьная", CellType::Street, 140, 20, 3},
        {"Студенческая", CellType::Street, 160, 25, 3},
        {"Вокзал 2", CellType::Station, 200, 25, 0},
        {"Рабочая", CellType::Street, 180, 30, 4},
        {"Шанс", CellType::Chance, 0, 0, 0},
        {"Торговая", CellType::Street, 180, 30, 4},
        {"Центральная", CellType::Street, 200, 35, 4},
        {"Парковка", CellType::Parking, 0, 0, 0},
        {"Набережная", CellType::Street, 220, 35, 5},
        {"Шанс", CellType::Chance, 0, 0, 0},
        {"Театральная", CellType::Street, 220, 35, 5},
        {"Проспект Мира", CellType::Street, 240, 40, 5},
        {"Вокзал 3", CellType::Station, 200, 25, 0},
        {"Арбат", CellType::Street, 260, 40, 6},
        {"Тверская", CellType::Street, 260, 40, 6},
        {"Водоканал", CellType::Utility, 150, 0, 0},
        {"Кутузовский", CellType::Street, 280, 45, 6},
        {"Иди в тюрьму", CellType::GoToJail, 0, 0, 0},
        {"Рублёвка", CellType::Street, 300, 50, 7},
        {"Пушкинская", CellType::Street, 300, 50, 7},
        {"Шанс", CellType::Chance, 0, 0, 0},
        {"Красная площадь", CellType::Street, 320, 55, 7},
        {"Вокзал 4", CellType::Station, 200, 25, 0},
        {"Шанс", CellType::Chance, 0, 0, 0},
        {"Кремлёвская", CellType::Street, 350, 60, 8},
        {"Роскошный налог", CellType::Tax, 0, 100, 0},
        {"Золотая миля", CellType::Street, 400, 75, 8}
    };

    // Безопасное приведение double -> int: без UB при NaN, отрицательных и переполнении
    static int safeCast(double value) {
        if (value != value) return 0;
        if (value < 0) return 0;
        if (value > INT_MAX) return INT_MAX;
        return static_cast<int>(value);
    }

    Cell& getCell(int index) {
        int size = static_cast<int>(cells.size());
        int safeIndex = ((index % size) + size) % size;
        return cells[safeIndex];
    }

    // const-версия: для отрисовки поля, где доска только читается
    const Cell& getCell(int index) const {
        int size = static_cast<int>(cells.size());
        int safeIndex = ((index % size) + size) % size;
        return cells[safeIndex];
    }

    int calcRent(const Cell& cell, double multiplier,
                 int stations = 0, int dice = 0, int utilities = 0) {
        if (cell.type == CellType::Street)
            return safeCast(cell.rent * multiplier);

        if (cell.type == CellType::Station) {
            int rents[4] = {25, 50, 100, 200};
            if (stations >= 1 && stations <= 4)
                return safeCast(rents[stations - 1] * multiplier);
        }

        if (cell.type == CellType::Utility) {
            int factor = 4;
            if (utilities == 2) factor = 10;
            return safeCast(dice * factor * multiplier);
        }

        if (cell.type == CellType::Tax)
            return cell.rent;

        return 0;
    }

    int calcPrice(const Cell& cell, double multiplier) {
        return safeCast(cell.price * multiplier);
    }
};
