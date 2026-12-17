#include "game_manager.h"
#include "../Debug/debug.h"
#include "../InputHandler/input_handler.h"
#include "../GameLogic/game_logic.h"
#include "../MultiplayerManager/multiplayer_manager.h"
#include "../IRCommunication/ir_communication.h"
#include "../DisplayManager/display_manager.h"
#include "../GameLogic/meteor_logic.h"
#include "../DisplayManager/meteor.h"
#include "../DisplayManager/background.h"
#include "../DisplayManager/game_timer.h"
#include "../config.h"
#include <stdint.h>
#include "../DisplayManager/lcd.h"
#include "../InputHandler/touch.h"
#include "../DisplayManager/plunder_background.h"
#include "../IRCommunication/ir_protocol.h"

#include <stddef.h>

#define PLUNDER_PREVIEW_SECONDS 120UL

static uint8_t selected_game_mode;
static uint8_t selected_difficulty = METEOR_MEDIUM;
static GameState game;
static uint8_t touch_was_pressed = 0;
static uint8_t loaded_gameover_screen = 0;
static uint8_t loaded_pause_screen = 0U;
static uint8_t loaded_diffuclty_screen = 0U;
static uint8_t loaded_highscore_screen = 0U;
GameScreen current_screen = MENU;

static uint16_t meteor_seed = 0;

// Verbindingsstatus linksboven in het menu
static ConnectionStatus shown_status = CONNECTION_NOT_CONNECTED;
static uint8_t connect_pressed = 0;

// Index van de eerstvolgende onverwerkte meteoriet
static uint16_t current_meteor_index = 0;

// Index van de eerstvolgende nog niet getekende waarschuwing
static uint16_t next_warning_index = 0;

// Indexen voor de vlucht en inslag
static uint16_t next_falling_index = 0;
static uint16_t next_impact_index = 0;

// Tijdstip van het laatst getekende animatieframe
static uint16_t last_meteor_frame = METEOR_NO_FRAME;

// Laatst getekende explosieframe
static uint8_t last_explosion_frame = EXPLOSION_NO_FRAME;

void game_manager_init(void)
{
    /*
     * Volgorde is belangrijk: debug eerst, zodat de andere modules tijdens
     * hun init al berichten kunnen sturen, en IR voor multiplayer, omdat
     * multiplayer via de IR-verbinding communiceert.
     */
    debug_init();
    input_init();
    game_init(&game);
    ir_init();
    multiplayer_init();
    display_init();
    game_timer_init();

    current_screen = MENU;

    display_draw_menu();
}

// Herstel de achtergrond op een meteorietpositie
static void clear_meteor_position(int x, int y)
{
    lcd_draw_background_region(
        x - METEOR_RADIUS,
        y - METEOR_RADIUS,
        METEOR_RADIUS * 2 + 1,
        METEOR_RADIUS * 2 + 1);
}

// Reset de tekenstatus van alle meteorieten
static void reset_meteor_status(void)
{
    current_meteor_index = 0;
    next_warning_index = 0;
    next_falling_index = 0;
    next_impact_index = 0;

    last_meteor_frame = METEOR_NO_FRAME;
    last_explosion_frame = EXPLOSION_NO_FRAME;
}

// Controleer welke spelers geraakt worden door een meteoriet
static void handle_meteor_collision(const MeteorEvent *meteor)
{
    // Controleer speler 1
    if (meteor_hits_player(
            meteor,
            game.player_x,
            game.player_y))
    {
        game_live_down(&game, PLAYER_SELF);
    }

    // Stop wanneer het spel afgelopen is
    if (current_screen != PLAYING)
    {
        return;
    }

    // Controleer speler 2
    if (meteor_hits_player(
            meteor,
            game.player2_x,
            game.player2_y))
    {
        game_live_down(&game, PLAYER_OPPONENT);
    }
}

