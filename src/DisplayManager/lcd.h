#ifndef LCD_H
#define LCD_H
#include <stdint.h>
void lcd_init(void);
void lcd_fill_screen(uint16_t color);
void lcd_draw_ball(int x,int y,uint16_t color);
void lcd_draw_player(int x, int y, uint16_t color, uint16_t shadow, uint16_t highlight, uint8_t direction);
void lcd_draw_char(int x, int y, char c, uint16_t color, uint16_t bg, uint8_t scale);
void lcd_draw_string(int x, int y, const char *str, uint16_t color, uint16_t bg, uint8_t scale);
void lcd_draw_rect(int x, int y, int width, int height, uint16_t color);
void hline(int x1, int x2, int y, uint16_t c);
void window_begin(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2);
void end_write(void) ;
void write_color(uint16_t c);
void lcd_draw_background(int8_t player1_lives, int8_t player2_lives);
void draw_trophy(int x, int y, uint16_t color);
void draw_speaker(int x, int y, uint16_t color);
void lcd_draw_pause_button(void);
void lcd_draw_lives(int8_t player1_lives, int8_t player2_lives);
void lcd_draw_clock(void);
void lcd_draw_clock_game_over(void);
void lcd_fill_rect(int x, int y, int width, int height, uint16_t color);
void lcd_draw_lives(int8_t player1_lives, int8_t player2_lives);
void lcd_draw_clock(void);
#endif
