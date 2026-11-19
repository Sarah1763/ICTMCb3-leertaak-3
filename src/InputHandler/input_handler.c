#include "input_handler.h"
#include "nunchuck.h"
#include "i2c.h"

void input_init(void)
{
    i2c_init();
    (void)nunchuck_init();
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
