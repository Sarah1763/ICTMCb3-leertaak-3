#include "ir_communication.h"
#include "ir_protocol.h"
#include "ir_transmitter.h"
#include "ir_receiver.h"

#include <avr/interrupt.h>
#include <util/atomic.h>

#define CHECKSUM_GROUPS ((IR_FRAME_BITS - 4) / 4) // 7 groepjes van 4

static volatile uint8_t is_host = 0;
static volatile uint8_t ms_without_reply = 0;
static volatile uint8_t disconnect_requested = 0;

// Brievenbus: wat ik verstuur
static volatile IrPlayerState my_state;
static volatile uint8_t in_game = 0;      // 1 = ik heb een seed
static volatile uint8_t seed_pending = 0; // 1 = ander heeft hem nog niet
static volatile uint16_t seed_to_send = 0;

/*
 * Commando's (pauze, hervatten, stoppen) gaan in het seed-veld van een
 * IR_TYPE_COMMAND-frame:
 *   bit 0-1: welk commando (IR_CMD_PAUSE, IR_CMD_RESUME, IR_CMD_STOP)
 *   bit 2-5: volgnummer, zodat de ontvanger herhalingen kan negeren
 * Elk commando wordt een paar beurten herhaald, voor als er een frame
 * mislukt.
 */
#define IR_COMMAND_MASK 0x03
#define IR_COMMAND_SEQ_SHIFT 2
#define IR_COMMAND_SEQ_MASK 0x0F
#define IR_COMMAND_REPEATS 5

static uint8_t command_seq = 0;              // alleen buiten interrupts
static volatile uint8_t command_to_send = 0; // commando + volgnummer
static volatile uint8_t command_repeats = 0; // nog zo vaak versturen

// Brievenbus: wat ik ontving
static volatile IrPlayerState other_state;
static volatile uint8_t other_state_new = 0;
static volatile uint16_t received_seed = 0;
static volatile uint8_t received_seed_new = 0;
static volatile uint8_t received_seed_valid = 0;
static volatile uint8_t seed_ack_pending = 0;
static volatile uint8_t received_command = IR_CMD_NONE;
static volatile uint8_t last_command_value = 0xFF; // nog niets ontvangen

static volatile uint16_t frames_ok = 0, frames_bad = 0; // voor stap 10

// Verbonden = de laatste halve seconde een goed bericht ontvangen
#define IR_CONNECTED_TIMEOUT_MS 500
static volatile uint16_t ms_since_valid_frame = IR_CONNECTED_TIMEOUT_MS;

// Alle bits boven het controlegetal in groepjes van 4, met
// exclusieve of gecombineerd. Uitkomst: 0 t/m 15.
static uint8_t calculate_checksum(uint32_t frame)
{
    uint32_t content = frame >> 4;
    uint8_t checksum = 0;

    for (uint8_t i = 0; i < CHECKSUM_GROUPS; i++)
    {
        checksum ^= content & IR_CHECKSUM_MASK;
        content >>= 4;
    }

    return checksum;
}

// Speltoestand: x, y, levens, geraakt en of ik een seed heb.
static uint32_t make_state_frame(void)
{
    uint32_t frame = 0;

    frame |= (uint32_t)IR_TYPE_STATE << IR_TYPE_SHIFT;
    frame |= (uint32_t)(my_state.x & IR_X_MASK) << IR_X_SHIFT;
    frame |= (uint32_t)(my_state.y & IR_Y_MASK) << IR_Y_SHIFT;
    frame |= (uint32_t)(my_state.lives & IR_LIVES_MASK) << IR_LIVES_SHIFT;
    frame |= (uint32_t)(my_state.hit & IR_HIT_MASK) << IR_HIT_SHIFT;
    frame |= (uint32_t)(in_game & IR_IN_GAME_MASK) << IR_IN_GAME_SHIFT;
    frame |= calculate_checksum(frame);

    return frame;
}

