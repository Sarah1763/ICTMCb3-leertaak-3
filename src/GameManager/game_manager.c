#include "game_manager.h"
#include "../Debug/debug.h"
#include "../InputHandler/input_handler.h"
#include "../GameLogic/game_logic.h"
#include "../MultiplayerManager/multiplayer_manager.h"
#include "../IRCommunication/ir_communication.h"
#include "../DisplayManager/display_manager.h"

static GameState game;

void game_manager_init(void)
{
    debug_init();
    input_init();
    game_init(&game);
    ir_init();
    multiplayer_init();
    display_init();
    display_draw_game(&game);
}

void game_manager_update(void)
{
    ControllerInput input;

    if (input_read(&input))
    {
        game_update_player(&game, &input);
    }

    game_check_switch(&game);
    multiplayer_update(&game);
    display_draw_game(&game);
}
