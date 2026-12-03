#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <clocale>  // setlocale: на MSVC без этого заголовка не компилируется
#ifdef _WIN32
#include <windows.h>  // SetConsoleOutputCP: кириллица в консоли Windows
#endif
#include "board.h"
#include "display.h"

using namespace std;

struct Player {
    string name;
    int money = 1500;
    int position = 0;
    bool bankrupt = false;
    bool insurance = false;
};

// Список игроков в виде, нужном отрисовке
vector<view::PlayerView> toViews(vector<Player>& players) {
    vector<view::PlayerView> views;
    for (int i = 0; i < static_cast<int>(players.size()); i++) {
        view::PlayerView v;
        v.name = players[i].name;
        v.position = players[i].position;
        v.bankrupt = players[i].bankrupt;
        views.push_back(v);
    }
    return views;
}

string events[8] = {
    "Кризис", "Бум", "Забастовка", "Инфляция",
    "Налоговая проверка", "Туристический сезон", "Стройка", "Тишина"
};

string eventText[8] = {
    "Рента уменьшается в 2 раза.",
    "Рента увеличивается в 2 раза.",
    "Одна цветовая группа не приносит ренту.",
    "Налоги и цены увеличиваются на 30%.",
    "Самый богатый игрок платит 20% своих денег.",
    "Вокзалы и коммунальные предприятия дают ренту в 3 раза больше.",
    "Улицы одной группы стоят в 2 раза дороже.",
    "Обычные правила."
};

void showStatus(vector<Player>& players, Board& board) {
    cout << "\nСТАТУС ИГРОКОВ\n";
    for (int i = 0; i < static_cast<int>(players.size()); i++) {
        cout << players[i].name << ": деньги = " << players[i].money
             << ", позиция = " << board.getCell(players[i].position).name
             << "\nИмущество: ";

        bool found = false;
        for (int j = 0; j < static_cast<int>(board.cells.size()); j++) {

            if (board.cells[j].owner == i) {
                cout << board.cells[j].name << ", ";
                found = true;
            }
        }
        if (!found) cout << "нет";
        cout << "\n";
    }
}

void showBoard(Board& board) {
    cout << "\nСПИСОК КЛЕТОК\n";
    for (int i = 0; i < static_cast<int>(board.cells.size()); i++) {
        cout << i << ". " << board.cells[i].name
             << " | цена: " << board.cells[i].price
             << " | рента: " << board.cells[i].rent << "\n";
    }
}

// Квадратная схема поля + где стоят игроки
void showField(Board& board, vector<Player>& players, int turn, int round,
               int currentEvent, int eventRounds) {
    view::drawBoard(board, toViews(players), turn, round, 20,
                    currentEvent, eventRounds,
                    currentEvent >= 0 ? events[currentEvent] : "");
    view::drawPosition(board, toViews(players), players[turn].position, turn);
}

void saveGame(vector<Player>& players, Board& board, int turn, int round,
              int currentEvent, int eventRounds) {
    ofstream file("save.txt");
    if (!file) {
        cout << "Не удалось сохранить игру.\n";
        return;
    }

    file << players.size() << " " << turn << " " << round << " "
         << currentEvent << " " << eventRounds << "\n";

    for (int i = 0; i < static_cast<int>(players.size()); i++) {
        file << players[i].name << "\n"
             << players[i].money << " " << players[i].position << " "
             << players[i].bankrupt << " " << players[i].insurance << "\n";
    }

    for (int i = 0; i < static_cast<int>(board.cells.size()); i++)
        file << board.cells[i].owner << " ";

    cout << "Игра сохранена в save.txt\n";
}

bool loadGame(vector<Player>& players, Board& board, int& turn, int& round,
              int& currentEvent, int& eventRounds) {
    ifstream file("save.txt");
    if (!file) return false;

    int count;
    file >> count >> turn >> round >> currentEvent >> eventRounds;
    if (count < 2 || count > 4) return false;

    players.resize(count);
    for (int i = 0; i < count; i++) {
        file.ignore();
        getline(file, players[i].name);
        file >> players[i].money >> players[i].position
             >> players[i].bankrupt >> players[i].insurance;
    }

    for (int i = 0; i < static_cast<int>(board.cells.size()); i++)
        file >> board.cells[i].owner;

    return !file.fail();
}

