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

void game_manager_init(void)
{
    debug_init();
    input_init();
    game_init(&game);
    ir_init();
    multiplayer_init();
    display_init();

    current_screen = MENU;

    display_draw_menu();
}

void game_manager_update(uint32_t opponent_x, uint32_t opponent_y, uint8_t player)
{
    if (current_screen == MENU)
    {
        ControllerInput input;

        // if (input_read(&input))
        // {
        //     current_screen = PLAYING;
        //     display_reset();
        //     display_draw_game(&game);
        // }

        return;
    }

    if (current_screen == PLAYING)
    {
        ControllerInput input;

        if (input_read(&input))
        {
            game_update_player(&game, &input,
                              opponent_x, opponent_y, player);
        }

        game_check_switch(&game);
        multiplayer_update(&game);
        display_draw_game(&game);
    }
}
