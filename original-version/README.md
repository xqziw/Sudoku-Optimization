# Исходная версия

В папке `SudokuSD` лежат 17 исходных файлов `.c` и `.h` без оптимизаций.

## Как устроен код

- `board.c`, `board.h` — игровое поле 9×9, клетки, заметки, проверка допустимости, консистентности и решения.
- `solver.c`, `solver.h` — поиск решения и подсчёт числа решений методом backtracking.
- `generator.c`, `generator.h` — построение полной доски и удаление чисел с проверкой единственности.
- `game.c`, `game.h` — состояние партии, история ходов, таймер, пауза, победа и сдача.
- `ui.c`, `ui.h` — игровой экран, отрисовка поля и ввод.
- `menu.c`, `menu.h` — меню, справка, рекорды и деморежим.
- `records.c`, `records.h` — таблица рекордов в `records.txt`.
- `logger.c`, `logger.h` — запись `sudoku.log`.
- `main.c` — точка входа и главный цикл.

## Особенности исходной версии

- `find_empty_cell` выбирает первую пустую клетку, без MRV.
- `board_is_valid_placement` обходит строку, столбец и блок 3×3.
- `fill_recursive` строит полную доску рекурсивным перебором.
- `remove_cells_uniquely` удаляет числа и после каждого удаления вызывает `solver_count_solutions(b, 2)`.

## Сборка тестов

```bash
gcc -O2 -Wall -Wextra -I original-version/SudokuSD testing/benchmark.c original-version/SudokuSD/board.c original-version/SudokuSD/solver.c original-version/SudokuSD/generator.c original-version/SudokuSD/logger.c -o benchmark_original.exe
./benchmark_original.exe --check
```

Для GUI нужны Visual Studio 2022, raylib и файлы проекта `.sln/.vcxproj`. В репозитории их нет.

Эта же версия доступна в ветке `original-version`.
