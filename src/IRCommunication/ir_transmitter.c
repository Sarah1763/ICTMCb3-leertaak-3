#include "../config.h"
#include "ir_transmitter.h"
#include <util/atomic.h>
#include "ir_protocol.h"

enum { SENDER_IDLE, SENDER_WAIT_BEFORE_START, SENDER_START_PULSE,
       SENDER_START_PAUSE, SENDER_BIT_PULSE, SENDER_BIT_PAUSE,
       SENDER_STOP_PULSE, SENDER_AFTER_SEND_PAUSE };

static volatile uint8_t  sender_state = SENDER_IDLE;
static volatile uint32_t bits_to_send = 0;
static volatile uint8_t  bits_sent = 0;

// led moet op PD6, dat is OC0A en die pin kan timer0 zelf togglen
#define IR_TX_BIT PD6

#define DELAY_STEP_US 10

#define BITS_PER_BYTE 8

// timer nog niet starten, dat gebeurt pas in ir_mark
void ir_transmitter_init(void)
{
    DDRD  |=  (1 << IR_TX_BIT); // pin 6 van poort D is een uitgang
    PORTD &= ~(1 << IR_TX_BIT); // lamp uit
    TCCR0A = (1 << WGM01);      // Timer0 telt tot OCR0A en begint opnieuw
    OCR0A  = IR_CARRIER_LIMIT;  // ongeveer 38 000 keer per seconde
    TCCR0B = (1 << CS00);       // Timer0 starten zonder deler em blijgt de hele tijd aan
    TIMSK1 &= ~(1 << OCIE1B);   // zender-interrupt nog uit
    sender_state = SENDER_IDLE;
}
static void carrier_on(void)
{
    TCCR0A |= (1 << COM0A0);     // Timer0 schakelt de pin om: lampje knippert
}

static void carrier_off(void)
{
    TCCR0A &= ~(1 << COM0A0);    // pin los van Timer0; Timer0 telt door
    PORTD  &= ~(1 << IR_TX_BIT); // pin laag: lampje zeker uit
}

static void next_step_after(uint16_t microseconds)
{
    OCR1B += IR_US_TO_TICKS(microseconds); // volgende interrupt na de vorige
}

uint8_t ir_transmitter_is_busy(void) {
    return sender_state != SENDER_IDLE;
}

uint8_t ir_transmitter_start(uint32_t frame, uint16_t delay_us) // delay minimaal 100
{
    uint8_t result = 0;

    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        if (sender_state == SENDER_IDLE)
        {
            bits_to_send = frame;
            bits_sent = 0;
            sender_state = SENDER_WAIT_BEFORE_START;
            OCR1B = TCNT1 + IR_US_TO_TICKS(delay_us);
            TIFR1 = (1 << OCF1B);
            TIMSK1 |= (1 << OCIE1B);
            result = 1;
        }else result = 0;
    }

    return result;
}

ISR(TIMER1_COMPB_vect)
{
    uint8_t bit;

    switch (sender_state)
    {
        case SENDER_WAIT_BEFORE_START:
            carrier_on();
            next_step_after(IR_START_PULSE_US);
            sender_state = SENDER_START_PULSE;
            break;

        case SENDER_START_PULSE:
            carrier_off();
            next_step_after(IR_START_PAUSE_US);
            sender_state = SENDER_START_PAUSE;
            break;

        case SENDER_START_PAUSE:
            carrier_on();
            next_step_after(IR_BIT_PULSE_US);
            sender_state = SENDER_BIT_PULSE;
            break;

        case SENDER_BIT_PULSE:
            carrier_off();
            bit = (bits_to_send >> (IR_FRAME_BITS - 1)) & 1;
            bits_to_send <<= 1;
            bits_sent++;
            next_step_after(bit ? IR_ONE_PAUSE_US : IR_ZERO_PAUSE_US);
            sender_state = SENDER_BIT_PAUSE;
            break;

        case SENDER_BIT_PAUSE:
            carrier_on();
            if (bits_sent < IR_FRAME_BITS)
            {
                next_step_after(IR_BIT_PULSE_US);   // volgende bit
                sender_state = SENDER_BIT_PULSE;
            }
            else
            {
                next_step_after(IR_STOP_PULSE_US);  // alle bits verstuurd
                sender_state = SENDER_STOP_PULSE;
            }
            break;

        case SENDER_STOP_PULSE:
            carrier_off();
            next_step_after(IR_AFTER_SEND_PAUSE_US);
            sender_state = SENDER_AFTER_SEND_PAUSE;
            break;

        case SENDER_AFTER_SEND_PAUSE:
        default:
            carrier_off();              // lampje zeker uit
            TIMSK1 &= ~(1 << OCIE1B);   // geen zend-interrupts meer
            sender_state = SENDER_IDLE; // zender is weer vrij
            break;
    }
}


void ir_transmitter_send_pause(void)
{
    ir_transmitter_send_frame(IR_FRAME_PAUSE, 0, 0);
}

void ir_transmitter_send_resume(void)
{
    ir_transmitter_send_frame(IR_FRAME_RESUME, 0, 0);
}

void ir_transmitter_send_stop(void)
{
    ir_transmitter_send_frame(IR_FRAME_STOP, 0, 0);
}
