#ifndef IR_TRANSMITTER_H
#define IR_TRANSMITTER_H
#include <stdint.h>
void ir_transmitter_init(void);
uint8_t ir_transmitter_start(uint32_t frame, uint16_t delay_us);
uint8_t ir_transmitter_is_busy(void);
#endif