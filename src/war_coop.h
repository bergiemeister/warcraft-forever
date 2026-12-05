#ifndef WAR_COOP_H
#define WAR_COOP_H

#include <stddef.h>
#include <stdint.h>

#define WAR_COOP_MAX_UNITS 1024

typedef struct {
    uint16_t owner;
    uint32_t epoch;
    int active;
} WarOwnership;

typedef struct {
    int initialized;
    int is_host;
    int peer_count;
    int local_player;
    uint32_t epoch;
    WarOwnership units[WAR_COOP_MAX_UNITS];
} WarCoopState;

void war_coop_init(WarCoopState *state, int is_host, int local_player);
void war_coop_advance_epoch(WarCoopState *state);
int war_coop_claim(WarCoopState *state, uint16_t unit, uint16_t owner);
int war_coop_release(WarCoopState *state, uint16_t unit, uint32_t epoch);
int war_coop_owner(const WarCoopState *state, uint16_t unit, uint32_t *epoch);

#endif