// Verwerk alle actieve meteorieten
static void update_meteor(void)
{
    uint32_t elapsed_seconds;
    uint16_t elapsed_milliseconds;

    game_timer_get_time(
        &elapsed_seconds,
        &elapsed_milliseconds);

    uint16_t meteor_count = meteor_get_count();

    if (meteor_count == 0)
    {
        return;
    }

    // Teken nieuwe waarschuwingen
    while (next_warning_index < meteor_count)
    {
        const MeteorEvent *meteor =
            meteor_get_event(next_warning_index);

        MeteorState state = meteor_get_state(
            meteor,
            elapsed_seconds,
            elapsed_milliseconds);

        if (state == METEOR_WAITING)
        {
            break;
        }

        if (state == METEOR_WARNING)
        {
            lcd_draw_meteor_warning(
                meteor->x,
                meteor->y);
        }

        next_warning_index++;
    }

    // Alle meteorieten binnen een groep hebben
    // hetzelfde impactmoment
    const MeteorEvent *first_meteor =
        meteor_get_event(0);

    MeteorState group_state = meteor_get_state(
        first_meteor,
        elapsed_seconds,
        elapsed_milliseconds);

    // Animeer de vallende meteorieten
    if (group_state == METEOR_FALLING)
    {
        uint16_t current_frame =
            (elapsed_milliseconds / METEOR_FRAME_INTERVAL_MS) * METEOR_FRAME_INTERVAL_MS;

        if (current_frame != last_meteor_frame)
        {
            // Verwijder waarschuwingen bij het eerste frame
            if (next_falling_index == 0)
            {
                for (uint16_t i = 0; i < meteor_count; i++)
                {
                    const MeteorEvent *meteor =
                        meteor_get_event(i);

                    clear_meteor_position(
                        meteor->x,
                        meteor->y);
                }

                next_falling_index = meteor_count;
            }

            // Verwijder alle vorige meteorietposities
            if (last_meteor_frame != METEOR_NO_FRAME)
            {
                for (uint16_t i = 0; i < meteor_count; i++)
                {
                    const MeteorEvent *meteor =
                        meteor_get_event(i);

                    int old_x;
                    int old_y;

                    meteor_get_falling_position(
                        meteor,
                        last_meteor_frame,
                        &old_x,
                        &old_y);

                    clear_meteor_position(old_x, old_y);
                }
            }

            // Teken alle meteorieten op hun nieuwe positie
            for (uint16_t i = 0; i < meteor_count; i++)
            {
                const MeteorEvent *meteor =
                    meteor_get_event(i);

                int x;
                int y;

                meteor_get_falling_position(
                    meteor,
                    current_frame,
                    &x,
                    &y);

                lcd_draw_meteor(x, y);
            }

            last_meteor_frame = current_frame;
        }
    }

    // Verwerk het inslagmoment
    if (group_state == METEOR_IMPACT ||
        group_state == METEOR_FINISHED)
    {
        // Verwijder de laatste vliegende meteorieten
        if (next_impact_index == 0)
        {
            for (uint16_t i = 0; i < meteor_count; i++)
            {
                const MeteorEvent *meteor =
                    meteor_get_event(i);

                if (last_meteor_frame != METEOR_NO_FRAME)
                {
                    int old_x;
                    int old_y;

                    meteor_get_falling_position(
                        meteor,
                        last_meteor_frame,
                        &old_x,
                        &old_y);

                    clear_meteor_position(old_x, old_y);
                }
                else
                {
                    clear_meteor_position(
                        meteor->x,
                        meteor->y);
                }
            }

            // Controleer botsingen bij de inslag
            for (uint16_t i = 0; i < meteor_count; i++)
            {
                const MeteorEvent *meteor =
                    meteor_get_event(i);

                handle_meteor_collision(meteor);

                // Stop met schade verwerken bij Game Over
                if (current_screen != PLAYING)
                {
                    return;
                }
            }

            next_impact_index = meteor_count;
            last_meteor_frame = METEOR_NO_FRAME;
        }

        // Animeer de explosie
        if (group_state == METEOR_IMPACT)
        {
            uint8_t explosion_frame;

            // Begin van de explosie
            if (elapsed_milliseconds < EXPLOSION_GROW_MS)
            {
                explosion_frame = 0;
            }

            // Volledige explosie
            else if (elapsed_milliseconds < EXPLOSION_FADE_MS)
            {
                explosion_frame = 1;
            }

            // Uitdovende explosie
            else
            {
                explosion_frame = 2;
            }

            // Teken alleen wanneer het frame verandert
            if (explosion_frame != last_explosion_frame)
            {
                // Verwijder alle vorige explosieframes
                for (uint16_t i = 0; i < meteor_count; i++)
                {
                    const MeteorEvent *meteor =
                        meteor_get_event(i);

                    clear_meteor_position(
                        meteor->x,
                        meteor->y);
                }

                // Teken alle nieuwe explosieframes
                for (uint16_t i = 0; i < meteor_count; i++)
                {
                    const MeteorEvent *meteor =
                        meteor_get_event(i);

                    lcd_draw_meteor_explosion(
                        meteor->x,
                        meteor->y,
                        explosion_frame);
                }

                last_explosion_frame = explosion_frame;
            }
        }
    }

    // Verwijder afgelopen meteorieten
    if (group_state == METEOR_FINISHED)
    {
        while (current_meteor_index < meteor_count)
        {
            const MeteorEvent *meteor =
                meteor_get_event(current_meteor_index);

            clear_meteor_position(
                meteor->x,
                meteor->y);

            current_meteor_index++;
        }

        // Genereer de volgende meteorietgroep
        meteor_generate_next_group();

        reset_meteor_status();
    }
}

