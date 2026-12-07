#include "../config.h"
#include "ir_transmitter.h"
#include "ir_protocol.h"

#include <util/delay.h>

// led moet op PD6, dat is OC0A en die pin kan timer0 zelf togglen
#define IR_TX_BIT PD6

// 16MHz / (2 * (210 + 1)) = ongeveer 38kHz, dat verwacht de ontvanger
#define IR_CARRIER_OCR 210

// tijden in us, moeten binnen de grenzen van ir_receiver.c vallen
#define HEADER_MARK_US 3000
#define HEADER_SPACE_US 1500
#define BIT_MARK_US 500
#define ZERO_SPACE_US 500
#define ONE_SPACE_US 1500
#define STOP_MARK_US 500
#define FRAME_GAP_US 3000

#define DELAY_STEP_US 10

// zelfde ID als in ir_receiver.c, anders keurt die alles af
// #define IR_FRAME_ID 0xA7

#define BITS_PER_BYTE 8
#define MSB_MASK 0x80

// x hoog, x laag, y hoog, y laag, checksum
#define PAYLOAD_LENGTH 5

// timer nog niet starten, dat gebeurt pas in ir_mark
void ir_transmitter_init(void)
{
    DDRD |= (1 << IR_TX_BIT);

    TCCR0A = 0;
    TCCR0B = 0;
    TCNT0 = 0;
    OCR0A = IR_CARRIER_OCR;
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
    ir_mark(BIT_MARK_US);
    ir_space(bit ? ONE_SPACE_US : ZERO_SPACE_US);
}

// MSB eerst
static void send_byte(uint8_t value)
{
    for (uint8_t i = 0; i < BITS_PER_BYTE; i++)
    {
        send_bit((value & MSB_MASK) != 0);
        value <<= 1;
    }
}


// frame: header, ID, x, y, checksum en dan nog een stop mark
// checksum is gewoon xor van het ID en de 4 bytes van x en y


// Verstuur een IR-frame met een berichttype en twee waarden
static void ir_transmitter_send_frame(uint8_t frame_id,
                                      uint16_t value1,
                                      uint16_t value2)
{
    uint8_t payload[PAYLOAD_LENGTH];

    payload[0] = value1 >> 8;
    payload[1] = value1;
    payload[2] = value2 >> 8;
    payload[3] = value2;

    payload[4] = frame_id ^ payload[0] ^ payload[1]
                 ^ payload[2] ^ payload[3];

    ir_mark(HEADER_MARK_US);
    ir_space(HEADER_SPACE_US);

    send_byte(frame_id);

    for (uint8_t i = 0; i < PAYLOAD_LENGTH; i++)
    {
        send_byte(payload[i]);
    }

    ir_mark(STOP_MARK_US);
    ir_space(FRAME_GAP_US);
}

// Verstuur de spelerspositie
void ir_transmitter_send_position(uint16_t x, uint16_t y)
{
    ir_transmitter_send_frame(IR_FRAME_POSITION, x, y);
}

// Verstuur de meteorietseed
void ir_transmitter_send_seed(uint16_t seed)
{
    ir_transmitter_send_frame(IR_FRAME_SEED, seed, 0);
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
