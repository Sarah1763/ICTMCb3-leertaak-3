#include "game_logic.h"
#include "../config.h"

void game_init(GameState *g)
{
    g->player_x = LCD_WIDTH / 2 - 50;
    g->player_y = LCD_HEIGHT / 2;
    g->player2_x = LCD_WIDTH / 2 + 50;
    g->player2_y = LCD_HEIGHT / 2;
    g->active_player = 2;
}

void game_update_player(GameState *g, const ControllerInput *i)
{
    int *x;
    int *y;

    if (g->active_player == 1)
    {
        x = &g->player_x;
        y = &g->player_y;
    }
    else
    {
        x = &g->player2_x;
        y = &g->player2_y;
    }

    if (i->joy_x < JOY_CENTER_X - DEAD_ZONE)
    {
        *x -= BALL_STEP;
    }
    else if (i->joy_x > JOY_CENTER_X + DEAD_ZONE)
    {
        *x += BALL_STEP;
    }

    if (i->joy_y < JOY_CENTER_Y - DEAD_ZONE)
    {
        *y += BALL_STEP;
    }
    else if (i->joy_y > JOY_CENTER_Y + DEAD_ZONE)
    {
        *y -= BALL_STEP;
    }

    if (*x < BALL_RADIUS)
        *x = BALL_RADIUS;

    if (*x > LCD_WIDTH - BALL_RADIUS - 1)
        *x = LCD_WIDTH - BALL_RADIUS - 1;

    if (*y < BALL_RADIUS)
        *y = BALL_RADIUS;

    if (*y > LCD_HEIGHT - BALL_RADIUS - 1)
        *y = LCD_HEIGHT - BALL_RADIUS - 1;
}

void game_check_switch(GameState *g)
{
    static int old_switch_state = 0;

    int switch_state = switch_pressed();

    if (switch_state && !old_switch_state)
    {
        if (g->active_player == 1)
        {
            g->active_player = 2;
        }
        else
        {
            g->active_player = 1;
        }
    }

    old_switch_state = switch_state;
}