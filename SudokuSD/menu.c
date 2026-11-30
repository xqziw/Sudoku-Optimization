#include "menu.h"
#include "ui.h"
#include "logger.h"

#include "raylib.h"

#include <stdio.h>
#include <string.h>

static const Color M_BG          = { 250, 248, 244, 255 };
static const Color M_BTN         = { 220, 215, 205, 255 };
static const Color M_BTN_HOVER   = { 200, 195, 185, 255 };
static const Color M_BTN_TEXT    = {  30,  30,  30, 255 };
static const Color M_HEADER      = {  40,  40,  40, 255 };
static const Color M_BORDER      = {  40,  40,  40, 255 };
static const Color M_ACCENT      = {  35,  85, 160, 255 };
static const Color M_DIM         = { 110, 110, 110, 255 };

static void m_text(const char *s, int x, int y, int size, Color c)
{
    if (ui_font_loaded()) {
        DrawTextEx(ui_get_font(), s,
                   (Vector2){ (float)x, (float)y }, (float)size, 1.0f, c);
    } else {
        DrawText(s, x, y, size, c);
    }
}

static int m_tw(const char *s, int size)
{
    if (ui_font_loaded()) {
        Vector2 v = MeasureTextEx(ui_get_font(), s, (float)size, 1.0f);
        return (int)v.x;
    }
    return MeasureText(s, size);
}

typedef struct {
    Rectangle rect;
    const char *label;
} MButton;

static bool m_button(MButton b)
{
    Vector2 mouse = GetMousePosition();
    bool hover = CheckCollisionPointRec(mouse, b.rect);
    bool clicked = hover && IsMouseButtonReleased(MOUSE_LEFT_BUTTON);
    DrawRectangleRec(b.rect, hover ? M_BTN_HOVER : M_BTN);
    DrawRectangleLinesEx(b.rect, 1.5f, M_BORDER);
    int fs = 20;
    int tw = m_tw(b.label, fs);
    m_text(b.label,
           (int)(b.rect.x + (b.rect.width - tw) / 2),
           (int)(b.rect.y + (b.rect.height - fs) / 2),
           fs, M_BTN_TEXT);
    return clicked;
}


static bool g_exit_requested = false;

bool menu_exit_requested(void)
{
    return g_exit_requested;
}


void menu_frame_main(Game *g)
{
    if (IsKeyPressed(KEY_F1)) {
        g->state = STATE_HELP;
    }

    BeginDrawing();
    ClearBackground(M_BG);

    const char *title = "СУДОКУ";
    int tfs = 64;
    int tw = m_tw(title, tfs);
    m_text(title, (WINDOW_WIDTH - tw) / 2, 80, tfs, M_HEADER);

    int sfs = 16;
 

    int btn_w = 280;
    int btn_h = 50;
    int gap = 14;
    int x = (WINDOW_WIDTH - btn_w) / 2;
    int y = 220;

    const char *labels[6] = {
        "Новая игра",
        "Демо (бот решает)",
        "Рекорды",
        "Справка (F1)",
        "О программе",
        "Выход"
    };

    for (int i = 0; i < 6; i++) {
        MButton b;
        b.rect = (Rectangle){ (float)x, (float)y, (float)btn_w, (float)btn_h };
        b.label = labels[i];
        if (m_button(b)) {
            switch (i) {
                case 0: g->state = STATE_DIFF;    break;
                case 1: g->state = STATE_DEMO;    break;
                case 2: g->state = STATE_RECORDS; break;
                case 3: g->state = STATE_HELP;    break;
                case 4: g->state = STATE_ABOUT;   break;
                case 5:
                    log_msg("MENU", "Запрошен выход через меню");
                    g_exit_requested = true;
                    break;
            }
        }
        y += btn_h + gap;
    }


    EndDrawing();
}


