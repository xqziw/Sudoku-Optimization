#include "game.h"
#include "generator.h"
#include "logger.h"

#include <stdlib.h>
#include <string.h>

static bool history_push(Game *g, const Move *move)
{
    MoveNode *node = (MoveNode *)malloc(sizeof(MoveNode));
    if (node == NULL) {
        log_msg("GAME", "ОШИБКА: нехватка памяти для записи в историю ходов");
        return false;
    }
    node->move = *move;
    node->next = g->history;
    g->history = node;
    return true;
}

static bool history_pop(Game *g, Move *out_move)
{
    if (g->history == NULL) {
        return false;
    }
    MoveNode *node = g->history;
    *out_move = node->move;
    g->history = node->next;
    free(node);
    return true;
}

static void history_clear(Game *g)
{
    while (g->history != NULL) {
        MoveNode *next = g->history->next;
        free(g->history);
        g->history = next;
    }
}

static void capture_cell_state(const Board *b, int row, int col, Move *m)
{
    const Cell *c = &b->cells[row][col];
    m->row = row;
    m->col = col;
    m->prev_kind  = c->kind;
    m->prev_value = (c->kind == CELL_VALUE) ? c->data.value : 0;
    m->prev_notes = (c->kind == CELL_NOTES) ? c->data.notes : 0;
}

static void restore_cell_state(Board *b, const Move *m)
{
    Cell *c = &b->cells[m->row][m->col];
    c->kind = m->prev_kind;
    switch (m->prev_kind) {
        case CELL_VALUE:
            c->data.value = m->prev_value;
            break;
        case CELL_NOTES:
            c->data.notes = m->prev_notes;
            break;
        case CELL_EMPTY:
        default:
            c->data.notes = 0;
            break;
    }
}

void game_init(Game *g)
{
    memset(g, 0, sizeof(*g));
    g->state = STATE_MENU;
    g->sel_row = -1;
    g->sel_col = -1;
    g->history = NULL;
}

void game_free(Game *g)
{
    history_clear(g);
}

bool game_start_new(Game *g, Difficulty diff)
{
    log_msg("GAME", "Новая игра, сложность=%s", difficulty_name(diff));

    history_clear(g);

    if (!generator_make(&g->puzzle, &g->solution, diff)) {
        log_msg("GAME", "ОШИБКА: генерация не удалась");
        return false;
    }

    board_copy(&g->current, &g->puzzle);

    g->difficulty = diff;
    g->state = STATE_PLAYING;
    g->sel_row = 0;
    g->sel_col = 0;
    g->note_mode = false;
    g->moves_count = 0;


    g->start_time = time(NULL);
    g->elapsed_before_pause = 0;
    g->final_seconds = 0;

    return true;
}

void game_input_value(Game *g, int value)
{
    if (g->state != STATE_PLAYING) return;
    if (g->sel_row < 0 || g->sel_col < 0) return;

    Cell *c = &g->current.cells[g->sel_row][g->sel_col];
    if (c->is_fixed) return;

    if (value < 1 || value > 9) return;


    Move m;
    m.type = MOVE_SET_VALUE;
    capture_cell_state(&g->current, g->sel_row, g->sel_col, &m);
    history_push(g, &m);

    board_set_value(&g->current, g->sel_row, g->sel_col, value);
    g->moves_count++;
}

void game_input_note(Game *g, int n)
{
    if (g->state != STATE_PLAYING) return;
    if (g->sel_row < 0 || g->sel_col < 0) return;
    if (n < 1 || n > 9) return;

    Cell *c = &g->current.cells[g->sel_row][g->sel_col];
    if (c->is_fixed) return;

    Move m;
    m.type = MOVE_TOGGLE_NOTE;
    capture_cell_state(&g->current, g->sel_row, g->sel_col, &m);
    history_push(g, &m);

    board_toggle_note(&g->current, g->sel_row, g->sel_col, n);
    g->moves_count++;
}

void game_clear_selected(Game *g)
{
    if (g->state != STATE_PLAYING) return;
    if (g->sel_row < 0 || g->sel_col < 0) return;

    Cell *c = &g->current.cells[g->sel_row][g->sel_col];
    if (c->is_fixed) return;
    if (c->kind == CELL_EMPTY) return; 

    Move m;
    m.type = MOVE_CLEAR;
    capture_cell_state(&g->current, g->sel_row, g->sel_col, &m);
    history_push(g, &m);

    board_clear_cell(&g->current, g->sel_row, g->sel_col);
    g->moves_count++;
}

bool game_undo(Game *g)
{
    if (g->state != STATE_PLAYING) return false;

    Move m;
    if (!history_pop(g, &m)) {
        return false;
    }
    restore_cell_state(&g->current, &m);

    g->sel_row = m.row;
    g->sel_col = m.col;


    if (g->moves_count > 0) g->moves_count--;
    return true;
}

long game_get_elapsed_seconds(const Game *g)
{
    if (g->state == STATE_WON || g->state == STATE_GAVE_UP) {
        return g->final_seconds;
    }
    if (g->state == STATE_PAUSED) {
        return g->elapsed_before_pause;
    }
    if (g->state == STATE_PLAYING) {
        long current_period = (long)(time(NULL) - g->start_time);
        return g->elapsed_before_pause + current_period;
    }
    return 0;
}

void game_pause(Game *g)
{
    if (g->state != STATE_PLAYING) return;
    g->elapsed_before_pause = game_get_elapsed_seconds(g);
    g->state = STATE_PAUSED;
    log_msg("GAME", "Пауза на отметке %ld сек", g->elapsed_before_pause);
}

void game_resume(Game *g)
{
    if (g->state != STATE_PAUSED) return;
    g->start_time = time(NULL);

    g->state = STATE_PLAYING;
    log_msg("GAME", "Возобновлено на отметке %ld сек", g->elapsed_before_pause);
}

bool game_check_win(Game *g)
{
    if (g->state != STATE_PLAYING) return false;
    if (!board_is_solved(&g->current)) return false;

    g->final_seconds = game_get_elapsed_seconds(g);
    g->state = STATE_WON;

    log_msg("GAME", "ПОБЕДА! Сложность=%s, время=%ld сек, ходов=%d",
            difficulty_name(g->difficulty),
            g->final_seconds,
            g->moves_count);
    return true;
}

void game_give_up(Game *g)
{
    if (g->state != STATE_PLAYING && g->state != STATE_PAUSED) return;

    g->final_seconds = game_get_elapsed_seconds(g);
    board_copy(&g->current, &g->solution);
    g->state = STATE_GAVE_UP;

    log_msg("GAME", "Игрок сдался. Сложность=%s, время до сдачи=%ld сек",
            difficulty_name(g->difficulty), g->final_seconds);
}
