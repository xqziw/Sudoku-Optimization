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
} puzzles[CASE_COUNT] = {
    {"EASY", "530070000600195000098000060800060003400803001700020006060000280000419005000080079"},
    {"MEDIUM", "000260701680070090190004500820100040004602900050003028009300074040050036703018000"},
    {"HARD", "800000000003600000070090200050007000000045700000100030001000068008500010090000400"}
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
    int count, ok;
    if (!load_board(&input, puzzles[idx].grid)) return 0;
    status = solver_solve(&input, &output);
    count = solver_count_solutions(&input, 2);
    ok = status == SOLVE_OK && board_is_solved(&output) &&
         solution_matches_clues(&input, &output) && count == 1;
    if (verbose) printf("solver %s: %s (solutions=%d)\n", puzzles[idx].name,
                        ok ? "PASS" : "FAIL", count);
    return ok;
}

static int check_generator_case(int idx, int verbose) {
    Board puzzle, solution;
    int empty, wanted, min_acceptable, solutions, ok;
    Difficulty diff = (Difficulty)idx;
    srand(12345u + (unsigned)idx); /* same generated sequence in every version */
    if (!generator_make(&puzzle, &solution, diff)) {
        if (verbose) printf("generator %s: FAIL (generation returned false)\n", puzzles[idx].name);
        return 0;
    }
    empty = count_empty(&puzzle);
    wanted = DIFFICULTY_EMPTY_CELLS[idx];
    min_acceptable = wanted * 9 / 10;
    solutions = solver_count_solutions(&puzzle, 2);
    ok = board_is_solved(&solution) && board_is_consistent(&puzzle) &&
         solution_matches_clues(&puzzle, &solution) && solutions == 1 &&
         empty >= min_acceptable && empty <= wanted;
    if (verbose) printf("generator %s: %s (empty=%d, solutions=%d)\n",
                        puzzles[idx].name, ok ? "PASS" : "FAIL", empty, solutions);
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
    int i, j;
    /* CSV separator is semicolon: easy to open in Excel with Russian locale. */
    puts("phase;case;mean_ms;recursive_calls;success");
    for (i = 0; i < CASE_COUNT; ++i) {
        Board input, output;
        double start, total;
        long steps = 0;
        int ok = 1;
        load_board(&input, puzzles[i].grid);
        start = now_ms();
        for (j = 0; j < SOLVER_REPEATS; ++j) {
            SolveResult status = solver_solve(&input, &output);
            if (status != SOLVE_OK || !board_is_solved(&output) ||
                !solution_matches_clues(&input, &output)) ok = 0;
            steps = solver_get_last_steps();
        }
        total = now_ms() - start;
        printf("solve;%s;%.6f;%ld;%d\n", puzzles[i].name,
               total / SOLVER_REPEATS, steps, ok);
        start = now_ms();
        for (j = 0; j < SOLVER_REPEATS; ++j) {
            int n = solver_count_solutions(&input, 2);
            if (n != 1) ok = 0;
            steps = solver_get_last_steps();
        }
        total = now_ms() - start;
        printf("count;%s;%.6f;%ld;%d\n", puzzles[i].name,
               total / SOLVER_REPEATS, steps, ok);
    }
    for (i = 0; i < CASE_COUNT; ++i) {
        Board puzzle, solution;
        double start, total = 0.0;
        int ok = 1;
        for (j = 0; j < GENERATOR_REPEATS; ++j) {
            /* Reset seed for every run: equal input randomness for all versions. */
            srand(12345u + (unsigned)i);
            start = now_ms();
            if (!generator_make(&puzzle, &solution, (Difficulty)i)) ok = 0;
            total += now_ms() - start;
            if (!board_is_solved(&solution) || !board_is_consistent(&puzzle) ||
                !solution_matches_clues(&puzzle, &solution) ||
                solver_count_solutions(&puzzle, 2) != 1) ok = 0;
        }
        printf("generate;%s;%.6f;-;%d\n", puzzles[i].name,
               total / GENERATOR_REPEATS, ok);
    }
    return 0;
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
