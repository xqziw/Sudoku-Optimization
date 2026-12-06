#include "raylib.h"

#include "logger.h"
#include "board.h"
#include "generator.h"
#include "game.h"
#include "records.h"
#include "ui.h"
#include "menu.h"

int main(void)
{

    logger_init();

    SetTraceLogLevel(LOG_WARNING);
    InitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "Sudoku");
    SetTargetFPS(60);
    ui_init();


    generator_init_rng();

    Game game;
    game_init(&game);

    RecordNode *records = records_load();

    log_msg(NULL, "Инициализация завершена, вход в главный цикл");


    while (!WindowShouldClose()) {
 
        if (menu_exit_requested()) {
            break;
        }

        switch (game.state) {
            case STATE_MENU: {
                menu_frame_main(&game);
                break;
            }
            case STATE_DIFF: {
                menu_frame_difficulty(&game);
                break;
            }
            case STATE_PLAYING:
            case STATE_PAUSED:
            case STATE_WON:
            case STATE_GAVE_UP: {
                bool want_back = false;
                ui_frame_play(&game, &records, &want_back);
                if (want_back) {
                    game.state = STATE_MENU;
                }
                break;
            }
            case STATE_DEMO: {
                menu_frame_demo(&game);
                break;
            }
            case STATE_RECORDS: {
                menu_frame_records(&game, records);
                break;
            }
            case STATE_HELP: {
                menu_frame_help(&game);
                break;
            }
            case STATE_ABOUT: {
                menu_frame_about(&game);
                break;
            }
            default: {
                log_msg(NULL, "ВНИМАНИЕ: неизвестное состояние %d, переход в меню",
                        game.state);
                game.state = STATE_MENU;
                break;
            }
        }
    }


    log_msg(NULL, "Выход из главного цикла, освобождение ресурсов");

    records_save(records);
    records_free(records);

    game_free(&game);

    ui_shutdown();
    CloseWindow();

    logger_shutdown();

    return 0;
}
