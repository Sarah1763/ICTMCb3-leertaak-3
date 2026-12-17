
#include "meteor_logic.h"
#include "../config.h"
#include <stddef.h>
#include <avr/pgmspace.h>

#define METEOR_FALLING_TIME_MS 500
#define METEOR_RNG_SHIFT_A 13
#define METEOR_RNG_SHIFT_B 17
#define METEOR_RNG_SHIFT_C 5
#define METEOR_RNG_DEFAULT_SEED 1UL

#define METEOR_FLIGHT_OFFSET_X 10
#define METEOR_FLIGHT_OFFSET_Y 10
#define METEOR_SEED_DIFFICULTY_SHIFT 14
#define METEOR_SEED_RANDOM_MASK      0x3FFF

static uint8_t meteor_difficulty = METEOR_MEDIUM;

// Afzonderlijke RNG-status voor meteorieten
static uint32_t meteor_rng_state = METEOR_RNG_DEFAULT_SEED;

// Opslag van de eerstvolgende groep meteorieten
static MeteorEvent meteor_planning[METEOR_MAX_COUNT];

static uint16_t meteor_count = 0;
static uint32_t last_impact_time = 0;

typedef struct
{
    uint8_t min_interval;
    uint8_t max_interval;
    uint8_t min_group_size;
    uint8_t max_group_size;
} MeteorDifficulty;

// Moeilijkheidsinstellingen per minuut in Flash-geheugen
static const MeteorDifficulty difficulty_table[3][METEOR_DIFFICULTY_LEVELS]
PROGMEM =
{
    // EASY
    {
        {3, 4, 1, 2}, {3, 4, 1, 3}, {2, 4, 2, 3}, {2, 3, 2, 4}, {2, 3, 3, 4},
        {2, 3, 3, 5}, {2, 2, 4, 5}, {2, 2, 4, 6}, {2, 2, 5, 6}, {2, 2, 5, 7}
    },
    // MEDIUM
    {
            {2, 3, 1, 3}, {2, 3, 2, 4}, {1, 3, 3, 5}, {1, 2, 3, 6}, {1, 2, 4, 7},
            {1, 2, 5, 8}, {1, 1, 6, 9}, {1, 1, 7, 10}, {1, 1, 8, 10}, {1, 1, 9, 10}
    },
    // HARD
    {
            {2, 2, 2, 4}, {1, 2, 3, 5}, {1, 2, 4, 6}, {1, 1, 5, 7}, {1, 1, 6, 8},
            {1, 1, 7, 9}, {1, 1, 8, 10}, {1, 1, 9, 10}, {1, 1, 10, 10}, {1, 1, 10, 10}
    }
};

// zin in de eerste 2 bit de moeilijkheid
uint16_t meteor_make_seed(uint16_t seed, uint8_t difficulty)
{
    return (uint16_t)((seed & METEOR_SEED_RANDOM_MASK) |
                      ((uint16_t)(difficulty + 1u) << METEOR_SEED_DIFFICULTY_SHIFT));
}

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

// Controleer of een meteoriet voldoende afstand heeft
static uint8_t meteor_position_is_valid(
    const MeteorEvent *meteor)
{
    for (uint16_t i = 0; i < meteor_count; i++)
    {
        int32_t dx = (int32_t)meteor->x -
                     meteor_planning[i].x;

        int32_t dy = (int32_t)meteor->y -
                     meteor_planning[i].y;

        int32_t distance_squared = dx * dx + dy * dy;

        if (distance_squared <
            METEOR_MIN_DISTANCE * METEOR_MIN_DISTANCE)
        {
            return 0;
        }
    }

    return 1;
}

// Bepaal het moeilijkheidsniveau
static uint8_t meteor_get_difficulty_level(void)
{
    uint32_t level =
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
        &difficulty_table[meteor_difficulty][level].min_interval);
    uint8_t max_interval = pgm_read_byte(
    &difficulty_table[meteor_difficulty][level].max_interval);

    return min_interval +
           meteor_random() %
           (max_interval - min_interval + 1);
}

// Genereer het aantal meteorieten op basis van de moeilijkheid
static uint8_t meteor_generate_group_size(void)
{
    uint8_t level = meteor_get_difficulty_level();

    uint8_t min_group_size = pgm_read_byte(
        &difficulty_table[meteor_difficulty][level].min_group_size);

    uint8_t max_group_size = pgm_read_byte(
        &difficulty_table[meteor_difficulty][level].max_group_size);

    return min_group_size +
           meteor_random() %
           (max_group_size - min_group_size + 1);
}


