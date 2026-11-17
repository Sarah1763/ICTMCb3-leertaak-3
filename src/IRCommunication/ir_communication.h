#ifndef IR_COMMUNICATION_H
#define IR_COMMUNICATION_H
#include <stdint.h>
#include <util/delay.h>
void ir_init(void);
void ir_send_position(uint16_t x,uint16_t y);
uint8_t ir_receive_position(uint16_t *x, uint16_t *y);
#endif
