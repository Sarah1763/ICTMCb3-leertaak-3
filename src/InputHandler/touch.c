#include "touch.h"
#include "i2c.h"

#define FT6206_ADDR       0x38

#define FT6206_TD_STATUS  0x02
#define FT6206_P1_XH      0x03
#define FT6206_P1_XL      0x04
#define FT6206_P1_YH      0x05
#define FT6206_P1_YL      0x06

static uint8_t touch_read_register(uint8_t reg, uint8_t *value)
{
    if (!i2c_start(FT6206_ADDR << 1))
        goto error;

    if (!i2c_write(reg))
        goto error;

    if (!i2c_start((FT6206_ADDR << 1) | 1))
        goto error;

    if (!i2c_read(0, value))
        goto error;

    i2c_stop();
    return 1;

error:
    i2c_stop();
    return 0;
}

void touch_init(void)
{
}

uint8_t touch_read(uint16_t *x, uint16_t *y)
{
    uint8_t touches;
    uint8_t x_high, x_low;
    uint8_t y_high, y_low;

    if (!touch_read_register(FT6206_TD_STATUS, &touches))
        return 0;

    if ((touches & 0x0F) == 0)
        return 0;

    if (!touch_read_register(FT6206_P1_XH, &x_high))
        return 0;

    if (!touch_read_register(FT6206_P1_XL, &x_low))
        return 0;

    if (!touch_read_register(FT6206_P1_YH, &y_high))
        return 0;

    if (!touch_read_register(FT6206_P1_YL, &y_low))
        return 0;

    *x = ((uint16_t)(x_high & 0x0F) << 8) | x_low;
    *y = ((uint16_t)(y_high & 0x0F) << 8) | y_low;

    return 1;
}

uint8_t touch_read_lcd(uint16_t *x, uint16_t *y)
{
    uint16_t raw_x, raw_y;

    if (!touch_read(&raw_x, &raw_y))
    {
        return 0;   // niet aangeraakt
    }

    *x = 320 - raw_y;
    *y = raw_x;

    return 1;       // aangeraakt
}