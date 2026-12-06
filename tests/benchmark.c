/* Sudoku baseline correctness checks and repeatable benchmarks.
 * Compile with board.c, solver.c, generator.c, logger.c; no raylib required.
 * Does not modify the Sudoku algorithms.
 */
#if !defined(_WIN32)
#define _POSIX_C_SOURCE 200809L
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <time.h>
#endif
#include "board.h"
#include "solver.h"
#include "generator.h"

#define CASE_COUNT 3
#define SOLVER_REPEATS 20
#define GENERATOR_REPEATS 3

static const struct {
    const char *name;
    const char *grid;
    int expected_empty;
} puzzles[CASE_COUNT] = {
    /* Three fixed unique-solution puzzles derived from the same complete board.
       Each successive difficulty has fewer given clues: 41 / 31 / 23. */
    {"EASY",   "800000049003680100675490280150007000000045720080160534521000068008500910090300452", 40},
    {"MEDIUM", "800000000003600000075090200150007000000045700080160534521000068008500910090000402", 50},
    {"HARD",   "800000000003600000070090200050007000000045700000100030001000068008500910090000402", 58}
};

static double now_ms(void) {
#ifdef _WIN32
    LARGE_INTEGER freq, value;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&value);
    return 1000.0 * (double)value.QuadPart / (double)freq.QuadPart;
#else
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return 1000.0 * (double)t.tv_sec + (double)t.tv_nsec / 1000000.0;
#endif
}

static int load_board(Board *b, const char *grid) {
    size_t i;
    if (strlen(grid) != BOARD_CELLS) return 0;
    board_clear(b);
    for (i = 0; i < BOARD_CELLS; ++i) {
        char c = grid[i];
        if (c >= '1' && c <= '9')
            board_set_value(b, (int)i / BOARD_SIZE, (int)i % BOARD_SIZE, c - '0');
        else if (c != '0' && c != '.') return 0;
    }
    return 1;
}

static int count_empty(const Board *b) {
    int r, c, n = 0;
    for (r = 0; r < BOARD_SIZE; ++r)
        for (c = 0; c < BOARD_SIZE; ++c)
            n += board_get_value(b, r, c) == 0;
    return n;
}

static int solution_matches_clues(const Board *puzzle, const Board *solution) {
    int r, c;
    for (r = 0; r < BOARD_SIZE; ++r) {
        for (c = 0; c < BOARD_SIZE; ++c) {
            int x = board_get_value(puzzle, r, c);
            if (x != 0 && x != board_get_value(solution, r, c)) return 0;
        }
    }
    return 1;
}

static int check_solver_case(int idx, int verbose) {
    Board input, output;
    SolveResult status;
    int count, empty, ok;
    if (!load_board(&input, puzzles[idx].grid)) return 0;
    empty = count_empty(&input);
    status = solver_solve(&input, &output);
    count = solver_count_solutions(&input, 2);
    ok = empty == puzzles[idx].expected_empty &&
         status == SOLVE_OK && board_is_solved(&output) &&
         solution_matches_clues(&input, &output) && count == 1;
    if (verbose) printf("solver %s: %s (empty=%d, target=%d, solutions=%d)\n",
                        puzzles[idx].name, ok ? "PASS" : "FAIL",
                        empty, puzzles[idx].expected_empty, count);
    return ok;
}

/* Mirrors the ORIGINAL generator.c acceptance rule (integer arithmetic):
   min_acceptable = (target_empty * 9) / 10.
   Never require exact target for a generated puzzle. */
static int acceptable_generated_empty(int empty, int target) {
    int min_acceptable = (target * 9) / 10;
    return empty >= min_acceptable && empty <= target;
}

static int check_generator_case(int idx, int verbose) {
    Board puzzle, solution;
    int empty, wanted, solutions, ok;
    Difficulty diff = (Difficulty)idx;
    srand(12345u + (unsigned)idx); /* same generated sequence in every version */
    if (!generator_make(&puzzle, &solution, diff)) {
        if (verbose) printf("generator %s: FAIL (generation returned false)\n", puzzles[idx].name);
        return 0;
    }
    empty = count_empty(&puzzle);
    wanted = DIFFICULTY_EMPTY_CELLS[idx];
    solutions = solver_count_solutions(&puzzle, 2);
    /* The original generator allows fewer blanks when uniqueness prevents more removals. */
    ok = board_is_solved(&solution) && board_is_consistent(&puzzle) &&
         solution_matches_clues(&puzzle, &solution) && solutions == 1 &&
         acceptable_generated_empty(empty, wanted);
    if (verbose) printf("generator %s: %s (empty=%d, target=%d, min=%d, solutions=%d)\n",
                        puzzles[idx].name, ok ? "PASS" : "FAIL", empty, wanted,
                        (wanted * 9) / 10, solutions);
    return ok;
}

