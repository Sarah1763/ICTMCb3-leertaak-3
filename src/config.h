#ifndef CONFIG_H
#define CONFIG_H

#include <stdint.h>
#include <avr/io.h>

#ifndef F_CPU
#define F_CPU 16000000UL
#endif

#define LCD_WIDTH 240
#define LCD_HEIGHT 320
#define LCD_CS PB2
#define LCD_DC PB1
#define NUNCHUCK_ADDR 0x52
#define BLACK 0x0000
#define RED 0xF800
#define BLUE 0x1111
#define BALL_RADIUS 6
#define BALL_STEP 2
#define JOY_CENTER_X 128
#define JOY_CENTER_Y 139
#define DEAD_ZONE 15
#define TWI_TIMEOUT 60000UL
extern uint16_t opponent_x;
extern uint16_t opponent_y;
extern uint8_t opponent_received;
#endif
