#include "input_handler.h"
#include "nunchuck.h"
#include "i2c.h"
#include "../config.h"

void input_init(void)
{
    i2c_init();
    (void)nunchuck_init();
    switch_init();
}

uint8_t input_read(ControllerInput *i)
{
    NunchuckData d;

    if (!nunchuck_read(&d))
    {
        return 0;
    }

    i->joy_x = d.joy_x;
    i->joy_y = d.joy_y;
    i->button_z = d.button_z;
    i->button_c = d.button_c;
    
    return 1;
}

void switch_init(void)
{
    DDRC &= ~(1 << DDC1);

    PORTC |= (1 << PORTC1);
}

int switch_pressed(void)
{
    return !(PINC & (1 << PINC1));
}