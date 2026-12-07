#include "multiplayer_manager.h"
#include "../IRCommunication/ir_communication.h"

void multiplayer_init(void) {}

void multiplayer_update(GameState *g)
{
    uint16_t x, y;

    ir_set_my_position((uint16_t)g->player_x, (uint16_t)g->player_y);

    if (ir_get_other_position(&x, &y))
    {
        g->player2_x = x;
        g->player2_y = y;
    }
}