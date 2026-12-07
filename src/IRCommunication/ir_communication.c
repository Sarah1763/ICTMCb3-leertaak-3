#include "ir_communication.h"
#include "ir_transmitter.h"
#include "ir_receiver.h"
#include "ir_protocol.h"
#include <util/atomic.h>
#include <avr/interrupt.h>

static volatile uint8_t  is_host = 0;
static volatile uint8_t  ms_without_reply = 0;
static volatile uint16_t my_x = 0, my_y = 0;       // wat ik verstuur
static volatile uint16_t other_x = 0, other_y = 0; // wat ik ontving
static volatile uint8_t  other_position_new = 0;
static volatile uint16_t frames_ok = 0, frames_bad = 0;

void ir_init(void)
{
    ir_transmitter_init();
    ir_receiver_init();
    sei();  // interrupts aan Timer2 start via game_timer_init()
}

void ir_become_host(void)
{
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        ms_without_reply = IR_HOST_TIMEOUT_MS;  // begint binnen 1 ms
        is_host = 1;
    }
}

static uint8_t calculate_checksum(uint32_t frame) {
    uint32_t content = frame >> 4;
    uint8_t checksum = 0;
    for (uint8_t i = 0; i < 5; i++) {
        checksum ^= content & 0xF;
    }
    content = frame >> 4;
    return checksum;
}

static uint32_t make_position_frame(uint16_t x, uint16_t y)
{
    uint32_t frame = 0;

    frame |= (uint32_t)IR_TYPE_POSITION << IR_TYPE_SHIFT;  // type in bit 23-22
    frame |= (uint32_t)(x & IR_X_MASK) << IR_X_SHIFT;      // x in bit 20-12
    frame |= (uint32_t)(y & IR_Y_MASK) << IR_Y_SHIFT;      // y in bit 11-4
    frame |= calculate_checksum(frame);                    // controlegetal in bit 3-0

    return frame;
}

static void start_my_turn(void)
{
    ms_without_reply = 0;

    uint32_t frame = make_position_frame(my_x, my_y);
    ir_transmitter_start(frame, IR_REPLY_DELAY_US);
}

void ir_frame_received(uint32_t frame)
{
    if ((frame & IR_CHECKSUM_MASK) == calculate_checksum(frame))
    {
        frames_ok++;

        uint8_t type = (frame >> IR_TYPE_SHIFT) & IR_TYPE_MASK;

        if (type == IR_TYPE_POSITION)
        {
            other_x = (frame >> IR_X_SHIFT) & IR_X_MASK;
            other_y = (frame >> IR_Y_SHIFT) & IR_Y_MASK;
            other_position_new = 1;
        }
    }
    else
    {
        frames_bad++;
    }
    start_my_turn();
}

void ir_tick_1ms(void)
{
    if (is_host && !ir_transmitter_is_busy())
    {
        ms_without_reply++;

        if (ms_without_reply >= IR_HOST_TIMEOUT_MS)
        {
            start_my_turn();
        }
    }
}

void ir_set_my_position(uint16_t x, uint16_t y)
{
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        my_x = x;
        my_y = y;
    }
}

uint8_t ir_get_other_position(uint16_t *x, uint16_t *y)
{
    uint8_t result = 0;

    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        if (other_position_new)
        {
            *x = other_x;
            *y = other_y;
            other_position_new = 0;
            result = 1;
        }
    }

    return result;
}