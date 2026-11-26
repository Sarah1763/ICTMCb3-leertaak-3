#include "display_manager.h"
#include "lcd.h"
#include "../config.h"

static int old_x1 = -1, old_y1 = -1;
static int old_x2 = -1, old_y2 = -1;

void display_init(void) 
{ 
    lcd_init(); 
}

void display_draw_menu(void)
{
    lcd_fill_screen(BLACK);

    // Verbindingssignaal (linksbovenin)
    lcd_draw_string(10, 10, "O NIET VERBONDEN", WHITE, BLACK, 1);
 
    // Titel
    lcd_draw_string(50, 60, "METEOR MAYHEM", RED, BLACK, 3);

    // Knop voor verbinden van apparaten
    lcd_draw_rect(35, 115, 250, 35, WHITE);
    lcd_draw_string(55, 125, "VERBIND APPARATEN", WHITE, BLACK, 2);

    // Knop voor gamemode plunder
    lcd_draw_rect(25, 175, 130, 45, WHITE);
    lcd_draw_string(46, 190, "PLUNDER", WHITE, BLACK, 2);

    // Knop voor gamemode survival
    lcd_draw_rect(165, 175, 130, 45, WHITE);
    lcd_draw_string(180, 190, "SURVIVAL", WHITE, BLACK, 2);

    // Knop voor highscores
    lcd_draw_rect(240, 10, 32, 32, YELLOW);
    draw_trophy(240, 13, YELLOW);

    // Knop voor volume
    lcd_draw_rect(280, 10, 32, 32, WHITE);
    draw_speaker(280, 13, WHITE);
}

MenuAction display_menu_handle_touch(uint16_t x, uint16_t y)
{
    // Verbinden
    if (x >= 35 && x <= 285 &&
        y >= 115 && y <= 150)
    {
        return MENU_CONNECT;
    }

    // Plunder
    if (x >= 25 && x <= 155 &&
        y >= 175 && y <= 220)
    {
        return MENU_PLUNDER;
    }

    // Survival
    if (x >= 165 && x <= 295 &&
        y >= 175 && y <= 220)
    {
        return MENU_SURVIVAL;
    }

    // Highscores
    if (x >= 240 && x <= 272 &&
        y >= 10 && y <= 42)
    {
        return MENU_HIGHSCORE;
    }

    // Volume
    if (x >= 280 && x <= 312 &&
        y >= 10 && y <= 42)
    {
        return MENU_VOLUME;
    }

    return MENU_NONE;
}

void display_draw_game(const GameState *g)
{
    static int old_x1 = -1, old_y1 = -1;
    static int old_x2 = -1, old_y2 = -1;

    // Oude positie speler 1 herstellen
    if (old_x1 >= 0 &&
        (old_x1 != g->player_x || old_y1 != g->player_y))
    {
        lcd_draw_background_region(
            old_x1 - BALL_RADIUS,
            old_y1 - BALL_RADIUS,
            BALL_RADIUS * 2 + 1,
            BALL_RADIUS * 2 + 1
        );
    }

    // Oude positie speler 2 herstellen
    if (old_x2 >= 0 &&
        (old_x2 != g->player2_x || old_y2 != g->player2_y))
    {
        lcd_draw_background_region(
            old_x2 - BALL_RADIUS,
            old_y2 - BALL_RADIUS,
            BALL_RADIUS * 2 + 1,
            BALL_RADIUS * 2 + 1
        );
    }

    // Nieuwe posities tekenen
    lcd_draw_ball(g->player_x, g->player_y, RED);
    lcd_draw_ball(g->player2_x, g->player2_y, BLUE);

    old_x1 = g->player_x;
    old_y1 = g->player_y;

    old_x2 = g->player2_x;
    old_y2 = g->player2_y;
}

void display_reset(void)
{
    old_x1 = -1;
    old_y1 = -1;
    old_x2 = -1;
    old_y2 = -1;
}

void draw_trophy(int x, int y, uint16_t color)
{
    lcd_draw_rect(x + 9, y + 2, 14, 12, color);

    lcd_draw_rect(x + 3, y + 4, 6, 7, color);
    lcd_draw_rect(x + 23, y + 4, 6, 7, color);

    lcd_draw_rect(x + 14, y + 14, 4, 7, color);

    lcd_draw_rect(x + 9, y + 21, 14, 3, color);
}

void draw_speaker(int x, int y, uint16_t color)
{
    hline(x + 11, x + 12, y + 7, color);
    hline(x + 9, x + 12, y + 8, color);
    hline(x + 7, x + 12, y + 9, color);
    hline(x + 5, x + 12, y + 10, color);
    hline(x + 3, x + 12, y + 11, color);
    hline(x + 3, x + 12, y + 12, color);
    hline(x + 3, x + 12, y + 13, color);
    hline(x + 5, x + 12, y + 14, color);
    hline(x + 7, x + 12, y + 15, color);
    hline(x + 9, x + 12, y + 16, color);
    hline(x + 11, x + 12, y + 17, color);

    hline(x + 15, x + 16, y + 7,  color);
    hline(x + 17, x + 18, y + 8,  color);
    hline(x + 18, x + 19, y + 9,  color);
    hline(x + 19, x + 20, y + 10, color);
    hline(x + 19, x + 20, y + 11, color);
    hline(x + 20, x + 21, y + 12, color);
    hline(x + 20, x + 21, y + 13, color);
    hline(x + 19, x + 20, y + 14, color);
    hline(x + 19, x + 20, y + 15, color);
    hline(x + 18, x + 19, y + 16, color);
    hline(x + 17, x + 18, y + 17, color);
    hline(x + 15, x + 16, y + 18, color);

    hline(x + 20, x + 21, y + 3,  color);
    hline(x + 22, x + 23, y + 4,  color);
    hline(x + 23, x + 24, y + 5,  color);
    hline(x + 24, x + 25, y + 6,  color);
    hline(x + 25, x + 26, y + 7,  color);
    hline(x + 26, x + 27, y + 8,  color);
    hline(x + 26, x + 27, y + 9,  color);
    hline(x + 27, x + 28, y + 10, color);
    hline(x + 27, x + 28, y + 11, color);
    hline(x + 27, x + 28, y + 12, color);
    hline(x + 27, x + 28, y + 13, color);
    hline(x + 27, x + 28, y + 14, color);
    hline(x + 26, x + 27, y + 15, color);
    hline(x + 26, x + 27, y + 16, color);
    hline(x + 25, x + 26, y + 17, color);
    hline(x + 24, x + 25, y + 18, color);
    hline(x + 23, x + 24, y + 19, color);
    hline(x + 22, x + 23, y + 20, color);
    hline(x + 20, x + 21, y + 21, color);
}