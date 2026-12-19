#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/atomic.h>
#include "game_timer.h"
#include "IRCommunication/ir_communication.h"

volatile uint32_t game_seconds = 0;
static volatile uint16_t millisecond_counter = 0;
static volatile uint8_t game_timer_running = 0;
static volatile uint32_t system_milliseconds = 0;

void game_timer_init(void)
{
    // Timer2 stoppen
    TCCR2A = 0;
    TCCR2B = 0;

    // CTC-modus
    TCCR2A |= (1 << WGM21);

    // 1 ms interval
    OCR2A = 249;

    // Compare Match A interrupt inschakelen
    TIMSK2 |= (1 << OCIE2A);

    // Prescaler 64
    TCCR2B |= (1 << CS22);
}

ISR(TIMER2_COMPA_vect)
{
    system_milliseconds++;
    ir_tick_1ms();
    if (game_timer_running)
    {
        millisecond_counter++;

        if (millisecond_counter >= 1000)
        {
            millisecond_counter = 0;
            game_seconds++;
        }
    }
}

void game_timer_start(void)
{
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        game_seconds = 0U;
        millisecond_counter = 0U;
        game_timer_running = 1U;
    }
}

void game_timer_stop(void)
{
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        game_timer_running = 0U;
    }
}

/**
 * @brief Hervat de speeltijd zonder de verstreken tijd te resetten.
 */
void game_timer_resume(void)
{
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        game_timer_running = 1U;
    }
}

// Lees de verstreken speeltijd veilig uit
uint32_t game_timer_get_seconds(void)
{
    uint32_t seconds;

    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        seconds = game_seconds;
    }

    return seconds;
}

// Lees het millisecondegedeelte van de speeltijd veilig uit
uint16_t game_timer_get_milliseconds(void)
{
    uint16_t milliseconds;

    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        milliseconds = millisecond_counter;
    }

    return milliseconds;
}

// Lees seconden en milliseconden tegelijkertijd uit
void game_timer_get_time(uint32_t *seconds,
                         uint16_t *milliseconds)
{
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        *seconds = game_seconds;
        *milliseconds = millisecond_counter;
    }
}
// Lees de systeemtijd veilig uit
uint32_t game_timer_get_system_milliseconds(void)
{
    uint32_t milliseconds;

    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        milliseconds = system_milliseconds;
    }

    return milliseconds;
}