#ifndef ICTMCB3_LEERTAAK_3_HIGH_SCORE_H
#define ICTMCB3_LEERTAAK_3_HIGH_SCORE_H

#include <stdint.h>

// opslag adres (2 vakjes per score)
#define HIGH_SCORE_PLUNDER_EASY_ADDR      0    // vakje 0 + 1
#define HIGH_SCORE_PLUNDER_NORMAL_ADDR    2    // vakje 2 + 3
#define HIGH_SCORE_PLUNDER_HARD_ADDR      4    // vakje 4 + 5

#define HIGH_SCORE_SURVIVAL_EASY_ADDR     6    // vakje 6 + 7
#define HIGH_SCORE_SURVIVAL_NORMAL_ADDR   8    // vakje 8 + 9
#define HIGH_SCORE_SURVIVAL_HARD_ADDR     10   // vakje 10 + 11

// maximale waarden
#define HIGH_SCORE_PLUNDER_MAX            999    // munten
#define HIGH_SCORE_SURVIVAL_MAX           5999   // seconden (99:59)

// de highscores
extern uint16_t HIGH_SCORE_PLUNDER_EASY;
extern uint16_t HIGH_SCORE_PLUNDER_NORMAL;
extern uint16_t HIGH_SCORE_PLUNDER_HARD;

extern uint16_t HIGH_SCORE_SURVIVAL_EASY;
extern uint16_t HIGH_SCORE_SURVIVAL_NORMAL;
extern uint16_t HIGH_SCORE_SURVIVAL_HARD;

void make_memory(void);                // 1x bij het opstarten
void high_score_task(void);            // elke ronde in de while(1)
void check_highscore(uint16_t score);

#endif //ICTMCB3_LEERTAAK_3_HIGH_SCORE_H