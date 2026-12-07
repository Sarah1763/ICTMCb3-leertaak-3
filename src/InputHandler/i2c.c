#include "i2c.h"
#include "../config.h"
#include <util/twi.h>

#ifndef F_CPU
#define F_CPU 16000000UL
#endif

#define I2C_SCL_FREQUENCY 100000UL

// SCL = F_CPU / (16 + 2 * TWBR * prescaler), met prescaler 1 (TWSR = 0).
#define I2C_TWBR_VALUE ((F_CPU / I2C_SCL_FREQUENCY - 16) / 2)

// Wacht tot de huidige TWI-stap klaar is. Geeft 0 bij een time-out,
// zodat een vastgelopen bus het programma niet blokkeert.

static uint8_t wait_twi(void)
{
    uint32_t remaining = TWI_TIMEOUT;

    while (!(TWCR & (1 << TWINT)))
    {
        if (--remaining == 0)
        {
            return 0;
        }
    }

    return 1;
}

void i2c_init(void)
{
    TWSR = 0;
    TWBR = I2C_TWBR_VALUE;
    TWCR = (1 << TWEN);
}

 // Stuurt een START of herhaalde START en daarna het adres. address is
 // het 7-bit adres, een plek opgeschoven, met in bit 0 lezen (1) of
 // schrijven (0). Geeft 1 terug als de slave het adres bevestigt (ACK).

uint8_t i2c_start(uint8_t address)
{
    TWCR = (1 << TWINT) | (1 << TWSTA) | (1 << TWEN);

    if (!wait_twi())
    {
        return 0;
    }

    uint8_t status = TW_STATUS;

    if (status != TW_START && status != TW_REP_START)
    {
        return 0;
    }

    TWDR = address;
    TWCR = (1 << TWINT) | (1 << TWEN);

    if (!wait_twi())
    {
        return 0;
    }

    status = TW_STATUS;

    if (address & TW_READ)
    {
        return status == TW_MR_SLA_ACK;
    }

    return status == TW_MT_SLA_ACK;
}

uint8_t i2c_write(uint8_t value)
{
    TWDR = value;
    TWCR = (1 << TWINT) | (1 << TWEN);

    if (!wait_twi())
    {
        return 0;
    }

    return TW_STATUS == TW_MT_DATA_ACK;
}

// Leest een byte in value. Gebruik ack = 1 als er nog bytes volgen en
// ack = 0 bij de laatste byte (NACK), zodat de slave stopt met zenden.

uint8_t i2c_read(uint8_t ack, uint8_t *value)
{
    TWCR = (1 << TWINT) | (1 << TWEN) | (ack ? (1 << TWEA) : 0);

    if (!wait_twi())
    {
        return 0;
    }

    uint8_t expected = ack ? TW_MR_DATA_ACK : TW_MR_DATA_NACK;

    if (TW_STATUS != expected)
    {
        return 0;
    }

    *value = TWDR;
    return 1;
}

void i2c_stop(void)
{
    TWCR = (1 << TWINT) | (1 << TWSTO) | (1 << TWEN);
}