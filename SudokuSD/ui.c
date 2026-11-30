#include "ui.h"
#include "logger.h"
#include "solver.h"

#include "raylib.h"

#include <stdio.h>
#include <string.h>

#define BOARD_PX        540
#define CELL_PX         (BOARD_PX / BOARD_SIZE) 
#define BOARD_X         40
#define BOARD_Y         60
#define SIDE_X          (BOARD_X + BOARD_PX + 30)
#define SIDE_W          (WINDOW_WIDTH - SIDE_X - 30)

static const Color COL_BG          = { 250, 248, 244, 255 };
static const Color COL_GRID_THIN   = { 200, 200, 200, 255 };
static const Color COL_GRID_THICK  = {  40,  40,  40, 255 };
static const Color COL_TEXT_FIXED  = {  20,  20,  20, 255 }; 
static const Color COL_TEXT_USER   = {  35,  85, 160, 255 }; 
static const Color COL_TEXT_NOTES  = { 130, 130, 130, 255 };
static const Color COL_SEL         = { 200, 220, 250, 255 }; 
static const Color COL_HIGHLIGHT   = { 230, 238, 250, 255 }; 
static const Color COL_SAME_VALUE  = { 215, 228, 245, 255 };
static const Color COL_CONFLICT    = { 252, 215, 215, 255 };
static const Color COL_PANEL_BG    = { 245, 240, 232, 255 };
static const Color COL_BTN         = { 220, 215, 205, 255 };
static const Color COL_BTN_HOVER   = { 200, 195, 185, 255 };
static const Color COL_BTN_TEXT    = {  30,  30,  30, 255 };
static const Color COL_HEADER      = {  60,  60,  60, 255 };
static const Color COL_WIN_BG      = { 220, 245, 220, 230 };
static const Color COL_WIN_TEXT    = {  30,  90,  40, 255 };
static const Color COL_GIVEUP_BG   = { 245, 235, 215, 230 };
static const Color COL_PAUSE_BG    = { 230, 230, 235, 240 };

static Font g_font;
static bool g_font_loaded = false;

void ui_init(void)
{
    int codepoints[512];
    int count = 0;
    for (int c = 32; c < 127; c++)        codepoints[count++] = c;     
    for (int c = 0x0400; c < 0x0500; c++) codepoints[count++] = c;     
    codepoints[count++] = 0x2014;  
    codepoints[count++] = 0x00AB;  
    codepoints[count++] = 0x00BB;  
    codepoints[count++] = 0x2026;  

    if (FileExists("assets/font.ttf")) {
        g_font = LoadFontEx("assets/font.ttf", 48, codepoints, count);
        SetTextureFilter(g_font.texture, TEXTURE_FILTER_BILINEAR);
        g_font_loaded = true;
        log_msg("UI", "Шрифт assets/font.ttf загружен");
    } else {
        g_font = GetFontDefault();
        g_font_loaded = false;
        log_msg("UI", "assets/font.ttf не найден, используется встроенный шрифт Raylib");
    }
}

Font ui_get_font(void)
{
    return g_font;
}

bool ui_font_loaded(void)
{
    return g_font_loaded;
}

void ui_shutdown(void)
{
    if (g_font_loaded) {
        UnloadFont(g_font);
        g_font_loaded = false;
    }
}

static void draw_text(const char *s, int x, int y, int size, Color c)
{
    if (g_font_loaded) {
        DrawTextEx(g_font, s, (Vector2){ (float)x, (float)y }, (float)size, 1.0f, c);
    } else {
        DrawText(s, x, y, size, c);
    }
}

static int text_width(const char *s, int size)
{
    if (g_font_loaded) {
        Vector2 v = MeasureTextEx(g_font, s, (float)size, 1.0f);
        return (int)v.x;
    }
    return MeasureText(s, size);
}


typedef struct {
    Rectangle rect;
    const char *label;
} UIButton;


static bool button_draw(UIButton b, bool enabled)
{
    Vector2 mouse = GetMousePosition();
    bool hover = enabled && CheckCollisionPointRec(mouse, b.rect);
    bool clicked = hover && IsMouseButtonReleased(MOUSE_LEFT_BUTTON);

    Color bg = enabled ? (hover ? COL_BTN_HOVER : COL_BTN)
                       : (Color){ 230, 230, 230, 255 };
    DrawRectangleRec(b.rect, bg);
    DrawRectangleLinesEx(b.rect, 1.5f, COL_GRID_THICK);

    int font_size = 18;
    int tw = text_width(b.label, font_size);
    int tx = (int)(b.rect.x + (b.rect.width - tw) / 2);
    int ty = (int)(b.rect.y + (b.rect.height - font_size) / 2);
    Color tc = enabled ? COL_BTN_TEXT : (Color){ 160, 160, 160, 255 };
    draw_text(b.label, tx, ty, font_size, tc);

    return clicked;
}


