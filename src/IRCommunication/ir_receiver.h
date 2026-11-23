#ifndef IR_RECEIVER_H
#define IR_RECEIVER_H
#include <stdint.h>
void ir_receiver_init(void);
uint8_t ir_receiver_receive_position(uint16_t *x, uint16_t *y);
#endif