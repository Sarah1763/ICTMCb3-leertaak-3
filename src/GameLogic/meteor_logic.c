#include "meteor_logic.h"
#include "../config.h"
#include <stdlib.h>
#include <avr/pgmspace.h>

// Vooraf vastgelegde inslagtijden in seconden
static const uint16_t meteor_impact_times[] PROGMEM =
{
    5,
    8, 8,
    9,
    14,
    22,
    23, 23, 23,
    24,
    30,
    35,
    53,
    72,
    80,
};

// Bepaal automatisch het maximale aantal meteorieten
#define METEOR_MAX_COUNT \
    (sizeof(meteor_impact_times) / sizeof(meteor_impact_times[0]))

// Opslag van de meteorietplanning
static MeteorEvent meteor_planning[METEOR_MAX_COUNT];
static uint16_t meteor_count = 0;

// Initialiseer de random number generator
void meteor_init_rng(uint16_t seed)
{
    srand(seed);
}

// Genereer een willekeurige positie binnen het speelveld
void meteor_generate_position(MeteorEvent *meteor)
{
    const int min_x = METEOR_RADIUS;
    const int max_x = LCD_WIDTH - METEOR_RADIUS - 1;

    const int min_y = HUD_HEIGHT + METEOR_RADIUS;
    const int max_y = LCD_HEIGHT - METEOR_RADIUS - 1;

    meteor->x = min_x + rand() % (max_x - min_x + 1);
    meteor->y = min_y + rand() % (max_y - min_y + 1);
}

// Genereer de meteorietplanning voor een nieuw potje
void meteor_generate_planning(uint16_t seed, uint16_t duration)
{
    meteor_init_rng(seed);

    meteor_count = 0;

    for (uint16_t i = 0; i < METEOR_MAX_COUNT; i++)
    {
        uint16_t impact_time =
            pgm_read_word(&meteor_impact_times[i]);

        // Geen meteorieten op of na het einde van het potje
        if (impact_time >= duration)
        {
            break;
        }

        meteor_planning[meteor_count].impact_time = impact_time;

        meteor_generate_position(&meteor_planning[meteor_count]);

        meteor_count++;
    }
}

// Geef het aantal geplande meteorieten terug
uint16_t meteor_get_count(void)
{
    return meteor_count;
}

// Geef de gegevens van een geplande meteoriet terug
const MeteorEvent *meteor_get_event(uint16_t index)
{
    if (index >= meteor_count)
    {
        return NULL;
    }

    return &meteor_planning[index];
}

// Bepaal de status van een meteoriet
MeteorState meteor_get_state(const MeteorEvent *meteor,
                             uint32_t elapsed_seconds)
{
    // Het inslagmoment is bereikt
    if (elapsed_seconds >= meteor->impact_time)
    {
        return METEOR_IMPACT;
    }

    // De meteoriet staat op het punt om in te slaan
    if (elapsed_seconds + METEOR_WARNING_TIME
        >= meteor->impact_time)
    {
        return METEOR_WARNING;
    }

    // Het is nog te vroeg voor een waarschuwing
    return METEOR_WAITING;
}