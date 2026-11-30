#include "nunchuck.h"
#include "i2c.h"
#include "../config.h"
#include <util/delay.h>
#include <util/twi.h>

#define NUNCHUCK_WRITE_ADDRESS ((NUNCHUCK_ADDR << 1) | TW_WRITE)
#define NUNCHUCK_READ_ADDRESS ((NUNCHUCK_ADDR << 1) | TW_READ)

#define NUNCHUCK_INIT_REGISTER 0x40
#define NUNCHUCK_INIT_VALUE 0x00
#define NUNCHUCK_DATA_REGISTER 0x00

#define INIT_DELAY_MS 100
#define CONVERSION_DELAY_MS 3

/*
 * Opbouw van de 6 databytes: 0 = joystick X, 1 = joystick Y,
 * 2-4 = versnellingsmeter (niet gebruikt), 5 = knoppen.
 * De knopbits zijn actief laag: 0 betekent ingedrukt.
 */
#define NUNCHUCK_DATA_LENGTH 6
#define JOY_X_BYTE 0
#define JOY_Y_BYTE 1
#define BUTTONS_BYTE 5
#define BUTTON_Z_MASK 0x01
#define BUTTON_C_MASK 0x02

// Activeert de nunchuck. Geeft 0 als hij niet reageert op de I2C-bus.
uint8_t nunchuck_init(void)
{
    if (!i2c_start(NUNCHUCK_WRITE_ADDRESS))
    {
        i2c_stop();
        return 0;
    }

    if (!i2c_write(NUNCHUCK_INIT_REGISTER)
        || !i2c_write(NUNCHUCK_INIT_VALUE))
    {
        i2c_stop();
        return 0;
    }

    i2c_stop();
    _delay_ms(INIT_DELAY_MS);
    return 1;
}

/*
 * Vraagt een nieuwe meting op, wacht tot die klaar is en leest dan alle
 * databytes. Elke byte krijgt een ACK behalve de laatste (NACK), zodat de
 * nunchuck weet dat het lezen klaar is. Geeft 0 bij een I2C-fout.
 */
uint8_t nunchuck_read(NunchuckData *data)
{
    uint8_t bytes[NUNCHUCK_DATA_LENGTH];

    if (!i2c_start(NUNCHUCK_WRITE_ADDRESS))
    {
        i2c_stop();
        return 0;
    }

    if (!i2c_write(NUNCHUCK_DATA_REGISTER))
    {
        i2c_stop();
        return 0;
    }

    i2c_stop();
    _delay_ms(CONVERSION_DELAY_MS);

    if (!i2c_start(NUNCHUCK_READ_ADDRESS))
    {
        i2c_stop();
        return 0;
    }

    for (uint8_t i = 0; i < NUNCHUCK_DATA_LENGTH; i++)
    {
        uint8_t is_last_byte = (i == NUNCHUCK_DATA_LENGTH - 1);

        if (!i2c_read(!is_last_byte, &bytes[i]))
        {
            i2c_stop();
            return 0;
        }
    }

    i2c_stop();

    data->joy_x = bytes[JOY_X_BYTE];
    data->joy_y = bytes[JOY_Y_BYTE];
    data->button_z = !(bytes[BUTTONS_BYTE] & BUTTON_Z_MASK);
    data->button_c = !(bytes[BUTTONS_BYTE] & BUTTON_C_MASK);

    return 1;
}