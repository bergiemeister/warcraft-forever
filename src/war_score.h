#ifndef WAR_SCORE_H
#define WAR_SCORE_H

#include <stddef.h>
#include <stdint.h>

#include "war_sim.h"

typedef struct {
    uint16_t player[4];
    uint16_t pool;
    uint16_t cap;
    uint16_t rate;
    uint8_t page;
} WarScore;

void war_score_init(WarScore *score, unsigned int scenario_id);
void war_score_tick(WarScore *score);
void war_score_apply_end_bonus(WarScore *score, int victory);
void war_score_apply_end_bonus_for(WarScore *score, int victory,
                                   uint8_t local_owner);
void war_score_award(WarScore *score, int owner, int amount);
void war_score_penalty(WarScore *score, int owner, int amount);
void war_score_on_kill(WarScore *score, int killer_owner, int victim_owner,
                       uint8_t victim_type, int killer_men, int total_men);
void war_score_compute_end_targets(const WarSim *sim, const WarScore *score,
                                   int32_t out_targets[13]);
void war_score_compute_end_targets_for(const WarSim *sim, const WarScore *score,
                                       uint8_t local_owner,
                                       int32_t out_targets[13]);
void war_score_format_number(int32_t value, char *out, size_t out_size);
const char *war_score_rank(const WarScore *score, int orc);
const char *war_score_rank_for(const WarScore *score, int orc,
                               uint8_t local_owner);

#endif
