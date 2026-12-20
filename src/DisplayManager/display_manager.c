#include "display_manager.h"
#include "lcd.h"
#include "background.h"
#include "../config.h"
#include "IRCommunication/ir_communication.h"
#include "../GameLogic/high_score.h"
#include <stdlib.h> // utoa
#include <string.h> // strcpy, strlen
#include "../GameLogic/meteor_logic.h"
#include "meteor.h"
#include "game_timer.h"

// Markeert dat er nog geen vorige positie is voor eerste frame
#define NO_POSITION (-1)

#define BACKGROUND_COLOR BLACK
#define DISABLED_BUTTON_COLOR 0x7BEF

// Laatst getekende posities word bewaard tussen aanroepen.
// Zodat we alleen de oude ball verwijderen en niet telkens helescherm refreshen.
static int old_x1 = NO_POSITION, old_y1 = NO_POSITION;
static int old_x2 = NO_POSITION, old_y2 = NO_POSITION;

// Speler 1 begint naar rechts en speler 2 naar links
static uint8_t player1_direction = PLAYER_RIGHT;
static uint8_t player2_direction = PLAYER_LEFT;

void display_init(void)
{
    lcd_init();
}

// Tekent de menuknoppen op basis van de hoststatus
static void display_draw_menu_buttons(void)
{
    uint16_t button_color = ir_is_host() ? WHITE : DISABLED_BUTTON_COLOR;
    uint16_t trophy_color = ir_is_host() ? YELLOW : DISABLED_BUTTON_COLOR;

    // Knop voor gamemode plunder
    lcd_draw_rect(25, 175, 130, 45, button_color);
    lcd_draw_string(46, 190, "PLUNDER", button_color, BLACK, 2);

    // Knop voor gamemode survival
    lcd_draw_rect(165, 175, 130, 45, button_color);
    lcd_draw_string(180, 190, "SURVIVAL", button_color, BLACK, 2);

    // Knop voor highscores
    lcd_draw_rect(240, 10, 32, 32, trophy_color);
    draw_trophy(240, 13, trophy_color);

    // Knop voor volume
    lcd_draw_rect(280, 10, 32, 32, button_color);
    draw_speaker(280, 13, button_color);
}

void display_draw_menu(void)
{
    lcd_fill_screen(BLACK);

    // Verbindingssignaal (linksbovenin)
    display_draw_connection_status(CONNECTION_NOT_CONNECTED);
    // Titel
    lcd_draw_string(50, 60, "METEOR MAYHEM", RED, BLACK, 3);

    // Knop voor verbinden van apparaten
    lcd_draw_rect(35, 115, 250, 35, WHITE);
    lcd_draw_string(70, 125, "CONNECT DEVICES", WHITE, BLACK, 2);
    display_draw_menu_buttons();
}

// Alle teksten zijn 16 tekens, zodat de nieuwe de oude helemaal bedekt.
void display_draw_connection_status(ConnectionStatus status)
{
    switch (status)
    {
    case CONNECTION_CONNECTED:
        if (ir_is_host())
        {
            lcd_draw_string(10, 10, "O CONNECTED - Host    ", GREEN, BLACK, 1);
        }
        else
        {
            lcd_draw_string(10, 10, "O CONNECTED           ", GREEN, BLACK, 1);
        }
        lcd_draw_string(100, 125, "DISCONNECT", WHITE, BLACK, 2);
        break;

    case CONNECTION_SEARCHING:
        lcd_draw_string(10, 10, "O SEARCHING...        ", YELLOW, BLACK, 1);
        // Knoptekst aanpassen tijdens het zoeken
        lcd_draw_string(124, 125, "CANCEL", WHITE, BLACK, 2);
        break;

    default:
        lcd_draw_string(10, 10, "O NOT CONNECTED       ", WHITE, BLACK, 1);
        // Oorspronkelijke knoptekst herstellen
        lcd_draw_string(70, 125, "CONNECT DEVICES", WHITE, BLACK, 2);
        break;
    }

    display_draw_menu_buttons();
}

