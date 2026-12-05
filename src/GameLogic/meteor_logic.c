
#include "meteor_logic.h"
#include "../config.h"
#include <stddef.h>
#include <avr/pgmspace.h>

#define METEOR_RNG_SHIFT_A 13
#define METEOR_RNG_SHIFT_B 17
#define METEOR_RNG_SHIFT_C 5
#define METEOR_RNG_DEFAULT_SEED 1UL

// Afzonderlijke RNG-status voor meteorieten
static uint32_t meteor_rng_state = METEOR_RNG_DEFAULT_SEED;

// Opslag van de eerstvolgende groep meteorieten
static MeteorEvent meteor_planning[METEOR_MAX_COUNT];

static uint16_t meteor_count = 0;
static uint16_t meteor_duration = 0;
static uint16_t last_impact_time = 0;

typedef struct
{
    uint8_t min_interval;
    uint8_t max_interval;
    uint8_t min_group_size;
    uint8_t max_group_size;
} MeteorDifficulty;

// Moeilijkheidsinstellingen per minuut in Flash-geheugen
static const MeteorDifficulty difficulty_table[METEOR_DIFFICULTY_LEVELS]
PROGMEM =
{
    // Interval min/max, meteorieten min/max
    {6, 8, 1, 2},   // Minuut 1
    {5, 7, 1, 3},   // Minuut 2
    {5, 6, 2, 3},   // Minuut 3
    {4, 6, 2, 4},   // Minuut 4
    {4, 5, 3, 5},   // Minuut 5
    {3, 5, 3, 6},   // Minuut 6
    {3, 4, 4, 7},   // Minuut 7
    {3, 4, 5, 8},   // Minuut 8
    {3, 3, 6, 9},   // Minuut 9
    {3, 3, 8, 10}   // Minuut 10
};

// Initialiseer de randomgenerator
void meteor_init_rng(uint16_t seed)
{
    if (seed == 0)
    {
        meteor_rng_state = METEOR_RNG_DEFAULT_SEED;
    }
    else
    {
        meteor_rng_state = seed;
    }
}

// Genereer een willekeurig getal met Xorshift32
static uint32_t meteor_random(void)
{
    meteor_rng_state ^= meteor_rng_state << METEOR_RNG_SHIFT_A;
    meteor_rng_state ^= meteor_rng_state >> METEOR_RNG_SHIFT_B;
    meteor_rng_state ^= meteor_rng_state << METEOR_RNG_SHIFT_C;

    return meteor_rng_state;
}

// Genereer een willekeurige positie binnen het speelveld
void meteor_generate_position(MeteorEvent *meteor)
{
    const int min_x = METEOR_RADIUS;
    const int max_x = LCD_WIDTH - METEOR_RADIUS - 1;

    const int min_y = HUD_HEIGHT + METEOR_RADIUS;
    const int max_y = LCD_HEIGHT - METEOR_RADIUS - 1;

    meteor->x = min_x +
                meteor_random() % (max_x - min_x + 1);

    meteor->y = min_y +
                meteor_random() % (max_y - min_y + 1);
}

// Bepaal het moeilijkheidsniveau op basis van de geplande tijd
static uint8_t meteor_get_difficulty_level(void)
{
    uint16_t level =
        last_impact_time / METEOR_DIFFICULTY_INTERVAL;

    if (level >= METEOR_DIFFICULTY_LEVELS)
    {
        level = METEOR_DIFFICULTY_LEVELS - 1;
    }

    return (uint8_t)level;
}

// Genereer een interval op basis van de moeilijkheid
static uint16_t meteor_generate_interval(void)
{
    uint8_t level = meteor_get_difficulty_level();

    uint8_t min_interval = pgm_read_byte(
        &difficulty_table[level].min_interval);

    uint8_t max_interval = pgm_read_byte(
        &difficulty_table[level].max_interval);

    return min_interval +
           meteor_random() %
           (max_interval - min_interval + 1);
}

// Genereer het aantal meteorieten op basis van de moeilijkheid
static uint8_t meteor_generate_group_size(void)
{
    uint8_t level = meteor_get_difficulty_level();

    uint8_t min_group_size = pgm_read_byte(
        &difficulty_table[level].min_group_size);

    uint8_t max_group_size = pgm_read_byte(
        &difficulty_table[level].max_group_size);

    return min_group_size +
           meteor_random() %
           (max_group_size - min_group_size + 1);
}

// Genereer de eerstvolgende groep meteorieten
void meteor_generate_next_group(void)
{
    meteor_count = 0;

    uint16_t impact_time =
        last_impact_time + meteor_generate_interval();

    // Stop wanneer de speelduur is bereikt
    if (impact_time >= meteor_duration)
    {
        return;
    }

    uint8_t group_size = meteor_generate_group_size();

    for (uint8_t i = 0; i < group_size; i++)
    {
        meteor_planning[i].impact_time = impact_time;

        meteor_generate_position(&meteor_planning[i]);

        meteor_count++;
    }

    last_impact_time = impact_time;
}

// Initialiseer de meteorietplanning voor een nieuw potje
void meteor_generate_planning(uint16_t seed,
                              uint16_t duration)
{
    meteor_init_rng(seed);

    meteor_duration = duration;
    meteor_count = 0;
    last_impact_time = 0;

    meteor_generate_next_group();
}

// Geef het aantal actieve meteorieten terug
uint16_t meteor_get_count(void)
{
    return meteor_count;
}

// Geef de gegevens van een meteoriet terug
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
    if (elapsed_seconds >= meteor->impact_time)
    {
        return METEOR_IMPACT;
    }

    if (elapsed_seconds + METEOR_WARNING_TIME
        >= meteor->impact_time)
    {
        return METEOR_WARNING;
    }

    return METEOR_WAITING;
}
