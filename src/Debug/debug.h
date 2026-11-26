#ifndef DEBUG_H
#define DEBUG_H
#include <stdint.h>
void debug_init(void);
void debug_send_char(char c);
void debug_send_string(const char *s);
void debug_send_number(uint8_t value);
void debug_print_joystick(uint8_t x, uint8_t y);
void debug_send_number16(uint16_t v);
void debug_print_touch(uint16_t x, uint16_t y);
#endif
