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
#include "../GameLogic/coin_logic.h"
#include <stddef.h>
#include <stdlib.h>

static GameState game;
static uint8_t touch_was_pressed = 0;
static uint8_t loaded_gameover_screen = 0;
static uint8_t loaded_pause_screen = 0U;
GameScreen current_screen = MENU;
GameScreen current_gamemode = PLAYING_SURVIVAL;

static uint8_t plunder_time = 1;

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
    srand(game_timer_get_seconds());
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
        if(current_gamemode == PLAYING_SURVIVAL){
            game_live_down(&game, PLAYER_SELF);
        }
        if(current_gamemode == PLAYING_PLUNDER){
            drop_coins(game.player_x, game.player_y, &game.player1_coins);
            lcd_draw_gained_coins(game.player1_coins, game.player2_coins);
        }
    }

    // Stop wanneer het spel afgelopen is
    if (current_screen != PLAYING_SURVIVAL && current_screen != PLAYING_PLUNDER)
    {
        return;
    }

    // Controleer speler 2
    if (meteor_hits_player(
            meteor,
            game.player2_x,
            game.player2_y))
    {
        if(current_gamemode == PLAYING_SURVIVAL){
            game_live_down(&game, PLAYER_OPPONENT);
        }
        if(current_gamemode == PLAYING_PLUNDER){
            drop_coins(game.player2_x, game.player2_y, &game.player2_coins);
            lcd_draw_gained_coins(game.player1_coins, game.player2_coins);
        }
    }
}

// Verwerk alle actieve meteorieten
static void update_meteor(void)
{
    uint32_t elapsed_seconds;
    uint16_t elapsed_milliseconds;

    game_timer_get_time(
        &elapsed_seconds,
        &elapsed_milliseconds
    );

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
            elapsed_milliseconds
        );

        if (state == METEOR_WAITING)
        {
            break;
        }

        if (state == METEOR_WARNING)
        {
            lcd_draw_meteor_warning(
                meteor->x,
                meteor->y
            );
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
        elapsed_milliseconds
    );

    // Animeer de vallende meteorieten
    if (group_state == METEOR_FALLING)
    {
        uint16_t current_frame =
            (elapsed_milliseconds / METEOR_FRAME_INTERVAL_MS)
            * METEOR_FRAME_INTERVAL_MS;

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
                        meteor->y
                    );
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
                        &old_y
                    );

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
                    &y
                );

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
                        &old_y
                    );

                    clear_meteor_position(old_x, old_y);
                }
                else
                {
                    clear_meteor_position(
                        meteor->x,
                        meteor->y
                    );
                }
            }

            // Controleer botsingen bij de inslag
            for (uint16_t i = 0; i < meteor_count; i++)
            {
                const MeteorEvent *meteor =
                    meteor_get_event(i);

                handle_meteor_collision(meteor);

                // Stop met schade verwerken bij Game Over
                if (current_screen != PLAYING_SURVIVAL && current_screen != PLAYING_PLUNDER)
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
                        meteor->y
                    );
                }

                // Teken alle nieuwe explosieframes
                for (uint16_t i = 0; i < meteor_count; i++)
                {
                    const MeteorEvent *meteor =
                        meteor_get_event(i);

                    lcd_draw_meteor_explosion(
                        meteor->x,
                        meteor->y,
                        explosion_frame
                    );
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
                meteor->y
            );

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
            uint8_t frame = milliseconds < EXPLOSION_GROW_MS ? 0 :
                            milliseconds < EXPLOSION_FADE_MS ? 1 : 2;
            lcd_draw_meteor_explosion(meteor->x, meteor->y, frame);
        }
    }
}

void game_manager_receive_pause(void)
{
    if (current_screen != PLAYING_SURVIVAL && current_screen != PLAYING_PLUNDER)
    {
        return;
    }

    game_timer_stop();
    countdown_stop();
    current_screen = PAUSED;
    loaded_pause_screen = 0U;
    touch_was_pressed = 1U;
}

void game_manager_receive_resume(GameScreen game_mode)
{
    if (current_screen != PAUSED)
    {
        return;
    }

    loaded_pause_screen = 0U;
    current_screen = game_mode;
    touch_was_pressed = 1U;

    if(game_mode == PLAYING_SURVIVAL){
        lcd_draw_background(game.player1_lives, game.player2_lives);
        game_timer_resume();
    }
    else {
        lcd_draw_background_plunder(game.player1_coins, game.player2_coins);
        countdown_resume();
        game_timer_resume();
    }
    
    display_reset();
    redraw_active_meteors();
    display_draw_player(&game);
    lcd_draw_clock(game_mode);
}

void game_manager_receive_stop(void)
{
    if (current_screen != PAUSED && current_screen != PLAYING_SURVIVAL && current_screen != PLAYING_PLUNDER)
    {
        return;
    }

    loaded_pause_screen = 0U;
    current_screen = MENU;
    touch_was_pressed = 1U;
    game_timer_stop();
    ir_end_game();      // anders negeert de andere console de volgende seed
    game_init(&game);
    display_reset();
    display_draw_menu();
    shown_status = CONNECTION_NOT_CONNECTED;
}