static void redraw_active_meteors(void)
{
    uint32_t seconds;
    uint16_t milliseconds;
    game_timer_get_time(&seconds, &milliseconds);

    for (uint16_t i = 0; i < meteor_get_count(); i++)
    {
        const MeteorEvent *meteor = meteor_get_event(i);
        MeteorState state = meteor_get_state(meteor, seconds, milliseconds);

        if (state == METEOR_WARNING)
        {
            lcd_draw_meteor_warning(meteor->x, meteor->y);
        }
        else if (state == METEOR_FALLING)
        {
            int x, y;
            uint16_t frame = (milliseconds / METEOR_FRAME_INTERVAL_MS) * METEOR_FRAME_INTERVAL_MS;
            meteor_get_falling_position(meteor, frame, &x, &y);
            lcd_draw_meteor(x, y);
        }
        else if (state == METEOR_IMPACT)
        {
            uint8_t frame = milliseconds < EXPLOSION_GROW_MS ? 0 : milliseconds < EXPLOSION_FADE_MS ? 1
                                                                                                    : 2;
            lcd_draw_meteor_explosion(meteor->x, meteor->y, frame);
        }
    }
}

void game_manager_receive_pause(void)
{
    if (current_screen != PLAYING)
    {
        return;
    }

    game_timer_stop();
    current_screen = PAUSED;
    loaded_pause_screen = 0U;
    touch_was_pressed = 1U;
}

void game_manager_receive_highscore(void)
{
    if (current_screen == PLAYING)
    {
        return;
    }

    current_screen = HIGHSCORE;
    loaded_highscore_screen = 0U;
    touch_was_pressed = 1U;
}

void game_manager_receive_stop_highscore(void)
{
    if (current_screen != HIGHSCORE)
    {
        return;
    }

    loaded_highscore_screen = 0U;
    current_screen = MENU;
    touch_was_pressed = 1U;
    game_init(&game);
    display_reset();
    display_draw_menu();
    shown_status = CONNECTION_NOT_CONNECTED;
}

void game_manager_receive_resume(void)
{
    if (current_screen != PAUSED)
    {
        return;
    }

    loaded_pause_screen = 0U;
    current_screen = PLAYING;
    touch_was_pressed = 1U;
    lcd_draw_background(game.player1_lives, game.player2_lives);
    display_reset();
    redraw_active_meteors();
    display_draw_player(&game);
    lcd_draw_clock();
    game_timer_resume();
}

