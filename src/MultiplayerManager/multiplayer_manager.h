#ifndef MULTIPLAYER_MANAGER_H
#define MULTIPLAYER_MANAGER_H

#include "../GameLogic/game_logic.h"

void multiplayer_init(void);

// Elke ronde, in elk scherm: mijn toestand klaarzetten voor verzending
void multiplayer_send(const GameState *game);

// Alleen tijdens het spelen de status van de ander ontvangen
void multiplayer_receive(GameState *game);

#endif