MenuAction display_menu_handle_touch(uint16_t x, uint16_t y)
{
    // Verbinden of verbinding verbreken
    if (x >= 35 && x <= 285 &&
        y >= 115 && y <= 150)
    {
        if (ir_is_connected())
        {
            return MENU_DISCONNECT;
        }

        return MENU_CONNECT;
    }

    if (ir_is_connected())
    {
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
// Herstel actieve meteorietwaarschuwingen bij overlap
// met een oude spelerpositie.
static void restore_meteor_warnings(int x, int y)
{
    uint32_t elapsed_seconds;
    uint16_t elapsed_milliseconds;

    game_timer_get_time(
        &elapsed_seconds,
        &elapsed_milliseconds);

    const int overlap_distance =
        METEOR_RADIUS + BALL_RADIUS;

    uint16_t meteor_count = meteor_get_count();

    for (uint16_t i = 0; i < meteor_count; i++)
    {
        const MeteorEvent *meteor =
            meteor_get_event(i);

        MeteorState state = meteor_get_state(
            meteor,
            elapsed_seconds,
            elapsed_milliseconds);

        if (state != METEOR_WARNING)
        {
            continue;
        }

        int dx = (int)meteor->x - x;
        int dy = (int)meteor->y - y;

        // Controleer of de oude spelerpositie
        // overlapt met de waarschuwing.
        if (dx >= -overlap_distance &&
            dx <= overlap_distance &&
            dy >= -overlap_distance &&
            dy <= overlap_distance)
        {
            lcd_draw_meteor_warning(
                meteor->x,
                meteor->y);
        }
    }
}

// tekent beide spelers
void display_draw_player(const GameState *game)
{
    // verwijderd eerst de oude bal en tekent daarna de nieuwe.
    if (old_x1 != NO_POSITION && (old_x1 != game->player_x || old_y1 != game->player_y))
    {
        lcd_draw_background_region(
            old_x1 - BALL_RADIUS,
            old_y1 - BALL_RADIUS,
            BALL_RADIUS * 2 + 1,
            BALL_RADIUS * 2 + 1);
    }

    if (old_x2 != NO_POSITION && (old_x2 != game->player2_x || old_y2 != game->player2_y))
    {
        lcd_draw_background_region(
            old_x2 - BALL_RADIUS,
            old_y2 - BALL_RADIUS,
            BALL_RADIUS * 2 + 1,
            BALL_RADIUS * 2 + 1);
    }
    // Herstel waarschuwingen onder de oude positie van speler 1.
    if (old_x1 != NO_POSITION && (old_x1 != game->player_x ||
                                  old_y1 != game->player_y))
    {
        restore_meteor_warnings(old_x1, old_y1);
    }

    // Herstel waarschuwingen onder de oude positie van speler 2.
    if (old_x2 != NO_POSITION && (old_x2 != game->player2_x ||
                                  old_y2 != game->player2_y))
    {
        restore_meteor_warnings(old_x2, old_y2);
    }

    // Bewegingsrichting speler 1 bepalen
    if (old_x1 >= 0 && old_y1 >= 0)
    {
        int dx = game->player_x - old_x1;
        int dy = game->player_y - old_y1;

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
        int dx = game->player2_x - old_x2;
        int dy = game->player2_y - old_y2;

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
        game->player_x,
        game->player_y,
        PLAYER1_COLOR,
        PLAYER1_SHADOW,
        PLAYER1_HIGHLIGHT,
        player1_direction);

    lcd_draw_player(
        game->player2_x,
        game->player2_y,
        PLAYER2_COLOR,
        PLAYER2_SHADOW,
        PLAYER2_HIGHLIGHT,
        player2_direction);

    // Huidige posities van beide spelers bewaren voor het volgende frame
    old_x1 = game->player_x;
    old_y1 = game->player_y;

    old_x2 = game->player2_x;
    old_y2 = game->player2_y;
}

// Functie om de displaymanager te resetten
void display_reset(void)
{
    old_x1 = NO_POSITION;
    old_y1 = NO_POSITION;
    old_x2 = NO_POSITION;
    old_y2 = NO_POSITION;
}

void display_draw_game_over_screen(const GameState *game)
{
    lcd_fill_screen(BLACK);

    // Spelmodus weergeven
    if (game->game_mode == GAME_MODE_SURVIVAL)
    {
        lcd_draw_string(112, 8, "SURVIVAL", WHITE, BLACK, 2);
    }
    else if (game->game_mode == GAME_MODE_PLUNDER)
    {
        lcd_draw_string(118, 8, "PLUNDER", WHITE, BLACK, 2);
    }

    // Titel
    lcd_draw_string(79, 30, "GAME OVER", RED, BLACK, 3);

    // Spelresultaat
    if (game->game_result == GAME_RESULT_DRAW)
    {
        lcd_draw_string(136, 65, "DRAW", YELLOW, BLACK, 2);
    }
    else if (game->winner == PLAYER_SELF)
    {
        lcd_draw_string(120, 65, "YOU WIN", GREEN, BLACK, 2);
    }
    else if (game->winner == PLAYER_OPPONENT)
    {
        lcd_draw_string(120, 65, "YOU LOSE", RED, BLACK, 2);
    }

    // Klok met de gespeelde tijd
    lcd_draw_clock_game_over();

    // Knop opnieuw spelen
    lcd_draw_rect(45, 120, 230, 40, WHITE);
    lcd_draw_string(100, 133, "PLAY AGAIN", WHITE, BLACK, 2);
    // Knop hoofdmenu
    lcd_draw_rect(45, 180, 230, 40, WHITE);
    lcd_draw_string(106, 193, "MAIN MENU", WHITE, BLACK, 2);
    player1_direction = PLAYER_RIGHT;
    player2_direction = PLAYER_LEFT;
}

GameoverAction display_game_over_handle_touch(uint16_t x, uint16_t y)
{
    // Opnieuw spelen
    if (x >= 45 && x <= 275 &&
        y >= 120 && y <= 160)
    {
        return GAMEOVER_PLAY_AGAIN;
    }

    // Hoofdmenu
    if (x >= 45 && x <= 275 &&
        y >= 180 && y <= 220)
    {
        return GAMEOVER_MENU;
    }

    return GAMEOVER_NONE;
}

void display_draw_pause_screen(void)
{
    lcd_fill_screen(BLACK);

    // Titel pauzescherm
    lcd_draw_string(115, 40, "PAUSE", YELLOW, BLACK, 3);
    // Knop voor hervatten
    lcd_draw_rect(45, 85, 230, 40, WHITE);
    lcd_draw_string(124, 98, "RESUME", WHITE, BLACK, 2);
    // Knop voor terugkeren naar hoofdmenu
    lcd_draw_rect(45, 145, 230, 40, WHITE);
    lcd_draw_string(106, 158, "MAIN MENU", WHITE, BLACK, 2);
}

PauseAction display_pause_handle_touch(uint16_t x, uint16_t y)
{
    // Hervatten
    if (x >= 45U && x <= 275U &&
        y >= 85U && y <= 125U)
    {
        return PAUSE_RESUME;
    }

    // Hoofdmenu
    if (x >= 45U && x <= 275U &&
        y >= 145U && y <= 185U)
    {
        return PAUSE_MENU;
    }

    return PAUSE_NONE;
}

DifficultyAction display_difficulty_handle_touch(uint16_t x, uint16_t y)
{
    // easy
    if (x >= 60u && x <= 260u &&
        y >= 48u && y <= 86u)
    {
        return DIFFICULTY_EASY;
    }

    // medium
    if (x >= 60u && x <= 260u &&
        y >= 94u && y <= 132u)
    {
        return DIFFICULTY_MEDIUM;
    }

    // hard
    if (x >= 60u && x <= 260u &&
        y >= 140u && y <= 178u)
    {
        return DIFFICULTY_HARD;
    }

    // sluiten
    if (x >= 100u && x <= 220u &&
        y >= 192u && y <= 230u)
    {
        return DIFFICULTY_MENU;
    }

    return DIFFICULTY_NONE;
}

void display_draw_diffuculty_screen(void)
{
    lcd_fill_screen(BLACK);

    // Titel
    lcd_draw_string(71, 10, "DIFFICULTY", YELLOW, BLACK, 3);

    // Knoppen voor de moeilijkheden
    lcd_draw_rect(60, 48, 200, 38, GREEN);
    lcd_draw_string(137, 60, "EASY", GREEN, BLACK, 2);

    lcd_draw_rect(60, 94, 200, 38, 0xFD20);
    lcd_draw_string(125, 106, "MEDIUM", 0xFD20, BLACK, 2);

    lcd_draw_rect(60, 140, 200, 38, RED);
    lcd_draw_string(137, 152, "HARD", RED, BLACK, 2);

    // Knop voor terugkeren naar hoofdmenu
    lcd_draw_rect(100, 192, 120, 38, WHITE);
    lcd_draw_string(119, 204, "< BACK", WHITE, BLACK, 2);
}

// Tekent één rij highscores. 0 of een te grote waarde (bv. 0xFFFF uit een
// lege EEPROM) wordt een placeholder.
static void draw_highscore_row(uint16_t y, const char *name, uint16_t color,
                               uint16_t seconds, uint16_t coins)
{
    char text[6];

    lcd_draw_string(8, y + 9, name, color, BLACK, 2);
    lcd_fill_rect(104, y, 102, 32, 0x2124);
    lcd_fill_rect(212, y, 102, 32, 0x2124);

    // Tijd als MM:SS (max 99:59)
    if (seconds == 0 || seconds > HIGH_SCORE_SURVIVAL_MAX)
    {
        strcpy(text, "--:--");
    }
    else
    {
        text[0] = '0' + seconds / 600;
        text[1] = '0' + seconds / 60 % 10;
        text[2] = ':';
        text[3] = '0' + seconds % 60 / 10;
        text[4] = '0' + seconds % 10;
        text[5] = '\0';
    }
    lcd_draw_string(126, y + 9, text, WHITE, 0x2124, 2);

    // Munten (max 999), gecentreerd: 12 px per teken bij grootte 2
    if (coins == 0 || coins > HIGH_SCORE_PLUNDER_MAX)
    {
        strcpy(text, "---");
    }
    else
    {
        utoa(coins, text, 10);
    }
    lcd_draw_string(264 - 6 * strlen(text), y + 9, text, WHITE, 0x2124, 2);
}

void display_draw_highscore_screen(void)
{
    lcd_fill_screen(BLACK);

    // Titel met aan beide kanten een trofee
    draw_trophy(28, 6, YELLOW);
    lcd_draw_string(71, 10, "HIGHSCORES", YELLOW, BLACK, 3);
    draw_trophy(261, 6, YELLOW);

    // Kolomkoppen, met in grijs wat er gemeten wordt
    lcd_draw_string(108, 40, "SURVIVAL", WHITE, BLACK, 2);
    lcd_draw_string(222, 40, "PLUNDER", WHITE, BLACK, 2);
    lcd_draw_string(143, 58, "TIME", 0x8410, BLACK, 1);
    lcd_draw_string(248, 58, "COINS", 0x8410, BLACK, 1);
    // Eén rij per moeilijkheid
    draw_highscore_row(70, "EASY", GREEN, HIGH_SCORE_SURVIVAL_EASY, HIGH_SCORE_PLUNDER_EASY);
    draw_highscore_row(108, "NORMAL", 0xFD20, HIGH_SCORE_SURVIVAL_NORMAL, HIGH_SCORE_PLUNDER_NORMAL);
    draw_highscore_row(146, "HARD", RED, HIGH_SCORE_SURVIVAL_HARD, HIGH_SCORE_PLUNDER_HARD);

    // Knop voor terugkeren naar hoofdmenu
    lcd_draw_rect(100, 192, 120, 38, WHITE);
    lcd_draw_string(124, 204, "< BACK", WHITE, BLACK, 2);
}
HighscoreAction display_highscore_handle_touch(uint16_t x, uint16_t y)
{
    // sluiten
    if (x >= 100u && x <= 220u &&
        y >= 192u && y <= 230u)
    {
        return HIGHSCORE_MENU;
    }

    return HIGHSCORE_NONE;
}
// Toon het countdowncijfer op het scherm
void display_draw_countdown(uint8_t number)
{
    char text[2];

    text[0] = '0' + number;
    text[1] = '\0';

    lcd_draw_string(100, 50, "GET READY", WHITE, BLACK, 2);
    lcd_draw_string(136, 95, text, WHITE, BLACK, 8);
}