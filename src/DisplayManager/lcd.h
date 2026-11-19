#ifndef LCD_H
#define LCD_H
#include <stdint.h>
void lcd_init(void);
void lcd_fill_screen(uint16_t color);
void lcd_draw_ball(int x,int y,uint16_t color);
#endif