void game_manager_receive_stop(void)
{
    if (current_screen != PAUSED && current_screen != PLAYING)
    {
        return;
    }

    loaded_pause_screen = 0U;
    current_screen = MENU;
    touch_was_pressed = 1U;
    game_timer_stop();
    ir_end_game(); // anders negeert de andere console de volgende seed
    game_init(&game);
    display_reset();
    display_draw_menu();
    shown_status = CONNECTION_NOT_CONNECTED;
}
// 0= survival 1= plunder
void game_manager_receive_diffuclty(uint8_t gamemode)
{
    if (current_screen == PLAYING)
    {
        return;
    }

    selected_game_mode = gamemode;
    current_screen = DIFFICULTY;
    loaded_diffuclty_screen = 0U;
    touch_was_pressed = 1U;
}
void game_manager_receive_stop_diffuclty(void)
{
    if (current_screen != DIFFICULTY)
    {
        return;
    }

    loaded_diffuclty_screen = 0U;
    current_screen = MENU;
    touch_was_pressed = 1U;
    game_init(&game);
    display_reset();
    display_draw_menu();
    shown_status = CONNECTION_NOT_CONNECTED;
}


// Ontvang de meteorietseed van de andere Arduino
void game_manager_receive_start(uint16_t seed, uint8_t game_mode)
{
    // Negeer startberichten tijdens een actief potje
    if (current_screen == PLAYING)
    {
        return;
    }

    game_init(&game);

    meteor_seed = seed;
    selected_game_mode = game_mode;

    current_screen = PLAYING;

    if (game_mode == IR_MODE_PLUNDER)
{
    game.game_mode = GAME_MODE_PLUNDER;
    game.plunder_duration_seconds = PLUNDER_PREVIEW_SECONDS;

        display_reset();

        plunder_draw_screen(game.plunder_duration_seconds);
    }
    else
    {
        plunder_background_select(0);

        meteor_generate_planning(meteor_seed);
        reset_meteor_status();

        lcd_draw_background(
            game.player1_lives,
            game.player2_lives);
    }

    game_timer_start();
}

void game_manager_receive_seed(uint16_t seed)
{
    game_manager_receive_start(seed, IR_MODE_SURVIVAL);
}

void start_survival(void)
{
    plunder_background_select(0);

    uint16_t seed = meteor_make_seed(meteor_seed, selected_difficulty);

    ir_send_seed(seed);

    debug_send_string("Seed verstuurd: ");
    debug_send_number(seed);
    debug_send_string("\r\n");

    meteor_generate_planning(seed);
    reset_meteor_status();

    current_screen = PLAYING;

    lcd_draw_background(game.player1_lives, game.player2_lives);
    game_timer_start();
}

static void start_plunder(void)
{
    game_init(&game);

    game.game_mode = GAME_MODE_PLUNDER;
    game.plunder_duration_seconds = PLUNDER_PREVIEW_SECONDS;

    ir_send_game_start(meteor_seed, IR_MODE_PLUNDER);

    current_screen = PLAYING;

    display_reset();

    plunder_draw_screen(game.plunder_duration_seconds);

    game_timer_start();
}

static void start_selected_game(void)
{
    if (!ir_is_host() || !ir_is_connected())
    {
        return;
    }

    if (selected_game_mode == IR_MODE_PLUNDER)
    {
        start_plunder();
    }
    else
    {
        start_survival();
    }
}
/*
 * Verwerkt één frame: invoer lezen, posities bijwerken, wisselen van
 * speler, multiplayergegevens uitwisselen en het scherm tekenen.
 * opponent_x, opponent_y en player gaan door naar game_update_player();
 * zie daar voor de betekenis.
 */
