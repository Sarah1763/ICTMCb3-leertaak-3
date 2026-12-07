#include "ir_receiver.h"
#include "../config.h"
#include "../Debug/debug.h"
#include "ir_protocol.h"

#include <avr/io.h>
#include <avr/interrupt.h>
#include <stdint.h>

#ifndef F_CPU
#define F_CPU 16000000UL
#endif

#define IR_BUFFER_SIZE 100

#define IR_RX_PIN PIND
#define IR_RX_BIT PD2


//  Mark = IR-signaal aanwezig de ontvanger maakt de pin dan laag.
//  Space = geen signaal pin hoog.

#define LEVEL_MARK 0
#define LEVEL_SPACE 1


// Alle tijden in microseconden, omgerekend naar timer1-ticks.
// Met prescaler 8 is een tick 0,5 µs bij 16 MHz.

#define TIMER1_PRESCALER 8
#define TIMER1_TICKS_PER_US (F_CPU / TIMER1_PRESCALER / 1000000UL)
#define US_TO_TICKS(us) ((us) * TIMER1_TICKS_PER_US)

#define IR_FRAME_TIMEOUT US_TO_TICKS(4000)
#define HEADER_MARK_MIN US_TO_TICKS(2000)
#define HEADER_MARK_MAX US_TO_TICKS(4500)
#define HEADER_SPACE_MIN US_TO_TICKS(1000)
#define HEADER_SPACE_MAX US_TO_TICKS(2500)
#define BIT_MARK_MIN US_TO_TICKS(300)
#define BIT_MARK_MAX US_TO_TICKS(800)
#define ZERO_SPACE_MIN US_TO_TICKS(300)
#define ONE_SPACE_MIN US_TO_TICKS(1000)
#define ONE_SPACE_MAX US_TO_TICKS(2200)

/*
 * Opbouw van een frame: header (mark + space), 6 bytes van 8 bits en een
 * afsluitende mark. Elke bit is een mark + space, MSB eerst; een korte
 * space is 0, een lange space is 1.
 * Bytes: ID, X hoog, X laag, Y hoog, Y laag, checksum (XOR van 0 t/m 4).
 */
// #define IR_FRAME_ID 0xA7
#define IR_FRAME_BYTES 6
#define BITS_PER_BYTE 8
#define DURATIONS_PER_BIT 2

#define HEADER_MARK_INDEX 0
#define HEADER_SPACE_INDEX 1
#define FIRST_BIT_INDEX 2
#define STOP_MARK_INDEX \
    (FIRST_BIT_INDEX + IR_FRAME_BYTES * BITS_PER_BYTE * DURATIONS_PER_BIT)
#define IR_FRAME_DURATIONS (STOP_MARK_INDEX + 1)

#define ID_BYTE 0
#define X_HIGH_BYTE 1
#define X_LOW_BYTE 2
#define Y_HIGH_BYTE 3
#define Y_LOW_BYTE 4
#define CHECKSUM_BYTE 5

static volatile uint16_t ir_durations[IR_BUFFER_SIZE];
static volatile uint8_t ir_levels[IR_BUFFER_SIZE];

static volatile uint8_t ir_buffer_count = 0;
static volatile uint8_t ir_collecting = 0;
static volatile uint8_t ir_frame_ready = 0;
static volatile uint8_t ir_overflow = 0;

static volatile uint8_t ir_last_level = LEVEL_SPACE;

/*
 * PD2 als ingang zonder pull-up. Timer1 telt vrij met prescaler 8 en
 * meet de tijd tussen flanken; INT0 reageert op elke flank.
 */
void ir_receiver_init(void)
{
    DDRD &= ~(1 << IR_RX_BIT);
    PORTD &= ~(1 << IR_RX_BIT);

    TCCR1A = 0;
    TCCR1B = (1 << CS11);
    TCNT1 = 0;

    TIMSK1 &= ~(1 << OCIE1A);

    EICRA &= ~((1 << ISC01) | (1 << ISC00));
    EICRA |= (1 << ISC00);

    EIFR = (1 << INTF0);
    EIMSK |= (1 << INT0);
}

/*
 * Een dalende flank (begin van een mark) start een frame. Daarna slaat
 * elke flank de duur en het niveau van het vorige stuk op. De timer wordt
 * bij elke flank herstart; blijft het IR_FRAME_TIMEOUT stil, dan vuurt
 * TIMER1_COMPA en is het frame klaar.
 */
ISR(INT0_vect)
{
    uint8_t level = (IR_RX_PIN & (1 << IR_RX_BIT)) ? LEVEL_SPACE
                                                   : LEVEL_MARK;

    if (!ir_collecting)
    {
        if (level == LEVEL_MARK)
        {
            ir_collecting = 1;
            ir_buffer_count = 0;
            ir_overflow = 0;
            ir_last_level = LEVEL_MARK;
        }
    }
    else
    {
        uint16_t duration = TCNT1;

        if (ir_buffer_count < IR_BUFFER_SIZE)
        {
            ir_durations[ir_buffer_count] = duration;
            ir_levels[ir_buffer_count] = ir_last_level;
            ir_buffer_count++;
        }
        else
        {
            ir_overflow = 1;
        }

        ir_last_level = level;
    }

    if (ir_collecting)
    {
        TCNT1 = 0;
        TIFR1 = (1 << OCF1A);
        OCR1A = IR_FRAME_TIMEOUT;
        TIMSK1 |= (1 << OCIE1A);
    }
}

