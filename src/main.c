#include <stdint.h>

#include "GameManager/game_manager.h"
#include "Debug/debug.h"
#include "IRCommunication/ir_communication.h"

uint16_t opponent_x = 0;
uint16_t opponent_y = 0;
uint8_t opponent_received = 0;

int main(void)
{
    debug_init();
    game_manager_init();

    debug_send_string("IR communicatie gestart\r\n");

    while (1)
    {
        game_manager_update();

        if (ir_receive_position(&opponent_x, &opponent_y))
        {
            opponent_received = 1;

            debug_send_string("Positie: ");
            debug_send_number(opponent_x);
            debug_send_string(", ");
            debug_send_number(opponent_y);
            debug_send_string("\r\n");
        }
    }

    return 0;
}