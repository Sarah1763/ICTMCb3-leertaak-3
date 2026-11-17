#include "spi.h"
#include <avr/io.h>

void spi_init(void)
{
    DDRB |= (1 << PB3) | (1 << PB5) | (1 << PB2);
    SPCR = (1 << SPE) | (1 << MSTR);
    SPSR = (1 << SPI2X);
}

void spi_write(uint8_t v)
{
    SPDR = v;
    while (!(SPSR & (1 << SPIF)))
    {
    }
}
