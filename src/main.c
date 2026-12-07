#include <stdint.h>

#include "GameManager/game_manager.h"
#include "GameLogic/game_logic.h"
#include "Debug/debug.h"
#include "IRCommunication/ir_communication.h"
#include "IRCommunication/ir_transmitter.h"
#include "DisplayManager/game_timer.h"

#include "IRCommunication/ir_protocol.h"

uint16_t opponent_x = 0;
uint16_t opponent_y = 0;
uint8_t opponent_received = 0;

#define IR_TEST_MODE 0 // 1 = testprogramma, 0 = echte game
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

    while (1)
    {
        game_manager_update(0, 0, 0);
    }

    return 0;
}
#endif