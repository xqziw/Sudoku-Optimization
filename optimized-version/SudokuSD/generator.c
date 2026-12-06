#include "generator.h"
#include "solver.h"
#include "logger.h"

#include <stdlib.h>
#include <time.h>

#define MAX_GENERATION_ATTEMPTS 10

void generator_init_rng(void)
{
    srand((unsigned int)time(NULL));
}


static void shuffle_array(int *arr, int n)
{
    for (int i = n - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        int tmp = arr[i];
        arr[i] = arr[j];
        arr[j] = tmp;
    }
}


static void build_grouped_permutation(int order[BOARD_SIZE])
{
    int groups[BOX_SIZE];
    for (int i = 0; i < BOX_SIZE; i++) {
        groups[i] = i;
    }
    shuffle_array(groups, BOX_SIZE);

    for (int group = 0; group < BOX_SIZE; group++) {
        int within[BOX_SIZE];
        for (int i = 0; i < BOX_SIZE; i++) {
            within[i] = i;
        }
        shuffle_array(within, BOX_SIZE);

        for (int i = 0; i < BOX_SIZE; i++) {
            order[group * BOX_SIZE + i] =
                groups[group] * BOX_SIZE + within[i];
        }
    }
}


static bool generate_full_board(Board *b)
{
    int digits[BOARD_SIZE];
    int rows[BOARD_SIZE];
    int cols[BOARD_SIZE];

    for (int i = 0; i < BOARD_SIZE; i++) {
        digits[i] = i + 1;
    }
    shuffle_array(digits, BOARD_SIZE);
    build_grouped_permutation(rows);
    build_grouped_permutation(cols);

    int transpose = rand() % 2;

    board_clear(b);
    for (int r = 0; r < BOARD_SIZE; r++) {
        for (int c = 0; c < BOARD_SIZE; c++) {
            int template_row = transpose ? cols[c] : rows[r];
            int template_col = transpose ? rows[r] : cols[c];
            int template_index =
                (template_row * BOX_SIZE + template_row / BOX_SIZE + template_col)
                % BOARD_SIZE;
            board_set_value(b, r, c, digits[template_index]);
        }
    }
    return true;
}


static int remove_cells_uniquely(Board *b, int target_empty)
{
    int positions[BOARD_CELLS];
    for (int i = 0; i < BOARD_CELLS; i++) {
        positions[i] = i;
    }
    shuffle_array(positions, BOARD_CELLS);

    int removed = 0;

    for (int i = 0; i < BOARD_CELLS && removed < target_empty; i++) {
        int row = positions[i] / BOARD_SIZE;
        int col = positions[i] % BOARD_SIZE;

        int saved = board_get_value(b, row, col);
        if (saved == 0) {
            continue;  
        }

        board_clear_cell(b, row, col);

      
        int sols = solver_count_solutions(b, 2);

        if (sols == 1) {
       
            removed++;
        } else {
            
            board_set_value(b, row, col, saved);
        }
    }

    return removed;
}


static void mark_fixed_cells(Board *b)
{
    for (int r = 0; r < BOARD_SIZE; r++) {
        for (int c = 0; c < BOARD_SIZE; c++) {
            if (board_get_value(b, r, c) != 0) {
                b->cells[r][c].is_fixed = true;
            } else {
                b->cells[r][c].is_fixed = false;
            }
        }
    }
}

bool generator_make(Board *puzzle, Board *solution, Difficulty diff)
{
    int target_empty = DIFFICULTY_EMPTY_CELLS[diff];

    log_msg("GEN", "Старт генерации: сложность=%s, цель пустых клеток=%d",
            difficulty_name(diff), target_empty);

    for (int attempt = 1; attempt <= MAX_GENERATION_ATTEMPTS; attempt++) {
        clock_t t_start = clock();


        Board full;
        if (!generate_full_board(&full)) {
    
            log_msg("GEN", "Попытка %d: не удалось заполнить полную доску",
                    attempt);
            continue;
        }

        clock_t t_full = clock();
        long ms_full = (long)((t_full - t_start) * 1000 / CLOCKS_PER_SEC);
        log_msg("GEN", "Попытка %d: полная доска готова за %ld мс",
                attempt, ms_full);


        Board work;
        board_copy(&work, &full);


        int removed = remove_cells_uniquely(&work, target_empty);

        clock_t t_end = clock();
        long ms_total = (long)((t_end - t_start) * 1000 / CLOCKS_PER_SEC);

        log_msg("GEN", "Попытка %d: удалено %d клеток из %d целевых, время %ld мс",
                attempt, removed, target_empty, ms_total);

        int min_acceptable = (target_empty * 9) / 10;
        if (removed >= min_acceptable) {
            mark_fixed_cells(&work);
            board_copy(puzzle, &work);
            board_copy(solution, &full);

            int final_check = solver_count_solutions(puzzle, 2);
            log_msg("GEN", "Контроль уникальности: найдено решений=%d",
                    final_check);

            log_msg("GEN", "Генерация успешна за %ld мс, пустых клеток: %d",
                    ms_total, removed);
            return true;
        }

        log_msg("GEN", "Попытка %d не достигла минимума (%d из %d), перезапуск",
                attempt, removed, min_acceptable);
    }

    log_msg("GEN", "ОШИБКА: исчерпан лимит попыток (%d)",
            MAX_GENERATION_ATTEMPTS);
    return false;
}
