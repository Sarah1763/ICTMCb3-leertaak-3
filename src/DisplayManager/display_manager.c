#include "display_manager.h"
#include "lcd.h"
#include "../config.h"

void display_init(void) 
{ 
    lcd_init(); 
}

void display_draw_game(const GameState *g)
{
    static int old_x1 = -1, old_y1 = -1;
    static int old_x2 = -1, old_y2 = -1;

    if (old_x1 >= 0 && (old_x1 != g->player_x || old_y1 != g->player_y))
    {
        lcd_draw_ball(old_x1, old_y1, BLACK);
    }

    if (old_x2 >= 0 && (old_x2 != g->player2_x || old_y2 != g->player2_y))
    {
        lcd_draw_ball(old_x2, old_y2, BLACK);
    }

    lcd_draw_ball(g->player_x, g->player_y, RED);

    lcd_draw_ball(g->player2_x, g->player2_y, BLUE);

    old_x1 = g->player_x;
    old_y1 = g->player_y;

    old_x2 = g->player2_x;
    old_y2 = g->player2_y;
}