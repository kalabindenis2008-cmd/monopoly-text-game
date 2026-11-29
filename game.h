#pragma once
#include <algorithm>
#include <random>
#include <string>
#include <utility>
#include <vector>

#include "board.h"
#include "event.h"
#include "player.h"

struct TurnResult {
    bool rolled = false;
    int die1 = 0;
    int die2 = 0;
    bool doubles = false;
    bool canBuy = false;
    int buyPrice = 0;
};

class Game {
public:
    static constexpr int kInsuranceCost = 100;
    static constexpr int kJailFine = 50;
    static constexpr int kMaxJailTurns = 3;

    Game(const std::vector<std::string>& names, int maxRounds = 20, int startMoney = 1500,
         unsigned seed = std::random_device{}())
        : events_(5, 3, seed + 1), rng_(seed), maxRounds_(maxRounds) {
        for (const auto& n : names) players_.emplace_back(n, startMoney);
        startRound();
    }

    TurnResult rollAndMove() {
        TurnResult r;
        if (isOver() || hasRolled_) return r;
        hasRolled_ = true;
        r.rolled = true;

        Player& p = cur();
        std::uniform_int_distribution<int> d6(1, 6);
        r.die1 = d6(rng_);
        r.die2 = d6(rng_);
        r.doubles = (r.die1 == r.die2);
        lastRoll_ = r.die1 + r.die2;
        log(p.name + " бросает кубики: " + std::to_string(r.die1) + " и " + std::to_string(r.die2));

        if (p.inJail) {
            if (r.doubles) {
                log(p.name + " выбросил дубль и выходит из тюрьмы");
                p.inJail = false;
                p.jailTurns = 0;
                r.doubles = false;
            } else {
                ++p.jailTurns;
                if (p.jailTurns < kMaxJailTurns) {
                    log(p.name + " остаётся в тюрьме (" + std::to_string(p.jailTurns) + "/" +
                        std::to_string(kMaxJailTurns) + ")");
                    return r;
                }
                log(p.name + " платит штраф " + std::to_string(kJailFine) + " и выходит из тюрьмы");
                p.inJail = false;
                p.jailTurns = 0;
                pay(curIdx_, kJailFine, -1);
                if (p.bankrupt) return r;
            }
        } else if (r.doubles) {
            if (++p.doublesCount >= 3) {
                log(p.name + " выбросил три дубля подряд!");
                sendToJail(p);
                return r;
            }
            extraTurn_ = true;
        }

        move(p, r.die1 + r.die2);
        applyCell(p, r);
        return r;
    }

    bool buyCurrent() {
        if (isOver() || !hasRolled_) return false;
        Player& p = cur();
        Cell& c = board_.getCell(p.position);
        if (!isBuyable(c) || c.owner != -1) return false;

        int price = board_.calcPrice(c, events_.priceMultiplier(c, p.shielded));
        if (!p.canAfford(price)) {
            log(p.name + ": не хватает денег на покупку (" + std::to_string(price) + ")");
            return false;
        }
        p.money -= price;
        c.owner = curIdx_;
        p.properties.push_back(p.position);
        log(p.name + " покупает \"" + c.name + "\" за " + std::to_string(price));
        return true;
    }

    bool buyInsurance() {
        if (isOver()) return false;
        Player& p = cur();
        if (p.insured) {
            log(p.name + ": страховка уже куплена");
            return false;
        }
        if (!p.canAfford(kInsuranceCost)) {
            log(p.name + ": не хватает денег на страховку");
            return false;
        }
        p.money -= kInsuranceCost;
        p.insured = true;
        log(p.name + " покупает страховку за " + std::to_string(kInsuranceCost));
        return true;
    }

    void endTurn() {
        if (isOver()) return;
        hasRolled_ = false;
        Player& p = cur();

        if (extraTurn_ && !p.bankrupt && !p.inJail) {
            extraTurn_ = false;
            log(p.name + " ходит ещё раз (дубль)");
            return;
        }
        extraTurn_ = false;
        p.doublesCount = 0;

        if (activeCount() <= 1) return;

        bool wrapped = false;
        do {
            if (++curIdx_ >= static_cast<int>(players_.size())) {
                curIdx_ = 0;
                wrapped = true;
            }
        } while (players_[curIdx_].bankrupt);

        if (wrapped) {
            ++round_;
            if (round_ > maxRounds_) {
                over_ = true;
                log("Игра окончена: прошло " + std::to_string(maxRounds_) + " кругов");
                return;
            }
            startRound();
        }
    }

    bool isOver() const { return over_ || activeCount() <= 1; }

    int winner() const {
        int best = -1;
        for (int i = 0; i < static_cast<int>(players_.size()); ++i) {
            if (players_[i].bankrupt) continue;
            if (best == -1 || netWorth(i) > netWorth(best)) best = i;
        }
        return best;
    }

    int netWorth(int idx) const {
        const Player& p = players_[idx];
        int total = p.money;
        for (int cellIdx : p.properties) total += board_.cells[cellIdx].price;
        return total;
    }

    int activeCount() const {
        int n = 0;
        for (const auto& p : players_) if (!p.bankrupt) ++n;
        return n;
    }

    const std::vector<Player>& players() const { return players_; }
    const Player& currentPlayer() const { return players_[curIdx_]; }
    int currentIndex() const { return curIdx_; }
    int round() const { return round_; }
    int maxRounds() const { return maxRounds_; }
    bool hasRolled() const { return hasRolled_; }
    const Board& board() const { return board_; }
    const EventManager& events() const { return events_; }

