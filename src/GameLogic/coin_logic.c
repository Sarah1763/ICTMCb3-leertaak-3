#include "coin_logic.h"
#include "game_logic.h"
#include "../DisplayManager/lcd.h"
#include "../DisplayManager/game_timer.h"
#include "../Debug/debug.h"
#include "../config.h"
#include <stdlib.h>

#define COIN_SPAWN_INTERVAL 5

uint32_t last_coin_spawn = 0;

Coin coins[MAX_COINS];

void spawn_coin(void)
{
    for (int i = 0; i < MAX_COINS; i++)
    {
        if (!coins[i].active)
        {
            coins[i].x = 5 + rand() % (LCD_WIDTH - 20);
            coins[i].y = HUD_HEIGHT + 5 +
                         rand() % (LCD_HEIGHT - HUD_HEIGHT - 20);

            coins[i].active = 1;

            debug_send_string("COIN SPAWNED!\r\n");
            break;
        }
    }
}

void draw_coins()
{
    for (int i = 0; i < MAX_COINS; i++)
    {
        if (coins[i].active)
        {
            lcd_draw_coin(coins[i].x, coins[i].y);
        }
    }
}

int collision(int x1, int y1, int w1, int h1,
              int x2, int y2, int w2, int h2)
{
    return (x1 < x2 + w2 &&
            x1 + w1 > x2 &&
            y1 < y2 + h2 &&
            y1 + h1 > y2);
}

void check_coin_collision(GameState *game)
{
    for (int i = 0; i < MAX_COINS; i++)
    {
        if (coins[i].active)
        {
            if (collision(game->player_x, game->player_y,
                          BALL_RADIUS * 2, BALL_RADIUS * 2,
                          coins[i].x, coins[i].y, 10, 10))
            {
                lcd_fill_rect(coins[i].x, coins[i].y, 10, 10, BLACK);

                game->player1_coins++;
                coins[i].active = 0;
            }
            else if (collision(game->player2_x, game->player2_y,
                               BALL_RADIUS * 2, BALL_RADIUS * 2,
                               coins[i].x, coins[i].y, 10, 10))
            {
                lcd_fill_rect(coins[i].x, coins[i].y, 10, 10, BLACK);

                game->player2_coins++;
                coins[i].active = 0;
            }
        }
    }
}

void drop_coins(int player_x, int player_y, int *player_coins)
{
    for (int i = 0; i < MAX_COINS && *player_coins > 0; i++)
    {
        if (!coins[i].active)
        {
            // Munten verder rondom de speler plaatsen
            int offset_x = rand() % 31 - 15;
            int offset_y = rand() % 31 - 15;

            // Voorkom dat de munt direct op de speler verschijnt
            if (abs(offset_x) < 10)
                offset_x = (offset_x < 0) ? -15 : 15;

            if (abs(offset_y) < 10)
                offset_y = (offset_y < 0) ? -15 : 15;

            coins[i].x = player_x + offset_x;
            coins[i].y = player_y + offset_y;

            // Binnen het speelveld houden
            if (coins[i].x < 0) coins[i].x = 0;
            if (coins[i].x > LCD_WIDTH - 10)
                coins[i].x = LCD_WIDTH - 10;

            if (coins[i].y < HUD_HEIGHT)
                coins[i].y = HUD_HEIGHT;
            if (coins[i].y > LCD_HEIGHT - 10)
                coins[i].y = LCD_HEIGHT - 10;

            coins[i].active = 1;
            (*player_coins)--;
        }
    }
}
void update_coin_spawn()
{
    uint32_t current_time = game_timer_get_seconds();

    if (current_time - last_coin_spawn >= COIN_SPAWN_INTERVAL)
    {
        spawn_coin();
        last_coin_spawn = current_time;
    }
}

void reset_coin_timer()
{
    last_coin_spawn = game_timer_get_seconds();
}

void reset_coins(void)
{
    for (int i = 0; i < MAX_COINS; i++)
    {
        coins[i].x = 0;
        coins[i].y = 0;
        coins[i].active = 0;
    }

    last_coin_spawn = game_timer_get_seconds();
}