#include "display_manager.h"
#include "lcd.h"
#include "../config.h"

void display_init(void) 
{ 
    lcd_init(); 
}

void display_draw_game(const GameState *g)
{
    static int old_x = -1, old_y = -1;

    if (old_x >= 0 && (old_x != g->player_x || old_y != g->player_y))
    {
        lcd_draw_ball(old_x, old_y, BLACK);
    }

    lcd_draw_ball(g->player_x, g->player_y, RED);
    old_x = g->player_x;
    old_y = g->player_y;
}
