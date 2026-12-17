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

void game_init(GameState *game)
{
    game->player_x = LCD_WIDTH / 2 - START_OFFSET_X;
    game->player_y = LCD_HEIGHT / 2;
    game->player2_x = LCD_WIDTH / 2 + START_OFFSET_X;
    game->player2_y = LCD_HEIGHT / 2;

    game->player1_remainder_x = 0;
    game->player1_remainder_y = 0;

    game->player2_remainder_x = 0;
    game->player2_remainder_y = 0;
    game->player1_lives = START_LIVES;
    game->player2_lives = START_LIVES;

    game->game_mode = GAME_MODE_SURVIVAL;
    game->game_result = GAME_RESULT_NONE;
    game->winner = PLAYER_NONE;

    game->plunder_duration_seconds = 0;

    game->player1_coins = 0;
    game->player2_coins = 0;

    game->player1_immobile_until = 0;
    game->player2_immobile_until = 0;

    game->sudden_death_active = 0;
    game->sudden_death_start = 0;
}

// update de positie van een bal als het speler 1 is wordt de joystick data gebruikt om positie te berekenen.
// Als het speler 2 is wordt direct de opponent_x en Y gebruikt.


void game_update_player(GameState *game, const ControllerInput *input,
                        uint32_t opponent_x, uint32_t opponent_y,
                        int8_t player)
{
    int *x;
    int *y;

    int16_t *remainder_x;
    int16_t *remainder_y;

    if (player == PLAYER_SELF)
    {
        x = &game->player_x;
        y = &game->player_y;

        remainder_x = &game->player1_remainder_x;
        remainder_y = &game->player1_remainder_y;
    }
    else
    {
        x = &game->player2_x;
        y = &game->player2_y;

        remainder_x = &game->player2_remainder_x;
        remainder_y = &game->player2_remainder_y;
    }

    if (opponent_x == NO_OPPONENT_POSITION &&
        opponent_y == NO_OPPONENT_POSITION)
    {
        // Blokkeer tijdelijk de lokale speler in Plunder
        if (game->game_mode == GAME_MODE_PLUNDER &&
            player == PLAYER_SELF)
        {
            uint32_t seconds;
            uint16_t milliseconds;

            game_timer_get_time(&seconds, &milliseconds);

            uint32_t current_time = seconds * 1000UL + milliseconds;

            if (current_time < game->player1_immobile_until)
            {
                return;
            }
        }

        int8_t direction_x = 0;
        int8_t direction_y = 0;

        // Bepaal de horizontale bewegingsrichting        
        if (input->joy_x < JOY_CENTER_X - DEAD_ZONE)
        {
            direction_x = -1;
        }
        else if (input->joy_x > JOY_CENTER_X + DEAD_ZONE)
        {
            direction_x = 1;
        }

        // Bepaal de verticale bewegingsrichting
        if (input->joy_y < JOY_CENTER_Y - DEAD_ZONE)
        {
            direction_y = 1;
        }
        else if (input->joy_y > JOY_CENTER_Y + DEAD_ZONE)
        {
            direction_y = -1;
        }

        // Bereken de bewegingssnelheid
        int32_t movement = (int32_t)PLAYER_SPEED * MOVEMENT_SCALE;

        // Corrigeer de snelheid bij diagonale beweging
        if (direction_x != 0 && direction_y != 0)
        {
            movement = (int32_t)PLAYER_SPEED * DIAGONAL_FACTOR;
        }

        // Bereken de verplaatsing inclusief eerdere restwaarden
        int32_t movement_x =
            direction_x * movement + *remainder_x;

        int32_t movement_y =
            direction_y * movement + *remainder_y;

        // Verplaats de speler met gehele pixels
        *x += movement_x / MOVEMENT_SCALE;
        *y += movement_y / MOVEMENT_SCALE;

        // Bewaar de resterende fracties
        *remainder_x = movement_x % MOVEMENT_SCALE;
        *remainder_y = movement_y % MOVEMENT_SCALE;
    }
    else
    {
        // Neem de ontvangen multiplayerpositie over
        *x = opponent_x;
        *y = opponent_y;

        *remainder_x = 0;
        *remainder_y = 0;
    }

    // Controleer de grenzen van het speelveld
    if (*x <= BALL_MIN_X)
    {
        *x = BALL_MIN_X;
        *remainder_x = 0;
    }

    if (*x >= BALL_MAX_X)
    {
        *x = BALL_MAX_X;
        *remainder_x = 0;
    }

    if (*y <= BALL_MIN_Y)
    {
        *y = BALL_MIN_Y;
        *remainder_y = 0;
    }

    if (*y >= BALL_MAX_Y)
    {
        *y = BALL_MAX_Y;
        *remainder_y = 0;
    }

    if (switch_pressed())
    {
        game_live_down(game, PLAYER_SELF);
    }
}


