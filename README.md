# Sudoku Optimization

Курсовая работа по дисциплине «Языки программирования». Тема — оптимизация приложения «Судоку» на языке C. Графический интерфейс построен на raylib.

## Возможности программы

- генерация головоломок 9×9 трёх уровней сложности;
- проверка единственности решения;
- поиск решения методом backtracking с эвристикой MRV;
- интерфейс, заметки, история ходов, пауза, таймер и рекорды;
- журналирование работы генератора и решателя.

## Структура репозитория

| Папка или файл | Что внутри |
|---|---|
| `original-version/SudokuSD` | 17 исходных `.c/.h` без оптимизаций |
| `optimized-version/SudokuSD` | 17 `.c/.h` с пятью оптимизациями |
| `testing` | `benchmark.c`, `generator_seed_study.c` |
| `testing/results` | CSV с замерами по этапам |
| `README.md` | описание проекта |
| `.gitignore` | исключения для сборки и временных файлов |

## Пять оптимизаций

| № | Оптимизация | Тип | Основной файл | Коммит |
|---|---|---|---|---|
| 1 | MRV: выбор клетки с минимальным числом кандидатов | алгоритмическая | `solver.c` | `f25da41` |
| 2 | Прямое построение заполненной доски | алгоритмическая | `generator.c` | `8ec7a3f` |
| 3 | Битовые маски занятых цифр | машинно-независимая | `solver.c` | `2e8f9b7` |
| 4 | Список пустых клеток | машинно-независимая | `solver.c` | `df5897d` |
| 5 | Перебор только допустимых цифр | машинно-независимая | `solver.c` | `b0ce0f5` |

## Что показали замеры

| Этап | Ключевой эффект |
|---|---|
| MRV | подсчёт решений HARD ускорился в 20,86 раза; вызовы 1 082 861 → 4 234 |
| Прямое заполнение | генерация HARD по 20 сидам ускорилась в 1,43 раза; на одном фиксированном сиде HARD была медленнее (0,18×) |
| Битовые маски | решение HARD — 21,60×, подсчёт HARD — 17,02× |
| Список пустых клеток | решение HARD — 1,24×, подсчёт HARD — 1,25× |
| Перебор кандидатов | решение HARD — 1,20×, подсчёт HARD — 1,04× |

Этапы измерялись на разных ПК и компиляторах, поэтому сравнивать нужно эффект внутри строки, а не абсолютные миллисекунды между строками. Подробные таблицы и исходные CSV находятся в `testing/results`.

## Сборка и проверка

Консольные тесты не требуют raylib. Сборка через GCC:

```bash
gcc -O2 -Wall -Wextra -I optimized-version/SudokuSD testing/benchmark.c optimized-version/SudokuSD/board.c optimized-version/SudokuSD/solver.c optimized-version/SudokuSD/generator.c optimized-version/SudokuSD/logger.c -o benchmark.exe
./benchmark.exe --check
./benchmark.exe --bench
```

Сборка через MSVC:

```bat
cl /nologo /O2 /W3 /I optimized-version\SudokuSD testing\benchmark.c optimized-version\SudokuSD\board.c optimized-version\SudokuSD\solver.c optimized-version\SudokuSD\generator.c optimized-version\SudokuSD\logger.c /Fe:benchmark.exe
```

Проверка генератора на 20 начальных значениях:

```bash
gcc -O2 -Wall -Wextra -I optimized-version/SudokuSD testing/generator_seed_study.c optimized-version/SudokuSD/board.c optimized-version/SudokuSD/solver.c optimized-version/SudokuSD/generator.c optimized-version/SudokuSD/logger.c -o gen_current.exe
./gen_current.exe 20
```

## Запуск игры

В репозитории нет `SudokuSD.sln`, `SudokuSD.vcxproj` и библиотеки raylib. Консольные тесты собираются, а для запуска GUI нужно:

1. Установить Visual Studio 2022 с рабочей нагрузкой для C++.
2. Установить raylib.
3. Восстановить файлы проекта Visual Studio и подключить raylib.
4. Положить шрифт `assets/font.ttf`. Без него используется стандартный шрифт raylib, который может не показывать кириллицу.

## Git

- `main` — итоговая версия и история изменений.
- `original-version` — начальная версия программы.

Оптимизации 1–2 выполнил Новиков А.А. (`xqziw`), оптимизации 3–5 — Трифонов М.А. (`inquaserdy`). Каждая оптимизация зафиксирована отдельным коммитом.

Репозиторий: https://github.com/xqziw/Sudoku-Optimization