    std::vector<std::string> takeLog() {
        std::vector<std::string> out;
        out.swap(log_);
        return out;
    }

private:
    Player& cur() { return players_[curIdx_]; }
    void log(const std::string& s) { log_.push_back(s); }

    static bool isBuyable(const Cell& c) {
        return c.type == CellType::Street || c.type == CellType::Station || c.type == CellType::Utility;
    }

    void startRound() {
        EventManager::Update u = events_.advanceRound(round_);
        if (u.ended) {
            for (auto& p : players_) p.shielded = false;
            log("Событие закончилось: " + EventManager::title(u.endedEvent));
        }
        if (u.started) {
            log("=== " + events_.activeBanner() + " ===");
            applyEventStart(u.startedEvent);
        }
        if (u.forecastCreated) log(events_.forecastBanner());
    }

    void applyEventStart(const Event& e) {
        if (EventManager::isNegative(e.type)) {
            for (auto& p : players_) {
                if (!p.bankrupt && p.insured) {
                    p.insured = false;
                    p.shielded = true;
                    log(p.name + ": страховка сработала, защита от этого события");
                }
            }
        }
        if (e.type == EventType::TaxAudit) {
            int richest = -1;
            for (int i = 0; i < static_cast<int>(players_.size()); ++i) {
                if (players_[i].bankrupt) continue;
                if (richest == -1 || players_[i].money > players_[richest].money) richest = i;
            }
            if (richest == -1) return;
            Player& p = players_[richest];
            if (p.shielded) {
                log(p.name + " богаче всех, но защищён страховкой от проверки");
            } else {
                int tax = p.money * 20 / 100;
                log(p.name + " богаче всех и платит налог " + std::to_string(tax));
                pay(richest, tax, -1);
            }
        }
    }

    void move(Player& p, int steps) {
        int n = static_cast<int>(board_.cells.size());
        int newPos = p.position + steps;
        if (newPos >= n) {
            int bonus = board_.cells[0].rent;
            p.money += bonus;
            log(p.name + " проходит \"Старт\" и получает " + std::to_string(bonus));
        }
        p.position = newPos % n;
        log(p.name + " попадает на \"" + board_.getCell(p.position).name + "\"");
    }

    void sendToJail(Player& p) {
        p.position = 10;
        p.inJail = true;
        p.jailTurns = 0;
        p.doublesCount = 0;
        extraTurn_ = false;
        log(p.name + " отправляется в тюрьму");
    }

    void applyCell(Player& p, TurnResult& r) {
        Cell& c = board_.getCell(p.position);
        switch (c.type) {
            case CellType::Street:
            case CellType::Station:
            case CellType::Utility:
                if (c.owner == -1) {
                    r.canBuy = true;
                    r.buyPrice = board_.calcPrice(c, events_.priceMultiplier(c, p.shielded));
                    log("\"" + c.name + "\" свободна, цена " + std::to_string(r.buyPrice));
                } else if (c.owner != curIdx_) {
                    payRent(p, c);
                }
                break;

            case CellType::Tax: {
                int tax = static_cast<int>(board_.calcRent(c, 1.0) * events_.taxMultiplier(p.shielded));
                log(p.name + " платит налог " + std::to_string(tax));
                pay(curIdx_, tax, -1);
                break;
            }
            case CellType::Chance:
                drawChance(p);
                break;
            case CellType::GoToJail:
                sendToJail(p);
                break;
            default:
                break;
        }
    }

    void payRent(Player& p, const Cell& c) {
        int ownerIdx = c.owner;
        const Player& owner = players_[ownerIdx];

        int stations = 0, utilities = 0;
        for (int idx : owner.properties) {
            CellType t = board_.cells[idx].type;
            if (t == CellType::Station) ++stations;
            if (t == CellType::Utility) ++utilities;
        }
        double mult = events_.rentMultiplier(c, owner.shielded);
        int rent = board_.calcRent(c, mult, stations, lastRoll_, utilities);

        if (rent <= 0) {
            log(owner.name + " не получает ренту за \"" + c.name + "\" (событие)");
            return;
        }
        log(p.name + " платит ренту " + std::to_string(rent) + " игроку " + owner.name);
        pay(curIdx_, rent, ownerIdx);
    }

    void drawChance(Player& p) {
        static const std::pair<const char*, int> cards[] = {
            {"находит клад", 150}, {"выигрывает в лотерею", 50},
            {"платит штраф за парковку", -50}, {"оплачивает ремонт", -100},
        };
        const auto& card = cards[std::uniform_int_distribution<int>(0, 3)(rng_)];
        if (card.second > 0) {
            p.money += card.second;
            log(p.name + " " + card.first + ": +" + std::to_string(card.second));
        } else {
            log(p.name + " " + card.first + ": " + std::to_string(card.second));
            pay(curIdx_, -card.second, -1);
        }
    }

    void pay(int payerIdx, int amount, int creditorIdx) {
        Player& payer = players_[payerIdx];
        if (amount <= 0) return;
        if (payer.money >= amount) {
            payer.money -= amount;
            if (creditorIdx >= 0) players_[creditorIdx].money += amount;
            return;
        }
        if (creditorIdx >= 0) players_[creditorIdx].money += payer.money;
        payer.money = 0;
        payer.bankrupt = true;
        for (int idx : payer.properties) board_.cells[idx].owner = -1;
        payer.properties.clear();
        log(payer.name + " банкрот!");
    }

    Board board_;
    EventManager events_;
    std::vector<Player> players_;
    std::mt19937 rng_;

    int curIdx_ = 0;
    int round_ = 1;
    int maxRounds_;
    int lastRoll_ = 0;
    bool hasRolled_ = false;
    bool extraTurn_ = false;
    bool over_ = false;

    std::vector<std::string> log_;
};