static bool cell_has_conflict(const Board *b, int row, int col)
{
    int v = board_get_value(b, row, col);
    if (v == 0) return false;

    return !board_is_valid_placement(b, row, col, v);
}



static void draw_board(const Game *g)
{
    DrawRectangle(BOARD_X, BOARD_Y, BOARD_PX, BOARD_PX, WHITE);

    int sel_r = g->sel_row;
    int sel_c = g->sel_col;
    int sel_value = (sel_r >= 0 && sel_c >= 0)
                    ? board_get_value(&g->current, sel_r, sel_c)
                    : 0;

    for (int r = 0; r < BOARD_SIZE; r++) {
        for (int c = 0; c < BOARD_SIZE; c++) {
            int x = BOARD_X + c * CELL_PX;
            int y = BOARD_Y + r * CELL_PX;

            bool is_selected = (r == sel_r && c == sel_c);
            bool same_row    = (r == sel_r);
            bool same_col    = (c == sel_c);
            bool same_box    = (sel_r >= 0) &&
                               (r / BOX_SIZE == sel_r / BOX_SIZE) &&
                               (c / BOX_SIZE == sel_c / BOX_SIZE);
            int  this_value  = board_get_value(&g->current, r, c);
            bool same_value  = (sel_value != 0) && (this_value == sel_value);
            bool conflict    = cell_has_conflict(&g->current, r, c);

            if (is_selected) {
                DrawRectangle(x, y, CELL_PX, CELL_PX, COL_SEL);
            } else if (conflict) {
                DrawRectangle(x, y, CELL_PX, CELL_PX, COL_CONFLICT);
            } else if (same_value) {
                DrawRectangle(x, y, CELL_PX, CELL_PX, COL_SAME_VALUE);
            } else if (same_row || same_col || same_box) {
                DrawRectangle(x, y, CELL_PX, CELL_PX, COL_HIGHLIGHT);
            }
        }
    }

  
    for (int i = 1; i < BOARD_SIZE; i++) {
        DrawLine(BOARD_X + i * CELL_PX, BOARD_Y,
                 BOARD_X + i * CELL_PX, BOARD_Y + BOARD_PX, COL_GRID_THIN);
        DrawLine(BOARD_X, BOARD_Y + i * CELL_PX,
                 BOARD_X + BOARD_PX, BOARD_Y + i * CELL_PX, COL_GRID_THIN);
    }

    float thick = 3.0f;
    for (int i = 0; i <= BOARD_SIZE; i += BOX_SIZE) {
        DrawRectangle(BOARD_X + i * CELL_PX - 1, BOARD_Y - 1,
                      (int)thick, BOARD_PX + 2, COL_GRID_THICK);
        DrawRectangle(BOARD_X - 1, BOARD_Y + i * CELL_PX - 1,
                      BOARD_PX + 2, (int)thick, COL_GRID_THICK);
    }

    int big_font = 36;
    int note_font = 14;

    for (int r = 0; r < BOARD_SIZE; r++) {
        for (int c = 0; c < BOARD_SIZE; c++) {
            const Cell *cell = &g->current.cells[r][c];
            int x = BOARD_X + c * CELL_PX;
            int y = BOARD_Y + r * CELL_PX;

            if (cell->kind == CELL_VALUE) {
                char buf[2] = { (char)('0' + cell->data.value), 0 };
                Color tc = cell->is_fixed ? COL_TEXT_FIXED : COL_TEXT_USER;
                if (g->state == STATE_GAVE_UP && !cell->is_fixed) {
                    tc = (Color){ 170, 110,  30, 255 }; 
                }
                int tw = text_width(buf, big_font);
                int tx = x + (CELL_PX - tw) / 2;
                int ty = y + (CELL_PX - big_font) / 2 - 2;
                draw_text(buf, tx, ty, big_font, tc);
            } else if (cell->kind == CELL_NOTES) {
                for (int n = 1; n <= 9; n++) {
                    if (NOTE_HAS(cell->data.notes, n)) {
                        int nr = (n - 1) / 3;
                        int nc = (n - 1) % 3;
                        char buf[2] = { (char)('0' + n), 0 };
                        int sub_w = CELL_PX / 3;
                        int tw = text_width(buf, note_font);
                        int tx = x + nc * sub_w + (sub_w - tw) / 2;
                        int ty = y + nr * sub_w + (sub_w - note_font) / 2;
                        draw_text(buf, tx, ty, note_font, COL_TEXT_NOTES);
                    }
                }
            }
        }
    }
}

