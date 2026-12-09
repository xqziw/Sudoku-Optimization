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
    int empty_cells[BOARD_CELLS];
    int empty_count;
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

static int bit_to_digit(unsigned bit)
{
    int digit = 1;

    while ((bit & 1u) == 0u) {
        bit >>= 1;
        digit++;
    }

    return digit;
}

static bool context_init(SolverContext *ctx, Board *board)
{
    ctx->board = board;
    ctx->empty_count = 0;

    for (int i = 0; i < BOARD_SIZE; i++) {
        ctx->row_mask[i] = 0;
        ctx->col_mask[i] = 0;
        ctx->box_mask[i] = 0;
    }

    for (int r = 0; r < BOARD_SIZE; r++) {
        for (int c = 0; c < BOARD_SIZE; c++) {
            int v = board_get_value(board, r, c);
            if (v == 0) {
                ctx->empty_cells[ctx->empty_count] = r * BOARD_SIZE + c;
                ctx->empty_count++;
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

static unsigned allowed_mask(const SolverContext *ctx, int row, int col)
{
    unsigned used = ctx->row_mask[row] | ctx->col_mask[col] |
                    ctx->box_mask[box_index(row, col)];
    return ALL_DIGITS_MASK & ~used;
}

static int find_mrv_position(SolverContext *ctx, int start, int *out_move_index)
{
    int best_count = BOARD_SIZE + 1;
    int best_index = -1;

    for (int i = start; i < ctx->empty_count; i++) {
        int pos = ctx->empty_cells[i];
        int row = pos / BOARD_SIZE;
        int col = pos % BOARD_SIZE;
        unsigned allowed = allowed_mask(ctx, row, col);
        int candidates = count_bits(allowed);

        if (candidates == 0) {
            *out_move_index = -1;
            return -1;
        }

        if (candidates < best_count) {
            best_count = candidates;
            best_index = i;
            if (best_count == 1) {
                break;
            }
        }
    }

    if (best_index < 0) {
        *out_move_index = -1;
        return 0;
    }

    int chosen = ctx->empty_cells[best_index];
    for (int i = best_index; i > start; i--) {
        ctx->empty_cells[i] = ctx->empty_cells[i - 1];
    }
    ctx->empty_cells[start] = chosen;
    *out_move_index = best_index;
    return 1;
}

static void restore_move(SolverContext *ctx, int start, int move_index)
{
    if (move_index > start) {
        int chosen = ctx->empty_cells[start];
        for (int i = start; i < move_index; i++) {
            ctx->empty_cells[i] = ctx->empty_cells[i + 1];
        }
        ctx->empty_cells[move_index] = chosen;
    }
}

static bool solve_recursive(SolverContext *ctx, int start)
{
    g_steps++;

    if (start >= ctx->empty_count) {
        return true;
    }

    int move_index = -1;
    int selection = find_mrv_position(ctx, start, &move_index);
    if (selection < 0) {
        return false;
    }
    if (selection == 0) {
        return true;
    }

    int pos = ctx->empty_cells[start];
    int row = pos / BOARD_SIZE;
    int col = pos % BOARD_SIZE;
    unsigned allowed = allowed_mask(ctx, row, col);

    unsigned candidates = allowed;
    while (candidates != 0u) {
        unsigned bit = candidates & (~candidates + 1u);
        candidates &= candidates - 1u;
        int v = bit_to_digit(bit);

        context_place(ctx, row, col, v);

        if (solve_recursive(ctx, start + 1)) {
            return true;
        }

        context_remove(ctx, row, col);
    }

    restore_move(ctx, start, move_index);
    return false;
}

static void count_recursive(SolverContext *ctx, int start, int *found, int limit)
{
    g_steps++;

    if (*found >= limit) {
        return;
    }

    if (start >= ctx->empty_count) {
        (*found)++;
        return;
    }

    int move_index = -1;
    int selection = find_mrv_position(ctx, start, &move_index);
    if (selection < 0) {
        return;
    }
    if (selection == 0) {
        (*found)++;
        return;
    }

    int pos = ctx->empty_cells[start];
    int row = pos / BOARD_SIZE;
    int col = pos % BOARD_SIZE;
    unsigned allowed = allowed_mask(ctx, row, col);

    unsigned candidates = allowed;
    while (candidates != 0u) {
        if (*found >= limit) {
            return;
        }

        unsigned bit = candidates & (~candidates + 1u);
        candidates &= candidates - 1u;
        int v = bit_to_digit(bit);

        context_place(ctx, row, col, v);
        count_recursive(ctx, start + 1, found, limit);
        context_remove(ctx, row, col);
    }

    restore_move(ctx, start, move_index);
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

    if (solve_recursive(&ctx, 0)) {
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
    count_recursive(&ctx, 0, &found, limit);
    return found;
}
