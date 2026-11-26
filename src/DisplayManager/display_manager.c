#include "display_manager.h"
#include "lcd.h"
#include "../config.h"

// Markeert dat er nog geen vorige positie is voor eerste frame
#define NO_POSITION (-1)

#define BACKGROUND_COLOR BLACK
#define PLAYER1_COLOR RED
#define PLAYER2_COLOR BLUE

void display_init(void)
{
    lcd_init();
}

// tekent beide spelers
void display_draw_player(const GameState *game)
{
    // Laatst getekende posities word bewaard tussen aanroepen.
    // Zodat we alleen de oude ball verwijderen en niet telkens helescherm refreshen.
    static int old_x1 = NO_POSITION, old_y1 = NO_POSITION;
    static int old_x2 = NO_POSITION, old_y2 = NO_POSITION;

    // verwijderd eerst de oude bal en tekent daarna de nieuwe.
    if (old_x1 != NO_POSITION
        && (old_x1 != game->player_x || old_y1 != game->player_y))
    {
        lcd_draw_ball(old_x1, old_y1, BACKGROUND_COLOR);
    }

    if (old_x2 != NO_POSITION
        && (old_x2 != game->player2_x || old_y2 != game->player2_y))
    {
        lcd_draw_ball(old_x2, old_y2, BACKGROUND_COLOR);
    }


    // Altijd beide ballen tekenen, ook als ze niet bewogen het wissen
    // hierboven kan een deel van een stilstaande bal hebben weggehaald.

    lcd_draw_ball(game->player_x, game->player_y, PLAYER1_COLOR);
    lcd_draw_ball(game->player2_x, game->player2_y, PLAYER2_COLOR);

    old_x1 = game->player_x;
    old_y1 = game->player_y;

    old_x2 = game->player2_x;
    old_y2 = game->player2_y;
}