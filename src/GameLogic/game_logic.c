#include "game_logic.h"
#include "../config.h"
#include <stdint.h>


void game_init(GameState *g)
{
    g->player_x = LCD_WIDTH / 2 - 50;
    g->player_y = LCD_HEIGHT / 2;
    g->player2_x = LCD_WIDTH / 2 + 50;
    g->player2_y = LCD_HEIGHT / 2;
    g->active_player = 2;
}

// player 0 = jij zelf player 1 = tegestander
void game_update_player(GameState *g, const ControllerInput *i, uint32_t opponent_x , uint32_t opponent_y, int8_t player)
{
    int *x;
    int *y;

    if (player == 0)
    {
        x = &g->player_x;
        y = &g->player_y;
    }
    else
    {
        x = &g->player2_x;
        y = &g->player2_y;
    }

    if (opponent_x == 0 && opponent_y == 0) {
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
    }else {
        *x = opponent_x;
        *y = opponent_y;
    }

    if (*x < BALL_RADIUS)
        *x = BALL_RADIUS;

    if (*x > LCD_WIDTH - BALL_RADIUS - 1)
        *x = LCD_WIDTH - BALL_RADIUS - 1;

    if (*y < HUD_HEIGHT + BALL_RADIUS)
        *y = HUD_HEIGHT + BALL_RADIUS;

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