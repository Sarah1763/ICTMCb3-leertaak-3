#ifndef TOUCH_H
#define TOUCH_H

#include <stdint.h>

void touch_init(void);
uint8_t touch_read(uint16_t *x, uint16_t *y);
void touch_read_lcd(uint16_t *x, uint16_t *y);

#endif