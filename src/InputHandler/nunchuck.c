#include "nunchuck.h"
#include "i2c.h"
#include "../config.h"
#include <util/delay.h>

uint8_t nunchuck_init(void)
{
    if (!i2c_start((NUNCHUCK_ADDR << 1) | 0))
    {
        i2c_stop();
        return 0;
    }

    if (!i2c_write(0x40) || !i2c_write(0x00))
    {
        i2c_stop();
        return 0;
    }

    i2c_stop();
    _delay_ms(100);
    return 1;
}

uint8_t nunchuck_read(NunchuckData *d)
{
    uint8_t b[6];

    if (!i2c_start((NUNCHUCK_ADDR << 1) | 0))
    {
        i2c_stop();
        return 0;
    }

    if (!i2c_write(0x00))
    {
        i2c_stop();
        return 0;
    }

    i2c_stop();
    _delay_ms(3);

    if (!i2c_start((NUNCHUCK_ADDR << 1) | 1))
    {
        i2c_stop();
        return 0;
    }

    for (uint8_t i = 0; i < 6; i++)
    {
        if (!i2c_read(i < 5, &b[i]))
        {
            i2c_stop();
            return 0;
        }
    }

    i2c_stop();
    
    d->joy_x = b[0];
    d->joy_y = b[1];
    d->button_z = !(b[5] & 1);
    d->button_c = !(b[5] & 2);

    return 1;
}
