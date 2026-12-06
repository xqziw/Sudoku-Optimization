#include "board.h"

#include <string.h>


const int DIFFICULTY_EMPTY_CELLS[3] = { 40, 50, 58 };

const char *difficulty_name(Difficulty d)
{
    switch (d) {
        case DIFF_EASY:   return "EASY";
        case DIFF_MEDIUM: return "MEDIUM";
        case DIFF_HARD:   return "HARD";
        default:          return "UNKNOWN";
    }
}

void board_clear(Board *b)
{

    memset(b, 0, sizeof(*b));
}

void board_copy(Board *dst, const Board *src)
{
    memcpy(dst, src, sizeof(*dst));
}

int board_get_value(const Board *b, int row, int col)
{
    const Cell *c = &b->cells[row][col];
    if (c->kind == CELL_VALUE) {
        return c->data.value;
    }
    return 0;
}

void board_set_value(Board *b, int row, int col, int val)
{
    Cell *c = &b->cells[row][col];
    c->kind = CELL_VALUE;
    c->data.value = val;
}

void board_clear_cell(Board *b, int row, int col)
{
    Cell *c = &b->cells[row][col];
    c->kind = CELL_EMPTY;
    c->data.notes = 0;
}

void board_toggle_note(Board *b, int row, int col, int n)
{
    Cell *c = &b->cells[row][col];

    if (c->kind != CELL_NOTES) {
        c->kind = CELL_NOTES;
        c->data.notes = 0;
    }

    if (NOTE_HAS(c->data.notes, n)) {
        NOTE_CLR(c->data.notes, n);
    } else {
        NOTE_SET(c->data.notes, n);
    }

    if (c->data.notes == 0) {
        c->kind = CELL_EMPTY;
    }
}

bool board_is_valid_placement(const Board *b, int row, int col, int val)
{
    if (val < 1 || val > 9) {
        return false;
    }

    for (int i = 0; i < BOARD_SIZE; i++) {
        if (i != col && board_get_value(b, row, i) == val) {
            return false;
        }
        if (i != row && board_get_value(b, i, col) == val) {
            return false;
        }
    }

    int box_row = (row / BOX_SIZE) * BOX_SIZE;
    int box_col = (col / BOX_SIZE) * BOX_SIZE;
    for (int r = box_row; r < box_row + BOX_SIZE; r++) {
        for (int c = box_col; c < box_col + BOX_SIZE; c++) {
            if (r == row && c == col) {
                continue;
            }
            if (board_get_value(b, r, c) == val) {
                return false;
            }
        }
    }

    return true;
}

bool board_is_consistent(const Board *b)
{

    for (int row = 0; row < BOARD_SIZE; row++) {
        bool seen[10] = { false };
        for (int col = 0; col < BOARD_SIZE; col++) {
            int v = board_get_value(b, row, col);
            if (v == 0) continue;
            if (seen[v]) return false;
            seen[v] = true;
        }
    }


    for (int col = 0; col < BOARD_SIZE; col++) {
        bool seen[10] = { false };
        for (int row = 0; row < BOARD_SIZE; row++) {
            int v = board_get_value(b, row, col);
            if (v == 0) continue;
            if (seen[v]) return false;
            seen[v] = true;
        }
    }


    for (int br = 0; br < BOARD_SIZE; br += BOX_SIZE) {
        for (int bc = 0; bc < BOARD_SIZE; bc += BOX_SIZE) {
            bool seen[10] = { false };
            for (int r = br; r < br + BOX_SIZE; r++) {
                for (int c = bc; c < bc + BOX_SIZE; c++) {
                    int v = board_get_value(b, r, c);
                    if (v == 0) continue;
                    if (seen[v]) return false;
                    seen[v] = true;
                }
            }
        }
    }

    return true;
}

bool board_is_solved(const Board *b)
{

    for (int r = 0; r < BOARD_SIZE; r++) {
        for (int c = 0; c < BOARD_SIZE; c++) {
            if (board_get_value(b, r, c) == 0) {
                return false;
            }
        }
    }
    return board_is_consistent(b);
}
