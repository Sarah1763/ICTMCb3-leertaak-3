#include <stdint.h>

#include "GameManager/game_manager.h"
#include "GameLogic/game_logic.h"
#include "Debug/debug.h"
#include "IRCommunication/ir_communication.h"
#include "IRCommunication/ir_transmitter.h"
#include "DisplayManager/game_timer.h"


uint16_t opponent_x = 0;
uint16_t opponent_y = 0;
uint8_t opponent_received = 0;

#define IR_TEST_MODE 1  // 1 = testprogramma, 0 = echte game
#define IS_CONSOLE_A 1  // console A = 1, console B = 0

#if IR_TEST_MODE

int main(void)
{
    debug_init();
    ir_init();
    debug_send_string("Testmodus\r\n");

    while (1)
    {
        if(IS_CONSOLE_A) {
            ir_transmitter_send_frame(0xA5C3F0);
        }
    }
}

#else

int main(void)
{

    game_manager_init();

    debug_send_string("IR communicatie gestart\r\n");

    while (1)
    {
        game_manager_update(0,0,0);
        if (ir_receive_position(&opponent_x, &opponent_y))
        {
            opponent_received = 1;

            game_manager_update(opponent_x,opponent_y,1);

            debug_send_string("Positie: ");
            debug_send_number(opponent_x);
            debug_send_string(", ");
            debug_send_number(opponent_y);
            debug_send_string("\r\n");

        }
    }

    return 0;
}

#endif