static int run_checks(void) {
    int i, pass = 1;
    Board invalid, output;
    for (i = 0; i < CASE_COUNT; ++i) pass &= check_solver_case(i, 1);
    load_board(&invalid, puzzles[0].grid);
    board_set_value(&invalid, 0, 2, 5); /* duplicate 5 in first row */
    if (solver_solve(&invalid, &output) != SOLVE_INVALID) {
        puts("solver INVALID: FAIL"); pass = 0;
    } else puts("solver INVALID: PASS");
    for (i = 0; i < CASE_COUNT; ++i) pass &= check_generator_case(i, 1);
    printf("RESULT: %s\n", pass ? "PASS" : "FAIL");
    return pass ? 0 : 1;
}

static int run_bench(void) {
    int i, j, all_ok = 1;
    /* CSV separator is semicolon: easy to open in Excel with Russian locale. */
    puts("phase;case;empty_cells;mean_ms;recursive_calls;success");
    for (i = 0; i < CASE_COUNT; ++i) {
        Board input, output;
        double start, total;
        long steps = 0;
        int ok = 1;
        int empty;
        load_board(&input, puzzles[i].grid);
        empty = count_empty(&input);
        if (empty != puzzles[i].expected_empty) ok = 0;
        start = now_ms();
        for (j = 0; j < SOLVER_REPEATS; ++j) {
            SolveResult status = solver_solve(&input, &output);
            if (status != SOLVE_OK || !board_is_solved(&output) ||
                !solution_matches_clues(&input, &output)) ok = 0;
            steps = solver_get_last_steps();
        }
        total = now_ms() - start;
        printf("solve;%s;%d;%.6f;%ld;%d\n", puzzles[i].name,
               empty, total / SOLVER_REPEATS, steps, ok);
        if (!ok) all_ok = 0;
        start = now_ms();
        for (j = 0; j < SOLVER_REPEATS; ++j) {
            int n = solver_count_solutions(&input, 2);
            if (n != 1) ok = 0;
            steps = solver_get_last_steps();
        }
        total = now_ms() - start;
        printf("count;%s;%d;%.6f;%ld;%d\n", puzzles[i].name,
               empty, total / SOLVER_REPEATS, steps, ok);
        if (!ok) all_ok = 0;
    }
    for (i = 0; i < CASE_COUNT; ++i) {
        Board puzzle, solution;
        double start, total = 0.0;
        int ok = 1;
        int empty = -1;
        for (j = 0; j < GENERATOR_REPEATS; ++j) {
            /* Reset seed for every run: equal input randomness for all versions. */
            srand(12345u + (unsigned)i);
            start = now_ms();
            int made = generator_make(&puzzle, &solution, (Difficulty)i);
            total += now_ms() - start;
            if (!made) {
                ok = 0;
                empty = -1;
                continue;
            }
            empty = count_empty(&puzzle);
            if (!board_is_solved(&solution) || !board_is_consistent(&puzzle) ||
                !solution_matches_clues(&puzzle, &solution) ||
                solver_count_solutions(&puzzle, 2) != 1 ||
                !acceptable_generated_empty(empty, DIFFICULTY_EMPTY_CELLS[i])) ok = 0;
        }
        printf("generate;%s;%d;%.6f;-;%d\n", puzzles[i].name,
               empty, total / GENERATOR_REPEATS, ok);
        if (!ok) all_ok = 0;
    }
    return all_ok ? 0 : 1;
}

int main(int argc, char **argv) {
    if (argc != 2) {
        fprintf(stderr, "Usage: benchmark --check | --bench\n");
        return 2;
    }
    if (!strcmp(argv[1], "--check")) return run_checks();
    if (!strcmp(argv[1], "--bench")) return run_bench();
    fprintf(stderr, "Unknown argument: %s\n", argv[1]);
    return 2;
}
