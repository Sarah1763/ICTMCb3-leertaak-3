#ifndef DISPLAY_MANAGER_H
#define DISPLAY_MANAGER_H
#include "../GameLogic/game_logic.h"
void display_init(void);
void display_draw_menu(void);
void display_draw_game(const GameState *game);
void display_reset(void);
#endif
