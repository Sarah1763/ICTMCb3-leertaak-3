#ifndef COIN_LOGIC_H
#define COIN_LOGIC_H

#include "game_logic.h"

#define MAX_COINS 10

typedef struct {
    int x;
    int y;
    int active;
} Coin;

extern Coin coins[MAX_COINS];

void spawn_coin(void);
void draw_coins(void);
void check_coin_collision(GameState *game);
void drop_coins(int player_x, int player_y, int *player_coins);
void update_coin_spawn(void);
void reset_coin_timer(void);
void reset_coins(void);

#endif