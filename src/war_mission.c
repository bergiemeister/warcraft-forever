#include "war_mission.h"

#define MISSION_CHECK_INTERVAL 320

static int is_town_hall(uint8_t type)
{
    return type == 0x28 || type == 0x29 || type == 0x30 || type == 0x31;
}

static int count_units(const WarSim *sim, uint8_t local_owner, int friends,
                       int *town_halls, int *workers)
{
    int count = 0;
    int i;

    if (town_halls) {
        *town_halls = 0;
    }
    if (workers) {
        *workers = 0;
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
        if (town_halls && is_town_hall(unit->type)) {
            (*town_halls)++;
        }
        if (workers && (unit->type == 2 || unit->type == 3)) {
            (*workers)++;
        }
    }
    return count;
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

    if (!mission || mission->result != WAR_MISSION_NONE) {
        return mission ? mission->result : WAR_MISSION_NONE;
    }
    friends = count_units(sim, mission->local_owner, 1, &town_halls, &workers);
    enemies = count_units(sim, mission->local_owner, 0, NULL, NULL);
    if (mission->objectives & (WAR_OBJECTIVE_ELIMINATION |
                               WAR_OBJECTIVE_DESTROY_ENEMY)) {
        if (friends == 0) {
            return WAR_MISSION_DEFEAT;
        }
        if (enemies == 0) {
            return WAR_MISSION_VICTORY;
        }
    } else if (mission->objectives & WAR_OBJECTIVE_SURVIVE) {
        if (friends >= 6 && town_halls >= 2) {
            return WAR_MISSION_VICTORY;
        }
        if (workers == 0 && mission->gold < 400) {
            return WAR_MISSION_DEFEAT;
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
