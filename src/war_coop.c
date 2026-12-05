#include "war_coop.h"

#include <string.h>

void war_coop_init(WarCoopState *state, int is_host, int local_player)
{
    if (!state) {
        return;
    }
    memset(state, 0, sizeof(*state));
    state->initialized = 1;
    state->is_host = is_host ? 1 : 0;
    state->peer_count = 1;
    state->local_player = local_player ? local_player : 1;
    state->epoch = 1;
}

void war_coop_advance_epoch(WarCoopState *state)
{
    if (state && state->initialized) {
        state->epoch++;
    }
}

int war_coop_claim(WarCoopState *state, uint16_t unit, uint16_t owner)
{
    WarOwnership *slot;

    if (!state || !state->initialized || unit >= WAR_COOP_MAX_UNITS) {
        return 0;
    }
    if (!state->is_host && owner != (uint16_t)state->local_player) {
        return 0;
    }
    slot = &state->units[unit];
    if (slot->active && slot->owner != owner) {
        return 0;
    }
    slot->active = 1;
    slot->owner = owner;
    slot->epoch = state->epoch;
    return 1;
}

int war_coop_release(WarCoopState *state, uint16_t unit, uint32_t epoch)
{
    WarOwnership *slot;

    if (!state || !state->initialized || unit >= WAR_COOP_MAX_UNITS) {
        return 0;
    }
    slot = &state->units[unit];
    if (!slot->active || slot->epoch != epoch) {
        return 0;
    }
    slot->active = 0;
    return 1;
}

int war_coop_owner(const WarCoopState *state, uint16_t unit, uint32_t *epoch)
{
    const WarOwnership *slot;

    if (!state || !state->initialized || unit >= WAR_COOP_MAX_UNITS) {
        return -1;
    }
    slot = &state->units[unit];
    if (!slot->active) {
        return -1;
    }
    if (epoch) {
        *epoch = slot->epoch;
    }
    return (int)slot->owner;
}
