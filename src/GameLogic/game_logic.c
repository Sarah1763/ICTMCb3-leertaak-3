#include "game_logic.h"
#include "../GameManager/game_manager.h"
#include "../DisplayManager/lcd.h"
#include "../DisplayManager/game_timer.h"
#include "../config.h"
#include <stdint.h>
#include "../DisplayManager/lcd.h"
#include "DisplayManager/game_timer.h"

// Afstand van het schermmidden tot de startpositie van elke bal.
#define START_OFFSET_X 50

// Waarden voor active_player
#define ACTIVE_PLAYER_ONE 1
#define ACTIVE_PLAYER_TWO 2

// (0, 0) betekent: geen positie van de tegenstander ontvangen.
// Dit is veilig als markering, want een geldige positie ligt altijd
// minstens BALL_RADIUS van de rand.

#define NO_OPPONENT_POSITION 0

// Grenzen voor het middelpunt, zodat de hele bal op het scherm blijft.
#define BALL_MIN_X BALL_RADIUS
#define BALL_MAX_X (LCD_WIDTH - BALL_RADIUS - 1)
#define BALL_MIN_Y BALL_RADIUS + HUD_HEIGHT
#define BALL_MAX_Y (LCD_HEIGHT - BALL_RADIUS - 1)

#define START_LIVES 3
#define START_COINS 0

void game_init(GameState *game)
{
    game->player_x = LCD_WIDTH / 2 - START_OFFSET_X;
    game->player_y = LCD_HEIGHT / 2;
    game->player2_x = LCD_WIDTH / 2 + START_OFFSET_X;
    game->player2_y = LCD_HEIGHT / 2;
    game->player1_lives = START_LIVES;
    game->player2_lives = START_LIVES;

    game->player1_coins = START_COINS;
    game->player2_coins = START_COINS;
}

// update de positie van een bal als het speler 1 is wordt de joystick data gebruikt om positie te berekenen.
// Als het speler 2 is wordt direct de opponent_x en Y gebruikt.

void game_update_player(GameState *game, const ControllerInput *input,
                        uint32_t opponent_x, uint32_t opponent_y,
                        int8_t player)
{
    int *x;
    int *y;

    if (player == PLAYER_SELF)
    {
        x = &game->player_x;
        y = &game->player_y;
    }
    else
    {
        x = &game->player2_x;
        y = &game->player2_y;
    }

    if (opponent_x == NO_OPPONENT_POSITION
        && opponent_y == NO_OPPONENT_POSITION)
    {
        if (input->joy_x < JOY_CENTER_X - DEAD_ZONE)
        {
            *x -= BALL_STEP;
        }
        else if (input->joy_x > JOY_CENTER_X + DEAD_ZONE)
        {
            *x += BALL_STEP;
        }

        if (input->joy_y < JOY_CENTER_Y - DEAD_ZONE)
        {
            *y += BALL_STEP;
        }
        else if (input->joy_y > JOY_CENTER_Y + DEAD_ZONE)
        {
            *y -= BALL_STEP;
        }
    }
    else
    {
        *x = opponent_x;
        *y = opponent_y;
    }

    if (*x < BALL_MIN_X)
    {
        *x = BALL_MIN_X;
    }

    if (*x > BALL_MAX_X)
    {
        *x = BALL_MAX_X;
    }

    if (*y < BALL_MIN_Y)
    {
        *y = BALL_MIN_Y;
    }

    if (*y > BALL_MAX_Y)
    {
        *y = BALL_MAX_Y;
    }
}

void game_live_down(GameState *game, int8_t player)
{
    // Voorkom schade wanneer het spel afgelopen is
    if (current_screen != PLAYING_SURVIVAL)
    {
        return;
    }

    // Verwerk schade aan speler 1
    if (player == PLAYER_SELF)
    {
        if (game->player1_lives > 0)
        {
            game->player1_lives--;

            lcd_draw_lives(
                game->player1_lives,
                game->player2_lives);
        }

        if (game->player1_lives == 0)
        {
            game_timer_stop();

            game->winner = PLAYER_OPPONENT;

            current_screen = GAMEOVER;
        }
    }

    // Verwerk schade aan speler 2
    else
    {

        if (game->player2_lives > 0)
        {
            game->player2_lives--;

            lcd_draw_lives(
                game->player1_lives,
                game->player2_lives);
        }

        if (game->player2_lives == 0)
        {
            game_timer_stop();

            game->winner = PLAYER_SELF;

            current_screen = GAMEOVER;
        }
    }
}