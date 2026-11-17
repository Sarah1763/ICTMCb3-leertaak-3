#include "i2c.h"
#include "../config.h"

static uint8_t wait_twi(void)
{
    uint32_t t = TWI_TIMEOUT;
    while (!(TWCR & (1 << TWINT)))
    {
        if (--t == 0)
            return 0;
    }

    return 1;
}

void i2c_init(void)
{
    TWSR = 0;
    TWBR = 72;
    TWCR = (1 << TWEN);
}

uint8_t i2c_start(uint8_t a)
{
    TWCR = (1 << TWINT) | (1 << TWSTA) | (1 << TWEN);

    if (!wait_twi())
    {
        return 0;
    }

    uint8_t s = TWSR & 0xF8;
    if (s != 0x08 && s != 0x10)
    {
        return 0;
    }

    TWDR = a;
    TWCR = (1 << TWINT) | (1 << TWEN);

    if (!wait_twi())
    {
        return 0;
    }

    s = TWSR & 0xF8;

    return ((a & 1) == 0) ? (s == 0x18) : (s == 0x40);
}

uint8_t i2c_write(uint8_t v)
{
    TWDR = v;
    TWCR = (1 << TWINT) | (1 << TWEN);

    if (!wait_twi())
    {
        return 0;
    }

    return ((TWSR & 0xF8) == 0x28);
}
uint8_t i2c_read(uint8_t ack, uint8_t *v)
{
    TWCR = (1 << TWINT) | (1 << TWEN) | (ack ? (1 << TWEA) : 0);

    if (!wait_twi())
    {
        return 0;
    }

    uint8_t s = TWSR & 0xF8;
    if (ack && s != 0x50)
    {
        return 0;
    }

    if (!ack && s != 0x58)
    {
        return 0;
    }

    *v = TWDR;
    return 1;
}

void i2c_stop(void) 
{ 
    TWCR = (1 << TWINT) | (1 << TWSTO) | (1 << TWEN); 
}
