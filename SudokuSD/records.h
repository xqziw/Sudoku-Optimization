#ifndef RECORDS_H
#define RECORDS_H

#include "board.h"
#include <time.h>

typedef struct {
    time_t     when;        
    Difficulty difficulty;  
    long       seconds;   
} Record;

typedef struct RecordNode {
    Record             rec;
    struct RecordNode *next;
} RecordNode;

extern const char *RECORDS_FILE;

RecordNode *records_load(void);

bool records_save(const RecordNode *head);

RecordNode *records_add(RecordNode *head, Difficulty diff, long seconds);

void records_free(RecordNode *head);

int records_count(const RecordNode *head);

void records_format_time(long seconds, char *out, int out_size);

void records_format_date(time_t when, char *out, int out_size);

#endif /* RECORDS_H */
