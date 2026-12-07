#ifndef METEOR_H
#define METEOR_H

#include <stdint.h>

void lcd_draw_meteor_warning(int x, int y);

void lcd_draw_meteor(int x, int y);

void lcd_draw_meteor_explosion(int x, int y, uint8_t frame);

#endif