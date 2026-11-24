#ifndef INPUT_HANDLER_H
#define INPUT_HANDLER_H

#include <stdint.h>

typedef struct {
    uint8_t joy_x, joy_y, button_z, button_c;
} ControllerInput;

void input_init(void);
uint8_t input_read(ControllerInput *input);

void switch_init(void);
int switch_pressed(void);

#endif