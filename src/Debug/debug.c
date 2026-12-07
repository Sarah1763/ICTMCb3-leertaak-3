#include "debug.h"
#include <avr/io.h>
#include <stdlib.h>
#include <stdint.h>

/* Normaal via de compiler meegegeven (-DF_CPU); 16 MHz = Arduino Uno. */
#ifndef F_CPU
#define F_CPU 16000000UL
#endif

#define DEBUG_BAUD_RATE 9600UL

// Waarde voor het baudrate-register UBRR0 in normale snelheidsmodus
#define DEBUG_UBRR_VALUE ((F_CPU / (16UL * DEBUG_BAUD_RATE)) - 1)

// Grootste uint8_t (255) heeft 3 cijfers, plus 1 voor de afsluitende '\0'.
#define NUMBER_BUFFER_SIZE 4
#define DECIMAL_BASE 10

void debug_init(void)
{
    UBRR0H = (uint8_t)(DEBUG_UBRR_VALUE >> 8);
    UBRR0L = (uint8_t)DEBUG_UBRR_VALUE;

    // Normale snelheid (geen U2X) en alleen de zender inschakelen.
    UCSR0A = 0;
    UCSR0B = (1 << TXEN0);

    // Frameformaat 8N1 dat is 8 databits, geen pariteit, 1 stopbit
    UCSR0C = (1 << UCSZ01) | (1 << UCSZ00);
}

void debug_send_char(char character)
{
    // Wacht tot het zendregister leeg is (UDRE0 = 1). Dit blokkeert de processor dit moet veranderd
    while (!(UCSR0A & (1 << UDRE0)))
    {
    }
    UDR0 = character;
}
// Verstuurt een string die eindigt op '\0'.
void debug_send_string(const char *text)
{
    while (*text)
    {
        debug_send_char(*text++);
    }
}
// Verstuurt een getal als decimale tekst.
void debug_send_number(uint8_t value)
{
    char buffer[NUMBER_BUFFER_SIZE];

    itoa(value, buffer, DECIMAL_BASE);
    debug_send_string(buffer);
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

void debug_send_number32(uint32_t v)
{
    char b[11];
    ultoa(v, b, 10);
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
