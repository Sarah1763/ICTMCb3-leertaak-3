#include "debug.h"
#include <avr/io.h>
#include <stdlib.h>
#include <stdint.h>

void debug_init(void)
{
    UBRR0H = 0;
    UBRR0L = 103;
    UCSR0A = 0;
    UCSR0B = (1 << TXEN0);
    UCSR0C = (1 << UCSZ01) | (1 << UCSZ00);
}

void debug_send_char(char c)
{
    while (!(UCSR0A & (1 << UDRE0)))
    {
    }
    UDR0 = c;
}

void debug_send_string(const char *s)
{
    while (*s)
        debug_send_char(*s++);
}

void debug_send_number(uint8_t v)
{
    char b[4];
    itoa(v, b, 10);
    debug_send_string(b);
}

void debug_print_joystick(uint8_t x, uint8_t y)
{
    debug_send_string("X=");
    debug_send_number(x);
    debug_send_string("  Y=");
    debug_send_number(y);
    debug_send_string("\r\n");
}

void debug_send_number16(uint16_t v)
{
    char b[6];
    utoa(v, b, 10);
    debug_send_string(b);
}

void debug_print_touch(uint16_t x, uint16_t y)
{
    debug_send_string("Touch X=");
    debug_send_number16(x);

    debug_send_string("  Y=");
    debug_send_number16(y);

    debug_send_string("\r\n");
}