// Startbericht met de seed.
static uint32_t make_start_frame(uint16_t seed)
{
    uint32_t frame = 0;

    frame |= (uint32_t)IR_TYPE_START << IR_TYPE_SHIFT;
    frame |= (uint32_t)(seed & IR_SEED_MASK) << IR_SEED_SHIFT;
    frame |= calculate_checksum(frame);

    return frame;
}

// Bevestigingsbericht met de ontvangen seed
static uint32_t make_start_ack_frame(uint16_t seed)
{
    uint32_t frame = 0;

    frame |= (uint32_t)IR_TYPE_START_ACK << IR_TYPE_SHIFT;
    frame |= (uint32_t)(seed & IR_SEED_MASK) << IR_SEED_SHIFT;
    frame |= calculate_checksum(frame);

    return frame;
}

// Commandobericht: pauze, hervatten of stoppen (met volgnummer).
static uint32_t make_command_frame(uint8_t value)
{
    uint32_t frame = 0;

    frame |= (uint32_t)IR_TYPE_COMMAND << IR_TYPE_SHIFT;
    frame |= (uint32_t)(value & IR_SEED_MASK) << IR_SEED_SHIFT;
    frame |= calculate_checksum(frame);

    return frame;
}

// Alleen aanroepen vanuit een interrupt-functie.
static void start_my_turn(void)
{
    uint32_t frame;

    ms_without_reply = 0;

    if (seed_ack_pending)
    {
        frame = make_start_ack_frame(received_seed);
        seed_ack_pending = 0;
    }
    else if (seed_pending)
    {
        frame = make_start_frame(seed_to_send);
    }
    else if (command_repeats > 0)
    {
        frame = make_command_frame(command_to_send);
        command_repeats--;
    }
    else
    {
        frame = make_state_frame();
    }

    ir_transmitter_start(frame, IR_REPLY_DELAY_US);
}

// Wordt door de ontvanger aangeroepen (vanuit een interrupt-functie).
void ir_frame_received(uint32_t frame)
{
    if (disconnect_requested)
    {
        return;
    }

    if ((frame & IR_CHECKSUM_MASK) == calculate_checksum(frame))
    {
        uint8_t type = (frame >> IR_TYPE_SHIFT) & IR_TYPE_MASK;

        frames_ok++;
        ms_since_valid_frame = 0;
        if (type == IR_TYPE_STATE)
        {
            other_state.x = (frame >> IR_X_SHIFT) & IR_X_MASK;
            other_state.y = (frame >> IR_Y_SHIFT) & IR_Y_MASK;
            other_state.lives = (frame >> IR_LIVES_SHIFT) & IR_LIVES_MASK;
            other_state.hit = (frame >> IR_HIT_SHIFT) & IR_HIT_MASK;
            other_state_new = 1;
        }
        else if (type == IR_TYPE_START)
        {
            if (!is_host)
            {
                uint16_t seed = (frame >> IR_SEED_SHIFT) & IR_SEED_MASK;

                if (!received_seed_valid || received_seed != seed)
                {
                    received_seed = seed;
                    received_seed_new = 1;
                    received_seed_valid = 1;
                    in_game = 1;
                    other_state_new = 0;
                }

                seed_ack_pending = 1;
            }
        }
        else if (type == IR_TYPE_START_ACK)
        {
            uint16_t ack_seed = (frame >> IR_SEED_SHIFT) & IR_SEED_MASK;

            if (is_host && seed_pending && ack_seed == seed_to_send)
            {
                seed_pending = 0;
                other_state_new = 0;
            }
        }
        else if (type == IR_TYPE_COMMAND)
        {
            uint8_t value = (uint8_t)((frame >> IR_SEED_SHIFT) & IR_SEED_MASK);

            // Herhaling van hetzelfde commando (zelfde volgnummer) negeren
            if (value != last_command_value)
            {
                last_command_value = value;
                received_command = value & IR_COMMAND_MASK;
            }
        }
    }
    else
    {
        frames_bad++;
    }

    // De tijden klopten, dus de ander is klaar: nu ben ik aan de beurt.
    start_my_turn();
}