void menu_frame_difficulty(Game *g)
{
    if (IsKeyPressed(KEY_ESCAPE)) {
        g->state = STATE_MENU;
    }

    BeginDrawing();
    ClearBackground(M_BG);

    const char *title = "Выберите сложность";
    int tfs = 36;
    int tw = m_tw(title, tfs);
    m_text(title, (WINDOW_WIDTH - tw) / 2, 100, tfs, M_HEADER);

    int btn_w = 320;
    int btn_h = 60;
    int gap = 16;
    int x = (WINDOW_WIDTH - btn_w) / 2;
    int y = 200;

    const char *labels[3] = {
        "Легко (40 пустых клеток)",
        "Средне (50 пустых клеток)",
        "Сложно (58 пустых клеток)"
    };
    Difficulty diffs[3] = { DIFF_EASY, DIFF_MEDIUM, DIFF_HARD };

    for (int i = 0; i < 3; i++) {
        MButton b;
        b.rect = (Rectangle){ (float)x, (float)y, (float)btn_w, (float)btn_h };
        b.label = labels[i];
        if (m_button(b)) {
            const char *gen_msg = "Генерация судоку...";
            int gw = m_tw(gen_msg, 24);
            m_text(gen_msg, (WINDOW_WIDTH - gw) / 2, WINDOW_HEIGHT - 80,
                   24, M_ACCENT);
            EndDrawing();

            if (game_start_new(g, diffs[i])) {
                g->state = STATE_PLAYING;
            } else {
                log_msg("MENU", "ОШИБКА: не удалось сгенерировать судоку");
                g->state = STATE_MENU;
            }
            return;
        }
        y += btn_h + gap;
    }

    MButton back;
    back.rect = (Rectangle){ (float)x, (float)(y + 20), (float)btn_w, 40.0f };
    back.label = "Назад";
    if (m_button(back)) g->state = STATE_MENU;

    EndDrawing();
}


static float g_records_scroll = 0.0f;

void menu_frame_records(Game *g, const RecordNode *records_head)
{
    if (IsKeyPressed(KEY_ESCAPE)) {
        g_records_scroll = 0.0f;
        g->state = STATE_MENU;
        return;
    }
    g_records_scroll -= GetMouseWheelMove() * 30.0f;
    if (g_records_scroll < 0) g_records_scroll = 0;

    BeginDrawing();
    ClearBackground(M_BG);

    const char *title = "Таблица рекордов";
    int tfs = 32;
    int tw = m_tw(title, tfs);
    m_text(title, (WINDOW_WIDTH - tw) / 2, 30, tfs, M_HEADER);

    int col_x[3] = { 80, 380, 580 };
    int header_y = 90;
    m_text("Дата и время",   col_x[0], header_y, 18, M_ACCENT);
    m_text("Сложность",       col_x[1], header_y, 18, M_ACCENT);
    m_text("Время решения",   col_x[2], header_y, 18, M_ACCENT);
    DrawLine(50, header_y + 26, WINDOW_WIDTH - 50, header_y + 26, M_BORDER);
    int list_top = header_y + 36;
    int list_bottom = WINDOW_HEIGHT - 70;
    BeginScissorMode(0, list_top, WINDOW_WIDTH, list_bottom - list_top);

    int count = records_count(records_head);
    if (count == 0) {
        const char *empty = "Пока нет ни одной победы. Сыграйте партию!";
        int fs = 18;
        int ew = m_tw(empty, fs);
        m_text(empty, (WINDOW_WIDTH - ew) / 2, list_top + 40, fs, M_DIM);
    } else {
        int y = list_top - (int)g_records_scroll;
        int row_h = 26;
        char date_buf[32];
        char time_buf[16];
        for (const RecordNode *n = records_head; n != NULL; n = n->next) {
            records_format_date(n->rec.when, date_buf, sizeof(date_buf));
            records_format_time(n->rec.seconds, time_buf, sizeof(time_buf));
            m_text(date_buf,                            col_x[0], y, 16, M_HEADER);
            m_text(difficulty_name(n->rec.difficulty),   col_x[1], y, 16, M_HEADER);
            m_text(time_buf,                            col_x[2], y, 16, M_HEADER);
            y += row_h;
        }
    }
    EndScissorMode();

    if (count > 18) {
        const char *hint = "Прокрутка колесом мыши";
        int fs = 14;
        int hw = m_tw(hint, fs);
        m_text(hint, (WINDOW_WIDTH - hw) / 2, list_bottom + 6, fs, M_DIM);
    }

    MButton back;
    back.rect = (Rectangle){ (float)(WINDOW_WIDTH / 2 - 100),
                             (float)(WINDOW_HEIGHT - 50),
                             200.0f, 36.0f };
    back.label = "Назад";
    if (m_button(back)) {
        g_records_scroll = 0.0f;
        g->state = STATE_MENU;
    }

    EndDrawing();
}



