#ifndef DEBUG_H
#define DEBUG_H

#include <stdint.h>

// Zet UART0 klaar voor zenden een keer aanroepen bij het opstarten.
void debug_init(void);

// Verstuurt één teken. Blokkeert tot de zendbuffer vrij is. DIT MOET WEG
void debug_send_char(char character);

void debug_send_string(const char *text);

void debug_send_number(uint8_t value);

void debug_print_joystick(uint8_t x, uint8_t y);

void debug_send_number16(uint16_t v);
void debug_send_number32(uint32_t v);

void debug_print_touch(uint16_t x, uint16_t y);
#endif