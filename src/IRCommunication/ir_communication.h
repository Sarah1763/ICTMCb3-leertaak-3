#ifndef IR_COMMUNICATION_H
#define IR_COMMUNICATION_H

#include <stdint.h>

void ir_init(void);
void ir_become_host(void);
void ir_tick_1ms(void);
void ir_set_my_position(uint16_t x, uint16_t y);
uint8_t ir_get_other_position(uint16_t *x, uint16_t *y);

#endif