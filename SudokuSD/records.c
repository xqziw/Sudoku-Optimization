#define _CRT_SECURE_NO_WARNINGS
#include "records.h"
#include "logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


const char *RECORDS_FILE = "records.txt";


static Difficulty parse_difficulty(const char *s)
{
    if (strcmp(s, "EASY") == 0)   return DIFF_EASY;
    if (strcmp(s, "MEDIUM") == 0) return DIFF_MEDIUM;
    if (strcmp(s, "HARD") == 0)   return DIFF_HARD;
    log_msg("REC", "Неизвестная сложность '%s', считаем EASY", s);
    return DIFF_EASY;
}

void records_format_time(long seconds, char *out, int out_size)
{
    if (seconds < 0) seconds = 0;
    long h = seconds / 3600;
    long m = (seconds % 3600) / 60;
    long s = seconds % 60;
    if (h > 0) {
        snprintf(out, out_size, "%02ld:%02ld:%02ld", h, m, s);
    } else {
        snprintf(out, out_size, "%02ld:%02ld", m, s);
    }
}

void records_format_date(time_t when, char *out, int out_size)
{
    struct tm *tm_info = localtime(&when);
    if (tm_info == NULL) {
        snprintf(out, out_size, "????-??-?? ??:??:??");
        return;
    }
    strftime(out, out_size, "%Y-%m-%d %H:%M:%S", tm_info);
}


static long parse_time_string(const char *s)
{
    int h = 0, m = 0, sec = 0;
    if (sscanf(s, "%d:%d:%d", &h, &m, &sec) == 3) {
        return (long)h * 3600 + (long)m * 60 + sec;
    }
    h = 0;
    if (sscanf(s, "%d:%d", &m, &sec) == 2) {
        return (long)m * 60 + sec;
    }
    return -1;
}

static time_t parse_date_string(const char *s)
{
    struct tm t;
    memset(&t, 0, sizeof(t));
    int y, mo, d, hh, mm, ss;
    if (sscanf(s, "%d-%d-%d %d:%d:%d", &y, &mo, &d, &hh, &mm, &ss) != 6) {
        return (time_t)0;
    }
    t.tm_year = y - 1900;
    t.tm_mon  = mo - 1;
    t.tm_mday = d;
    t.tm_hour = hh;
    t.tm_min  = mm;
    t.tm_sec  = ss;
    t.tm_isdst = -1;  
    return mktime(&t);
}

RecordNode *records_load(void)
{
    FILE *f = fopen(RECORDS_FILE, "r");
    if (f == NULL) {
        log_msg("REC", "Файл %s не найден — пустая таблица рекордов",
                RECORDS_FILE);
        return NULL;
    }

    RecordNode *head = NULL;
    RecordNode *tail = NULL;   
    char line[256];
    int line_no = 0;
    int loaded = 0;

    while (fgets(line, sizeof(line), f) != NULL) {
        line_no++;


        size_t len = strlen(line);
        while (len > 0 && (line[len-1] == '\n' || line[len-1] == '\r')) {
            line[--len] = '\0';
        }
        if (len == 0) continue;


        char date_buf[32];
        char diff_buf[16];
        char time_buf[16];


        if (sscanf(line, "%19[^\t]\t%15[^\t]\t%15s", date_buf, diff_buf, time_buf) != 3) {
            log_msg("REC", "Строка %d файла рекордов повреждена, пропуск", line_no);
            continue;
        }

        Record rec;
        rec.when       = parse_date_string(date_buf);
        rec.difficulty = parse_difficulty(diff_buf);
        rec.seconds    = parse_time_string(time_buf);
        if (rec.seconds < 0) {
            log_msg("REC", "Строка %d: некорректное время '%s', пропуск",
                    line_no, time_buf);
            continue;
        }

        RecordNode *node = (RecordNode *)malloc(sizeof(RecordNode));
        if (node == NULL) {
            log_msg("REC", "ОШИБКА: нехватка памяти при загрузке рекордов");
            break;
        }
        node->rec  = rec;
        node->next = NULL;

        if (head == NULL) {
            head = node;
            tail = node;
        } else {
            tail->next = node;
            tail = node;
        }
        loaded++;
    }

    fclose(f);
    log_msg("REC", "Загружено записей: %d", loaded);
    return head;
}

bool records_save(const RecordNode *head)
{
    FILE *f = fopen(RECORDS_FILE, "w");
    if (f == NULL) {
        log_msg("REC", "ОШИБКА: не удалось открыть %s для записи",
                RECORDS_FILE);
        return false;
    }

    int saved = 0;
    for (const RecordNode *n = head; n != NULL; n = n->next) {
        char date_buf[32];
        char time_buf[16];
        records_format_date(n->rec.when, date_buf, sizeof(date_buf));
        records_format_time(n->rec.seconds, time_buf, sizeof(time_buf));

        fprintf(f, "%s\t%s\t%s\n",
                date_buf,
                difficulty_name(n->rec.difficulty),
                time_buf);
        saved++;
    }
    fclose(f);
    log_msg("REC", "Сохранено записей: %d", saved);
    return true;
}

RecordNode *records_add(RecordNode *head, Difficulty diff, long seconds)
{
    RecordNode *node = (RecordNode *)malloc(sizeof(RecordNode));
    if (node == NULL) {
        log_msg("REC", "ОШИБКА: нехватка памяти при добавлении рекорда");
        return head;
    }
    node->rec.when       = time(NULL);
    node->rec.difficulty = diff;
    node->rec.seconds    = seconds;
    node->next           = head;
    log_msg("REC", "Новая запись: сложность=%s, время=%ld сек",
            difficulty_name(diff), seconds);
    return node;
}

void records_free(RecordNode *head)
{
    while (head != NULL) {
        RecordNode *next = head->next;
        free(head);
        head = next;
    }
}

int records_count(const RecordNode *head)
{
    int n = 0;
    for (const RecordNode *p = head; p != NULL; p = p->next) {
        n++;
    }
    return n;
}
