#include "ir_communication.h"
#include "ir_transmitter.h"
#include "ir_receiver.h"
#include "ir_protocol.h"
#include <util/atomic.h>

#include <avr/interrupt.h>
static volatile uint8_t test_new;
static volatile uint32_t test_frame;

void ir_init(void)
{
    ir_transmitter_init();
    ir_receiver_init();

    sei();
}

void ir_frame_received(uint32_t frame) {
    test_frame = frame;
    test_new = 1;
}

uint8_t ir_test_get_frame(uint32_t *frame)
{
    uint8_t result = 0;

    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        if (test_new)
        {
            *frame = test_frame;
            test_new = 0;
            result = 1;
        }
    }

    return result;
}

// void ir_send_position(uint16_t x, uint16_t y)
// {
//     ir_transmitter_send_position(x, y);
// }
//
// uint8_t ir_receive_position(uint16_t *x, uint16_t *y)
// {
//     return ir_receiver_receive_position(x, y);
// }