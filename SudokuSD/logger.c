#define _CRT_SECURE_NO_WARNINGS
#include "logger.h"
#include <stdio.h>
#include <stdarg.h>
#include <time.h>

static FILE *g_log_file = NULL;

int logger_init(void)
{

    g_log_file = fopen("sudoku.log", "a");
    if (g_log_file == NULL) {
        return 0;
    }

   
    log_msg(NULL, "=== Программа запущена ===");
    return 1;
}

void logger_shutdown(void)
{
    if (g_log_file != NULL) {
        log_msg(NULL, "=== Программа завершена ===\n");
        fclose(g_log_file);
        g_log_file = NULL;
    }
}

void log_msg(const char *category, const char *fmt, ...)
{
    if (g_log_file == NULL || fmt == NULL) {
        return;
    }

  
    time_t now = time(NULL);
    struct tm *tm_info = localtime(&now);


    char time_buf[32];
    strftime(time_buf, sizeof(time_buf), "%Y-%m-%d %H:%M:%S", tm_info);


    if (category != NULL && category[0] != '\0') {
        fprintf(g_log_file, "[%s] [%s] ", time_buf, category);
    } else {
        fprintf(g_log_file, "[%s] ", time_buf);
    }


    va_list args;
    va_start(args, fmt);
    vfprintf(g_log_file, fmt, args);
    va_end(args);

    fputc('\n', g_log_file);


    fflush(g_log_file);
}