/*
 * Stilte na het laatste signaal: het frame is compleet. INT0 blijft uit
 * tot het frame is uitgelezen, zodat de buffer niet wordt overschreven.
 */
ISR(TIMER1_COMPA_vect)
{
    TIMSK1 &= ~(1 << OCIE1A);
    EIMSK &= ~(1 << INT0);

    ir_collecting = 0;
    ir_frame_ready = 1;
}

static uint8_t is_pulse_valid(uint8_t index, uint8_t level,
                              uint16_t min_ticks, uint16_t max_ticks)
{
    uint16_t duration = ir_durations[index];

    return ir_levels[index] == level
           && duration >= min_ticks
           && duration <= max_ticks;
}

// Controleert alle tijden en zet de bits om naar bytes in data.
static uint8_t decode_frame(uint8_t *data)
{
    if (!is_pulse_valid(HEADER_MARK_INDEX, LEVEL_MARK,
                        HEADER_MARK_MIN, HEADER_MARK_MAX)
        || !is_pulse_valid(HEADER_SPACE_INDEX, LEVEL_SPACE,
                           HEADER_SPACE_MIN, HEADER_SPACE_MAX))
    {
        return 0;
    }

    for (uint8_t byte_index = 0; byte_index < IR_FRAME_BYTES; byte_index++)
    {
        for (uint8_t bit_index = 0; bit_index < BITS_PER_BYTE; bit_index++)
        {
            uint8_t index = FIRST_BIT_INDEX
                            + (byte_index * BITS_PER_BYTE + bit_index)
                            * DURATIONS_PER_BIT;
            uint16_t space = ir_durations[index + 1];
            uint8_t bit;

            if (!is_pulse_valid(index, LEVEL_MARK,
                                BIT_MARK_MIN, BIT_MARK_MAX)
                || ir_levels[index + 1] != LEVEL_SPACE)
            {
                return 0;
            }

            if (space >= ZERO_SPACE_MIN && space < ONE_SPACE_MIN)
            {
                bit = 0;
            }
            else if (space >= ONE_SPACE_MIN && space < ONE_SPACE_MAX)
            {
                bit = 1;
            }
            else
            {
                return 0;
            }

            data[byte_index] = (data[byte_index] << 1) | bit;
        }
    }

    if (!is_pulse_valid(STOP_MARK_INDEX, LEVEL_MARK,
                        BIT_MARK_MIN, BIT_MARK_MAX))
    {
        return 0;
    }

    // Controleer of het berichttype wordt ondersteund
    if (data[ID_BYTE] != IR_FRAME_POSITION &&
        data[ID_BYTE] != IR_FRAME_SEED &&
        data[ID_BYTE] != IR_FRAME_SEED_ACK &&
        data[ID_BYTE] != IR_FRAME_START &&
        data[ID_BYTE] != IR_FRAME_PAUSE &&
        data[ID_BYTE] != IR_FRAME_RESUME &&
        data[ID_BYTE] != IR_FRAME_STOP)
    {
        return 0;
    }

    uint8_t checksum = 0;

    for (uint8_t i = ID_BYTE; i < CHECKSUM_BYTE; i++)
    {
        checksum ^= data[i];
    }

    return checksum == data[CHECKSUM_BYTE];
}

/*
 * Geeft 1 en de ontvangen positie als er een geldig frame klaarstaat.
 * Interrupts staan tijdens het uitlezen uit, zodat de ISR de buffer niet
 * tegelijk aanpast. Daarna wordt INT0 vrijgegeven voor het volgende
 * frame, ook als dit frame ongeldig was.
 */

// Ontvang een geldig IR-frame
uint8_t ir_receiver_receive_frame(uint8_t *frame_id,
                                 uint16_t *value1,
                                 uint16_t *value2)
{
    uint8_t data[IR_FRAME_BYTES] = {0};
    uint8_t valid = 0;
    uint8_t old_sreg = SREG;

    cli();

    if (!ir_frame_ready)
    {
        SREG = old_sreg;
        return 0;
    }

    if (!ir_overflow
        && ir_buffer_count == IR_FRAME_DURATIONS
        && decode_frame(data))
    {
        valid = 1;

        *frame_id = data[ID_BYTE];

        *value1 = ((uint16_t)data[X_HIGH_BYTE] << 8)
                  | data[X_LOW_BYTE];

        *value2 = ((uint16_t)data[Y_HIGH_BYTE] << 8)
                  | data[Y_LOW_BYTE];
    }

    ir_frame_ready = 0;
    ir_buffer_count = 0;
    ir_overflow = 0;
    ir_collecting = 0;

    EIFR = (1 << INTF0);
    EIMSK |= (1 << INT0);

    SREG = old_sreg;

    return valid;
}

// Behoud de bestaande positieontvangst
uint8_t ir_receiver_receive_position(uint16_t *x,
                                    uint16_t *y)
{
    uint8_t frame_id;
    uint16_t value1;
    uint16_t value2;

    if (!ir_receiver_receive_frame(&frame_id,
                                   &value1,
                                   &value2))
    {
        return 0;
    }

    if (frame_id != IR_FRAME_POSITION)
    {
        return 0;
    }

    *x = value1;
    *y = value2;

    return 1;
}