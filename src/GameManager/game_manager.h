#ifndef GAME_MANAGER_H
#define GAME_MANAGER_H
#include <stdint.h>
void game_manager_init(void);
void game_manager_update(uint32_t opponent_x , uint32_t opponent_y, uint8_t player);
void game_manager_receive_seed(uint16_t seed);
#endif
