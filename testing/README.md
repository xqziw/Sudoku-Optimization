# Тесты и замеры

В папке лежат две консольные программы и CSV с результатами.

## benchmark.c

Проверяет корректность и измеряет время. Не требует raylib.

Проверки `--check`:

- три фиксированных поля EASY, MEDIUM и HARD с единственным решением;
- некорректное поле с повторяющейся цифрой;
- три сгенерированные головоломки с проверкой единственности.

Замеры `--bench`:

- `solve` и `count` — по 20 повторов на каждое поле;
- `generate` — по 3 повтора;
- для генерации используется фиксированное начальное значение `srand`, одинаковое для сравниваемых версий;
- CSV разделён точкой с запятой, чтобы открываться в Excel с русской локалью.

Колонки:

```text
phase;case;empty_cells;mean_ms;recursive_calls;success
```

- `phase` — `solve`, `count` или `generate`;
- `case` — `EASY`, `MEDIUM` или `HARD`;
- `empty_cells` — число пустых клеток;
- `mean_ms` — среднее время одной операции в миллисекундах;
- `recursive_calls` — число рекурсивных вызовов, для генерации `-`;
- `success` — `1`, если проверка прошла.

## generator_seed_study.c

Запускает генератор на разных начальных значениях `srand`. По умолчанию 30 значений на каждую сложность, можно передать число от 1 до 100. В работе использовалось 20.

Колонки:

```text
case;seed;empty_cells;time_ms;success
```

В stderr программа выводит среднее, медиану, минимум, максимум и число успешных запусков. Для каждой сложности проверяется допустимое число пустых клеток и единственность решения.

## Сборка

GCC:

```bash
gcc -O2 -Wall -Wextra -I optimized-version/SudokuSD testing/benchmark.c optimized-version/SudokuSD/board.c optimized-version/SudokuSD/solver.c optimized-version/SudokuSD/generator.c optimized-version/SudokuSD/logger.c -o benchmark.exe
gcc -O2 -Wall -Wextra -I optimized-version/SudokuSD testing/generator_seed_study.c optimized-version/SudokuSD/board.c optimized-version/SudokuSD/solver.c optimized-version/SudokuSD/generator.c optimized-version/SudokuSD/logger.c -o gen_current.exe
```

MSVC:

```bat
cl /nologo /O2 /W3 /I optimized-version\SudokuSD testing\benchmark.c optimized-version\SudokuSD\board.c optimized-version\SudokuSD\solver.c optimized-version\SudokuSD\generator.c optimized-version\SudokuSD\logger.c /Fe:benchmark.exe
```

Запуск:

```bash
./benchmark.exe --check
./benchmark.exe --bench
./gen_current.exe 20
```

## Файлы результатов

| Файлы | Этап |
|---|---|
| `baseline_corrected_1..3.csv` | исходная версия |
| `mrv_run1..3.csv` | после MRV |
| `direct_fill_run1..3.csv` | после прямого заполнения |
| `generator_before_multi.csv`, `generator_after_multi.csv` | генерация до и после №2 на 20 сидах |
| `bitmask_run1..3.csv` | после битовых масок |
| `direct_fill_local_run1..3.csv` | версия №2, переизмеренная перед №3 |
| `generator_before_bitmask_multi.csv`, `generator_bitmask_multi.csv` | генерация до и после №3 |
| `bitmask_local_run1..3.csv` | версия №3, переизмеренная перед №4 |
| `empty_list_run1..3.csv` | после списка пустых клеток |
| `generator_before_empty_list_multi.csv`, `generator_empty_list_multi.csv` | генерация до и после №4 |
| `empty_list_local_run1..3.csv` | версия №4, переизмеренная перед №5 |
| `candidate_bits_run1..3.csv` | после перебора только допустимых цифр |
| `generator_before_candidate_bits_multi.csv`, `generator_candidate_bits_multi.csv` | генерация до и после №5 |

## Как считать результаты

Для одной операции берётся среднее по трём сериям:

```text
mean = (run1 + run2 + run3) / 3
```

Ускорение:

```text
S = T_до / T_после
```

Если `S > 1`, версия стала быстрее; если `S < 1` — медленнее. Замедление тоже нужно указывать, а не скрывать.

Абсолютные значения зависят от ПК, компилятора и состояния процессора. В отчёте этапы 1–2 измерены в MSVC на одном ПК, этапы 3–5 — в GCC 16.2.0 на другом. Для честного сравнения предыдущая версия перед каждым этапом переизмерялась на том же ПК. Поэтому сравнивать нужно строки внутри одной серии, а не миллисекунды между разными сериями.
