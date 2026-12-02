#ifndef METEOR_LOGIC_H
#define METEOR_LOGIC_H

#include <stdint.h>

typedef struct
{
    uint16_t x;
    uint8_t y;
    uint16_t impact_time;
} MeteorEvent;

void meteor_init_rng(uint16_t seed);
void meteor_generate_position(MeteorEvent *meteor);

void meteor_generate_planning(uint16_t seed, uint16_t duration);
uint16_t meteor_get_count(void);
const MeteorEvent *meteor_get_event(uint16_t index);

typedef enum
{
    METEOR_WAITING,
    METEOR_WARNING,
    METEOR_IMPACT
} MeteorState;

MeteorState meteor_get_state(const MeteorEvent *meteor,
                             uint32_t elapsed_seconds);
                             
#endif