#include "solver.h"

static long g_steps = 0;

long solver_get_last_steps(void)
{
    return g_steps;
}

static bool find_empty_cell(const Board *b, int *out_row, int *out_col)
{
    for (int r = 0; r < BOARD_SIZE; r++) {
        for (int c = 0; c < BOARD_SIZE; c++) {
            if (board_get_value(b, r, c) == 0) {
                *out_row = r;
                *out_col = c;
                return true;
            }
        }
    }
    return false;
}

static bool solve_recursive(Board *b)
{
    g_steps++;

    int row, col;
    if (!find_empty_cell(b, &row, &col)) {

        return true;
    }

    for (int v = 1; v <= 9; v++) {
        if (board_is_valid_placement(b, row, col, v)) {
            board_set_value(b, row, col, v);

            if (solve_recursive(b)) {
                return true;
            }

   
            board_clear_cell(b, row, col);
        }
    }

    return false;
}


static void count_recursive(Board *b, int *found, int limit)
{
    g_steps++;


    if (*found >= limit) {
        return;
    }

    int row, col;
    if (!find_empty_cell(b, &row, &col)) {
        (*found)++;
        return;
    }

    for (int v = 1; v <= 9; v++) {
        if (*found >= limit) {
            return;
        }
        if (board_is_valid_placement(b, row, col, v)) {
            board_set_value(b, row, col, v);
            count_recursive(b, found, limit);
            board_clear_cell(b, row, col);
        }
    }
}



SolveResult solver_solve(const Board *in, Board *out)
{
    g_steps = 0;

    if (!board_is_consistent(in)) {
        return SOLVE_INVALID;
    }

    Board work;
    board_copy(&work, in);

    if (solve_recursive(&work)) {
        board_copy(out, &work);
        return SOLVE_OK;
    }

    return SOLVE_NO_SOLUTION;
}

int solver_count_solutions(const Board *in, int limit)
{
    g_steps = 0;

    if (limit <= 0) {
        return 0;
    }
    if (!board_is_consistent(in)) {
        return 0;
    }

    Board work;
    board_copy(&work, in);

    int found = 0;
    count_recursive(&work, &found, limit);
    return found;
}
