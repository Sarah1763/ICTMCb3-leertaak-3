#include "../config.h"
#include "ir_transmitter.h"

#include <util/delay.h>

void ir_transmitter_init(void)
{
    DDRD |= (1 << DDD6);

    TCCR0A = 0;
    TCCR0B = 0;
    TCNT0 = 0;
    OCR0A = 210;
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

void ir_transmitter_send_position(uint16_t x, uint16_t y)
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