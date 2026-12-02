#include "multiplayer_manager.h"
#include "../IRCommunication/ir_communication.h"

void multiplayer_init(void) {}

void multiplayer_update(const GameState *g)
{
    static uint8_t count = 0;
    if (++count >= 3)
    {
        // ir_send_position((uint16_t)g->player_x, (uint16_t)g->player_y);
        count = 0;
    }
}
