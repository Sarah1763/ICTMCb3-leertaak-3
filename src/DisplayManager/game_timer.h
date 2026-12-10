#ifndef GAME_TIMER_H
#define GAME_TIMER_H

#include <stdint.h>

extern volatile uint32_t game_seconds;
extern volatile uint32_t countdown_seconds;

void game_timer_init(void);
void game_timer_start(void);
void game_timer_stop(void);
void game_timer_resume(void);

uint32_t game_timer_get_seconds(void);

uint16_t game_timer_get_milliseconds(void);

void game_timer_get_time(uint32_t *seconds,
                         uint16_t *milliseconds);

void countdown_start(uint16_t minutes);
void countdown_stop(void);
void countdown_resume(void);

uint32_t countdown_get_seconds(void);

void countdown_get_time(uint32_t *seconds,
                        uint16_t *milliseconds);

#endif /* GAME_TIMER_H */