// Genereer de eerstvolgende groep meteorieten
void meteor_generate_next_group(void)
{
    meteor_count = 0;

    uint32_t impact_time =
        last_impact_time + meteor_generate_interval();

    uint8_t group_size = meteor_generate_group_size();

    for (uint8_t i = 0; i < group_size; i++)
    {
        MeteorEvent *meteor =
            &meteor_planning[meteor_count];

        uint8_t position_found = 0;

        for (uint16_t attempt = 0;
             attempt < METEOR_POSITION_ATTEMPTS;
             attempt++)
        {
            meteor_generate_position(meteor);

            if (meteor_position_is_valid(meteor))
            {
                position_found = 1;
                break;
            }
        }

        // Sla de meteoriet over als er geen vrije plek is
        if (!position_found)
        {
            continue;
        }

        meteor->impact_time = impact_time;

        meteor_count++;
    }

    last_impact_time = impact_time;
}

// Geef het level van het huidige potje terug (uit de seed)
uint8_t meteor_get_difficulty(void)
{
    return meteor_difficulty;
}

// Initialiseer de meteorietplanning voor een nieuw potje
void meteor_generate_planning(uint16_t seed)
{
    // Haal de moeilijkheid uit de bovenste 2 bits
    uint8_t bits = (uint8_t)(seed >> METEOR_SEED_DIFFICULTY_SHIFT);

    if (bits == 0u)
    {
        meteor_difficulty = METEOR_MEDIUM;   // seed zonder moeilijkheid
    }
    else
    {
        meteor_difficulty = bits - 1u;
    }

    meteor_init_rng(seed);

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

// Bepaal de huidige status van een meteoriet
MeteorState meteor_get_state(const MeteorEvent *meteor,
                             uint32_t elapsed_seconds,
                             uint16_t elapsed_milliseconds)
{
    // De meteoriet is volledig afgelopen
    if (elapsed_seconds > meteor->impact_time)
    {
        return METEOR_FINISHED;
    }

    // Meteoriet verschijnt en slaat daarna in
    if (elapsed_seconds == meteor->impact_time)
    {
        if (elapsed_milliseconds < METEOR_FALLING_TIME_MS)
        {
            return METEOR_FALLING;
        }

        return METEOR_IMPACT;
    }

    // Waarschuwing tonen voor de meteoriet verschijnt
    if (meteor->impact_time - elapsed_seconds
        <= METEOR_WARNING_TIME)
    {
        return METEOR_WARNING;
    }

    return METEOR_WAITING;
}
// Bereken de positie van een vallende meteoriet
void meteor_get_falling_position(
    const MeteorEvent *meteor,
    uint16_t elapsed_milliseconds,
    int *x,
    int *y)
{
    int start_x = meteor->x + METEOR_FLIGHT_OFFSET_X;
    int start_y = meteor->y - METEOR_FLIGHT_OFFSET_Y;

    const int max_x = LCD_WIDTH - METEOR_RADIUS - 1;
    const int min_y = HUD_HEIGHT + METEOR_RADIUS;

    // Houd de meteoriet binnen het speelveld
    if (start_x > max_x)
    {
        start_x = max_x;
    }

    if (start_y < min_y)
    {
        start_y = min_y;
    }

    // Verdeel de beweging in stappen van 50 ms
    uint16_t flight_time =
        (elapsed_milliseconds / METEOR_FRAME_INTERVAL_MS)
        * METEOR_FRAME_INTERVAL_MS;

    if (flight_time > METEOR_FALLING_TIME_MS)
    {
        flight_time = METEOR_FALLING_TIME_MS;
    }

    // Bereken de positie tussen beginpunt en impactlocatie
    *x = start_x +
         ((int32_t)(meteor->x - start_x) * flight_time)
         / METEOR_FALLING_TIME_MS;

    *y = start_y +
         ((int32_t)(meteor->y - start_y) * flight_time)
         / METEOR_FALLING_TIME_MS;
}

// Controleer of een speler geraakt wordt door een meteoriet
uint8_t meteor_hits_player(
    const MeteorEvent *meteor,
    int player_x,
    int player_y)
{
    const int32_t collision_radius =
        METEOR_RADIUS + BALL_RADIUS;

    int32_t dx = (int32_t)meteor->x - player_x;
    int32_t dy = (int32_t)meteor->y - player_y;

    int32_t distance_squared = dx * dx + dy * dy;

    if (distance_squared <=
        collision_radius * collision_radius)
    {
        return 1;
    }

    return 0;
}