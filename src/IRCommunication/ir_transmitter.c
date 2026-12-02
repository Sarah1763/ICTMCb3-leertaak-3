#include "../config.h"
#include "ir_transmitter.h"
#include "ir_protocol.h"
#include <util/delay.h>

// led moet op PD6, dat is OC0A en die pin kan timer0 zelf togglen
#define IR_TX_BIT PD6

#define DELAY_STEP_US 10

#define BITS_PER_BYTE 8

// timer nog niet starten, dat gebeurt pas in ir_mark
void ir_transmitter_init(void)
{
    DDRD |= (1 << IR_TX_BIT);

    TCCR0A = 0;
    TCCR0B = 0;
    TCNT0 = 0;
    OCR0A = IR_CARRIER_LIMIT;
}

// _delay_us wil een vaste waarde, daarom wachten in stapjes van 10us
static void wait_us(uint16_t us)
{
    while (us > 0)
    {
        _delay_us(DELAY_STEP_US);
        us = (us > DELAY_STEP_US) ? us - DELAY_STEP_US : 0;
    }
}

// timer uit en pin laag, anders kan de led blijven branden
static void carrier_off(void)
{
    TCCR0B = 0;
    TCCR0A = (1 << WGM01);
    PORTD &= ~(1 << IR_TX_BIT);
}

// 38kHz aan voor een tijdje, timer0 in CTC mode togglet de pin
static void ir_mark(uint16_t us)
{
    TCNT0 = 0;
    TCCR0A = (1 << WGM01) | (1 << COM0A0);
    TCCR0B = (1 << CS00);

    wait_us(us);

    carrier_off();
}

static void ir_space(uint16_t us)
{
    carrier_off();
    wait_us(us);
}

// korte space is een 0, lange space is een 1
static void send_bit(uint8_t bit)
{
    ir_mark(IR_BIT_PULSE_US);
    ir_space(bit ? IR_ONE_PAUSE_US : IR_ZERO_PAUSE_US);
}

void ir_transmitter_send_frame(uint32_t frame) {
    ir_mark(IR_START_PULSE_US);
    ir_space(IR_START_PAUSE_US);

    for (uint8_t n = 0; n < IR_FRAME_BITS; n++) {
        uint8_t bit = (frame >> (IR_FRAME_BITS - 1 - n)) & 1;
        send_bit(bit);
    }

    ir_mark(IR_STOP_PULSE_US);
    ir_space(10000); /// TEMP GEBRUIK STRAKS IR_AFTER_SEND_PAUSE_US
}