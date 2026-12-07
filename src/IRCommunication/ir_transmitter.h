#ifndef IR_TRANSMITTER_H
#define IR_TRANSMITTER_H

#include <stdint.h>

void ir_transmitter_init(void);

void ir_transmitter_send_position(uint16_t x, uint16_t y);

void ir_transmitter_send_seed(uint16_t seed);

void ir_transmitter_send_pause(void);

void ir_transmitter_send_resume(void);

void ir_transmitter_send_stop(void);

#endif