static int draw_side_panel(Game *g)
{
    DrawRectangle(SIDE_X, BOARD_Y, SIDE_W, BOARD_PX, COL_PANEL_BG);
    DrawRectangleLines(SIDE_X, BOARD_Y, SIDE_W, BOARD_PX, COL_GRID_THICK);

    int x = SIDE_X + 15;
    int y = BOARD_Y + 15;


    char buf[64];
    snprintf(buf, sizeof(buf), "Сложность: %s",
             difficulty_name(g->difficulty));
    draw_text(buf, x, y, 18, COL_HEADER);
    y += 28;

  
    char time_buf[16];
    records_format_time(game_get_elapsed_seconds(g), time_buf, sizeof(time_buf));
    snprintf(buf, sizeof(buf), "Время: %s", time_buf);
    draw_text(buf, x, y, 18, COL_HEADER);
    y += 28;

    snprintf(buf, sizeof(buf), "Ходов: %d", g->moves_count);
    draw_text(buf, x, y, 16, COL_HEADER);
    y += 30;

 
    snprintf(buf, sizeof(buf), "Режим: %s", g->note_mode ? "ЗАМЕТКИ" : "ЦИФРЫ");
    draw_text(buf, x, y, 16,
              g->note_mode ? (Color){ 35, 85, 160, 255 } : COL_HEADER);
    y += 30;


    int btn_h = 36;
    int btn_w = SIDE_W - 30;
    int gap = 8;
    int clicked = -1;

    const char *labels[6] = {
        "[N] Заметки",
        "[Del] Очистить",
        "[U] Отменить",
        "Пауза",       
        "[S] Сдаться",
        "В меню"
    };
    if (g->state == STATE_PAUSED) labels[3] = "[P] Продолжить";
    else                          labels[3] = "[P] Пауза";

    for (int i = 0; i < 6; i++) {
        UIButton b;
        b.rect = (Rectangle){ (float)x, (float)y, (float)btn_w, (float)btn_h };
        b.label = labels[i];
   
        bool enabled = true;
        if (i == 2 && g->history == NULL) enabled = false;
        if ((i == 0 || i == 1 || i == 4) && g->state != STATE_PLAYING) enabled = false;
        if (button_draw(b, enabled)) {
            clicked = i;
        }
        y += btn_h + gap;
    }

    return clicked;
}

static void draw_overlay_text_centered(const char *line1,
                                       const char *line2,
                                       const char *line3,
                                       Color bg, Color fg)
{
    int ow = 360, oh = 180;
    int ox = BOARD_X + (BOARD_PX - ow) / 2;
    int oy = BOARD_Y + (BOARD_PX - oh) / 2;

    DrawRectangle(ox, oy, ow, oh, bg);
    DrawRectangleLinesEx((Rectangle){ (float)ox, (float)oy, (float)ow, (float)oh },
                         2.0f, COL_GRID_THICK);

    int y = oy + 25;
    if (line1 && line1[0]) {
        int fs = 28;
        int tw = text_width(line1, fs);
        draw_text(line1, ox + (ow - tw) / 2, y, fs, fg);
        y += fs + 12;
    }
    if (line2 && line2[0]) {
        int fs = 20;
        int tw = text_width(line2, fs);
        draw_text(line2, ox + (ow - tw) / 2, y, fs, fg);
        y += fs + 8;
    }
    if (line3 && line3[0]) {
        int fs = 16;
        int tw = text_width(line3, fs);
        draw_text(line3, ox + (ow - tw) / 2, y, fs, fg);
    }
}

static void handle_mouse_click_on_board(Game *g)
{
    if (g->state != STATE_PLAYING) return;

    Vector2 m = GetMousePosition();
    if (m.x < BOARD_X || m.x >= BOARD_X + BOARD_PX) return;
    if (m.y < BOARD_Y || m.y >= BOARD_Y + BOARD_PX) return;

    int col = (int)((m.x - BOARD_X) / CELL_PX);
    int row = (int)((m.y - BOARD_Y) / CELL_PX);
    if (row < 0 || row >= BOARD_SIZE) return;
    if (col < 0 || col >= BOARD_SIZE) return;

    g->sel_row = row;
    g->sel_col = col;
}

