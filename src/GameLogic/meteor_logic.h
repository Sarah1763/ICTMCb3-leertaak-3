#ifndef METEOR_LOGIC_H
#define METEOR_LOGIC_H

#include <stdint.h>

typedef struct
{
    uint32_t x : 9;
    uint32_t y : 8;
    uint32_t impact_time : 10;
} MeteorEvent;

_Static_assert(sizeof(MeteorEvent) == 4,
               "MeteorEvent moet 4 bytes groot zijn");

typedef enum
{
    METEOR_WAITING,
    METEOR_WARNING,
    METEOR_IMPACT
} MeteorState;

void meteor_init_rng(uint16_t seed);

void meteor_generate_position(MeteorEvent *meteor);

void meteor_generate_planning(uint16_t seed,
                              uint16_t duration);

void meteor_generate_next_group(void);

uint16_t meteor_get_count(void);

const MeteorEvent *meteor_get_event(uint16_t index);

MeteorState meteor_get_state(const MeteorEvent *meteor,
                             uint32_t elapsed_seconds);

#endif