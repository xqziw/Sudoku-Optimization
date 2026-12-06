#ifndef SOLVER_H
#define SOLVER_H

#include "board.h"

typedef enum {
    SOLVE_OK        = 0,  
    SOLVE_NO_SOLUTION = 1, 
    SOLVE_INVALID   = 2   
} SolveResult;

SolveResult solver_solve(const Board *in, Board *out);

int solver_count_solutions(const Board *in, int limit);

long solver_get_last_steps(void);

#endif /* SOLVER_H */
