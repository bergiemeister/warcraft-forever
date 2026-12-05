#include "war_score.h"

#include "war_loc.h"

#include <stdio.h>
#include <string.h>

static const uint16_t score_cap_table[12] = {
    1800, 2600, 3400, 4200, 5000, 5400,
    6200, 7000, 9800, 11800, 11900, 30000
};

static const uint16_t score_rate_table[12] = {
    50, 50, 50, 300, 50, 50, 55, 500, 50, 50, 50, 50
};

static const uint16_t rank_thresholds[18] = {
    200, 300, 400, 800, 1600, 2400, 3200, 4000,
    4800, 5200, 5600, 6000, 6400, 6800, 7200, 9600,
    11400, 11880
};

static const char *const rank_names_human[19] = {
    "Slave", "Peasant", "Squire", "Footman", "Corporal",
    "Sergeant", "Lieutenant", "Captain", "Major", "Knight",
    "General", "Brigadier", "Marshall", "Lord", "Duke",
    "War Leader", "Demigod", "God", "Designer"
};

static const char *const rank_names_orc[19] = {
    "Slave", "Peon", "Rogue", "Grunt", "Slasher",
    "Sergeant", "Commander", "Captain", "Major", "Raider",
    "General", "Master", "Marshall", "Slayer", "Dictator",
    "War Chief", "Demigod", "God", "Designer"
};

static int score_level(unsigned int scenario_id)
{
    int level;

    if (scenario_id < 0x77u) {
        return 0;
    }
    level = (int)((scenario_id - 0x77u) / 2u);
    return level > 11 ? 11 : level;
}

static int score_value(uint8_t type)
{
    return type >= 32 ? 90 : 40;
}

void war_score_init(WarScore *score, unsigned int scenario_id)
{
    int level;
    int i;

    if (!score) {
        return;
    }
    level = score_level(scenario_id);
    for (i = 0; i < 4; i++) {
        score->player[i] = 300;
    }
    score->pool = 2500;
    score->cap = score_cap_table[level];
    score->rate = score_rate_table[level];
    score->page = 0;
}

void war_score_tick(WarScore *score)
{
    int room;
    int delta;

    if (!score) {
        return;
    }
    room = (int)score->cap - (int)score->player[0];
    if (room <= 0) {
        return;
    }
    delta = score->rate;
    if (delta > (int)score->pool) {
        delta = (int)score->pool;
    }
    if (delta > room) {
        delta = room;
    }
    if (delta > 0) {
        score->player[0] = (uint16_t)(score->player[0] + delta);
        score->pool = (uint16_t)(score->pool - delta);
    }
}

void war_score_apply_end_bonus_for(WarScore *score, int victory,
                                   uint8_t local_owner)
{
    int delta;
    int room;

    if (!score || local_owner >= 4) {
        return;
    }
    delta = (int)score->rate + (victory ? 500 : 0);
    room = (int)score->cap - (int)score->player[local_owner];
    if (room <= 0) {
        return;
    }
    if (delta > (int)score->pool) {
        delta = (int)score->pool;
    }
    if (delta > room) {
        delta = room;
    }
    if (delta > 0) {
        score->player[local_owner] = (uint16_t)(score->player[local_owner] + delta);
        score->pool = (uint16_t)(score->pool - delta);
    }
}

void war_score_apply_end_bonus(WarScore *score, int victory)
{
    war_score_apply_end_bonus_for(score, victory, 0u);
}

void war_score_award(WarScore *score, int owner, int amount)
{
    int room;

    if (!score || owner < 0 || owner > 3 || amount <= 0) {
        return;
    }
    room = (int)score->cap - (int)score->player[owner];
    if (room <= 0) {
        return;
    }
    if (amount > (int)score->pool) {
        amount = (int)score->pool;
    }
    if (amount > room) {
        amount = room;
    }
    if (amount > 0) {
        score->player[owner] = (uint16_t)(score->player[owner] + amount);
        score->pool = (uint16_t)(score->pool - amount);
    }
}

void war_score_penalty(WarScore *score, int owner, int amount)
{
    if (!score || owner < 0 || owner > 3 || amount <= 0) {
        return;
    }
    if (amount > (int)score->player[owner]) {
        amount = score->player[owner];
    }
    if (amount > 0) {
        score->player[owner] = (uint16_t)(score->player[owner] - amount);
        score->pool = (uint16_t)(score->pool + amount);
    }
}

