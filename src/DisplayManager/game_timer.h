#ifndef GAME_TIMER_H
#define GAME_TIMER_H

#include <stdint.h>

extern volatile uint32_t game_seconds;

void game_timer_init(void);
void game_timer_start(void);
void game_timer_stop(void);
void game_timer_resume(void);

#endif /* GAME_TIMER_H */