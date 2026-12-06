#ifndef GENERATOR_H
#define GENERATOR_H

#include "board.h"


bool generator_make(Board *puzzle, Board *solution, Difficulty diff);

void generator_init_rng(void);

#endif /* GENERATOR_H */