void menu_frame_help(Game *g)
{
    if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_F1)) {
        g->state = STATE_MENU;
        return;
    }

    BeginDrawing();
    ClearBackground(M_BG);

    const char *title = "Справка";
    int tfs = 32;
    int tw = m_tw(title, tfs);
    m_text(title, (WINDOW_WIDTH - tw) / 2, 30, tfs, M_HEADER);

    int x = 80;
    int y = 90;
    int line = 24;

    m_text("Правила судоку:", x, y, 20, M_ACCENT); y += line + 4;
    m_text("Заполните доску цифрами от 1 до 9 так, чтобы в каждой",      x, y, 16, M_HEADER); y += line;
    m_text("строке, столбце и блоке 3x3 каждая цифра встречалась",        x, y, 16, M_HEADER); y += line;
    m_text("ровно один раз. Чёрные цифры даны изначально и неизменяемы.", x, y, 16, M_HEADER);
    y += line + 12;

    m_text("Управление мышью:", x, y, 20, M_ACCENT); y += line + 4;
    m_text("Левый клик   - выбрать клетку",                  x, y, 16, M_HEADER); y += line;
    m_text("Правый клик  - переключить режим заметок",       x, y, 16, M_HEADER); y += line;
    m_text("Кнопки справа - действия (Отменить, Сдаться...)",x, y, 16, M_HEADER);
    y += line + 12;

    m_text("Управление клавиатурой:", x, y, 20, M_ACCENT); y += line + 4;
    m_text("Стрелки      - перемещение по клеткам",            x, y, 16, M_HEADER); y += line;
    m_text("1-9          - ввести цифру",                      x, y, 16, M_HEADER); y += line;
    m_text("Shift + 1-9  - переключить заметку",               x, y, 16, M_HEADER); y += line;
    m_text("0 / Del / Bk - очистить клетку",                   x, y, 16, M_HEADER); y += line;
    m_text("U            - отменить последний ход",            x, y, 16, M_HEADER); y += line;
    m_text("N            - переключить режим заметок",         x, y, 16, M_HEADER); y += line;
    m_text("P            - пауза / продолжить",                x, y, 16, M_HEADER); y += line;
    m_text("S            - сдаться (показать решение)",        x, y, 16, M_HEADER); y += line;
    m_text("F1           - открыть эту справку",               x, y, 16, M_HEADER);

    MButton back;
    back.rect = (Rectangle){ (float)(WINDOW_WIDTH / 2 - 100),
                             (float)(WINDOW_HEIGHT - 50),
                             200.0f, 36.0f };
    back.label = "Назад";
    if (m_button(back)) g->state = STATE_MENU;

    EndDrawing();
}


void menu_frame_about(Game *g)
{
    if (IsKeyPressed(KEY_ESCAPE)) {
        g->state = STATE_MENU;
        return;
    }

    BeginDrawing();
    ClearBackground(M_BG);

    const char *title = "О программе";
    int tfs = 32;
    int tw = m_tw(title, tfs);
    m_text(title, (WINDOW_WIDTH - tw) / 2, 30, tfs, M_HEADER);

    int x = 120;
    int y = 110;
    int line = 26;

    m_text("Курсовая работа: Генерация и решение судоку",   x, y, 18, M_HEADER); y += line + 6;

    m_text("Авторы:",                                       x, y, 18, M_ACCENT); y += line;
    m_text("  Новиков Артем Алексеевич",                              x, y, 16, M_HEADER); y += line;
    m_text("  Трифонов Матвей Антонович",                              x, y, 16, M_HEADER); y += line + 8;

    m_text("Группа: 5131001/50601",                        x, y, 18, M_HEADER); y += line;
    m_text("ВУЗ: Санкт-Петербургский Политехнический Университет Петра Великого",                               x, y, 18, M_HEADER); y += line;
    m_text("Институт/факультет: ИКНК",                x, y, 18, M_HEADER); y += line;
    m_text("Кафедра: Высшая школа кибербезопастности",                           x, y, 18, M_HEADER); y += line;
    m_text("Год: 2026",                                     x, y, 18, M_HEADER); y += line + 12;

    MButton back;
    back.rect = (Rectangle){ (float)(WINDOW_WIDTH / 2 - 100),
                             (float)(WINDOW_HEIGHT - 50),
                             200.0f, 36.0f };
    back.label = "Назад";
    if (m_button(back)) g->state = STATE_MENU;

    EndDrawing();
}


static bool   g_demo_initialized = false;
static Board  g_demo_state;
static Board  g_demo_solution;
static Board  g_demo_puzzle;
static int    g_demo_order[BOARD_CELLS];
static int    g_demo_empty_count = 0;
static int    g_demo_step = 0;
static float  g_demo_timer = 0.0f;
static const float DEMO_STEP_DELAY = 0.08f;

static void demo_init(void)
{
    if (!generator_make(&g_demo_puzzle, &g_demo_solution, DIFF_MEDIUM)) {
        log_msg("MENU", "ОШИБКА: не удалось сгенерировать судоку для демо");
        board_clear(&g_demo_puzzle);
        board_clear(&g_demo_solution);
    }
    board_copy(&g_demo_state, &g_demo_puzzle);

    g_demo_empty_count = 0;
    for (int i = 0; i < BOARD_CELLS; i++) {
        int r = i / BOARD_SIZE;
        int c = i % BOARD_SIZE;
        if (board_get_value(&g_demo_puzzle, r, c) == 0) {
            g_demo_order[g_demo_empty_count++] = i;
        }
    }
    g_demo_step = 0;
    g_demo_timer = 0.0f;
    g_demo_initialized = true;
    log_msg("MENU", "Демо инициализировано, пустых клеток: %d",
            g_demo_empty_count);
}