void game_live_down(GameState *game, int8_t player)
{
    // Voorkom levensverlies buiten een actief Survival-potje
    if (current_screen != PLAYING ||
        game->game_mode != GAME_MODE_SURVIVAL)
    {
        return;
    }

    // Verwerk schade aan speler 1
    if (player == PLAYER_SELF)
    {
        if (game->player1_lives > 0)
        {
            game->player1_lives--;
        }
    }

    // Verwerk schade aan speler 2
    else if (player == PLAYER_OPPONENT)
    {
        if (game->player2_lives > 0)
        {
            game->player2_lives--;
        }
    }

    // Werk het aantal levens op het scherm bij
    lcd_draw_lives(
        game->player1_lives,
        game->player2_lives);
}

void game_activate_immobility(GameState *game)
{
    if (game->game_mode != GAME_MODE_PLUNDER)
    {
        return;
    }

    uint32_t seconds;
    uint16_t milliseconds;

    game_timer_get_time(&seconds, &milliseconds);

    uint32_t current_time = seconds * 1000UL + milliseconds;

    // Blokkeer de lokale speler tijdelijk na muntverlies
    game->player1_immobile_until = current_time + 1000UL;
}

void game_check_over(GameState *game)
{
    if (current_screen != PLAYING)
    {
        return;
    }

    // Game Over-conditie voor Survival
    if (game->game_mode == GAME_MODE_SURVIVAL)
    {
        if (game->player1_lives == 0 &&
            game->player2_lives == 0)
        {
            game->game_result = GAME_RESULT_DRAW;
            game->winner = PLAYER_NONE;
        }
        else if (game->player1_lives == 0)
        {
            game->game_result = GAME_RESULT_PLAYER2;
            game->winner = PLAYER_OPPONENT;
        }
        else if (game->player2_lives == 0)
        {
            game->game_result = GAME_RESULT_PLAYER1;
            game->winner = PLAYER_SELF;
        }
    }

    // Game Over-conditie voor Plunder
    else if (game->game_mode == GAME_MODE_PLUNDER)
    {
        uint32_t elapsed_seconds = game_timer_get_seconds();

        if (game->plunder_duration_seconds > 0 &&
            elapsed_seconds >= game->plunder_duration_seconds)
        {
            if (game->player1_coins > game->player2_coins)
            {
                game->game_result = GAME_RESULT_PLAYER1;
                game->winner = PLAYER_SELF;
            }
            else if (game->player2_coins > game->player1_coins)
            {
                game->game_result = GAME_RESULT_PLAYER2;
                game->winner = PLAYER_OPPONENT;
            }

            // Sudden Death starten bij gelijke score
            else if (!game->sudden_death_active)
            {
                game->sudden_death_active = 1;
                game->sudden_death_start = elapsed_seconds;
            }

            // Gelijkspel na 45 seconden Sudden Death
            else if (elapsed_seconds - game->sudden_death_start >= SUDDEN_DEATH_DURATION_SECONDS)
            {
                game->game_result = GAME_RESULT_DRAW;
                game->winner = PLAYER_NONE;
            }
        }
    }

    // Spel beëindigen wanneer een resultaat bekend is
    if (game->game_result != GAME_RESULT_NONE)
    {
        game->sudden_death_active = 0;
        game_timer_stop();
        current_screen = GAMEOVER;
    }
}
