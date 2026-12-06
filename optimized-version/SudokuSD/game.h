#ifndef GAME_H
#define GAME_H

#include "board.h"
#include <time.h>

typedef enum {
    STATE_MENU      = 0,   
    STATE_DIFF      = 1,   
    STATE_PLAYING   = 2,   
    STATE_PAUSED    = 3,   
    STATE_WON       = 4,   
    STATE_GAVE_UP   = 5,   
    STATE_DEMO      = 6,   
    STATE_RECORDS   = 7,   
    STATE_HELP      = 8,   
    STATE_ABOUT     = 9    
} GameState;

typedef enum {
    MOVE_SET_VALUE   = 0,  
    MOVE_TOGGLE_NOTE = 1,  
    MOVE_CLEAR       = 2   
} MoveType;

typedef struct {
    MoveType type;          
    int      row, col;     


    CellKind prev_kind;
    int      prev_value;   
    uint16_t prev_notes;    
} Move;


typedef struct MoveNode {
    Move             move;
    struct MoveNode *next;  
} MoveNode;


typedef struct {

    Board puzzle;      
    Board current;   
    Board solution;   

    GameState  state;
    Difficulty difficulty;

    int sel_row;
    int sel_col;

    bool note_mode;

    time_t start_time;
    long   elapsed_before_pause;
    long   final_seconds;

    MoveNode *history;

    int moves_count;
} Game;

void game_init(Game *g);

bool game_start_new(Game *g, Difficulty diff);

void game_free(Game *g);

void game_input_value(Game *g, int value);

void game_input_note(Game *g, int n);

void game_clear_selected(Game *g);

bool game_undo(Game *g);

long game_get_elapsed_seconds(const Game *g);

void game_pause(Game *g);

void game_resume(Game *g);

bool game_check_win(Game *g);

void game_give_up(Game *g);

#endif /* GAME_H */
