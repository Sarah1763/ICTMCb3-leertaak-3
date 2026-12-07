#include "spi.h"
#include <avr/io.h>

// Arduino Uno pins: D11, D13, D10
#define SPI_MOSI_PIN PB3
#define SPI_SCK_PIN PB5
#define SPI_SS_PIN PB2

void spi_init(void)
{
    /*
     * SS moet ook een uitgang zijn, ook als hij niet als chip select wordt
     * gebruikt: als SS een ingang is en laag wordt, schakelt de SPI stil
     * terug naar slave-modus en stopt het verzenden.
     */
    DDRB |= (1 << SPI_MOSI_PIN) | (1 << SPI_SCK_PIN) | (1 << SPI_SS_PIN);

    /*
     * Master, mode 0, MSB eerst. Geen SPR-bits plus SPI2X geeft een
     * klok van F_CPU / 2 (8 MHz bij 16 MHz), de hoogste snelheid.
     */
    SPCR = (1 << SPE) | (1 << MSTR);
    SPSR = (1 << SPI2X);
}

void spi_write(uint8_t value)
{
    SPDR = value;

    /*
     * Wacht tot de byte volledig is verzonden. SPIF wordt automatisch
     * gewist doordat SPSR hier gelezen wordt en daarna SPDR weer wordt
     * beschreven bij de volgende aanroep.
     */
    while (!(SPSR & (1 << SPIF)))
    {
    }
}