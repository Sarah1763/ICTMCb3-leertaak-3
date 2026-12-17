#ifndef GAME_MANAGER_H
#define GAME_MANAGER_H

#include <stdint.h>
#include "../config.h"

void game_manager_init(void);

void game_manager_update(uint32_t opponent_x,
                         uint32_t opponent_y,
                         uint8_t player);

void game_manager_receive_seed(uint16_t seed);
void game_manager_receive_start(uint16_t seed, uint8_t game_mode);

void game_manager_receive_pause(void);

void game_manager_receive_resume(void);

void game_manager_receive_stop(void);

extern GameScreen current_screen;

#endif