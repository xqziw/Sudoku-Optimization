/* Supplementary benchmark: generation with multiple independent RNG seeds.
   Compare the original generator (with the MRV solver) with direct fill.
   This does not modify generator.c, solver.c, or the existing benchmark.c.
*/
#if !defined(_WIN32)
#define _POSIX_C_SOURCE 200809L
#endif

#include <stdio.h>
#include <stdlib.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <time.h>
#endif
#include "board.h"
#include "generator.h"
#include "solver.h"

#define MAX_SAMPLES 100

static double now_ms(void)
{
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

static int compare_doubles(const void *pa, const void *pb)
{
    const double a = *(const double *)pa;
    const double b = *(const double *)pb;
    return (a > b) - (a < b);
}

static int check_generated(const Board *p, const Board *s, int diff, int *empty)
{
    int e = 0;
    if (!board_is_solved(s) || !board_is_consistent(p))
        return 0;
    for (int r = 0; r < BOARD_SIZE; ++r) {
        for (int c = 0; c < BOARD_SIZE; ++c) {
            int v = board_get_value(p, r, c);
            e += v == 0;
            if (v != 0 && v != board_get_value(s, r, c))
                return 0;
        }
    }
    *empty = e;
    int target = DIFFICULTY_EMPTY_CELLS[diff];
    return e >= target * 9 / 10 && e <= target &&
           solver_count_solutions(p, 2) == 1;
}

int main(int argc, char **argv)
{
    int samples = argc == 2 ? atoi(argv[1]) : 30;
    if (samples < 1 || samples > MAX_SAMPLES) {
        fprintf(stderr, "Usage: generator_seed_study.exe [1..100 samples per difficulty]\n");
        return 2;
    }

    puts("case;seed;empty_cells;time_ms;success");
    int all_good = 1;
    for (int diff = 0; diff < 3; ++diff) {
        double elapsed[MAX_SAMPLES], sum = 0.0;
        int passed = 0;
        for (int i = 0; i < samples; ++i) {
            unsigned seed = 24001u + (unsigned)diff * 100000u +
                            (unsigned)i * 9973u;
            Board puzzle, solution;
            srand(seed);
            double start = now_ms();
            int created = generator_make(&puzzle, &solution, (Difficulty)diff);
            double ms = now_ms() - start;
            int empty = -1;
            int ok = created && check_generated(&puzzle, &solution, diff, &empty);
            elapsed[i] = ms;
            sum += ms;
            passed += ok;
            all_good &= ok;
            printf("%s;%u;%d;%.6f;%d\n", difficulty_name((Difficulty)diff),
                   seed, empty, ms, ok);
        }
        qsort(elapsed, (size_t)samples, sizeof(elapsed[0]), compare_doubles);
        double median = samples % 2 ? elapsed[samples / 2] :
                        (elapsed[samples / 2 - 1] + elapsed[samples / 2]) / 2.0;
        fprintf(stderr,
                "%s: mean=%.3f ms; median=%.3f ms; min=%.3f ms; max=%.3f ms; PASS=%d/%d\n",
                difficulty_name((Difficulty)diff), sum / samples,
                median, elapsed[0], elapsed[samples - 1], passed, samples);
    }
    return all_good ? 0 : 1;
}
