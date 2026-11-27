#include "game_manager.h"
#include "../Debug/debug.h"
#include "../InputHandler/input_handler.h"
#include "../GameLogic/game_logic.h"
#include "../MultiplayerManager/multiplayer_manager.h"
#include "../IRCommunication/ir_communication.h"
#include "../DisplayManager/display_manager.h"
#include "../config.h"
#include <stdint.h>

static GameState game;
GameScreen current_screen = MENU;
static uint8_t touch_was_pressed = 0;
uint8_t player_lives = 3;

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

    // Startpositie direct tekenen, anders blijft het scherm leeg.
    display_draw_game(&game);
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
                        lcd_draw_background();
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
        // Reset touchscreenstatus wanneer je het menu verlaat
        touch_was_pressed = 0;

        ControllerInput input;

        if (input_read(&input))
        {
            game_update_player(&game, &input, opponent_x, opponent_y, player);
        }

        lcd_draw_clock();
        game_check_switch(&game);
        multiplayer_update(&game);
        display_draw_game(&game);
    }
}