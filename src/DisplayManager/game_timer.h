#ifndef GAME_TIMER_H
#define GAME_TIMER_H

#include <stdint.h>

extern volatile uint32_t game_seconds;

void game_timer_init(void);
void game_timer_start(void);
void game_timer_stop(void);
uint32_t game_timer_get_seconds(void);

#endif