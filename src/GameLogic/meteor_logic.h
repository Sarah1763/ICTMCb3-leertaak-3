#ifndef METEOR_LOGIC_H
#define METEOR_LOGIC_H

#include <stdint.h>

typedef struct __attribute__((packed))
{
    uint16_t x;
    uint8_t y;
    uint32_t impact_time;
} MeteorEvent;

_Static_assert(sizeof(MeteorEvent) == 7,
               "MeteorEvent moet 7 bytes groot zijn");

typedef enum
{
    METEOR_WAITING,
    METEOR_WARNING,
    METEOR_FALLING,
    METEOR_IMPACT,
    METEOR_FINISHED
} MeteorState;

uint16_t meteor_make_seed(uint16_t seed, uint8_t difficulty);

uint8_t meteor_get_difficulty(void);

void meteor_init_rng(uint16_t seed);

void meteor_generate_position(MeteorEvent *meteor);

void meteor_generate_planning(uint16_t seed);

void meteor_generate_next_group(void);

uint16_t meteor_get_count(void);

const MeteorEvent *meteor_get_event(uint16_t index);

MeteorState meteor_get_state(const MeteorEvent *meteor,
                             uint32_t elapsed_seconds,
                             uint16_t elapsed_milliseconds);

void meteor_get_falling_position(
    const MeteorEvent *meteor,
    uint16_t elapsed_milliseconds,
    int *x,
    int *y);

uint8_t meteor_hits_player(
    const MeteorEvent *meteor,
    int player_x,
    int player_y);

#endif