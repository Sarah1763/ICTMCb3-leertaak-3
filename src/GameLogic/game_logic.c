#include "game_logic.h"
#include "../config.h"

void game_init(GameState *g)
{
    g->player_x = LCD_WIDTH / 2 - 50;
    g->player_y = LCD_HEIGHT / 2;
    g->player2_x = LCD_WIDTH / 2 + 50;
    g->player2_y = LCD_HEIGHT / 2;
    // g->score = 0;
    // g->lives = 3;
}

void game_update_player(GameState *g, const ControllerInput *i)
{
    if (i->joy_x < JOY_CENTER_X - DEAD_ZONE)
    {
        g->player_x -= BALL_STEP;
    } else if (i->joy_x > JOY_CENTER_X + DEAD_ZONE)
    {
        g->player_x += BALL_STEP;
    }

    if (i->joy_y < JOY_CENTER_Y - DEAD_ZONE)
    {
        g->player_y += BALL_STEP;
    } else if (i->joy_y > JOY_CENTER_Y + DEAD_ZONE)
    {
        g->player_y -= BALL_STEP;
    }

    if (g->player_x < BALL_RADIUS)
    {
        g->player_x = BALL_RADIUS;
    }

    if (g->player_x > LCD_WIDTH - BALL_RADIUS - 1)
    {
        g->player_x = LCD_WIDTH - BALL_RADIUS - 1;
    }

    if (g->player_y < BALL_RADIUS)
    {
        g->player_y = BALL_RADIUS;
    }

    if (g->player_y > LCD_HEIGHT - BALL_RADIUS - 1)
    {
        g->player_y = LCD_HEIGHT - BALL_RADIUS - 1;
    }
}