// Ontvang de meteorietseed van de andere Arduino
void game_manager_receive_seed(uint16_t seed, GameScreen game_mode)
{
    // Negeer seedberichten tijdens een actief potje
    if (current_screen == game_mode)
    {
        return;
    }

    game_init(&game);
    meteor_seed = seed;
    meteor_generate_planning(meteor_seed);

    current_meteor_index = 0;
    next_warning_index = 0;

    current_screen = game_mode;

    if(game_mode == PLAYING_SURVIVAL){
        lcd_draw_background(game.player1_lives, game.player2_lives);
        game_timer_start();
    }
    else {
        lcd_draw_background_plunder(game.player1_coins, game.player2_coins);
        countdown_start(plunder_time);
        game_timer_start();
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
                        touch_y
                    );

                // CONNECT mag altijd, de andere knoppen alleen als je host bent
                // if (action != MENU_CONNECT && !ir_is_host())
                // {
                //     debug_send_string("Alleen de host kan dit kiezen\r\n");
                //     return;
                // }

                switch (action)
                {
                    case MENU_CONNECT:
                        ir_become_host();
                        connect_pressed = 1;
                        break;

                    case MENU_PLUNDER:
                        debug_send_string(
                            "PLUNDER geselecteerd\r\n");
                            
                        current_gamemode = PLAYING_PLUNDER;

                        // Voorkom een ongeldige seed
                        if (meteor_seed == 0)
                        {
                            meteor_seed = 1;
                        }

                        // Verstuur de seed naar de andere Arduino
                        ir_send_seed(meteor_seed);

                        debug_send_string("Seed verstuurd: ");
                        debug_send_number(meteor_seed);
                        debug_send_string("\r\n");

                        // Genereer de meteorietplanning
                        meteor_generate_planning(meteor_seed);

                        // Reset de meteorietstatus
                        reset_meteor_status();

                        // Reset munten
                        reset_coins();
                        reset_coin_timer();

                        current_screen = PLAYING_PLUNDER;

                        lcd_draw_background_plunder(
                            game.player1_coins,
                            game.player2_coins);

                        countdown_start(plunder_time);
                        game_timer_start();

                        break;

                    case MENU_SURVIVAL:
                        debug_send_string(
                            "SURVIVAL geselecteerd\r\n");
                        
                        current_gamemode = PLAYING_SURVIVAL;

                        // Voorkom een ongeldige seed
                        if (meteor_seed == 0)
                        {
                            meteor_seed = 1;
                        }

                        // Verstuur de seed naar de andere Arduino
                        ir_send_seed(meteor_seed);

                        debug_send_string("Seed verstuurd: ");
                        debug_send_number(meteor_seed);
                        debug_send_string("\r\n");

                        // Genereer de meteorietplanning
                        meteor_generate_planning(meteor_seed);

                        // Reset de meteorietstatus
                        reset_meteor_status();

                        current_screen = PLAYING_SURVIVAL;

                        lcd_draw_background(
                            game.player1_lives,
                            game.player2_lives);

                        game_timer_start();

                        break;

                    case MENU_HIGHSCORE:
                        debug_send_string(
                            "HIGHSCORE geselecteerd\r\n"
                        );
                        break;

                    case MENU_VOLUME:
                        debug_send_string(
                            "VOLUME geselecteerd\r\n"
                        );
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

    // PLAYING SURVIVAL
    if (current_screen == PLAYING_SURVIVAL)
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

        lcd_draw_clock(PLAYING_SURVIVAL);

        multiplayer_receive(&game);

        update_meteor();

        if (current_screen == PLAYING_SURVIVAL)
        {
            display_draw_player(&game);
        }
    }

    // PLAYING PLUNDER
    if (current_screen == PLAYING_PLUNDER)
    {
        if (countdown_get_seconds() == 0)
        {
            game_timer_stop();

            if (game.player1_coins > game.player2_coins){
                game.winner = PLAYER_SELF;
            }
            else {
                game.winner = PLAYER_OPPONENT;
            }

            current_screen = GAMEOVER;
        }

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

        lcd_draw_clock(PLAYING_PLUNDER);

        multiplayer_receive(&game);

        update_meteor();

        update_coin_spawn();

        check_coin_collision(&game);

        draw_coins();

        if (current_screen == PLAYING_PLUNDER)
        {
            display_draw_player(&game);
        }
    }

    // PAUSED
    if (current_screen == PAUSED)
    {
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
                    game_manager_receive_resume(current_gamemode);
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
                        touch_y
                    );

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
                        if (meteor_seed == 0)
                        {
                            meteor_seed = 1;
                        }
                        ir_send_seed(meteor_seed);
                        meteor_generate_planning(meteor_seed);
                        current_meteor_index = 0;
                        next_warning_index = 0;

                        current_screen = PLAYING_SURVIVAL;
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