#include "war_mission.h"

#define MISSION_CHECK_INTERVAL 32

static int is_town_hall(uint8_t type)
{
    return type == 0x28 || type == 0x29 || type == 0x30 || type == 0x31;
}

static int count_units(const WarSim *sim, uint8_t local_owner, int friends,
                       int *town_halls, int *workers, int *farms,
                       int *barracks, int *men_only, int *bld_only)
{
    int count = 0;
    int i;

    if (town_halls) {
        *town_halls = 0;
    }
    if (workers) {
        *workers = 0;
    }
    if (farms) {
        *farms = 0;
    }
    if (barracks) {
        *barracks = 0;
    }
    if (men_only) {
        *men_only = 0;
    }
    if (bld_only) {
        *bld_only = 0;
    }
    if (!sim) {
        return 0;
    }
    for (i = 0; i < sim->count; i++) {
        const WarSimUnit *unit = &sim->units[i];
        int allied;

        if (!unit->active || unit->type == 0x32 ||
            unit->type == WAR_SIM_CORPSE_TYPE || unit->owner >= 4) {
            continue;
        }
        allied = war_sim_are_allies(sim, unit->owner, local_owner);
        if (friends) {
            if (!allied) {
                continue;
            }
        } else if (allied) {
            continue;
        }
        count++;
        if (war_sim_is_building(unit)) {
            if (bld_only) {
                (*bld_only)++;
            }
        } else if (men_only) {
            (*men_only)++;
        }
        if (town_halls && is_town_hall(unit->type)) {
            (*town_halls)++;
        }
        if (workers && (unit->type == 2 || unit->type == 3)) {
            (*workers)++;
        }
        if (farms && !unit->under_construction &&
            (unit->type == 0x20 || unit->type == 0x21)) {
            (*farms)++;
        }
        if (barracks && !unit->under_construction &&
            (unit->type == 0x22 || unit->type == 0x23)) {
            (*barracks)++;
        }
    }
    return count;
}

static void check_escape_heroes(const WarSim *sim, uint8_t local_owner,
                                int *hero_alive, int *hero_escaped)
{
    int i;

    *hero_alive = 0;
    *hero_escaped = 0;
    if (!sim) {
        return;
    }
    for (i = 0; i < sim->count; i++) {
        const WarSimUnit *u = &sim->units[i];

        if (!u->active || (u->type != 0x0fu && u->type != 0x12u)) {
            continue;
        }
        if (u->owner < 4 && !war_sim_are_allies(sim, u->owner, local_owner)) {
            continue;
        }
        *hero_alive = 1;
        if (u->owner < 4 && sim->terrain_flags && u->tx >= 0 && u->tx < 64 &&
            u->ty >= 0 && u->ty < 64 &&
            (sim->terrain_flags[u->ty * 64 + u->tx] & 0x0020u) != 0) {
            *hero_escaped = 1;
        }
    }
}

void war_mission_init(WarMission *mission, uint16_t objectives,
                      uint16_t objective_count, uint16_t gold)
{
    if (!mission) {
        return;
    }
    mission->objectives = objectives;
    mission->objective_count = objective_count;
    mission->gold = gold;
    mission->timer = MISSION_CHECK_INTERVAL;
    mission->result = WAR_MISSION_NONE;
    mission->local_owner = 0;
}

uint8_t war_mission_check(const WarMission *mission, const WarSim *sim)
{
    int friends;
    int enemies;
    int town_halls = 0;
    int workers = 0;
    int farms = 0;
    int barracks = 0;
    int enemy_men = 0;
    int enemy_bld = 0;

    if (!mission || mission->result != WAR_MISSION_NONE) {
        return mission ? mission->result : WAR_MISSION_NONE;
    }
    friends = count_units(sim, mission->local_owner, 1, &town_halls, &workers,
                          &farms, &barracks, NULL, NULL);
    enemies = count_units(sim, mission->local_owner, 0, NULL, NULL, NULL, NULL,
                          &enemy_men, &enemy_bld);
    if (mission->objectives & WAR_OBJECTIVE_SURVIVE) {
        uint32_t cur_gold =
            sim ? war_sim_player_gold(sim, mission->local_owner) : mission->gold;

        if (farms >= 6 && barracks >= 1) {
            return WAR_MISSION_VICTORY;
        }
        if (friends == 0 ||
            (workers == 0 && town_halls == 0 && cur_gold < 400u)) {
            return WAR_MISSION_DEFEAT;
        }
        return WAR_MISSION_NONE;
    }
    if (mission->objectives & 0x10u) {
        if (friends == 0) {
            return WAR_MISSION_DEFEAT;
        }
        if (enemy_men == 0 && enemy_bld <= 1) {
            return WAR_MISSION_VICTORY;
        }
        return WAR_MISSION_NONE;
    }
    if (mission->objectives & WAR_OBJECTIVE_ESCAPE) {
        int hero_alive = 0;
        int hero_escaped = 0;

        check_escape_heroes(sim, mission->local_owner, &hero_alive,
                            &hero_escaped);
        if (friends == 0 || !hero_alive) {
            return WAR_MISSION_DEFEAT;
        }
        if (mission->objectives &
            (WAR_OBJECTIVE_ELIMINATION | WAR_OBJECTIVE_DESTROY_ENEMY)) {
            if (enemies == 0 && hero_escaped) {
                return WAR_MISSION_VICTORY;
            }
        } else if (hero_escaped) {
            return WAR_MISSION_VICTORY;
        }
        return WAR_MISSION_NONE;
    }
    if (mission->objectives & (WAR_OBJECTIVE_ELIMINATION |
                               WAR_OBJECTIVE_DESTROY_ENEMY)) {
        if (friends == 0) {
            return WAR_MISSION_DEFEAT;
        }
        if (enemies == 0) {
            return WAR_MISSION_VICTORY;
        }
    } else if (enemies == 0) {
        return WAR_MISSION_VICTORY;
    } else if (friends == 0) {
        return WAR_MISSION_DEFEAT;
    }
    return WAR_MISSION_NONE;
}

uint8_t war_mission_tick(WarMission *mission, const WarSim *sim)
{
    if (!mission || mission->result != WAR_MISSION_NONE) {
        return mission ? mission->result : WAR_MISSION_NONE;
    }
    if (++mission->timer < MISSION_CHECK_INTERVAL) {
        return WAR_MISSION_NONE;
    }
    mission->timer = 0;
    mission->result = war_mission_check(mission, sim);
    return mission->result;
}
