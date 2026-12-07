#include "multiplayer_manager.h"
#include "../IRCommunication/ir_communication.h"
#include "../DisplayManager/game_timer.h"
#include "../DisplayManager/lcd.h"
#include "../GameManager/game_manager.h"
#include "../config.h"

#define HIT_SHOW_SECONDS 1  // zo lang 'geraakt' meesturen

static int last_my_lives = 0;
static uint8_t hit_active = 0;
static uint32_t hit_until = 0;

void multiplayer_init(void) {}

void multiplayer_send(const GameState *g)
{
    IrPlayerState me;
    uint32_t now = game_timer_get_seconds();

    // geraakt melding meesturen als je leven hebt verloren
    if (g->player1_lives < last_my_lives)
    {
        hit_active = 1;
        hit_until = now + HIT_SHOW_SECONDS;
    }
    else if (hit_active && now > hit_until)
    {
        hit_active = 0;
    }
    last_my_lives = g->player1_lives;

    me.x = (uint16_t)g->player_x;
    me.y = (uint16_t)g->player_y;
    me.lives = (uint8_t)g->player1_lives;
    me.hit = hit_active;

    ir_set_my_state(&me);
}

void multiplayer_receive(GameState *g)
{
    IrPlayerState other;

    if (!ir_get_other_state(&other))
    {
        return; // niets nieuws binnen
    }

    g->player2_x = other.x;
    g->player2_y = other.y;

    if (other.lives != g->player2_lives)
    {
        g->player2_lives = other.lives;
        lcd_draw_lives(g->player1_lives, g->player2_lives);
    }

    if (other.lives == 0)
    {
        // gewonnen melding
        game_timer_stop();
        g->winner = PLAYER_SELF;
        current_screen = GAMEOVER;
    }


}