#ifndef BOARD_H
#define BOARD_H

#include <stdbool.h>
#include <stdint.h>
#define BOARD_SIZE 9
#define BOX_SIZE 3
#define BOARD_CELLS (BOARD_SIZE * BOARD_SIZE)

typedef enum {
    DIFF_EASY   = 0,  
    DIFF_MEDIUM = 1,  
    DIFF_HARD   = 2   
} Difficulty;

extern const int DIFFICULTY_EMPTY_CELLS[3];


const char *difficulty_name(Difficulty d);

typedef enum {
    CELL_EMPTY = 0,   
    CELL_VALUE = 1,   
    CELL_NOTES = 2    
} CellKind;

typedef struct {
    CellKind kind;        
    bool     is_fixed;   
    union {
        int      value;    
        uint16_t notes;    
    } data;
} Cell;

#define NOTE_BIT(n)        ((uint16_t)(1u << ((n) - 1)))    
#define NOTE_HAS(mask, n)  (((mask) & NOTE_BIT(n)) != 0)
#define NOTE_SET(mask, n)  ((mask) |=  NOTE_BIT(n))
#define NOTE_CLR(mask, n)  ((mask) &= (uint16_t)~NOTE_BIT(n))


typedef struct {
    Cell cells[BOARD_SIZE][BOARD_SIZE];
} Board;

void board_clear(Board *b);

void board_copy(Board *dst, const Board *src);

bool board_is_valid_placement(const Board *b, int row, int col, int val);

bool board_is_consistent(const Board *b);

bool board_is_solved(const Board *b);

int board_get_value(const Board *b, int row, int col);

void board_set_value(Board *b, int row, int col, int val);

void board_clear_cell(Board *b, int row, int col);

void board_toggle_note(Board *b, int row, int col, int n);

#endif /* BOARD_H */