void war_score_on_kill(WarScore *score, int killer_owner, int victim_owner,
                       uint8_t victim_type, int killer_men, int total_men)
{
    int building;
    int value;
    int delta;
    int mine;
    int others;

    if (!score || victim_owner < 0 || victim_owner > 3) {
        return;
    }
    building = victim_type >= 32;
    value = score_value(victim_type);
    if (killer_owner == victim_owner || killer_owner < 0 || killer_owner > 3) {
        delta = building ? value : value / 2;
        if (delta > (int)score->player[victim_owner]) {
            delta = score->player[victim_owner];
        }
        score->player[victim_owner] = (uint16_t)(score->player[victim_owner] - delta);
        return;
    }
    mine = killer_men < 1 ? 1 : killer_men;
    others = total_men - killer_men;
    if (others < 1) {
        others = 1;
    }
    delta = value;
    if (mine > others) {
        delta = delta * others / mine;
    }
    delta = building ? delta / 4 : delta / 8;
    if (delta > (int)score->pool) {
        delta = (int)score->pool;
    }
    if (score->player[victim_owner] + delta > score->cap) {
        delta = (int)score->cap - score->player[victim_owner];
    }
    if (delta > 0) {
        score->player[victim_owner] = (uint16_t)(score->player[victim_owner] + delta);
        score->pool = (uint16_t)(score->pool - delta);
    }
}

const char *war_score_rank_for(const WarScore *score, int orc,
                               uint8_t local_owner)
{
    int i = 0;
    char key[32];
    const char *fallback;

    if (score && local_owner < 4) {
        while (i < 18 && score->player[local_owner] > rank_thresholds[i]) {
            i++;
        }
    }
    fallback = (orc ? rank_names_orc : rank_names_human)[i];
    snprintf(key, sizeof(key), "rank.%s.%d", orc ? "orc" : "human", i);
    return war_loc_get(key, fallback);
}

const char *war_score_rank(const WarScore *score, int orc)
{
    return war_score_rank_for(score, orc, 0u);
}

void war_score_compute_end_targets_for(const WarSim *sim, const WarScore *score,
                                       uint8_t local_owner,
                                       int32_t out_targets[13])
{
    uint32_t active_men[4] = {0, 0, 0, 0};
    uint32_t active_buildings[4] = {0, 0, 0, 0};
    int i;

    if (!out_targets) {
        return;
    }
    if (local_owner >= 4) {
        local_owner = 0u;
    }
    memset(out_targets, 0, sizeof(int32_t) * 13);
    if (sim) {
        for (i = 0; i < sim->count; i++) {
            const WarSimUnit *u = &sim->units[i];

            if (!u->active || u->owner >= 4) {
                continue;
            }
            if (u->type < 32) {
                active_men[u->owner]++;
            } else if (u->type >= 0x20 && u->type <= 0x31) {
                active_buildings[u->owner]++;
            }
        }
        out_targets[1] = (int32_t)sim->dead_men[local_owner];
        out_targets[2] = (int32_t)(sim->dead_men[local_owner] +
                                   active_men[local_owner]);
        out_targets[5] = (int32_t)sim->dead_buildings[local_owner];
        out_targets[6] = (int32_t)(sim->dead_buildings[local_owner] +
                                   active_buildings[local_owner]);
        out_targets[8] = (int32_t)sim->harvested_gold[local_owner];
        out_targets[10] = (int32_t)sim->harvested_lumber[local_owner];
        for (i = 0; i < 4; i++) {
            int is_enemy = sim->lan_mode
                               ? !war_sim_are_allies(sim, local_owner, (uint8_t)i)
                               : (i != (int)local_owner);

            if (!is_enemy) {
                continue;
            }
            out_targets[0] += (int32_t)sim->dead_men[i];
            out_targets[3] += (int32_t)(sim->dead_men[i] + active_men[i]);
            out_targets[4] += (int32_t)sim->dead_buildings[i];
            out_targets[7] += (int32_t)(sim->dead_buildings[i] +
                                        active_buildings[i]);
            out_targets[9] += (int32_t)sim->harvested_gold[i];
            out_targets[11] += (int32_t)sim->harvested_lumber[i];
        }
    }
    if (score) {
        out_targets[12] = (int32_t)score->player[local_owner];
    }
}

void war_score_compute_end_targets(const WarSim *sim, const WarScore *score,
                                   int32_t out_targets[13])
{
    war_score_compute_end_targets_for(sim, score, 0u, out_targets);
}

void war_score_format_number(int32_t value, char *out, size_t out_size)
{
    char raw[32];
    size_t len;
    size_t pos = 0;
    size_t i;

    if (!out || out_size == 0) {
        return;
    }
    snprintf(raw, sizeof(raw), "%ld", (long)value);
    len = strlen(raw);
    for (i = 0; i < len && pos + 1 < out_size; i++) {
        size_t rem = len - 1 - i;

        out[pos++] = raw[i];
        if (raw[i] != '-' && rem > 0 && (rem % 3u) == 0u &&
            pos + 1 < out_size) {
            out[pos++] = ',';
        }
    }
    out[pos] = '\0';
}
