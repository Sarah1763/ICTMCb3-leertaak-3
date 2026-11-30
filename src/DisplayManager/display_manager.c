#include "display_manager.h"
#include "lcd.h"
#include "background.h"
#include "../config.h"

// Markeert dat er nog geen vorige positie is voor eerste frame
#define NO_POSITION (-1)

#define BACKGROUND_COLOR BLACK
#define PLAYER1_COLOR RED
#define PLAYER2_COLOR BLUE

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

void display_reset(void)
{
    old_x1 = -1;
    old_y1 = -1;
    old_x2 = -1;
    old_y2 = -1;
}

void display_draw_pause_screen(void)
{
    lcd_fill_screen(BLACK);

    // Titel pauzescherm
    lcd_draw_string(106, 40, "PAUZE", YELLOW, BLACK, 3);

    // Knop voor hervatten
    lcd_draw_rect(45, 85, 230, 40, WHITE);
    lcd_draw_string(106, 98, "HERVATTEN", WHITE, BLACK, 2);

    // Knop voor terugkeren naar hoofdmenu
    lcd_draw_rect(45, 145, 230, 40, WHITE);
    lcd_draw_string(106, 158, "HOOFDMENU", WHITE, BLACK, 2);
}