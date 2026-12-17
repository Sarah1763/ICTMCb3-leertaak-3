#ifndef PLUNDER_BACKGROUND_H
#define PLUNDER_BACKGROUND_H

#include <stdint.h>

void plunder_background_select(uint8_t active);

uint8_t plunder_background_is_active(void);

void plunder_draw_background_region(int x, int y, int width, int height);

void plunder_draw_screen(uint32_t remaining_seconds);

void plunder_draw_hud(uint32_t remaining_seconds);

void plunder_draw_clock(uint32_t remaining_seconds);

#endif