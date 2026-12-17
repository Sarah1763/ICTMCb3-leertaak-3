#include "high_score.h"
#include "../GameManager/game_manager.h"
#include "../DisplayManager/lcd.h"
#include "DisplayManager/game_timer.h"
#include <avr/io.h>
#include <avr/interrupt.h>
#include <stdint.h>
#include "meteor_logic.h"
#include "Debug/debug.h"

// de highscores
uint16_t HIGH_SCORE_PLUNDER_EASY;
uint16_t HIGH_SCORE_PLUNDER_NORMAL;
uint16_t HIGH_SCORE_PLUNDER_HARD;

uint16_t HIGH_SCORE_SURVIVAL_EASY;
uint16_t HIGH_SCORE_SURVIVAL_NORMAL;
uint16_t HIGH_SCORE_SURVIVAL_HARD;

// wat de interrupt nog moet opslaan
static volatile uint16_t save_address;   // eerste vakje
static volatile uint8_t  save_bytes[2];  // rechterdeel, linkerdeel
static volatile uint8_t  save_index;     // hoeveel vakjes al geschreven

static uint8_t my_eeprom_write(uint16_t address, uint8_t data)
{
    uint8_t sreg = SREG;
    cli();
    EEAR = address;
    EEDR = data;
    EECR |= (1 << EEMPE);
    EECR |= (1 << EEPE);
    SREG = sreg;
    return 1;                    // 1 = schrijven gestart
}

static uint8_t my_eeprom_read(uint16_t address)
{
    EEAR = address;
    EECR |= (1 << EERE);
    return EEDR;
}

static uint16_t load_score(uint16_t address, uint16_t max)
{
    uint16_t low  = my_eeprom_read(address);       // rechterdeel
    uint16_t high = my_eeprom_read(address + 1);   // linkerdeel
    uint16_t score = (high << 8) | low;            // de twee delen samenvoegen

    if (score > max)             // leeg return 0
        score = 0;
    return score;
}

void make_memory(void)
{
    HIGH_SCORE_PLUNDER_EASY    = load_score(HIGH_SCORE_PLUNDER_EASY_ADDR,    HIGH_SCORE_PLUNDER_MAX);
    HIGH_SCORE_PLUNDER_NORMAL  = load_score(HIGH_SCORE_PLUNDER_NORMAL_ADDR,  HIGH_SCORE_PLUNDER_MAX);
    HIGH_SCORE_PLUNDER_HARD    = load_score(HIGH_SCORE_PLUNDER_HARD_ADDR,    HIGH_SCORE_PLUNDER_MAX);

    HIGH_SCORE_SURVIVAL_EASY   = load_score(HIGH_SCORE_SURVIVAL_EASY_ADDR,   HIGH_SCORE_SURVIVAL_MAX);
    HIGH_SCORE_SURVIVAL_NORMAL = load_score(HIGH_SCORE_SURVIVAL_NORMAL_ADDR, HIGH_SCORE_SURVIVAL_MAX);
    HIGH_SCORE_SURVIVAL_HARD   = load_score(HIGH_SCORE_SURVIVAL_HARD_ADDR,   HIGH_SCORE_SURVIVAL_MAX);

    debug_send_number32(HIGH_SCORE_SURVIVAL_NORMAL);
}

// Start het opslaan van een score
static void start_save(uint16_t address, uint16_t value)
{
    save_address  = address;
    save_bytes[0] = value & 0xFF;    // rechterdeel
    save_bytes[1] = value >> 8;      // linkerdeel
    save_index    = 0;
    EECR |= (1 << EERIE);            // EEPROM klaar interrupt aan
}

// Komt vanzelf zodra de EEPROM klaar is Schrijft 1 vakje per keer.
ISR(EE_READY_vect)
{
    my_eeprom_write(save_address + save_index, save_bytes[save_index]);
    save_index++;
    if (save_index >= 2)
        EECR &= ~(1 << EERIE);       // interrupt uit
}

void check_highscore(uint16_t score)   // aan het einde van een game
{
    switch (meteor_get_difficulty())
    {
        case METEOR_EASY:
            if (score > HIGH_SCORE_SURVIVAL_EASY)
            {
                HIGH_SCORE_SURVIVAL_EASY = score;
                start_save(HIGH_SCORE_SURVIVAL_EASY_ADDR, score);
            }
            break;

        case METEOR_MEDIUM:
            if (score > HIGH_SCORE_SURVIVAL_NORMAL)
            {
                HIGH_SCORE_SURVIVAL_NORMAL = score;
                start_save(HIGH_SCORE_SURVIVAL_NORMAL_ADDR, score);
            }
            break;

        case METEOR_HARD:
            if (score > HIGH_SCORE_SURVIVAL_HARD)
            {
                HIGH_SCORE_SURVIVAL_HARD = score;
                start_save(HIGH_SCORE_SURVIVAL_HARD_ADDR, score);
            }
            break;

        default:
            break;
    }
}