#pragma once
#include <string>
#include <vector>

struct Player {
    std::string name;
    int money = 1500;
    int position = 0;
    std::vector<int> properties;

    bool inJail = false;
    int jailTurns = 0;
    int doublesCount = 0;

    bool bankrupt = false;

    bool insured = false;
    bool shielded = false;

    Player() = default;
    Player(std::string n, int startMoney) : name(std::move(n)), money(startMoney) {}

    bool canAfford(int amount) const { return money >= amount; }
};
