#include "game_manager.h"
#include "../Debug/debug.h"
#include "../InputHandler/input_handler.h"
#include "../GameLogic/game_logic.h"
#include "../MultiplayerManager/multiplayer_manager.h"
#include "../IRCommunication/ir_communication.h"
#include "../DisplayManager/display_manager.h"
#include "../GameLogic/meteor_logic.h"
#include "../DisplayManager/meteor.h"
#include "../DisplayManager/background.h"
#include "../DisplayManager/game_timer.h"
#include "../config.h"
#include <stdint.h>
#include <stddef.h>

static GameState game;
static uint8_t touch_was_pressed = 0;
static uint8_t loaded_gameover_screen = 0;
GameScreen current_screen = MENU;

static uint16_t meteor_seed = 0;

// Index van de eerstvolgende onverwerkte meteoriet
static uint16_t current_meteor_index = 0;
// Index van de eerstvolgende nog niet getekende waarschuwing
static uint16_t next_warning_index = 0;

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


// Verwerk alle actieve meteorieten
static void update_meteor(void)
{
    uint32_t elapsed_seconds = game_timer_get_seconds();
    uint16_t meteor_count = meteor_get_count();

    // Verwerk alle bereikte inslagmomenten
    while (current_meteor_index < meteor_count)
    {
        const MeteorEvent *meteor =
            meteor_get_event(current_meteor_index);

        if (meteor_get_state(meteor, elapsed_seconds)
            != METEOR_IMPACT)
        {
            break;
        }

        // Herstel de achtergrond
        lcd_draw_background_region(
            meteor->x - METEOR_RADIUS,
            meteor->y - METEOR_RADIUS,
            METEOR_RADIUS * 2 + 1,
            METEOR_RADIUS * 2 + 1
        );

        current_meteor_index++;
    }

    // Genereer een nieuwe groep wanneer de vorige klaar is
    if (meteor_count > 0 &&
        current_meteor_index >= meteor_count)
    {
        meteor_generate_next_group();

        current_meteor_index = 0;
        next_warning_index = 0;

        return;
    }

    // Teken alleen nieuwe waarschuwingen
    while (next_warning_index < meteor_count)
    {
        const MeteorEvent *meteor =
            meteor_get_event(next_warning_index);

        if (meteor_get_state(meteor, elapsed_seconds)
            != METEOR_WARNING)
        {
            break;
        }

        lcd_draw_meteor_warning(meteor->x, meteor->y);

        next_warning_index++;
    }
}
void game_manager_receive_seed(uint16_t seed)
{
    // Negeer seedberichten tijdens een actief potje
    if (current_screen != MENU)
    {
        return;
    }

    meteor_seed = seed;

    meteor_generate_planning(meteor_seed);

    current_meteor_index = 0;
    next_warning_index = 0;

    current_screen = PLAYING;

    lcd_draw_background();
    game_timer_start();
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
        // Verander de seed zolang de speler in het menu zit
        meteor_seed++;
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
                        ir_become_host();
                        break;

                    case MENU_PLUNDER:
                        debug_send_string("PLUNDER geselecteerd\r\n");
                        break;

                    case MENU_SURVIVAL:
                        // ir_send_seed(meteor_seed);
                        debug_send_string("SURVIVAL geselecteerd\r\n");

                        // Voorkom een ongeldige seed
                        if (meteor_seed == 0)
                        {
                            meteor_seed = 1;
                        }

                        // Verstuur de seed naar de andere Arduino
                        ir_send_seed(meteor_seed);

                        debug_send_string("Seed verstuurd: ");
                        debug_send_number(meteor_seed);
                        debug_send_string("\r\n");

                        // Genereer de meteorietplanning
                        meteor_generate_planning(meteor_seed);

                        // Reset de meteorietstatus voor een nieuw potje
                        current_meteor_index = 0;
                        next_warning_index = 0;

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
        loaded_gameover_screen = 0;

        // Reset touchscreenstatus wanneer je het menu verlaat
        touch_was_pressed = 0;

        ControllerInput input;

        if (input_read(&input))
        {
            game_update_player(&game, &input, opponent_x, opponent_y, player);
        }

        lcd_draw_clock();
        multiplayer_update(&game);
        update_meteor();
        display_draw_player(&game);
    }

    // GAMEOVER
    if (current_screen == GAMEOVER)
    {
        if(!loaded_gameover_screen){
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