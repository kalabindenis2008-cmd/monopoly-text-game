#pragma once
#include <random>
#include <string>
#include "cell.h"

enum class EventType {
    Crisis,
    Boom,
    Blockade,
    Inflation,
    TaxAudit,
    Tourism,
    Construction,
    Calm
};

struct Event {
    EventType type = EventType::Calm;
    int targetGroup = -1;
    int startRound = 0;
    int endRound = 0;
};

class EventManager {
public:
    static constexpr int kGroupCount = 8;

    struct Update {
        bool ended = false;
        Event endedEvent;
        bool started = false;
        Event startedEvent;
        bool forecastCreated = false;
        Event forecastEvent;
    };

    explicit EventManager(int interval = 5, int duration = 3,
                          unsigned seed = std::random_device{}())
        : interval_(interval), duration_(duration), rng_(seed) {}

    Update advanceRound(int round) {
        Update u;

        if (hasActive_ && round > active_.endRound) {
            u.ended = true;
            u.endedEvent = active_;
            hasActive_ = false;
        }
        if (hasForecast_ && round >= forecast_.startRound) {
            active_ = forecast_;
            hasActive_ = true;
            hasForecast_ = false;
            u.started = true;
            u.startedEvent = active_;
        }
        if (!hasForecast_ && (round + 1) % interval_ == 0) {
            forecast_ = randomEvent(round + 1);
            hasForecast_ = true;
            u.forecastCreated = true;
            u.forecastEvent = forecast_;
        }
        return u;
    }

    bool hasActive() const { return hasActive_; }
    const Event& active() const { return active_; }
    bool hasForecast() const { return hasForecast_; }
    const Event& forecast() const { return forecast_; }

    static bool isNegative(EventType t) {
        return t == EventType::Crisis || t == EventType::Blockade ||
               t == EventType::Inflation || t == EventType::TaxAudit ||
               t == EventType::Construction;
    }

    double rentMultiplier(const Cell& c, bool ownerProtected = false) const {
        if (!hasActive_) return 1.0;
        switch (active_.type) {
            case EventType::Crisis:
                return ownerProtected ? 1.0 : 0.5;
            case EventType::Boom:
                return 2.0;
            case EventType::Blockade:
                if (!ownerProtected && c.type == CellType::Street && c.group == active_.targetGroup)
                    return 0.0;
                return 1.0;
            case EventType::Tourism:
                if (c.type == CellType::Station || c.type == CellType::Utility) return 3.0;
                return 1.0;
            default:
                return 1.0;
        }
    }

    double priceMultiplier(const Cell& c, bool buyerProtected = false) const {
        if (!hasActive_ || buyerProtected) return 1.0;
        switch (active_.type) {
            case EventType::Inflation:
                return 1.3;
            case EventType::Construction:
                if (c.type == CellType::Street && c.group == active_.targetGroup) return 2.0;
                return 1.0;
            default:
                return 1.0;
        }
    }

    double taxMultiplier(bool payerProtected = false) const {
        if (hasActive_ && !payerProtected && active_.type == EventType::Inflation) return 1.3;
        return 1.0;
    }

    static std::string title(const Event& e) {
        switch (e.type) {
            case EventType::Crisis:       return "КРИЗИС: рента -50%";
            case EventType::Boom:         return "БУМ: рента x2";
            case EventType::Blockade:     return "ЗАБАСТОВКА: группа " + std::to_string(e.targetGroup) + " не приносит ренту";
            case EventType::Inflation:    return "ИНФЛЯЦИЯ: налоги и цены покупки +30%";
            case EventType::TaxAudit:     return "НАЛОГОВАЯ ПРОВЕРКА: самый богатый платит 20% своих денег";
            case EventType::Tourism:      return "ТУРИСТИЧЕСКИЙ СЕЗОН: рента вокзалов и коммунальных x3";
            case EventType::Construction: return "СТРОЙКА: улицы группы " + std::to_string(e.targetGroup) + " стоят вдвое дороже";
            case EventType::Calm:         return "ТИШИНА: обычные правила";
        }
        return "";
    }

    std::string activeBanner() const {
        if (!hasActive_) return "";
        return "НАСТУПИЛО СОБЫТИЕ - " + title(active_) + " (до конца круга " +
               std::to_string(active_.endRound) + ")";
    }

    std::string forecastBanner() const {
        if (!hasForecast_) return "";
        return "ПРЕДСКАЗАНИЕ: со следующего круга - " + title(forecast_);
    }

private:
    Event randomEvent(int startRound) {
        Event e;
        e.type = static_cast<EventType>(std::uniform_int_distribution<int>(0, 7)(rng_));
        if (e.type == EventType::Blockade || e.type == EventType::Construction)
            e.targetGroup = std::uniform_int_distribution<int>(1, kGroupCount)(rng_);
        e.startRound = startRound;
        e.endRound = startRound + duration_ - 1;
        return e;
    }

    int interval_;
    int duration_;
    std::mt19937 rng_;

    Event active_;
    Event forecast_;
    bool hasActive_ = false;
    bool hasForecast_ = false;
};
