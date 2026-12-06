#ifndef IR_RECEIVER_H
#define IR_RECEIVER_H

#include <stdint.h>

void ir_receiver_init(void);

uint8_t ir_receiver_receive_position(uint16_t *x,
                                    uint16_t *y);

uint8_t ir_receiver_receive_frame(uint8_t *frame_id,
                                 uint16_t *value1,
                                 uint16_t *value2);

#endif