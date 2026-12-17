#ifndef IR_PROTOCOL_H
#define IR_PROTOCOL_H

#include <stdint.h>

// Basistijd / tick  moet later korter maar dit is beter voor nu
#define IR_BASE_TIME_US        500

#define IR_START_PULSE_US      (4 * IR_BASE_TIME_US)  // startpuls (terug naar 4)
#define IR_START_PULSE_MIN_US  (3 * IR_BASE_TIME_US)  // NIEUW: ondergrens startpuls
#define IR_START_PULSE_MAX_US  (5 * IR_BASE_TIME_US)  // NIEUW: bovengrens startpuls
#define IR_START_PAUSE_US      (1 * IR_BASE_TIME_US)  // pauze na startpuls (terug naar 1)
#define IR_BIT_PULSE_US        (1 * IR_BASE_TIME_US)  // puls aan begin van elke bit
#define IR_ZERO_PAUSE_US       (1 * IR_BASE_TIME_US)  // korte pauze = bit 0
#define IR_ONE_PAUSE_US        (2 * IR_BASE_TIME_US)  // lange pauze = bit 1
#define IR_STOP_PULSE_US       (1 * IR_BASE_TIME_US)  // puls die het bericht afsluit

// Hoeveel een gemeten tijd mag afwijken een halve basistijd
#define IR_MARGIN_US           (IR_BASE_TIME_US / 2)

// Zo lang stil midden in een bericht dan is het mislukt
#define IR_ERROR_TIMEOUT_US    (6 * IR_BASE_TIME_US)

// Om de beurt zenden
#define IR_REPLY_DELAY_US      2000  // wachten voordat je antwoordt
#define IR_AFTER_SEND_PAUSE_US 1000  // eigen signaal negeren na zenden dit MOET kleiner zijn dan IR_REPLY_DELAY_US
#define IR_HOST_TIMEOUT_MS     60    // host: zo lang niets terug = opnieuw

// Timer1 telt 2 keer per microseconde
#define IR_US_TO_TICKS(us)     ((us) * 2)

// Timer0: 16 000 000 / (2 * (210 + 1)) = ongeveer 38 000 per seconde
#define IR_CARRIER_LIMIT       210

// bericht is 24 bits
/* ---------- Opbouw van een bericht: 32 bits ---------- */
#define IR_FRAME_BITS          32

// Soort bericht: bit 31-30 (bij elk bericht hetzelfde)
#define IR_TYPE_SHIFT          30
#define IR_TYPE_MASK           0x3     // 2 enen
#define IR_TYPE_STATE          0       // speltoestand (bijna altijd)
#define IR_TYPE_START          1       // startbericht met seed
#define IR_TYPE_COMMAND        2       // pauze / hervatten / stoppen

// Controle door de compiler: past het nieuwe type in het frame?
_Static_assert(IR_TYPE_COMMAND != IR_TYPE_STATE &&
               IR_TYPE_COMMAND != IR_TYPE_START,
               "IR_TYPE_COMMAND moet een ander nummer hebben dan STATE en START");
_Static_assert(IR_TYPE_COMMAND <= IR_TYPE_MASK,
               "IR_TYPE_COMMAND past niet in het typeveld: IR_TYPE_MASK is te klein");

// Speltoestand (IR_TYPE_STATE)
#define IR_X_SHIFT             21      // bit 29-21: x
#define IR_X_MASK              0x1FF   // 9 enen (0 t/m 511)
#define IR_Y_SHIFT             13      // bit 20-13: y
#define IR_Y_MASK              0xFF    // 8 enen (0 t/m 255)
#define IR_LIVES_SHIFT         10      // bit 12-10: levens
#define IR_LIVES_MASK          0x7     // 3 enen (0 t/m 7)
#define IR_HIT_SHIFT           9       // bit 9: net geraakt
#define IR_HIT_MASK            0x1
#define IR_IN_GAME_SHIFT       8       // bit 8: ik heb een seed
#define IR_IN_GAME_MASK        0x1
                                       // bit 7-4: vrij voor later

// Startbericht (IR_TYPE_START)
#define IR_SEED_SHIFT          14      // bit 29-14: seed
#define IR_SEED_MASK           0xFFFF  // 16 enen

#define IR_GAME_MODE_SHIFT     13      // bit 13: gamemode
#define IR_GAME_MODE_MASK      0x1     // 1 = survival, 0 = plunder

#define IR_MODE_SURVIVAL       0        // survival mode
#define IR_MODE_PLUNDER        1        // plunder mode

                                       // bit 12-4: vrij voor later

// Controlegetal: bit 3-0 (bij elk bericht hetzelfde)
#define IR_CHECKSUM_MASK       0xF     // 4 enen


// De ontvanger roept deze functie aan als het een bericht met kloppende tijden ontvangt.
void ir_frame_received(uint32_t frame);

#endif