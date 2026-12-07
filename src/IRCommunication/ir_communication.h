#ifndef IR_COMMUNICATION_H
#define IR_COMMUNICATION_H

#include <stdint.h>

void ir_init(void);
void ir_frame_received(uint32_t frame);
uint8_t ir_test_get_frame(uint32_t *frame);
// void ir_send_position(uint16_t x,uint16_t y);
// uint8_t ir_receive_position(uint16_t *x, uint16_t *y);
#endif