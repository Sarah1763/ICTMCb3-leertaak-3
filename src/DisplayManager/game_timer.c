#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/atomic.h>
#include "game_timer.h"
#include "IRCommunication/ir_communication.h"

volatile uint32_t game_seconds = 0;
static volatile uint16_t millisecond_counter = 0;
static volatile uint8_t game_timer_running = 0;

volatile uint32_t countdown_seconds = 0;
static volatile uint16_t countdown_milliseconds = 0;
static volatile uint8_t countdown_running = 0;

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
    ir_tick_1ms();

    // Stopwatch
    if (game_timer_running)
    {
        millisecond_counter++;

        if (millisecond_counter >= 1000)
        {
            millisecond_counter = 0;
            game_seconds++;
        }
    }

    // Countdown
    if (countdown_running)
    {
        if (countdown_milliseconds > 0)
        {
            countdown_milliseconds--;
        }
        else
        {
            if (countdown_seconds > 0)
            {
                countdown_seconds--;
                countdown_milliseconds = 999;
            }
            else
            {
                countdown_running = 0;
            }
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

void countdown_start(uint16_t minutes)
{
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        countdown_seconds = (uint32_t)minutes * 60U;
        countdown_milliseconds = 0U;
        countdown_running = 1U;
    }
}

void countdown_stop(void)
{
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        countdown_running = 0U;
    }
}

void countdown_resume(void)
{
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        if (countdown_seconds > 0 || countdown_milliseconds > 0)
        {
            countdown_running = 1U;
        }
    }
}

uint32_t countdown_get_seconds(void)
{
    uint32_t seconds;

    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        seconds = countdown_seconds;
    }

    return seconds;
}

void countdown_get_time(uint32_t *seconds, uint16_t *milliseconds)
{
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        *seconds = countdown_seconds;
        *milliseconds = countdown_milliseconds;
    }
}