// Elke milliseconde vanuit de Timer2-interrupt in game_timer.c.
void ir_tick_1ms(void)
{
    if (ms_since_valid_frame < IR_CONNECTED_TIMEOUT_MS)
    {
        ms_since_valid_frame++;
    }
    if (is_host && !disconnect_requested && !ir_transmitter_is_busy())
    {
        ms_without_reply++;

        if (ms_without_reply >= IR_HOST_TIMEOUT_MS)
        {
            start_my_turn();
        }
    }
}

void ir_init(void)
{
    ir_transmitter_init();
    ir_receiver_init();
    sei();
}

void ir_become_host(void)
{
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        disconnect_requested = 0;
        if (!is_host)
        {
            ms_without_reply = IR_HOST_TIMEOUT_MS; // begint binnen 1 ms
            is_host = 1;
        }
    }
}

void ir_disconnect(void)
{
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        disconnect_requested = 1;
        is_host = 0;
        ms_without_reply = 0;
        ms_since_valid_frame = IR_CONNECTED_TIMEOUT_MS;

        in_game = 0;
        seed_pending = 0;
        command_repeats = 0;

        other_state_new = 0;
        received_seed_new = 0;
        received_seed_valid = 0;
        seed_ack_pending = 0;
        received_command = IR_CMD_NONE;
        last_command_value = 0xFF;
    }
}

void ir_set_my_state(const IrPlayerState *state)
{
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        my_state = *state;
    }
}

// Stopt het zoeken naar een andere console
void ir_stop_connecting(void)
{
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        is_host = 0;
        ms_without_reply = 0;
    }
}

uint8_t ir_get_other_state(IrPlayerState *state)
{
    uint8_t result = 0;

    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        if (other_state_new)
        {
            *state = other_state;
            other_state_new = 0;
            result = 1;
        }
    }

    return result;
}

void ir_send_seed(uint16_t seed)
{
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        seed_to_send = seed;
        seed_pending = 1;
        in_game = 1;

        // Oude commando's (bijv. een STOP) niet meer na de seed versturen
        command_repeats = 0;
    }

    ir_become_host();
}

uint8_t ir_get_seed(uint16_t *seed)
{
    uint8_t result = 0;

    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        if (received_seed_new)
        {
            *seed = received_seed;
            received_seed_new = 0;
            result = 1;
        }
    }

    return result;
}

// Controleert of de host nog wacht op een seedbevestiging.
uint8_t ir_seed_is_pending(void)
{
    return seed_pending;
}

void ir_end_game(void)
{
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        in_game = 0;
        seed_pending = 0;
    }
}

uint8_t ir_is_connected(void)
{
    uint8_t result;

    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        result = !disconnect_requested &&
                 ms_since_valid_frame < IR_CONNECTED_TIMEOUT_MS;
    }

    return result;
}

// 1 = deze Arduino is de host (CONNECT, SURVIVAL of PLAY AGAIN ingedrukt)
uint8_t ir_is_host(void)
{
    return is_host;
}

// Zet een commando in de brievenbus; het gaat mee bij mijn volgende beurten.
static void send_command(uint8_t command)
{
    command_seq = (command_seq + 1) & IR_COMMAND_SEQ_MASK;

    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        command_to_send = (uint8_t)((command_seq << IR_COMMAND_SEQ_SHIFT) |
                                    (command & IR_COMMAND_MASK));
        command_repeats = IR_COMMAND_REPEATS;
    }
}

void ir_send_pause(void)
{
    send_command(IR_CMD_PAUSE);
}

void ir_send_resume(void)
{
    send_command(IR_CMD_RESUME);
}

void ir_send_stop(void)
{
    send_command(IR_CMD_STOP);
}

// Geeft IR_CMD_PAUSE, IR_CMD_RESUME, IR_CMD_STOP of IR_CMD_NONE.
uint8_t ir_get_command(void)
{
    uint8_t result;

    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        result = received_command;
        received_command = IR_CMD_NONE;
    }

    return result;
}