int main() {
#ifdef _WIN32
    // Консоль Windows по умолчанию не UTF-8: переключаем в кодировку исходников,
    // иначе вместо русского текста будут кракозябры.
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    setlocale(LC_ALL, "");
    srand(static_cast<unsigned int>(time(nullptr)));

    Board board;
    vector<Player> players;

    int turn = 0;
    int round = 1;
    int currentEvent = -1;
    int eventRounds = 0;

    cout << "ГОРОДСКАЯ ИГРА\n";
    cout << "1. Новая игра\n2. Загрузить игру\n";
    int choice;
    cin >> choice;
    if (!cin) { cin.clear(); cin.ignore(10000, '\n'); choice = 1; }
    cin.ignore();

    if (choice == 2 && loadGame(players, board, turn, round,
                                currentEvent, eventRounds)) {
        cout << "Сохранение загружено.\n";
    } else {
        int count;
        do {
            cout << "Количество игроков (2-4): ";
            cin >> count;
            if (!cin) { cin.clear(); cin.ignore(10000, '\n'); count = 0; continue; }
            cin.ignore(10000, '\n');
        } while (count < 2 || count > 4);


        for (int i = 0; i < count; i++) {
            Player p;
            cout << "Имя игрока " << i + 1 << ": ";
            getline(cin, p.name);
            if (p.name.empty()) p.name = "Игрок " + to_string(i + 1);
            players.push_back(p);
        }
    }

    bool game = true;

    while (game && round <= 20) {
        if (turn >= static_cast<int>(players.size())) turn = 0;

        if (turn == 0 && round > 1 && eventRounds > 0) {
            eventRounds--;
            if (eventRounds == 0) {
                currentEvent = -1;
                cout << "Событие закончилось.\n";
            }
        }

        if (turn == 0 && round % 5 == 0 && eventRounds == 0) {
            currentEvent = rand() % 8;
            eventRounds = 3;
            cout << "\nСОБЫТИЕ: " << events[currentEvent] << "\n";
            cout << eventText[currentEvent] << "\n";

            if (currentEvent == 4) {
                int richest = 0;
                for (int i = 1; i < static_cast<int>(players.size()); i++) {
                    if (players[i].money > players[richest].money)
                        richest = i;
                }
                int tax = players[richest].money / 5;
                players[richest].money -= tax;
                cout << players[richest].name << " заплатил налог " << tax << "\n";
            }
        }

        int alive = 0;
        for (int i = 0; i < static_cast<int>(players.size()); i++)
            if (!players[i].bankrupt) alive++;

        if (alive <= 1) break;

        Player& p = players[turn];

        if (p.bankrupt) {
            turn++;
            if (turn == 0) round++;
            continue;
        }

        cout << "\nРаунд " << round << " из 20\n";
        cout << "Ход игрока: " << p.name << "\n";
        cout << "Деньги: " << p.money << "\n";
        if (currentEvent != -1)
            cout << "Событие: " << events[currentEvent]
                 << " (осталось кругов: " << eventRounds << ")\n";

        cout << "\nКоманды: 1-бросить, 2-статус, 3-поле, "
             << "4-сохранить, 5-помощь, 6-выход, 7-клетки\n";
        int command;
        cin >> command;
        if (!cin) { cin.clear(); cin.ignore(10000, '\n'); command = 0; }

        if (command == 2) {
            showStatus(players, board);
            continue;
        }
        if (command == 3) {
            showField(board, players, turn, round, currentEvent, eventRounds);
            continue;
        }
        if (command == 4) {
            saveGame(players, board, turn, round, currentEvent, eventRounds);
            continue;
        }
        if (command == 5) {
            cout << "Бросьте кубики, чтобы походить. На свободной улице "
                 << "можно купить её. Страховка стоит 100.\n"
                 << "Команда 3 показывает схему поля и вашу клетку, "
                 << "команда 7 - список клеток с ценами.\n";
            continue;
        }
        if (command == 7) {
            showBoard(board);
            continue;
        }
        if (command == 6) {
            saveGame(players, board, turn, round, currentEvent, eventRounds);
            game = false;
            break;
        }
        if (command != 1) {
            cout << "Такой команды нет.\n";
            cin.clear();
            cin.ignore(10000, '\n');
            continue;
        }

        if (!p.insurance && p.money >= 100) {
            cout << "Купить страховку за 100? (1-да, 0-нет): ";
            int answer;
            cin >> answer;
            if (!cin) { cin.clear(); cin.ignore(10000, '\n'); answer = 0; }
            if (answer == 1) {
                p.money -= 100;
                p.insurance = true;
            }
        }

        int dice1 = rand() % 6 + 1;
        int dice2 = rand() % 6 + 1;
        int dice = dice1 + dice2;
        cout << "Кубики: " << dice1 << " и " << dice2 << "\n";

        int oldPosition = p.position;
        p.position = (p.position + dice) % board.cells.size();

        if (p.position < oldPosition) {
            p.money += 200;
            cout << "Вы прошли старт и получили 200.\n";
        }

        Cell& cell = board.getCell(p.position);
        cout << "Вы попали на: " << cell.name << "\n";

        if (cell.type == CellType::GoToJail) {
            p.position = 10;
            cout << "Вы отправились в тюрьму.\n";
        } else if (cell.type == CellType::Tax) {
            int tax = cell.rent;
            if (currentEvent == 3) tax = tax * 1.3;
            if (p.insurance && currentEvent == 3) {
                p.insurance = false;
                cout << "Страховка защитила от повышения налога.\n";
            } else {
                p.money -= tax;
                cout << "Вы заплатили налог: " << tax << "\n";
            }
        } else if (cell.type == CellType::Street ||
                   cell.type == CellType::Station ||
                   cell.type == CellType::Utility) {
            if (cell.owner == -1) {
                int price = cell.price;
                if (currentEvent == 3) price = price * 1.3;
                if (currentEvent == 6) price = price * 2;

                cout << "Купить клетку за " << price << "? (1-да, 0-нет): ";
                int answer;
                cin >> answer;
                if (!cin) { cin.clear(); cin.ignore(10000, '\n'); answer = 0; }
                if (answer == 1 && p.money >= price) {
                    p.money -= price;
                    cell.owner = turn;
                    cout << "Клетка куплена.\n";
                } else {
                    cout << "Покупка не выполнена.\n";
                }
            } else if (cell.owner != turn) {
                int owner = cell.owner;
                int rent = cell.rent;

                if (currentEvent == 0) rent = rent / 2;
                if (currentEvent == 1) rent = rent * 2;
                if (currentEvent == 2 && cell.group == 1) rent = 0;
                if (currentEvent == 5 &&
                    (cell.type == CellType::Station || cell.type == CellType::Utility))
                    rent = rent * 3;

                if (p.insurance && rent < cell.rent) {
                    p.insurance = false;
                    cout << "Страховка защитила от события.\n";
                } else {
                    if (rent > p.money) rent = p.money;
                    p.money -= rent;
                    players[owner].money += rent;
                    cout << "Вы заплатили ренту: " << rent << "\n";
                }
            }
        }

        if (p.money <= 0) {
            p.bankrupt = true;
            cout << p.name << " стал банкротом.\n";
            for (int i = 0; i < static_cast<int>(board.cells.size()); i++)
                if (board.cells[i].owner == turn) board.cells[i].owner = -1;
        }

        // Куда попал игрок: видно свою клетку, соседей и остальных на поле
        cout << "\n";
        view::drawPosition(board, toViews(players), players[turn].position, turn);

        turn++;
        if (turn == static_cast<int>(players.size())) {
            turn = 0;
            round++;
        }
    }

    cout << "\nИГРА ОКОНЧЕНА\n";
    showStatus(players, board);

    int winner = -1;
    for (int i = 0; i < static_cast<int>(players.size()); i++) {
        if (!players[i].bankrupt &&
            (winner == -1 || players[i].money > players[winner].money))
            winner = i;
    }

    if (winner != -1)
        cout << "Победитель: " << players[winner].name << "\n";
    else
        cout << "Победителя нет.\n";

    return 0;
}
