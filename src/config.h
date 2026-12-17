#ifndef CONFIG_H
#define CONFIG_H

#include <stdint.h>
#include <avr/io.h>

#ifndef F_CPU
#define F_CPU 16000000UL
#endif

#define LCD_WIDTH  320
#define LCD_HEIGHT 240
#define LCD_CS PB2
#define LCD_DC PB1
#define NUNCHUCK_ADDR 0x52

#define HUD_HEIGHT 25

#define BLACK   0x0000
#define WHITE   0xFFFF
#define RED     0xF800
#define GREEN   0x07E0
#define BLUE    0x001F
#define YELLOW  0xFFE0
#define CYAN    0x07FF
#define MAGENTA 0xF81F

#define PLAYER1_COLOR     0xE1E7
#define PLAYER1_SHADOW    0x9124
#define PLAYER1_HIGHLIGHT 0xFDF7
#define PLAYER_OUTLINE    0x18E3
#define PLAYER_SKIN       0xDCCC

#define PLAYER2_COLOR     0x249F
#define PLAYER2_SHADOW    0x1152
#define PLAYER2_HIGHLIGHT 0xA65F

#define PLAYER_RIGHT      0
#define PLAYER_DOWN_RIGHT 1
#define PLAYER_DOWN       2
#define PLAYER_DOWN_LEFT  3
#define PLAYER_LEFT       4
#define PLAYER_UP_LEFT    5
#define PLAYER_UP         6
#define PLAYER_UP_RIGHT   7

#define BALL_RADIUS 6

#define PLAYER_SPEED 2
#define MOVEMENT_SCALE 256
#define DIAGONAL_FACTOR 181

#define JOY_CENTER_X 128
#define JOY_CENTER_Y 139
#define DEAD_ZONE 15
#define TWI_TIMEOUT 60000UL

#define METEOR_RADIUS              20
#define METEOR_WARNING_TIME         2

#define METEOR_MIN_INTERVAL         3
#define METEOR_MAX_INTERVAL         8

#define METEOR_MIN_GROUP_SIZE       1
#define METEOR_MAX_GROUP_SIZE      10
#define METEOR_MAX_COUNT           METEOR_MAX_GROUP_SIZE

#define METEOR_DIFFICULTY_INTERVAL 60
#define METEOR_DIFFICULTY_LEVELS   10

#define METEOR_MIN_DISTANCE (METEOR_RADIUS * 2)
#define METEOR_POSITION_ATTEMPTS 100

#define METEOR_EASY   0
#define METEOR_MEDIUM 1
#define METEOR_HARD   2

#define SURVIVAL_DURATION_SECONDS 600
#define SUDDEN_DEATH_DURATION_SECONDS 45

#define PLAYER_SELF 0
#define PLAYER_OPPONENT 1
#define PLAYER_NONE -1

#define METEOR_FRAME_INTERVAL_MS 100
#define METEOR_NO_FRAME UINT16_MAX

#define EXPLOSION_START_MS       500
#define EXPLOSION_GROW_MS        650
#define EXPLOSION_FADE_MS        850
#define EXPLOSION_NO_FRAME       UINT8_MAX

extern uint16_t opponent_x;
extern uint16_t opponent_y;
extern uint8_t opponent_received;

typedef enum
{
    DIFFICULTY,
    MENU,
    PLAYING,
    GAMEOVER,
    PAUSED,
    HIGHSCORE
} GameScreen;
#endif