# Monopoly

Текстовая «Монополия» на C++17. Кроссплатформенная: macOS, Linux, Windows.

## Как собрать и запустить

### macOS / Linux (g++ или clang++)

```bash
g++ -std=c++17 -o monopoly main.cpp
./monopoly
```

### Windows

**Вариант 1 — MinGW (как в Linux):**

```powershell
g++ -std=c++17 -o monopoly.exe main.cpp
monopoly.exe
```

**Вариант 2 — MSVC (Visual Studio Developer Command Prompt):**

```powershell
cl /utf-8 /EHsc main.cpp
main.exe
```

Флаг `/utf-8` обязателен: исходники в UTF-8, без него MSVC неверно
прочитает русский текст. Кодировка консоли и так ставится самой
программой (`SetConsoleOutputCP`), отдельно `chcp 65001` не нужен.

## Управление

В меню: 1 — новая игра, 2 — загрузить сохранение.
В игре: 1 — бросить кубики, 2 — статус, 3 — поле, 4 — сохранить, 5 — помощь, 6 — выход.
