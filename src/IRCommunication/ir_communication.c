#include "ir_communication.h"

#include "ir_transmitter.h"
#include "ir_receiver.h"

#include <avr/interrupt.h>

void ir_init(void)
{
    ir_transmitter_init();
    ir_receiver_init();

    sei();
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