#ifndef GAME_LOGIC_H
#define GAME_LOGIC_H
#include <stdint.h>
#include "../InputHandler/input_handler.h"
typedef struct { int player_x,player_y; uint16_t score; uint8_t lives; } GameState;
void game_init(GameState *game);
void game_update_player(GameState *game,const ControllerInput *input);
#endif
