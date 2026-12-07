#ifndef IR_COMMUNICATION_H
#define IR_COMMUNICATION_H

#include <stdint.h>

/*
 * Alles wat een console over zichzelf naar de ander stuurt.
 * Iets toevoegen: een veld hier, bits in ir_protocol.h, en een regel
 * in make_state_frame() en in ir_frame_received().
 */
typedef struct
{
    uint16_t x;      // 0 t/m 511
    uint16_t y;      // 0 t/m 255
    uint8_t  lives;  // 0 t/m 7
    uint8_t  hit;    // 1 = net geraakt
} IrPlayerState;

void ir_init(void);

void ir_become_host(void);

void ir_tick_1ms(void);

void ir_set_my_state(const IrPlayerState *state);

uint8_t ir_get_other_state(IrPlayerState *state);

void ir_send_seed(uint16_t seed);

uint8_t ir_get_seed(uint16_t *seed);

void ir_end_game(void);

uint8_t ir_is_connected(void);

uint8_t ir_is_host(void);

void ir_send_pause(void);

void ir_send_resume(void);

void ir_send_stop(void);

#endif