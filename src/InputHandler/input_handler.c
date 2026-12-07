#include "input_handler.h"
#include "nunchuck.h"
#include "i2c.h"
#include "../config.h"
#include <avr/io.h>

/* Wisselknop op PC1 (Arduino A1). */
#define SWITCH_PIN PC1

/* I2C moet eerst: de nunchuck communiceert via I2C. */
void input_init(void)
{
    i2c_init();
    (void)nunchuck_init();
    switch_init();
}

/*
 * Zet nunchuckdata om naar ControllerInput, zodat de spellogica niet van
 * de nunchuck afhangt. Geeft 0 als lezen mislukt; input wordt dan niet
 * ingevuld.
 */
uint8_t input_read(ControllerInput *input)
{
    NunchuckData data;

    if (!nunchuck_read(&data))
    {
        return 0;
    }

    input->joy_x = data.joy_x;
    input->joy_y = data.joy_y;
    input->button_z = data.button_z;
    input->button_c = data.button_c;

    return 1;
}

/*
 * Ingang met interne pull-up. De knop verbindt de pin met GND, dus
 * ingedrukt = laag; daarom keert switch_pressed() de waarde om.
 */
void switch_init(void)
{
    DDRC &= ~(1 << SWITCH_PIN);
    PORTC |= (1 << SWITCH_PIN);
}

int switch_pressed(void)
{
    return !(PINC & (1 << SWITCH_PIN));
}