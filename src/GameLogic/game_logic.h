#ifndef GAME_LOGIC_H
#define GAME_LOGIC_H
#include <stdint.h>
#include "../InputHandler/input_handler.h"

typedef enum
{
    GAME_MODE_SURVIVAL,
    GAME_MODE_PLUNDER
} GameMode;

typedef enum
{
    GAME_RESULT_NONE,
    GAME_RESULT_PLAYER1,
    GAME_RESULT_PLAYER2,
    GAME_RESULT_DRAW
} GameResult;

typedef struct

{
    int player_x;
    int player_y;

    int player2_x;
    int player2_y;

    // Restwaarden voor nauwkeurige spelerbewegingen
    int16_t player1_remainder_x;
    int16_t player1_remainder_y;

    int16_t player2_remainder_x;
    int16_t player2_remainder_y;

    int player1_lives;
    int player2_lives;

    int winner;

    GameMode game_mode;
    GameResult game_result;

    uint32_t plunder_duration_seconds;

    uint16_t player1_coins;
    uint16_t player2_coins;

    uint32_t player1_immobile_until;
    uint32_t player2_immobile_until;

    uint8_t sudden_death_active;
    uint32_t sudden_death_start;

} GameState;

void game_init(GameState *game);
void game_update_player(GameState *g, const ControllerInput *i, uint32_t opponent_x, uint32_t opponent_y, int8_t player);
void game_live_down(GameState *game, int8_t player);
void game_activate_immobility(GameState *game);
void game_check_over(GameState *game);
#endif
