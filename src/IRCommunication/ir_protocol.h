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
#define IR_HOST_TIMEOUT_MS     50    // host: zo lang niets terug = opnieuw

// Timer1 telt 2 keer per microseconde
#define IR_US_TO_TICKS(us)     ((us) * 2)

// Timer0: 16 000 000 / (2 * (210 + 1)) = ongeveer 38 000 per seconde
#define IR_CARRIER_LIMIT       210

// bericht is 24 bits
#define IR_FRAME_BITS          24

#define IR_TYPE_SHIFT          22  // bit 23-22: soort bericht
#define IR_TOGGLE_SHIFT        21  // bit 21:    toggle-bit
#define IR_X_SHIFT             12  // bit 20-12: x
#define IR_Y_SHIFT             4   // bit 11-4:  y
#define IR_EVENT_CODE_SHIFT    17  // bit 20-17: soort gebeurtenis
#define IR_EVENT_DATA_SHIFT    4   // bit 16-4:  gegevens bij gebeurtenis
                                   // bit 3-0:   controlegetal

#define IR_TYPE_MASK           0x3     // 2 enen
#define IR_X_MASK              0x1FF   // 9 enen
#define IR_Y_MASK              0xFF    // 8 enen
#define IR_EVENT_CODE_MASK     0xF     // 4 enen
#define IR_EVENT_DATA_MASK     0x1FFF  // 13 enen
#define IR_CHECKSUM_MASK       0xF     // 4 enen

#define IR_TYPE_POSITION       0
#define IR_TYPE_EVENT          1

// De ontvanger roept deze functie aan als het een bericht met kloppende tijden ontvangt.
void ir_frame_received(uint32_t frame);

#endif