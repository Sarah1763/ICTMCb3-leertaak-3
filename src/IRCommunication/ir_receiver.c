#include "ir_receiver.h"
#include "../config.h"
#include "../Debug/debug.h"
#include "ir_protocol.h"
#include <avr/io.h>
#include <avr/interrupt.h>
#include <stdint.h>
#include "ir_transmitter.h"

#define IR_RX_PIN PIND
#define IR_RX_BIT PD2

enum { WAIT_FOR_START, START_PULSE, START_PAUSE,
       BIT_PULSE, BIT_PAUSE, STOP_PULSE };

static volatile uint8_t  receiver_state = WAIT_FOR_START;
static volatile uint16_t last_edge_time = 0;     // Timer1 bij vorige flank
static volatile uint32_t received_bits = 0;
static volatile uint8_t  received_bit_count = 0;

void ir_receiver_init(void)
{
    DDRD &= ~(1 << IR_RX_BIT);
    PORTD &= ~(1 << IR_RX_BIT);

    TCCR1A = 0;
    TCCR1B = (1 << CS11);
    TCNT1 = 0;

    TIMSK1 &= ~(1 << OCIE1A);

    EICRA &= ~((1 << ISC01) | (1 << ISC00));
    EICRA |= (1 << ISC00);

    EIFR = (1 << INTF0);
    EIMSK |= (1 << INT0);
}

static uint8_t is_in_range(uint16_t duration, uint16_t expected_us)
{
    if (IR_US_TO_TICKS(expected_us - IR_MARGIN_US) <= duration
        && duration <= IR_US_TO_TICKS(expected_us + IR_MARGIN_US))
    {
        return 1;
    }
    else
    {
        return 0;
    }
}

static void start_over(uint8_t pin_high) {
    switch (pin_high) {
        case 1:
            receiver_state = WAIT_FOR_START;
            break;
        case 0:
            receiver_state = START_PULSE;
            break;
        default:
            break;
    }
}

ISR(INT0_vect) {
    uint16_t now = TCNT1;
    uint16_t duration = now - last_edge_time;
    last_edge_time = now;

    if (ir_transmitter_is_busy())
    {
        receiver_state = WAIT_FOR_START; // zo dat het eige signaal negeert
        TIMSK1 &= ~(1 << OCIE1A);        // vangnet uit
        return;
    }

    uint8_t pin_high = (IR_RX_PIN & (1 << IR_RX_BIT)) !=0;
    uint8_t bit = 0;

    switch (receiver_state) {
        case WAIT_FOR_START:
            if (pin_high) {
                start_over(pin_high);
            }else if (!pin_high) {
                receiver_state = START_PULSE;
            }else {
                start_over(pin_high);
            }
            break;
        case START_PULSE:
            if (pin_high
                && duration >= IR_US_TO_TICKS(IR_START_PULSE_MIN_US)
                && duration <= IR_US_TO_TICKS(IR_START_PULSE_MAX_US))
            {
                receiver_state = START_PAUSE;
            }
            else
            {
                start_over(pin_high);
            }
            break;
        case START_PAUSE:
            if (!pin_high && is_in_range(duration, IR_START_PAUSE_US)) {
                received_bit_count = 0;
                received_bits = 0;
                receiver_state = BIT_PULSE;
            }else {
                start_over(pin_high);
            }
            break;
        case BIT_PULSE:
            if (pin_high && is_in_range(duration, IR_BIT_PULSE_US)) {
                receiver_state = BIT_PAUSE;
            }else {
                start_over(pin_high);
            }
            break;
        case BIT_PAUSE:

            if (!pin_high && is_in_range(duration, IR_ZERO_PAUSE_US))
            {
                bit = 0;
            }
            else if (!pin_high && is_in_range(duration, IR_ONE_PAUSE_US))
            {
                bit = 1;
            }
            else
            {
                start_over(pin_high);
                break;                 // stop hier: geen geldige bit
            }

            received_bits = (received_bits << 1) | bit;
            received_bit_count++;

            if (received_bit_count >= IR_FRAME_BITS)
            {
                receiver_state = STOP_PULSE;
            }
            else
            {
                receiver_state = BIT_PULSE;
            }
            break;
        case STOP_PULSE:
            if (pin_high && is_in_range(duration, IR_STOP_PULSE_US)) {
                ir_frame_received(received_bits);
                receiver_state = WAIT_FOR_START;
            }else {
                start_over(pin_high);
            }
            break;
        default:
            break;
    }

    if (receiver_state != WAIT_FOR_START)
    {
        OCR1A = now + IR_US_TO_TICKS(IR_ERROR_TIMEOUT_US); // wanneer het vangnet afgaat
        TIFR1 = (1 << OCF1A);                             // oude melding wissen
        TIMSK1 |= (1 << OCIE1A);                          // vangnet aan
    }
    else
    {
        TIMSK1 &= ~(1 << OCIE1A);                         // vangnet uit
    }
}

ISR(TIMER1_COMPA_vect) {
    receiver_state = WAIT_FOR_START;
    TIMSK1 &= ~(1 << OCIE1A);
}