void game_manager_update(uint32_t opponent_x,
                         uint32_t opponent_y,
                         uint8_t player)
{
    uint16_t touch_x, touch_y;
    multiplayer_send(&game);
    // MENU
    if (current_screen == MENU)
    {
        // Verander de seed zolang de speler in het menu zit
        meteor_seed++;

        loaded_gameover_screen = 0;
        // Verbindingsstatus bijwerken, alleen als hij verandert
        ConnectionStatus status = CONNECTION_NOT_CONNECTED;

        if (ir_is_connected())
        {
            status = CONNECTION_CONNECTED;
        }
        else if (connect_pressed)
        {
            status = CONNECTION_SEARCHING;
        }

        if (status != shown_status)
        {
            shown_status = status;
            display_draw_connection_status(status);
        }

        if (touch_read_lcd(&touch_x, &touch_y))
        {
            if (!touch_was_pressed)
            {
                touch_was_pressed = 1;

                MenuAction action =
                    display_menu_handle_touch(
                        touch_x,
                        touch_y);

                // Plunder en Survival mag alleen de host kiezen, de rest
                // (CONNECT, DISCONNECT, HIGHSCORE, VOLUME) mag iedereen
                if ((action == MENU_PLUNDER || action == MENU_SURVIVAL) &&
                    !ir_is_host())
                {
                    debug_send_string("Alleen de host kan dit kiezen\r\n");
                    return;
                }
                // Spel starten mag alleen als beide consoles verbonden zijn
                if ((action == MENU_SURVIVAL || action == MENU_PLUNDER) && !ir_is_connected())
                {
                    debug_send_string("Geen verbinding met andere console\r\n");
                    return;
                }

                switch (action)
                {
                case MENU_CONNECT:
                        game_manager_receive_diffuclty(0);

                    if (connect_pressed && !ir_is_connected())
                    {
                        ir_stop_connecting();
                        connect_pressed = 0;
                    }
                    else if (!ir_is_connected())
                    {
                        ir_become_host();
                        connect_pressed = 1;
                    }
                    break;

                case MENU_DISCONNECT:
                    ir_disconnect();
                    connect_pressed = 0;
                    break;

                case MENU_PLUNDER:
                    debug_send_string("PLUNDER geselecteerd\r\n");

                    game_manager_receive_diffuclty(IR_MODE_PLUNDER);
                    break;

                case MENU_SURVIVAL:
                    debug_send_string("SURVIVAL geselecteerd\r\n");

                    game_manager_receive_diffuclty(IR_MODE_SURVIVAL);
                    break;

                case MENU_HIGHSCORE:
                    game_manager_receive_highscore();
                    break;
                default:
                    break;
                }
            }
        }
        else
        {
            touch_was_pressed = 0;
        }

        return;
    }

    // difficulty
    if (current_screen == DIFFICULTY)
    {
        if (!loaded_diffuclty_screen)
        {
            loaded_diffuclty_screen = 1U;
            display_draw_diffuculty_screen();
        }

        if (touch_read_lcd(&touch_x, &touch_y))
        {
            if (!touch_was_pressed)
            {
                touch_was_pressed = 1U;

                DifficultyAction action=
                    display_difficulty_handle_touch(touch_x, touch_y);

                switch (action)
                {
                    case DIFFICULTY_EASY:
                        selected_difficulty = METEOR_EASY;
                        start_selected_game();
                        break;

                    case DIFFICULTY_MEDIUM:
                        selected_difficulty = METEOR_MEDIUM;
                        start_selected_game();
                        break;

                    case DIFFICULTY_HARD:
                        selected_difficulty = METEOR_HARD;
                        start_selected_game();
                        break;

                    case DIFFICULTY_MENU:
                        game_manager_receive_stop_diffuclty();
                        break;

                    default:
                        break;
                }
            }
        }
        else
        {
            touch_was_pressed = 0U;
        }

        return;
    }

    // PLAYING
    if (current_screen == PLAYING)
    {
        loaded_gameover_screen = 0U;

        // Controleren of de pauzeknop wordt ingedrukt
        if (touch_read_lcd(&touch_x, &touch_y))
        {
            if (!touch_was_pressed)
            {
                touch_was_pressed = 1U;

                // Laat in de seriële monitor zien waar je drukt
                debug_print_touch(touch_x, touch_y);

                // Raakgebied iets ruimer dan de getekende knop
                // (220-248 x 2-23), want de knop is klein en ligt
                // tegen de rand van het scherm. Tijdens het spel
                // wordt het touchscreen verder nergens voor gebruikt.
                if ((touch_x >= 210U) && (touch_x < 255U) &&
                    (touch_y < 40U))
                {
                    game_manager_receive_pause();
                    ir_send_pause();

                    debug_send_string("PAUZE geselecteerd\r\n");

                    return;
                }
            }
        }
        else
        {
            touch_was_pressed = 0U;
        }

        ControllerInput input;

        if (input_read(&input))
        {
            game_update_player(
                &game,
                &input,
                opponent_x,
                opponent_y,
                player);
        }

        if (game.game_mode == GAME_MODE_SURVIVAL)
        {
            lcd_draw_clock();
        }
        else if (game.game_mode == GAME_MODE_PLUNDER)
        {
            uint32_t elapsed_seconds = game_timer_get_seconds();
            uint32_t remaining_seconds = 0;

            if (elapsed_seconds < game.plunder_duration_seconds)
            {
                remaining_seconds =
                    game.plunder_duration_seconds - elapsed_seconds;
            }

            plunder_draw_clock(remaining_seconds);
        }

        multiplayer_receive(&game);

        if (game.game_mode == GAME_MODE_SURVIVAL)
        {
        update_meteor();
        }

        // Controleer of het spel afgelopen is
        game_check_over(&game);

        if (current_screen == PLAYING)
        {
            display_draw_player(&game);
        }
    }

    // PAUSED
    if (current_screen == PAUSED){
        if (!loaded_pause_screen)
        {
            loaded_pause_screen = 1U;

            game_timer_stop();
            display_draw_pause_screen();
        }

        if (touch_read_lcd(&touch_x, &touch_y))
        {
            if (!touch_was_pressed)
            {
                touch_was_pressed = 1U;

                PauseAction action =
                    display_pause_handle_touch(touch_x, touch_y);

                switch (action)
                {
                case PAUSE_RESUME:
                    debug_send_string("HERVATTEN geselecteerd\r\n");
                    ir_send_resume();
                    game_manager_receive_resume();
                    break;

                case PAUSE_MENU:
                    debug_send_string("HOOFDMENU geselecteerd\r\n");
                    ir_send_stop();
                    game_manager_receive_stop();
                    break;

                default:
                    break;
                }
            }
        }
        else
        {
            touch_was_pressed = 0U;
        }

        return;
    }

    // HIGHSCORE
    if (current_screen == HIGHSCORE)
    {
        if (!loaded_highscore_screen)
        {
            loaded_highscore_screen = 1U;
            display_draw_highscore_screen();
        }

        if (touch_read_lcd(&touch_x, &touch_y))
        {
            if (!touch_was_pressed)
            {
                touch_was_pressed = 1U;

                HighscoreAction action =
                    display_highscore_handle_touch(touch_x, touch_y);

                switch (action)
                {
                case HIGHSCORE_MENU:
                    debug_send_string("HOOFDMENU geselecteerd\r\n");
                    game_manager_receive_stop_highscore();
                    break;

                default:
                    break;
                }
            }
        }
        else
        {
            touch_was_pressed = 0U;
        }

        return;
    }

    // GAMEOVER
    if (current_screen == GAMEOVER)
    {
        if (!loaded_gameover_screen)
        {
            loaded_gameover_screen = 1;
            ir_end_game();
            display_draw_game_over_screen(&game);
            shown_status = CONNECTION_NOT_CONNECTED;
        }

        if (touch_read_lcd(&touch_x, &touch_y))
        {
            if (!touch_was_pressed)
            {
                touch_was_pressed = 1;

                GameoverAction action =
                    display_game_over_handle_touch(
                        touch_x,
                        touch_y);

                switch (action)
                {
                case GAMEOVER_PLAY_AGAIN:
                    if (!ir_is_host())
                    {
                        debug_send_string("Alleen de host kan dit kiezen\r\n");
                        break;
                    }

                    debug_send_string("PLAY AGAIN geselecteerd\r\n");

                    // Nieuwe seed, zodat beide consoles hetzelfde
                    // nieuwe potje spelen
                    meteor_seed++;
                    uint16_t seed = meteor_make_seed(meteor_seed, selected_difficulty);
                    ir_send_seed(seed);
                    meteor_generate_planning(seed);
                    current_meteor_index = 0;
                    next_warning_index = 0;

                    current_screen = PLAYING;
                    game_init(&game);
                    lcd_draw_background(game.player1_lives,
                                        game.player2_lives);
                    game_timer_start();
                    break;

                case GAMEOVER_MENU:
                    debug_send_string(
                        "MENU geselecteerd\r\n");

                    current_screen = MENU;

                    game_init(&game);

                    display_draw_menu();
                    shown_status = CONNECTION_NOT_CONNECTED;

                    break;

                default:
                    break;
                }
            }
        }
        else
        {
            touch_was_pressed = 0;
        }
    }
}