#ifndef WAR_AI_H
#define WAR_AI_H

#include "war_sim.h"

void war_ai_reset(WarSim *sim);
int war_ai_prepare_economy(WarSim *sim);
void war_ai_assign_initial_specs(WarSim *sim);
void war_ai_tick(WarSim *sim);
const char *war_ai_difficulty_name(uint8_t difficulty);

#endif
