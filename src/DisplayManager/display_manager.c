#include "display_manager.h"
#include "lcd.h"
#include "background.h"
#include "../config.h"

static int old_x1 = -1, old_y1 = -1;
static int old_x2 = -1, old_y2 = -1;

// Speler 1 begint naar rechts en speler 2 naar links
static uint8_t player1_direction = PLAYER_RIGHT;
static uint8_t player2_direction = PLAYER_LEFT;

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
    // Bewegingsrichting speler 1 bepalen
if (old_x1 >= 0 && old_y1 >= 0)
{
    int dx = g->player_x - old_x1;
    int dy = g->player_y - old_y1;

    if (dx > 0 && dy < 0)
    {
        player1_direction = PLAYER_UP_RIGHT;
    }
    else if (dx > 0 && dy > 0)
    {
        player1_direction = PLAYER_DOWN_RIGHT;
    }
    else if (dx < 0 && dy < 0)
    {
        player1_direction = PLAYER_UP_LEFT;
    }
    else if (dx < 0 && dy > 0)
    {
        player1_direction = PLAYER_DOWN_LEFT;
    }
    else if (dx > 0)
    {
        player1_direction = PLAYER_RIGHT;
    }
    else if (dx < 0)
    {
        player1_direction = PLAYER_LEFT;
    }
    else if (dy < 0)
    {
        player1_direction = PLAYER_UP;
    }
    else if (dy > 0)
    {
        player1_direction = PLAYER_DOWN;
    }
}

// Bewegingsrichting speler 2 bepalen
if (old_x2 >= 0 && old_y2 >= 0)
{
    int dx = g->player2_x - old_x2;
    int dy = g->player2_y - old_y2;

    if (dx > 0 && dy < 0)
    {
        player2_direction = PLAYER_UP_RIGHT;
    }
    else if (dx > 0 && dy > 0)
    {
        player2_direction = PLAYER_DOWN_RIGHT;
    }
    else if (dx < 0 && dy < 0)
    {
        player2_direction = PLAYER_UP_LEFT;
    }
    else if (dx < 0 && dy > 0)
    {
        player2_direction = PLAYER_DOWN_LEFT;
    }
    else if (dx > 0)
    {
        player2_direction = PLAYER_RIGHT;
    }
    else if (dx < 0)
    {
        player2_direction = PLAYER_LEFT;
    }
    else if (dy < 0)
    {
        player2_direction = PLAYER_UP;
    }
    else if (dy > 0)
    {
        player2_direction = PLAYER_DOWN;
    }
}

    // Spelers tekenen met hun eigen kleur en bewegingsrichting
    lcd_draw_player(
        g->player_x,
        g->player_y,
        PLAYER1_COLOR,
        PLAYER1_SHADOW,
        PLAYER1_HIGHLIGHT,
        player1_direction
    );

    lcd_draw_player(
        g->player2_x,
        g->player2_y,
        PLAYER2_COLOR,
        PLAYER2_SHADOW,
        PLAYER2_HIGHLIGHT,
        player2_direction
    );

    // Huidige posities van beide spelers bewaren voor het volgende frame
    old_x1 = g->player_x;
    old_y1 = g->player_y;

    old_x2 = g->player2_x;
    old_y2 = g->player2_y;
}
// Functie om de displaymanager te resetten
void display_reset(void)
{
    old_x1 = -1;
    old_y1 = -1;
    old_x2 = -1;
    old_y2 = -1;

    player1_direction = PLAYER_RIGHT;
    player2_direction = PLAYER_LEFT;
}