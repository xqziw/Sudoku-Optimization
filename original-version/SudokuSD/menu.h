#ifndef MENU_H
#define MENU_H

#include "game.h"
#include "records.h"

void menu_frame_main(Game *g);

void menu_frame_difficulty(Game *g);

void menu_frame_records(Game *g, const RecordNode *records_head);

void menu_frame_help(Game *g);

void menu_frame_about(Game *g);

void menu_frame_demo(Game *g);


bool menu_exit_requested(void);

#endif /* MENU_H */