static void handle_keyboard(Game *g)
{
    if (g->state != STATE_PLAYING) {
        if (g->state == STATE_PAUSED) {
            if (IsKeyPressed(KEY_P)) game_resume(g);
        }
        return;
    }


    if (g->sel_row < 0) g->sel_row = 0;
    if (g->sel_col < 0) g->sel_col = 0;
    if (IsKeyPressed(KEY_UP)    && g->sel_row > 0)              g->sel_row--;
    if (IsKeyPressed(KEY_DOWN)  && g->sel_row < BOARD_SIZE - 1) g->sel_row++;
    if (IsKeyPressed(KEY_LEFT)  && g->sel_col > 0)              g->sel_col--;
    if (IsKeyPressed(KEY_RIGHT) && g->sel_col < BOARD_SIZE - 1) g->sel_col++;

  
    for (int n = 1; n <= 9; n++) {
        int key1 = KEY_ONE + (n - 1);              
        int key2 = KEY_KP_1 + (n - 1);            
        if (IsKeyPressed(key1) || IsKeyPressed(key2)) {
            bool shift = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
            if (shift || g->note_mode) {
                game_input_note(g, n);
            } else {
                game_input_value(g, n);
            }
        }
    }


    if (IsKeyPressed(KEY_ZERO) || IsKeyPressed(KEY_KP_0)
        || IsKeyPressed(KEY_BACKSPACE) || IsKeyPressed(KEY_DELETE)) {
        game_clear_selected(g);
    }

    if (IsKeyPressed(KEY_U)) game_undo(g);
    if (IsKeyPressed(KEY_N)) g->note_mode = !g->note_mode;
    if (IsKeyPressed(KEY_P)) game_pause(g);
    if (IsKeyPressed(KEY_S)) {
 
        log_msg("UI", "Кнопка 'Сдаться' (S)");
        game_give_up(g);
    }
}


void ui_frame_play(Game *g,
                   RecordNode **records_head_ptr,
                   bool *want_back_to_menu)
{
    *want_back_to_menu = false;

    if (IsMouseButtonReleased(MOUSE_LEFT_BUTTON)) {
        handle_mouse_click_on_board(g);
    }
    if (IsMouseButtonReleased(MOUSE_RIGHT_BUTTON) && g->state == STATE_PLAYING) {
        g->note_mode = !g->note_mode;
    }

    if (IsKeyPressed(KEY_ESCAPE)) {
        *want_back_to_menu = true;
    }
    handle_keyboard(g);

    if (g->state == STATE_PLAYING) {
        if (game_check_win(g)) {
            *records_head_ptr = records_add(*records_head_ptr,
                                            g->difficulty, g->final_seconds);
            records_save(*records_head_ptr);
        }
    }

    BeginDrawing();
    ClearBackground(COL_BG);

    draw_text("СУДОКУ", BOARD_X, 15, 28, COL_HEADER);

    draw_board(g);
    int btn = draw_side_panel(g);

    if (btn == 0 && g->state == STATE_PLAYING) g->note_mode = !g->note_mode;
    if (btn == 1) game_clear_selected(g);
    if (btn == 2) game_undo(g);
    if (btn == 3) {
        if (g->state == STATE_PLAYING)  game_pause(g);
        else if (g->state == STATE_PAUSED) game_resume(g);
    }
    if (btn == 4 && g->state == STATE_PLAYING) {
        log_msg("UI", "Кнопка 'Сдаться'");
        game_give_up(g);
    }
    if (btn == 5) {
        *want_back_to_menu = true;
    }

    if (g->state == STATE_PAUSED) {
        draw_overlay_text_centered("ПАУЗА", "Нажмите P или кнопку",
                                   "чтобы продолжить",
                                   COL_PAUSE_BG, COL_HEADER);
    } else if (g->state == STATE_WON) {
        char t[16];
        records_format_time(g->final_seconds, t, sizeof(t));
        char line2[64];
        snprintf(line2, sizeof(line2), "Сложность %s, время %s",
                 difficulty_name(g->difficulty), t);
        draw_overlay_text_centered("ПОБЕДА!", line2,
                                   "Нажмите кнопку: в меню",
                                   COL_WIN_BG, COL_WIN_TEXT);
    } else if (g->state == STATE_GAVE_UP) {
        draw_overlay_text_centered("Решение показано",
                                   "Партия не засчитана",
                                   "Нажмите кнопку: в меню",
                                   COL_GIVEUP_BG, COL_HEADER);
    }

    EndDrawing();
}
