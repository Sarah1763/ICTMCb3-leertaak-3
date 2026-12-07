#ifndef IR_COMMUNICATION_H
#define IR_COMMUNICATION_H

#include <stdint.h>

void ir_init(void);

void ir_send_position(uint16_t x, uint16_t y);

uint8_t ir_receive_position(uint16_t *x,
                            uint16_t *y);

void ir_send_seed(uint16_t seed);

uint8_t ir_receive_frame(uint8_t *frame_id,
                         uint16_t *value1,
                         uint16_t *value2);

#endif