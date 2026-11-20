#include "ir_communication.h"
#include "../config.h"
#include <avr/interrupt.h>
#include <stdint.h>

#define IR_BUFFER_SIZE 100
#define IR_FRAME_TIMEOUT 8000

#define IR_RX_PIN PIND
#define IR_RX_BIT PIND2

#define IR_TIMEOUT 30000

volatile uint16_t ir_buffer[IR_BUFFER_SIZE];
volatile uint8_t ir_levels[IR_BUFFER_SIZE];

volatile uint8_t ir_buffer_count = 0;
volatile uint8_t ir_collecting = 0;
volatile uint8_t ir_frame_ready = 0;
volatile uint8_t ir_overflow = 0;

volatile uint8_t ir_last_level = 1;

void ir_init(void)
{
    DDRD |= (1 << DDD6);

    DDRD &= ~(1 << DDD2);

    PORTD &= ~(1 << PORTD2);

    TCCR0A = 0;
    TCCR0B = 0;
    TCNT0 = 0;
    OCR0A = 210;

    TCCR1A = 0;
    TCCR1B = (1 << CS11);
    TCNT1 = 0;

    TIMSK1 &= ~(1 << OCIE1A);

    EICRA &= ~((1 << ISC01) | (1 << ISC00));
    EICRA |= (1 << ISC00);

    EIFR = (1 << INTF0);

    EIMSK |= (1 << INT0);

    sei();
}

static void ir_mark(uint16_t us)
{
    TCNT0 = 0;
    TCCR0A = (1 << WGM01) | (1 << COM0A0);
    TCCR0B = (1 << CS00);

    while (us > 0)
    {
        _delay_us(10);
        us = (us > 10) ? us - 10 : 0;
    }

    TCCR0B = 0;
    TCCR0A = (1 << WGM01);
    PORTD &= ~(1 << PORTD6);
}

static void ir_space(uint16_t us)
{
    TCCR0B = 0;
    TCCR0A = (1 << WGM01);
    PORTD &= ~(1 << PORTD6);

    while (us > 0)
    {
        _delay_us(10);
        us = (us > 10) ? us - 10 : 0;
    }
}

static void send_bit(uint8_t b)
{
    ir_mark(500);
    ir_space(b ? 1500 : 500);
}

static void send_byte(uint8_t v)
{
    for (uint8_t i = 0; i < 8; i++)
    {
        send_bit((v & 0x80) != 0);
        v <<= 1;
    }
}

void ir_send_position(uint16_t x, uint16_t y)
{
    uint8_t p[5];

    p[0] = x >> 8;
    p[1] = x;
    p[2] = y >> 8;
    p[3] = y;
    p[4] = 0xA7 ^ p[0] ^ p[1] ^ p[2] ^ p[3];

    ir_mark(3000);
    ir_space(1500);
    send_byte(0xA7);

    for (uint8_t i = 0; i < 5; i++)
    {
        send_byte(p[i]);
    }
    
    ir_mark(500);
    ir_space(3000);
}

static uint8_t ir_wait_level(uint8_t level, uint16_t timeout)
{
    while (((IR_RX_PIN & (1 << IR_RX_BIT)) != 0) != level)
    {
        if (timeout == 0)
            return 0;

        _delay_us(1);
        timeout--;
    }

    return 1;
}

static uint16_t ir_measure_level(uint8_t level)
{
    uint16_t duration = 0;

    while (((IR_RX_PIN & (1 << IR_RX_BIT)) != 0) == level)
    {
        if (duration >= IR_TIMEOUT)
            break;

        _delay_us(10);
        duration += 10;
    }

    return duration;
}

static uint8_t ir_receive_bit(uint8_t *bit)
{
    uint16_t mark;
    uint16_t space;

    mark = ir_measure_level(0);

    if (mark < 300 || mark > 800)
        return 0;

    space = ir_measure_level(1);

    if (space >= 300 && space < 1000)
    {
        *bit = 0;
        return 1;
    }

    if (space >= 1000 && space < 2200)
    {
        *bit = 1;
        return 1;
    }

    return 0;
}

static uint8_t ir_receive_byte(uint8_t *value)
{
    uint8_t result = 0;
    uint8_t bit;

    for (uint8_t i = 0; i < 8; i++)
    {
        if (!ir_receive_bit(&bit))
            return 0;

        result = (result << 1) | bit;
    }

    *value = result;
    return 1;
}

uint8_t ir_receive_position(uint16_t *x, uint16_t *y)
{
    if (!ir_frame_ready)
        return 0;

    uint8_t valid = 0;
    uint8_t data[6] = {0};

    if (!ir_overflow && ir_buffer_count == 99)
    {
        if (ir_levels[0] == 0 &&
            ir_buffer[0] >= 4000 &&
            ir_buffer[0] <= 9000)
        {
            if (ir_levels[1] == 1 &&
                ir_buffer[1] >= 2000 &&
                ir_buffer[1] <= 5000)
            {
                valid = 1;
            }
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

        if (valid)
        {
            if (ir_levels[98] != 0 ||
                ir_buffer[98] < 600 ||
                ir_buffer[98] > 1600)
            {
                valid = 0;
            }
        }

        if (valid && data[0] != 0xA7)
            valid = 0;

        if (valid)
        {
            uint8_t checksum = 0xA7;

            for (uint8_t i = 1; i < 5; i++)
                checksum ^= data[i];

            if (checksum != data[5])
                valid = 0;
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

    return valid;
}

ISR(INT0_vect)
{
    uint8_t level = (PIND & (1 << PD2)) ? 1 : 0;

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
