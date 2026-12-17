#include <stdint.h>

#include "GameManager/game_manager.h"
#include "GameLogic/game_logic.h"
#include "Debug/debug.h"
#include "IRCommunication/ir_communication.h"
#include "IRCommunication/ir_transmitter.h"
#include "DisplayManager/game_timer.h"
#include "GameLogic/high_score.h"
#include "IRCommunication/ir_protocol.h"

uint16_t opponent_x = 0;
uint16_t opponent_y = 0;
uint8_t opponent_received = 0;

// #define IR_TEST_MODE 1  // 1 = testprogramma, 0 = echte game
// #define IS_CONSOLE_A 1  // console A = 1, console B = 0


int main(void)
{
    uint16_t seed;
    uint8_t game_mode;

    game_manager_init();
    make_memory();
    while (1)
    {
        game_manager_update(0, 0, 0);

        // Seed en gamemode van de andere console ontvangen
        if (ir_get_game_start(&seed, &game_mode))
        {
            game_manager_receive_start(seed, game_mode);
        }

        // Pauze, hervatten of stoppen van de andere console
        switch (ir_get_command())
        {
            case IR_CMD_PAUSE:
                debug_send_string("PAUZE ontvangen\r\n");
                game_manager_receive_pause();
                break;

            case IR_CMD_RESUME:
                debug_send_string("HERVATTEN ontvangen\r\n");
                game_manager_receive_resume();
                break;

            case IR_CMD_STOP:
                debug_send_string("STOP ontvangen\r\n");
                game_manager_receive_stop();
                break;

            default:
                break;
        }
    }

    return 0;
}