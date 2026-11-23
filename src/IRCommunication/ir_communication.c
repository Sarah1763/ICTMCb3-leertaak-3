#include "ir_communication.h"
#include "../config.h"

// This is just a test, can all be replaced by correct code that follows the protocol

#define IR_RX_PIN PIND
#define IR_RX_BIT PIND2

#define IR_TIMEOUT 30000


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

void ir_init(void)
{
    DDRD |= (1 << DDD6);

    DDRD &= ~(1 << DDD2);

    PORTD &= ~(1 << PORTD2);

    TCCR0A = 0;
    TCCR0B = 0;
    TCNT0 = 0;
    OCR0A = 210;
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
    uint8_t start;
    uint8_t p[5];

    if (!ir_wait_level(0, 30000))
        return 0;

    uint16_t start_mark = ir_measure_level(0);

    if (start_mark < 2000 || start_mark > 4500)
        return 0;

    uint16_t start_space = ir_measure_level(1);

    if (start_space < 1000 || start_space > 2500)
        return 0;

    if (!ir_receive_byte(&start))
        return 0;

    if (start != 0xA7)
        return 0;

    for (uint8_t i = 0; i < 5; i++)
    {
        if (!ir_receive_byte(&p[i]))
            return 0;
    }

    uint8_t checksum = 0xA7;

    for (uint8_t i = 0; i < 4; i++)
        checksum ^= p[i];

    if (checksum != p[4])
        return 0;

    *x = ((uint16_t)p[0] << 8) | p[1];
    *y = ((uint16_t)p[2] << 8) | p[3];

    return 1;
}