static void demo_reset(void)
{
    g_demo_initialized = false;
    g_demo_step = 0;
    g_demo_timer = 0.0f;
    g_demo_empty_count = 0;
}

void menu_frame_demo(Game *g)
{

    if (!g_demo_initialized) {
        BeginDrawing();
        ClearBackground(M_BG);
        const char *msg = "Генерация судоку для демо...";
        int mw = m_tw(msg, 24);
        m_text(msg, (WINDOW_WIDTH - mw) / 2,
               WINDOW_HEIGHT / 2 - 12, 24, M_ACCENT);
        EndDrawing();
        demo_init();
        return;
    }

    if (IsKeyPressed(KEY_ESCAPE)) {
        demo_reset();
        g->state = STATE_MENU;
        return;
    }

    g_demo_timer += GetFrameTime();
    while (g_demo_timer >= DEMO_STEP_DELAY && g_demo_step < g_demo_empty_count) {
        g_demo_timer -= DEMO_STEP_DELAY;
        int idx = g_demo_order[g_demo_step];
        int r = idx / BOARD_SIZE;
        int c = idx % BOARD_SIZE;
        int v = board_get_value(&g_demo_solution, r, c);
        board_set_value(&g_demo_state, r, c, v);
        g_demo_step++;
    }

    BeginDrawing();
    ClearBackground(M_BG);

    const char *title = "Демо: бот решает судоку";
    int tfs = 24;
    int tw = m_tw(title, tfs);
    m_text(title, (WINDOW_WIDTH - tw) / 2, 15, tfs, M_HEADER);

    int board_px = 540;
    int cell_px = board_px / BOARD_SIZE;
    int bx = (WINDOW_WIDTH - board_px) / 2;
    int by = 60;

    DrawRectangle(bx, by, board_px, board_px, WHITE);

    for (int i = 1; i < BOARD_SIZE; i++) {
        DrawLine(bx + i * cell_px, by,
                 bx + i * cell_px, by + board_px,
                 (Color){ 200, 200, 200, 255 });
        DrawLine(bx, by + i * cell_px,
                 bx + board_px, by + i * cell_px,
                 (Color){ 200, 200, 200, 255 });
    }
    for (int i = 0; i <= BOARD_SIZE; i += BOX_SIZE) {
        DrawRectangle(bx + i * cell_px - 1, by - 1, 3, board_px + 2, M_BORDER);
        DrawRectangle(bx - 1, by + i * cell_px - 1, board_px + 2, 3, M_BORDER);
    }

    int fs = 36;
    for (int r = 0; r < BOARD_SIZE; r++) {
        for (int cc = 0; cc < BOARD_SIZE; cc++) {
            int v = board_get_value(&g_demo_state, r, cc);
            if (v == 0) continue;
            bool fixed = board_get_value(&g_demo_puzzle, r, cc) != 0;
            char buf[2] = { (char)('0' + v), 0 };
            int tw2 = m_tw(buf, fs);
            int tx = bx + cc * cell_px + (cell_px - tw2) / 2;
            int ty = by + r * cell_px + (cell_px - fs) / 2 - 2;
            m_text(buf, tx, ty, fs, fixed ? M_HEADER : M_ACCENT);
        }
    }

    char buf[128];
    if (g_demo_step < g_demo_empty_count) {
        int percent = g_demo_empty_count > 0
                      ? (g_demo_step * 100) / g_demo_empty_count
                      : 100;
        snprintf(buf, sizeof(buf), "Заполнено %d из %d клеток (%d%%)",
                 g_demo_step, g_demo_empty_count, percent);
    } else {
        snprintf(buf, sizeof(buf), "Готово! Решение найдено.");
    }
    int bw = m_tw(buf, 18);
    m_text(buf, (WINDOW_WIDTH - bw) / 2, by + board_px + 15, 18, M_DIM);

    MButton back;
    back.rect = (Rectangle){ (float)(WINDOW_WIDTH / 2 - 100),
                             (float)(WINDOW_HEIGHT - 50),
                             200.0f, 36.0f };
    back.label = "Назад ";
    if (m_button(back)) {
        demo_reset();
        g->state = STATE_MENU;
    }

    EndDrawing();
}
