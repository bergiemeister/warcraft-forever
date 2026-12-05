#ifndef WAR_MISSION_H
#define WAR_MISSION_H

#include <stdint.h>

#include "war_sim.h"

#define WAR_MISSION_NONE 0
#define WAR_MISSION_VICTORY 1
#define WAR_MISSION_DEFEAT 2

#define WAR_OBJECTIVE_SURVIVE 0x01
#define WAR_OBJECTIVE_ESCAPE 0x04
#define WAR_OBJECTIVE_ELIMINATION 0x02
#define WAR_OBJECTIVE_DESTROY_ENEMY 0x20

typedef struct {
    uint16_t objectives;
    uint16_t objective_count;
    uint16_t gold;
    uint16_t timer;
    uint8_t result;
    uint8_t local_owner;
} WarMission;

void war_mission_init(WarMission *mission, uint16_t objectives,
                      uint16_t objective_count, uint16_t gold);
uint8_t war_mission_check(const WarMission *mission, const WarSim *sim);
uint8_t war_mission_tick(WarMission *mission, const WarSim *sim);

#endif
