#ifndef GAME_LOGIC_H
#define GAME_LOGIC_H
#include <stdint.h>
#include "../InputHandler/input_handler.h"
typedef struct
{
    int player_x;
    int player_y;

    int player2_x;
    int player2_y;

    int active_player;

} GameState;
void game_init(GameState *game);
void game_update_player(GameState *g, const ControllerInput *i, uint32_t opponent_x , uint32_t opponent_y, int8_t player);
void game_check_switch(GameState *g);
#endif
