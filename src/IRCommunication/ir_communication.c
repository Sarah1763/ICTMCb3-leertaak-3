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

void ir_send_position(uint16_t x, uint16_t y)
{
    ir_transmitter_send_position(x, y);
}

uint8_t ir_receive_position(uint16_t *x, uint16_t *y)
{
    return ir_receiver_receive_position(x, y);
}

// Verstuur de meteorietseed
void ir_send_seed(uint16_t seed)
{
    ir_transmitter_send_seed(seed);
}

void ir_send_pause(void)
{
    ir_transmitter_send_pause();
}

void ir_send_resume(void)
{
    ir_transmitter_send_resume();
}

void ir_send_stop(void)
{
    ir_transmitter_send_stop();
}

// Ontvang een IR-frame met berichttype
uint8_t ir_receive_frame(uint8_t *frame_id,
                         uint16_t *value1,
                         uint16_t *value2)
{
    return ir_receiver_receive_frame(frame_id,
                                     value1,
                                     value2);
}