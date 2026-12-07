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

#define IR_TEST_MODE 1  // 1 = testprogramma, 0 = echte game
#define IS_CONSOLE_A 1  // console A = 1, console B = 0


#if IR_TEST_MODE

int main(void)
{
    debug_init();
    ir_init();
    game_timer_init();
    game_timer_start();          // game_seconds telt elke seconde op
#if IS_CONSOLE_A
    ir_become_host();            // A begint, zonder knop
#endif
    debug_send_string("Testmodus\r\n");

    uint16_t loops = 0, my_x = 0;
    uint16_t other_x = 0, other_y = 0;
    uint16_t received = 0;
    uint32_t last_second = 0;

    while (1)
    {
        // eigen positie laten veranderen
        if (++loops >= 20000)
        {
            loops = 0;
            my_x = (my_x + 1) % 300;
            ir_set_my_position(my_x, IS_CONSOLE_A ? 100 : 200);
        }

        // ontvangen en tellen
        if (ir_get_other_position(&other_x, &other_y))
        {
            received++;
        }

        // elke seconde printen
        uint32_t now = game_timer_get_seconds();
        if (now != last_second)
        {
            last_second = now;
            debug_send_string("per seconde: ");
            debug_send_number16(received);
            debug_send_string("  laatste: ");
            debug_send_number16(other_x);
            debug_send_string(", ");
            debug_send_number16(other_y);
            debug_send_string("\r\n");
            received = 0;
        }
    }
}

#else

int main(void)
{
    uint8_t frame_id;
    uint16_t value1;
    uint16_t value2;

    game_manager_init();

    debug_send_string("IR communicatie gestart\r\n");

    while (1)
    {
        game_manager_update(0, 0, 0);

        if (ir_receive_frame(&frame_id, &value1, &value2))
        {
            switch (frame_id)
            {
                case IR_FRAME_POSITION:

                    opponent_x = value1;
                    opponent_y = value2;
                    opponent_received = 1;

                    game_manager_update(
                        opponent_x, opponent_y, 1);

                    debug_send_string("Positie: ");
                    debug_send_number(opponent_x);
                    debug_send_string(", ");
                    debug_send_number(opponent_y);
                    debug_send_string("\r\n");

                    break;

                case IR_FRAME_SEED:

                    debug_send_string("Seed ontvangen: ");
                    debug_send_number(value1);
                    debug_send_string("\r\n");

                    game_manager_receive_seed(value1);

                    break;
            }
        }
    }

    return 0;

}

#endif