#ifndef DISPLAY_MANAGER_H
#define DISPLAY_MANAGER_H

#include "../GameLogic/game_logic.h"
#include <stdint.h>

void display_init(void);
void display_draw_menu(void);
void display_draw_player(const GameState *game);
void display_reset(void);

typedef enum
{
    MENU_NONE,
    MENU_CONNECT,
    MENU_PLUNDER,
    MENU_SURVIVAL,
    MENU_HIGHSCORE,
    MENU_DIFFICULTY,
    MENU_VOLUME,
    MENU_DISCONNECT
} MenuAction;

typedef enum
{
    GAMEOVER_NONE,
    GAMEOVER_PLAY_AGAIN,
    GAMEOVER_MENU
} GameoverAction;

typedef enum
{
    CONNECTION_NOT_CONNECTED,
    CONNECTION_SEARCHING,
    CONNECTION_CONNECTED
} ConnectionStatus;
typedef enum
{
    PAUSE_NONE,
    PAUSE_RESUME,
    PAUSE_MENU
} PauseAction;
typedef enum
{
    DIFFICULTY_NONE,
    DIFFICULTY_RESUME,
    DIFFICULTY_MENU,
    DIFFICULTY_EASY,
    DIFFICULTY_MEDIUM,
    DIFFICULTY_HARD
} DifficultyAction;

typedef enum
{
    HIGHSCORE_NONE,
    HIGHSCORE_MENU
} HighscoreAction;

void display_draw_connection_status(ConnectionStatus status);
MenuAction display_menu_handle_touch(uint16_t x, uint16_t y);
GameoverAction display_game_over_handle_touch(uint16_t x, uint16_t y);
PauseAction display_pause_handle_touch(uint16_t x, uint16_t y);
void display_draw_game_over_screen(const GameState *game);
void display_draw_pause_screen(void);
void display_draw_highscore_screen(void);
HighscoreAction display_highscore_handle_touch(uint16_t x, uint16_t y);
void display_draw_diffuculty_screen(void);
DifficultyAction display_difficulty_handle_touch(uint16_t x, uint16_t y);

void display_draw_countdown(uint8_t number);

#endif