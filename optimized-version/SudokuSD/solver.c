#include "solver.h"

#define ALL_DIGITS_MASK 0x1FFu
#define DIGIT_BIT(v)    (1u << ((v) - 1))

static long g_steps = 0;

long solver_get_last_steps(void)
{
    return g_steps;
}

typedef struct {
    Board *board;
    unsigned row_mask[BOARD_SIZE];
    unsigned col_mask[BOARD_SIZE];
    unsigned box_mask[BOARD_SIZE];
} SolverContext;

static int box_index(int row, int col)
{
    return (row / BOX_SIZE) * BOX_SIZE + col / BOX_SIZE;
}

static int count_bits(unsigned mask)
{
    int count = 0;

    while (mask != 0u) {
        mask &= mask - 1u;
        count++;
    }

    return count;
}

static bool context_init(SolverContext *ctx, Board *board)
{
    ctx->board = board;

    for (int i = 0; i < BOARD_SIZE; i++) {
        ctx->row_mask[i] = 0;
        ctx->col_mask[i] = 0;
        ctx->box_mask[i] = 0;
    }

    for (int r = 0; r < BOARD_SIZE; r++) {
        for (int c = 0; c < BOARD_SIZE; c++) {
            int v = board_get_value(board, r, c);
            if (v == 0) {
                continue;
            }

            unsigned bit = DIGIT_BIT(v);
            int box = box_index(r, c);

            if ((ctx->row_mask[r] & bit) != 0 ||
                (ctx->col_mask[c] & bit) != 0 ||
                (ctx->box_mask[box] & bit) != 0) {
                return false;
            }

            ctx->row_mask[r] |= bit;
            ctx->col_mask[c] |= bit;
            ctx->box_mask[box] |= bit;
        }
    }

    return true;
}

static void context_place(SolverContext *ctx, int row, int col, int val)
{
    unsigned bit = DIGIT_BIT(val);
    int box = box_index(row, col);

    ctx->row_mask[row] |= bit;
    ctx->col_mask[col] |= bit;
    ctx->box_mask[box] |= bit;
    board_set_value(ctx->board, row, col, val);
}

static void context_remove(SolverContext *ctx, int row, int col)
{
    int v = board_get_value(ctx->board, row, col);
    if (v == 0) {
        return;
    }

    unsigned bit = DIGIT_BIT(v);
    int box = box_index(row, col);

    ctx->row_mask[row] &= ~bit;
    ctx->col_mask[col] &= ~bit;
    ctx->box_mask[box] &= ~bit;
    board_clear_cell(ctx->board, row, col);
}

static int find_mrv_cell(const SolverContext *ctx, int *out_row, int *out_col)
{
    int best_count = BOARD_SIZE + 1;
    int best_row = -1;
    int best_col = -1;

    for (int r = 0; r < BOARD_SIZE; r++) {
        for (int c = 0; c < BOARD_SIZE; c++) {
            if (board_get_value(ctx->board, r, c) != 0) {
                continue;
            }

            unsigned used = ctx->row_mask[r] | ctx->col_mask[c] |
                            ctx->box_mask[box_index(r, c)];
            unsigned allowed = ALL_DIGITS_MASK & ~used;
            int candidates = count_bits(allowed);

            if (candidates == 0) {
                return -1;
            }

            if (candidates < best_count) {
                best_count = candidates;
                best_row = r;
                best_col = c;
                if (best_count == 1) {
                    *out_row = best_row;
                    *out_col = best_col;
                    return 1;
                }
            }
        }
    }

    if (best_row == -1) {
        return 0;
    }

    *out_row = best_row;
    *out_col = best_col;
    return 1;
}

static unsigned allowed_mask(const SolverContext *ctx, int row, int col)
{
    unsigned used = ctx->row_mask[row] | ctx->col_mask[col] |
                    ctx->box_mask[box_index(row, col)];
    return ALL_DIGITS_MASK & ~used;
}

static bool solve_recursive(SolverContext *ctx)
{
    g_steps++;

    int row, col;
    int selection = find_mrv_cell(ctx, &row, &col);
    if (selection == 0) {
        return true;
    }
    if (selection < 0) {
        return false;
    }

    unsigned allowed = allowed_mask(ctx, row, col);

    for (int v = 1; v <= 9; v++) {
        unsigned bit = DIGIT_BIT(v);
        if ((allowed & bit) == 0) {
            continue;
        }

        context_place(ctx, row, col, v);

        if (solve_recursive(ctx)) {
            return true;
        }

        context_remove(ctx, row, col);
    }

    return false;
}

static void count_recursive(SolverContext *ctx, int *found, int limit)
{
    g_steps++;

    if (*found >= limit) {
        return;
    }

    int row, col;
    int selection = find_mrv_cell(ctx, &row, &col);
    if (selection == 0) {
        (*found)++;
        return;
    }
    if (selection < 0) {
        return;
    }

    unsigned allowed = allowed_mask(ctx, row, col);

    for (int v = 1; v <= 9; v++) {
        if (*found >= limit) {
            return;
        }

        unsigned bit = DIGIT_BIT(v);
        if ((allowed & bit) == 0) {
            continue;
        }

        context_place(ctx, row, col, v);
        count_recursive(ctx, found, limit);
        context_remove(ctx, row, col);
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

    SolverContext ctx;
    if (!context_init(&ctx, &work)) {
        return SOLVE_INVALID;
    }

    if (solve_recursive(&ctx)) {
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

    SolverContext ctx;
    if (!context_init(&ctx, &work)) {
        return 0;
    }

    int found = 0;
    count_recursive(&ctx, &found, limit);
    return found;
}
