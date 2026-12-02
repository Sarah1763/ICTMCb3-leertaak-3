#ifndef GAME_MANAGER_H
#define GAME_MANAGER_H
#include <stdint.h>
#include "../config.h"

void game_manager_init(void);
void game_manager_update(uint32_t opponent_x , uint32_t opponent_y, uint8_t player);
extern GameScreen current_screen;
#endif
