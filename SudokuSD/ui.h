#ifndef UI_H
#define UI_H

#include "game.h"
#include "records.h"

#define WINDOW_WIDTH  900
#define WINDOW_HEIGHT 700

void ui_init(void);
void ui_shutdown(void);

#include "raylib.h"
Font ui_get_font(void);
bool ui_font_loaded(void);

void ui_frame_play(Game *g,
                   RecordNode **records_head_ptr,
                   bool *want_back_to_menu);

#endif /* UI_H */
