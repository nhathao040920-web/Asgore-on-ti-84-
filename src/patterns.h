#ifndef ASGORE_PATTERNS_H
#define ASGORE_PATTERNS_H

#include "types.h"

int16_t ce_sin256(uint8_t angle);
int16_t ce_cos256(uint8_t angle);
void pat_init_attack(GameState *gs, uint8_t index);
void pat_step_attack(GameState *gs);

#endif /* ASGORE_PATTERNS_H */
