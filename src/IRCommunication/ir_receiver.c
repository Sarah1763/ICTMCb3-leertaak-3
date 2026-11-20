#include "ir_receiver.h"
#include "../config.h"
#include "../Debug/debug.h"

#include <avr/io.h>
#include <avr/interrupt.h>
#include <stdint.h>

#define IR_BUFFER_SIZE 100
#define IR_FRAME_TIMEOUT 8000

#define IR_RX_PIN PIND
#define IR_RX_BIT PD2

static volatile uint16_t ir_buffer[IR_BUFFER_SIZE];
static volatile uint8_t ir_levels[IR_BUFFER_SIZE];

static volatile uint8_t ir_buffer_count = 0;
static volatile uint8_t ir_collecting = 0;
static volatile uint8_t ir_frame_ready = 0;
static volatile uint8_t ir_overflow = 0;

static volatile uint8_t ir_last_level = 1;

void ir_receiver_init(void)
{
    DDRD &= ~(1 << DDD2);

    PORTD &= ~(1 << PORTD2);

    TCCR1A = 0;
    TCCR1B = (1 << CS11);
    TCNT1 = 0;

    TIMSK1 &= ~(1 << OCIE1A);

    EICRA &= ~((1 << ISC01) | (1 << ISC00));
    EICRA |= (1 << ISC00);

    EIFR = (1 << INTF0);

    EIMSK |= (1 << INT0);
}

ISR(INT0_vect)
{
    uint8_t level = (PIND & (1 << IR_RX_BIT)) ? 1 : 0;

    if (!ir_collecting)
    {
        if (level == 0)
        {
            ir_collecting = 1;
            ir_buffer_count = 0;
            ir_overflow = 0;
            ir_last_level = 0;
        }
    }
    else
    {
        uint16_t duration = TCNT1;

        if (ir_buffer_count < IR_BUFFER_SIZE)
        {
            ir_buffer[ir_buffer_count] = duration;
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

ISR(TIMER1_COMPA_vect)
{
    TIMSK1 &= ~(1 << OCIE1A);

    EIMSK &= ~(1 << INT0);

    ir_collecting = 0;
    ir_frame_ready = 1;
}

uint8_t ir_receiver_receive_position(uint16_t *x, uint16_t *y)
{
    uint8_t data[6] = {0};
    uint8_t valid = 0;

    uint8_t old_sreg = SREG;
    cli();

    if (!ir_frame_ready)
    {
        SREG = old_sreg;
        return 0;
    }

    uint8_t count = ir_buffer_count;
    uint8_t overflow = ir_overflow;

    if (!overflow && count == 99)
    {
        valid = 1;

        if (ir_levels[0] != 0 ||
            ir_buffer[0] < 4000 ||
            ir_buffer[0] > 9000)
        {
            valid = 0;
        }

        if (ir_levels[1] != 1 ||
            ir_buffer[1] < 2000 ||
            ir_buffer[1] > 5000)
        {
            valid = 0;
        }

        for (uint8_t i = 0; i < 6 && valid; i++)
        {
            for (uint8_t b = 0; b < 8; b++)
            {
                uint8_t index = 2 + (i * 8 + b) * 2;

                uint16_t mark = ir_buffer[index];
                uint16_t space = ir_buffer[index + 1];

                if (ir_levels[index] != 0 ||
                    mark < 600 || mark > 1600)
                {
                    valid = 0;
                    break;
                }

                if (ir_levels[index + 1] != 1)
                {
                    valid = 0;
                    break;
                }

                uint8_t bit;

                if (space >= 600 && space < 2000)
                {
                    bit = 0;
                }
                else if (space >= 2000 && space < 4400)
                {
                    bit = 1;
                }
                else
                {
                    valid = 0;
                    break;
                }

                data[i] = (data[i] << 1) | bit;
            }
        }

        if (valid &&
            (ir_levels[98] != 0 ||
             ir_buffer[98] < 600 ||
             ir_buffer[98] > 1600))
        {
            valid = 0;
        }

        if (valid && data[0] != 0xA7)
        {
            valid = 0;
        }

        if (valid)
        {
            uint8_t checksum = 0xA7;

            for (uint8_t i = 1; i < 5; i++)
            {
                checksum ^= data[i];
            }

            if (checksum != data[5])
            {
                valid = 0;
            }
        }

        if (valid)
        {
            *x = ((uint16_t)data[1] << 8) | data[2];
            *y = ((uint16_t)data[3] << 8) | data[4];
        }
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