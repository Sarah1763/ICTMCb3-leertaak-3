#include "game_manager.h"
#include "../Debug/debug.h"
#include "../InputHandler/input_handler.h"
#include "../GameLogic/game_logic.h"
#include "../MultiplayerManager/multiplayer_manager.h"
#include "../IRCommunication/ir_communication.h"
#include "../DisplayManager/display_manager.h"
#include "../DisplayManager/game_timer.h"
#include "../config.h"
#include <stdint.h>

static GameState game;
static uint8_t touch_was_pressed = 0;
static uint8_t loaded_gameover_screen = 0;
static uint8_t loaded_pause_screen = 0U;
GameScreen current_screen = MENU;

void game_manager_init(void)
{
    /*
     * Volgorde is belangrijk: debug eerst, zodat de andere modules tijdens
     * hun init al berichten kunnen sturen, en IR voor multiplayer, omdat
     * multiplayer via de IR-verbinding communiceert.
     */
    debug_init();
    input_init();
    game_init(&game);
    ir_init();
    multiplayer_init();
    display_init();
    game_timer_init();

    current_screen = MENU;

    display_draw_menu();
}

/*
 * Verwerkt één frame: invoer lezen, posities bijwerken, wisselen van
 * speler, multiplayergegevens uitwisselen en het scherm tekenen.
 * opponent_x, opponent_y en player gaan door naar game_update_player();
 * zie daar voor de betekenis.
 */
void game_manager_update(uint32_t opponent_x, uint32_t opponent_y,
                         uint8_t player)
{
    uint16_t touch_x, touch_y;

    // MENU
    if (current_screen == MENU)
    {
        loaded_gameover_screen = 0;

        if (touch_read_lcd(&touch_x, &touch_y))
        {
            if (!touch_was_pressed)
            {
                touch_was_pressed = 1;

                MenuAction action =
                    display_menu_handle_touch(touch_x, touch_y);

                switch (action)
                {
                case MENU_CONNECT:
                    debug_send_string("CONNECT geselecteerd\r\n");
                    break;

                case MENU_PLUNDER:
                    debug_send_string("PLUNDER geselecteerd\r\n");
                    break;

                case MENU_SURVIVAL:
                    debug_send_string("SURVIVAL geselecteerd\r\n");
                    current_screen = PLAYING;
                    lcd_draw_background(game.player1_lives, game.player2_lives);
                    game_timer_start();
                    break;

                case MENU_HIGHSCORE:
                    debug_send_string("HIGHSCORE geselecteerd\r\n");
                    break;

                case MENU_VOLUME:
                    debug_send_string("VOLUME geselecteerd\r\n");
                    break;

                default:
                    break;
                }
            }
        }
        else
        {
            touch_was_pressed = 0;
        }

        return;
    }

    // PLAYING
    if (current_screen == PLAYING)
    {
        loaded_gameover_screen = 0U;

        // Controleren of de pauzeknop wordt ingedrukt
        if (touch_read_lcd(&touch_x, &touch_y))
        {
            if (!touch_was_pressed)
            {
                touch_was_pressed = 1U;

                if ((touch_x >= 220U) && (touch_x < 248U) &&
                    (touch_y >= 2U) && (touch_y < 23U))
                {
                    current_screen = PAUSED;
                    loaded_pause_screen = 0U;
                    game_timer_stop();

                    debug_send_string("PAUZE geselecteerd\r\n");

                    return;
                }
            }
        }
        else
        {
            touch_was_pressed = 0U;
        }

        ControllerInput input;

        if (input_read(&input))
        {
            game_update_player(&game, &input,
                               opponent_x, opponent_y, player);
        }

        lcd_draw_clock();
        multiplayer_update(&game);
        display_draw_player(&game);
    }

    // PAUSED
    if (current_screen == PAUSED)
    {
        if (!loaded_pause_screen)
        {
            loaded_pause_screen = 1U;

            game_timer_stop();
            display_draw_pause_screen();
        }

        if (touch_read_lcd(&touch_x, &touch_y))
        {
            if (!touch_was_pressed)
            {
                touch_was_pressed = 1U;

                PauseAction action =
                    display_pause_handle_touch(touch_x, touch_y);

                switch (action)
                {
                case PAUSE_RESUME:
                    debug_send_string("HERVATTEN geselecteerd\r\n");
                    loaded_pause_screen = 0U;
                    current_screen = PLAYING;
                    lcd_draw_background(game.player1_lives,
                                        game.player2_lives);
                    game_timer_resume();
                    break;

                case PAUSE_MENU:
                    debug_send_string("HOOFDMENU geselecteerd\r\n");
                    loaded_pause_screen = 0U;
                    current_screen = MENU;
                    game_timer_stop();
                    game_init(&game);
                    display_draw_menu();
                    break;

                default:
                    break;
                }
            }
        }
        else
        {
            touch_was_pressed = 0U;
        }

        return;
    }

    // GAMEOVER
    if (current_screen == GAMEOVER)
    {
        if (!loaded_gameover_screen)
        {
            loaded_gameover_screen = 1;

            display_draw_game_over_screen(&game);
        }

        if (touch_read_lcd(&touch_x, &touch_y))
        {
            if (!touch_was_pressed)
            {
                touch_was_pressed = 1;

                GameoverAction action =
                    display_game_over_handle_touch(touch_x, touch_y);

                switch (action)
                {
                case GAMEOVER_PLAY_AGAIN:
                    debug_send_string("PLAY AGAIN geselecteerd\r\n");
                    current_screen = PLAYING;
                    game_init(&game);
                    game_timer_init();
                    lcd_draw_background(game.player1_lives, game.player2_lives);
                    game_timer_start();
                    break;

                case GAMEOVER_MENU:
                    debug_send_string("MENU geselecteerd\r\n");
                    current_screen = MENU;
                    game_init(&game);
                    display_draw_menu();
                    break;

                default:
                    break;
                }
            }
        }
        else
        {
            touch_was_pressed = 0;
        }
    }
}