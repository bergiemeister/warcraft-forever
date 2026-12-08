#include "war_sim.h"
#include "war_ai.h"

#include <string.h>

#define RNG_MULTIPLIER 0x15a4e35u
#define MOVE_STEP 1
#define WAR_ROAD_SPEED_Q10 16
#define WAR_GRID_SIDE 64
#define WAR_TILE_SIZE 16

static const uint8_t unit_footprint[52][2] = {
    {1, 1}, {1, 1}, {1, 1}, {1, 1}, {1, 1}, {1, 1}, {1, 1}, {1, 1},
    {1, 1}, {1, 1}, {1, 1}, {1, 1}, {1, 1}, {1, 1}, {1, 1}, {1, 1},
    {1, 1}, {1, 1}, {1, 1}, {1, 1}, {1, 1}, {1, 1}, {1, 1}, {1, 1},
    {1, 1}, {1, 1}, {1, 1}, {1, 1}, {1, 1}, {1, 1}, {1, 1}, {1, 1},
    {2, 2}, {2, 2}, {3, 3}, {3, 3}, {3, 3}, {3, 3}, {2, 2}, {2, 2},
    {3, 3}, {3, 3}, {3, 3}, {3, 3}, {3, 3}, {3, 2}, {2, 2}, {2, 2},
    {4, 4}, {4, 4}, {3, 3}, {1, 1}
};

static int is_gold_worker(const WarSimUnit *unit)
{
    return unit && !war_sim_is_building(unit) &&
           (unit->type == WAR_SIM_WORKER_TYPE ||
            unit->type == WAR_SIM_WORKER_TYPE_ALT);
}

static int is_gold_mine(const WarSimUnit *unit)
{
    return unit && unit->type == WAR_SIM_GOLD_MINE_TYPE;
}

static int is_gold_depot_type(uint8_t type)
{
    return type == WAR_SIM_TOWN_HALL_TYPE ||
           type == WAR_SIM_TOWN_HALL_TYPE_ALT ||
           type == WAR_SIM_DEPOT_TYPE_A || type == WAR_SIM_DEPOT_TYPE_B;
}

static int is_lumber_depot_type(uint8_t type)
{
    return is_gold_depot_type(type) || type == 0x2au || type == 0x2bu;
}

static int is_gold_depot(const WarSimUnit *unit)
{
    return unit && is_gold_depot_type(unit->type);
}

static int is_depot_for_carry(const WarSimUnit *unit, uint8_t carry_kind)
{
    if (!unit || !unit->active || unit->under_construction) {
        return 0;
    }
    if (carry_kind == WAR_HARVEST_LUMBER) {
        return is_lumber_depot_type(unit->type);
    }
    return is_gold_depot_type(unit->type);
}

int war_sim_is_caster(uint8_t type)
{
    return type == 0x0a || type == 0x0b || type == 0x0c || type == 0x0d;
}

uint8_t war_sim_unit_range(uint8_t type)
{
    switch (type) {
    case 4:
    case 5:
        return 8;
    case 8:
    case 9:
        return 4;
    case 0x0a:
    case 0x0b:
        return 4;
    case 0x0c:
    case 0x0d:
    case 0x18:
        return 3;
    default:
        return 1;
    }
}

uint16_t war_sim_unit_damage(const WarSim *sim, const WarSimUnit *unit)
{
    uint16_t base = 5;

    if (!unit) {
        return 0;
    }
    switch (unit->type) {
    case 0:
    case 1:
        base = 9;
        break;
    case 2:
    case 3:
        base = 3;
        break;
    case 4:
    case 5:
        base = 80;
        break;
    case 6:
    case 7:
        base = 12;
        break;
    case 8:
    case 9:
        base = 4;
        break;
    case 0x0a:
    case 0x0b:
    case 0x0c:
    case 0x0d:
        base = 6;
        break;
    case 0x0e:
    case 0x0f:
    case 0x10:
    case 0x11:
    case 0x12:
        base = 14;
        break;
    case 0x15:
        base = 5;
        break;
    case 0x18:
        base = 25;
        break;
    case 0x1a:
        base = 8;
        break;
    case 0x1c:
        base = 6;
        break;
    case 0x1f:
        base = 35;
        break;
    default:
        base = 2;
        break;
    }
    if (sim && unit->owner < 5) {
        if (unit->type == 8 || unit->type == 9) {
            base = (uint16_t)(base + sim->upgrades[unit->owner][0] * 2u);
        } else if (!war_sim_is_caster(unit->type) && unit->type < 0x20) {
            base = (uint16_t)(base + sim->upgrades[unit->owner][1] * 2u);
        }
    }
    return base;
}

static uint8_t unit_base_armor(uint8_t type)
{
    switch (type) {
    case 0:
    case 1:
        return 2;
    case 6:
    case 7:
        return 4;
    case 0x0e:
    case 0x0f:
    case 0x10:
    case 0x11:
    case 0x12:
        return 4;
    case 0x1f:
        return 3;
    default:
        return 0;
    }
}

static uint8_t unit_attack_cooldown_ticks(uint8_t type)
{
    if (type == 4 || type == 5) {
        return 96;
    }
    if (war_sim_unit_range(type) > 1) {
        return 40;
    }
    return 32;
}

uint8_t war_sim_spell_mana_cost(uint8_t spell_id)
{
    switch (spell_id) {
    case 0x11:
        return 3;
    case 0x12:
        return 50;
    case 0x13:
        return 125;
    case 0x14:
        return 70;
    case 0x15:
        return 125;
    case 0x16:
        return 60;
    case 0x17:
        return 200;
    case 0x18:
        return 60;
    case 0x19:
        return 150;
    case 0x1a:
        return 100;
    case 0x1b:
        return 50;
    default:
        return 255;
    }
}

uint8_t war_sim_spell_research_row(uint8_t spell_id)
{
    switch (spell_id) {
    case 0x11:
    case 0x14:
        return 6;
    case 0x12:
        return 7;
    case 0x13:
    case 0x15:
        return 8;
    case 0x16:
    case 0x18:
        return 3;
    case 0x1a:
    case 0x1b:
        return 4;
    case 0x17:
    case 0x19:
        return 5;
    default:
        return 255;
    }
}

int war_sim_spell_is_targeted(uint8_t spell_id)
{
    return spell_id == 0x11 || spell_id == 0x12 || spell_id == 0x13 ||
           spell_id == 0x14 || spell_id == 0x15 || spell_id == 0x1a ||
           spell_id == 0x1b;
}

int war_sim_spell_targets_unit(uint8_t spell_id)
{
    return spell_id == 0x11 || spell_id == 0x13 || spell_id == 0x15;
}

int war_sim_can_cast_spell(const WarSim *sim, const WarSimUnit *unit,
                           uint8_t spell_id)
{
    uint8_t row;

    if (!sim || !unit || !unit->active || !war_sim_is_caster(unit->type) ||
        unit->owner >= 5) {
        return 0;
    }
    row = war_sim_spell_research_row(spell_id);
    if (row >= 10) {
        return 0;
    }
    return sim->upgrades[unit->owner][row] > 0;
}

void war_sim_init(WarSim *sim, uint32_t seed)
{
    int i;

    if (!sim) {
        return;
    }
    memset(sim, 0, sizeof(*sim));
    sim->rng_state = seed ? seed : 1u;
    sim->ai_player_mask = 0x0eu;
    sim->ai_difficulty = WAR_AI_CLASSIC;
    for (i = 0; i < 4; i++) {
        sim->ai_difficulties[i] = WAR_AI_CLASSIC;
    }
    sim->gameplay_new = 1;
    for (i = 0; i < 5; i++) {
        sim->team[i] = (uint8_t)i;
    }
    war_ai_reset(sim);
}

int war_sim_are_allies(const WarSim *sim, uint8_t owner_a, uint8_t owner_b)
{
    if (owner_a == owner_b) {
        return 1;
    }
    if (!sim || owner_a >= 4 || owner_b >= 4) {
        return 0;
    }
    return sim->team[owner_a] == sim->team[owner_b];
}

void war_sim_set_ai_enabled(WarSim *sim, int enabled)
{
    if (!sim) {
        return;
    }
    sim->ai_enabled = enabled ? 1 : 0;
    sim->spawn_corpses = enabled ? 1 : 0;
    if (sim->ai_enabled) {
        war_ai_reset(sim);
    }
}

void war_sim_set_difficulty(WarSim *sim, uint8_t difficulty)
{
    uint16_t wave_cap;
    uint16_t macro_cap;
    int i;

    if (!sim) {
        return;
    }
    if (difficulty > WAR_AI_HARD) {
        difficulty = WAR_AI_CLASSIC;
    }
    sim->ai_difficulty = difficulty;
    wave_cap = difficulty == WAR_AI_EASY
                   ? 3600u
                   : (difficulty == WAR_AI_MEDIUM
                          ? 1440u
                          : (difficulty == WAR_AI_HARD ? 960u : 1800u));
    macro_cap = difficulty == WAR_AI_EASY
                    ? 360u
                    : (difficulty == WAR_AI_MEDIUM
                           ? 140u
                           : (difficulty == WAR_AI_HARD ? 80u : 180u));
    if (sim->ai_wave_timer == 0 || sim->ai_wave_timer > wave_cap) {
        sim->ai_wave_timer = wave_cap;
    }
    if (sim->ai_macro_timer == 0 || sim->ai_macro_timer > macro_cap) {
        sim->ai_macro_timer = macro_cap;
    }
    for (i = 0; i < 4; i++) {
        sim->ai_difficulties[i] = difficulty;
        if (sim->ai_wave_timers[i] == 0 || sim->ai_wave_timers[i] > wave_cap) {
            sim->ai_wave_timers[i] = wave_cap;
        }
        if (sim->ai_macro_timers[i] == 0 ||
            sim->ai_macro_timers[i] > macro_cap) {
            sim->ai_macro_timers[i] = macro_cap;
        }
    }
}

void war_sim_set_owner_difficulty(WarSim *sim, uint8_t owner, uint8_t difficulty)
{
    uint16_t wave_cap;
    uint16_t macro_cap;

    if (!sim || owner >= 4) {
        return;
    }
    if (difficulty > WAR_AI_HARD) {
        difficulty = WAR_AI_CLASSIC;
    }
    sim->ai_difficulties[owner] = difficulty;
    wave_cap = difficulty == WAR_AI_EASY
                   ? 3600u
                   : (difficulty == WAR_AI_MEDIUM
                          ? 1440u
                          : (difficulty == WAR_AI_HARD ? 960u : 1800u));
    macro_cap = difficulty == WAR_AI_EASY
                    ? 360u
                    : (difficulty == WAR_AI_MEDIUM
                           ? 140u
                           : (difficulty == WAR_AI_HARD ? 80u : 180u));
    if (sim->ai_wave_timers[owner] == 0 ||
        sim->ai_wave_timers[owner] > wave_cap) {
        sim->ai_wave_timers[owner] = wave_cap;
    }
    if (sim->ai_macro_timers[owner] == 0 ||
        sim->ai_macro_timers[owner] > macro_cap) {
        sim->ai_macro_timers[owner] = macro_cap;
    }
}

uint8_t war_sim_ai_difficulty(const WarSim *sim, uint8_t owner)
{
    if (!sim) {
        return WAR_AI_CLASSIC;
    }
    if (owner < 4 && sim->ai_difficulties[owner] <= WAR_AI_HARD) {
        return sim->ai_difficulties[owner];
    }
    return sim->ai_difficulty;
}

void war_sim_set_pop_limit(WarSim *sim, uint16_t pop_limit)
{
    if (!sim) {
        return;
    }
    sim->pop_limit = pop_limit;
}

void war_sim_set_gameplay_new(WarSim *sim, int gameplay_new)
{
    if (!sim) {
        return;
    }
    sim->gameplay_new = gameplay_new ? 1 : 0;
}

void war_sim_set_mission_objectives(WarSim *sim, uint16_t objectives)
{
    if (!sim) {
        return;
    }
    sim->mission_objectives = objectives;
}

static void nearest_footprint_tile(const WarSimUnit *target, int from_x,
                                   int from_y, int *out_x, int *out_y);
static int tile_distance_chebyshev(int x0, int y0, int x1, int y1);

static void recompute_player_income(WarSim *sim)
{
    int owner;
    int i;

    if (!sim) {
        return;
    }
    for (owner = 0; owner < 5; owner++) {
        uint32_t g_rate = 0;
        uint32_t l_rate = 0;

        for (i = 0; i < sim->count; i++) {
            const WarSimUnit *u = &sim->units[i];

            if (!u->active) {
                continue;
            }
            if (is_gold_mine(u) && u->gold > 0) {
                int assigned = 0;
                int optimal = 0;

                if (war_sim_mine_worker_stats(sim, i, (uint8_t)owner,
                                              &assigned, &optimal) &&
                    assigned > 0 && optimal > 0) {
                    int eff = assigned < optimal ? assigned : optimal;
                    uint32_t cycle = (uint32_t)(WAR_SIM_HARVEST_TICKS * optimal);

                    g_rate += (uint32_t)((eff * WAR_SIM_GOLD_LOAD * 2000u +
                                          cycle / 2u) /
                                         cycle);
                }
            } else if (u->owner == (uint8_t)owner && is_gold_worker(u) &&
                       (u->order == WAR_ORDER_HARVEST ||
                        u->order == WAR_ORDER_RETURN) &&
                       (u->harvest_flags & WAR_HARVEST_LUMBER) != 0) {
                int best_dist = 0x7fffffff;
                int j;

                for (j = 0; j < sim->count; j++) {
                    const WarSimUnit *dep = &sim->units[j];
                    int cx;
                    int cy;
                    int d;

                    if (dep->owner != (uint8_t)owner ||
                        !is_depot_for_carry(dep, WAR_HARVEST_LUMBER)) {
                        continue;
                    }
                    nearest_footprint_tile(dep, u->harvest_x, u->harvest_y,
                                           &cx, &cy);
                    d = tile_distance_chebyshev(u->harvest_x, u->harvest_y,
                                                cx, cy);
                    if (d < best_dist) {
                        best_dist = d;
                    }
                }
                if (best_dist != 0x7fffffff) {
                    uint32_t cycle =
                        (uint32_t)(WAR_SIM_CHOP_TICKS + 32 * best_dist);

                    l_rate += (uint32_t)((WAR_SIM_LUMBER_LOAD * 2000u +
                                          cycle / 2u) /
                                         cycle);
                }
            }
        }
        sim->income_gold_per_min[owner] = g_rate;
        sim->income_lumber_per_min[owner] = l_rate;
    }
}

void war_sim_player_income_per_min(const WarSim *sim, uint8_t owner,
                                   uint32_t *out_gold, uint32_t *out_lumber)
{
    uint32_t g = 0;
    uint32_t l = 0;

    if (sim && owner < 5) {
        g = sim->income_gold_per_min[owner];
        l = sim->income_lumber_per_min[owner];
    }
    if (out_gold) {
        *out_gold = g;
    }
    if (out_lumber) {
        *out_lumber = l;
    }
}

double war_sim_speed_hz(int speed)
{
    if (speed < WAR_SIM_SPEED_MIN) {
        speed = WAR_SIM_SPEED_MIN;
    } else if (speed > WAR_SIM_SPEED_MAX) {
        speed = WAR_SIM_SPEED_MAX;
    }
    if (speed <= WAR_SIM_SPEED_DEFAULT) {
        return WAR_SIM_TICK_HZ_CLASSIC *
               ((double)speed / (double)WAR_SIM_SPEED_DEFAULT);
    }
    return WAR_SIM_TICK_HZ_CLASSIC *
           (1.0 + 2.0 * (double)(speed - WAR_SIM_SPEED_DEFAULT) /
                      (double)(WAR_SIM_SPEED_MAX - WAR_SIM_SPEED_DEFAULT));
}

void war_sim_bind_terrain(WarSim *sim, WarTerrain *terrain)
{
    if (!sim) {
        return;
    }
    sim->terrain = terrain;
    sim->terrain_flags = terrain ? terrain->flags : NULL;
}

static void update_sim_explored(WarSim *sim)
{
    int i;

    if (!sim) {
        return;
    }
    for (i = 0; i < sim->count; i++) {
        const WarSimUnit *u = &sim->units[i];
        uint8_t bit;
        int rad;
        int dy;
        int dx;

        if (!u->active || u->owner >= 4 || u->type == WAR_SIM_CORPSE_TYPE ||
            u->under_construction) {
            continue;
        }
        bit = (uint8_t)(1u << u->owner);
        rad = (u->type == 8 || u->type == 9 || war_sim_is_building(u)) ? 4 : 3;
        for (dy = -rad; dy <= rad; dy++) {
            int ty = u->ty + dy;

            if (ty < 0 || ty >= WAR_GRID_SIDE) {
                continue;
            }
            for (dx = -rad; dx <= rad; dx++) {
                int tx = u->tx + dx;

                if (tx < 0 || tx >= WAR_GRID_SIDE ||
                    dx * dx + dy * dy > rad * rad + 1) {
                    continue;
                }
                sim->explored[ty * WAR_MAP_SIZE + tx] |= bit;
            }
        }
    }
}

int war_sim_road_line_tiles(int x0, int y0, int x1, int y1,
                            int16_t out_x[128], int16_t out_y[128])
{
    int count = 0;
    int dx;
    int dy;
    int adx;
    int ady;
    int sx;
    int sy;
    int cx;
    int cy;

    if (!out_x || !out_y) {
        return 0;
    }
    if (x0 < 0) {
        x0 = 0;
    } else if (x0 >= WAR_GRID_SIDE) {
        x0 = WAR_GRID_SIDE - 1;
    }
    if (y0 < 0) {
        y0 = 0;
    } else if (y0 >= WAR_GRID_SIDE) {
        y0 = WAR_GRID_SIDE - 1;
    }
    if (x1 < 0) {
        x1 = 0;
    } else if (x1 >= WAR_GRID_SIDE) {
        x1 = WAR_GRID_SIDE - 1;
    }
    if (y1 < 0) {
        y1 = 0;
    } else if (y1 >= WAR_GRID_SIDE) {
        y1 = WAR_GRID_SIDE - 1;
    }
    dx = x1 - x0;
    dy = y1 - y0;
    adx = dx < 0 ? -dx : dx;
    ady = dy < 0 ? -dy : dy;
    sx = dx > 0 ? 1 : -1;
    sy = dy > 0 ? 1 : -1;
    cx = x0;
    cy = y0;
    out_x[count] = (int16_t)cx;
    out_y[count] = (int16_t)cy;
    count++;
    if (adx >= ady) {
        while (cx != x1 && count < 128) {
            cx += sx;
            out_x[count] = (int16_t)cx;
            out_y[count] = (int16_t)cy;
            count++;
        }
        while (cy != y1 && count < 128) {
            cy += sy;
            out_x[count] = (int16_t)cx;
            out_y[count] = (int16_t)cy;
            count++;
        }
    } else {
        while (cy != y1 && count < 128) {
            cy += sy;
            out_x[count] = (int16_t)cx;
            out_y[count] = (int16_t)cy;
            count++;
        }
        while (cx != x1 && count < 128) {
            cx += sx;
            out_x[count] = (int16_t)cx;
            out_y[count] = (int16_t)cy;
            count++;
        }
    }
    return count;
}

int war_sim_load_units(WarSim *sim, const WarScenarioUnits *scenario)
{
    int i;

    if (!sim || !scenario) {
        return 0;
    }
    sim->count = 0;
    memset(sim->explored, 0, sizeof(sim->explored));
    for (i = 0; i < scenario->count && i < WAR_SIM_MAX_UNITS; i++) {
        const WarUnit *src = &scenario->units[i];
        WarSimUnit *dst = &sim->units[i];

        memset(dst, 0, sizeof(*dst));
        dst->px = (int32_t)src->px;
        dst->py = (int32_t)src->py;
        dst->tx = (int16_t)(src->px / 16);
        dst->ty = (int16_t)(src->py / 16);
        dst->dest_x = dst->tx;
        dst->dest_y = dst->ty;
        dst->prev_tile_x = dst->tx;
        dst->prev_tile_y = dst->ty;
        dst->type = (uint8_t)src->type;
        dst->owner = (uint8_t)src->owner;
        dst->hp = war_sim_unit_max_hp((uint8_t)src->type);
        dst->mana = war_sim_is_caster(dst->type) ? 100u : 0u;
        dst->gold = src->gold;
        dst->active = 1;
        dst->under_construction = 0;
        sim->count++;
    }
    update_sim_explored(sim);
    return sim->count;
}

int32_t war_sim_random(WarSim *sim, int id)
{
    (void)id;
    if (!sim) {
        return 0;
    }
    sim->rng_state = sim->rng_state * RNG_MULTIPLIER + 1u;
    return (int32_t)((sim->rng_state >> 16) & 0x7fffu);
}

uint16_t war_sim_sync_id(const WarSim *sim)
{
    uint32_t folded;
    uint16_t id;

    if (!sim) {
        return 1;
    }
    folded = (sim->rng_state >> 16) ^ sim->rng_state;
    id = (uint16_t)folded;
    return id ? id : 1;
}

uint32_t war_sim_player_gold(const WarSim *sim, uint8_t owner)
{
    uint32_t gold = 0;
    int i;

    if (!sim) {
        return 0;
    }
    if (owner < 5) {
        gold = sim->gold[owner];
    }
    for (i = 0; i < sim->count; i++) {
        const WarSimUnit *unit = &sim->units[i];
        if (unit->active && is_gold_depot(unit) && unit->owner == owner) {
            gold += unit->gold;
        }
    }
    return gold;
}

int war_sim_add_player_gold(WarSim *sim, uint8_t owner, uint32_t amount)
{
    if (!sim || owner >= 5) {
        return 0;
    }
    sim->gold[owner] += amount;
    return 1;
}

uint32_t war_sim_player_lumber(const WarSim *sim, uint8_t owner)
{
    if (!sim || owner >= 5) {
        return 0;
    }
    return sim->lumber[owner];
}

uint16_t war_sim_unit_max_hp(uint8_t type)
{
    static const uint16_t unit_max_hp[52] = {
        60, 60, 40, 40, 120, 120, 90, 90, 60, 60, 40, 40, 40, 40, 150, 50,
        40, 30, 30, 60, 250, 30, 150, 200, 30, 40, 40, 30, 300, 250,
        250, 250, 400, 400, 800, 800, 700, 700, 900, 900, 2500, 2500,
        600, 600, 500, 500, 800, 800, 5000, 5000, 0, 255
    };

    if (type >= 52) {
        return 500;
    }
    return unit_max_hp[type];
}

uint32_t war_sim_gold_cost(uint8_t type)
{
    static const uint16_t score_value[54] = {
        40, 40, 40, 40, 90, 90, 85, 85, 45, 45, 90, 90, 70, 70, 250, 250,
        250, 250, 250, 90, 0, 20, 20, 150, 20, 50, 10, 40, 200, 0, 0, 200,
        50, 50, 60, 60, 80, 80, 140, 140, 40, 40, 60, 60, 100, 100, 90, 90,
        250, 250, 0, 0, 5, 10
    };

    if (type >= 54) {
        return 0;
    }
    return (uint32_t)score_value[type] * 10u;
}

uint32_t war_sim_research_gold_cost(const WarSim *sim, uint8_t owner,
                                    uint8_t row)
{
    static const uint16_t spell_costs[6] = {
        750, 1500, 3000, 750, 1500, 3000
    };
    uint8_t level;

    if (!sim || owner >= 5 || row >= 10) {
        return 0;
    }
    level = sim->upgrades[owner][row];
    if (row >= 3 && row <= 8) {
        return level == 0 ? spell_costs[row - 3] : 0;
    }
    if (level == 0) {
        return 750;
    }
    if (level == 1) {
        return 1500;
    }
    return 0;
}

static uint8_t research_duration(uint8_t row)
{
    static const uint8_t research_time[10] = {
        140, 120, 140, 140, 140, 140, 120, 120, 120, 120
    };

    return row < 10 ? research_time[row] : 120;
}

static uint8_t unit_train_duration(uint8_t type)
{
    static const uint8_t unit_train_time[14] = {
        60, 60, WAR_TRAIN_WORKER_TICKS, WAR_TRAIN_WORKER_TICKS,
        100, 100, 80, 80, 70, 70, 90, 90, 80, 80
    };

    if (type < 14) {
        return unit_train_time[type];
    }
    return 80;
}

int war_sim_has_building(const WarSim *sim, uint8_t owner, uint8_t type_a,
                         uint8_t type_b)
{
    int i;

    if (!sim) {
        return 0;
    }
    for (i = 0; i < sim->count; i++) {
        const WarSimUnit *unit = &sim->units[i];

        if (unit->active && !unit->under_construction &&
            unit->owner == owner &&
            (unit->type == type_a || unit->type == type_b)) {
            return 1;
        }
    }
    return 0;
}

int war_sim_player_raw_food(const WarSim *sim, uint8_t owner)
{
    int food = 0;
    int i;

    if (!sim) {
        return 0;
    }
    for (i = 0; i < sim->count; i++) {
        const WarSimUnit *unit = &sim->units[i];

        if (!unit->active || unit->under_construction || unit->owner != owner) {
            continue;
        }
        if (unit->type == 0x20 || unit->type == 0x21) {
            food += 4;
        } else if (is_gold_depot(unit)) {
            food += 1;
        }
    }
    return food;
}

int war_sim_player_food(const WarSim *sim, uint8_t owner)
{
    int food = war_sim_player_raw_food(sim, owner);

    if (sim && sim->pop_limit > 0 && food > (int)sim->pop_limit) {
        food = (int)sim->pop_limit;
    }
    return food;
}

static void build_blocked(const WarSim *sim,
                          unsigned char blocked[WAR_GRID_SIDE][WAR_GRID_SIDE]);
static int next_path_step_cost_ex(
    const unsigned char blocked[WAR_GRID_SIDE][WAR_GRID_SIDE],
    const uint8_t unit_penalty[WAR_GRID_SIDE][WAR_GRID_SIDE],
    const uint16_t *terrain_flags, int prefer_roads, int start_x, int start_y,
    int goal_x, int goal_y, int *next_x, int *next_y, int *out_reached);

int war_sim_mine_worker_stats(const WarSim *sim, int mine_index, uint8_t owner,
                              int *out_assigned, int *out_optimal)
{
    const WarSimUnit *mine;
    uint16_t mine_ref;
    int assigned = 0;
    int best_dist = 0x7fffffff;
    int best_cx = -1;
    int best_cy = -1;
    int ex;
    int ey;
    int i;

    if (out_assigned) {
        *out_assigned = 0;
    }
    if (out_optimal) {
        *out_optimal = 0;
    }
    if (!sim || mine_index < 0 || mine_index >= sim->count) {
        return 0;
    }
    mine = &sim->units[mine_index];
    if (!mine->active || !is_gold_mine(mine)) {
        return 0;
    }
    mine_ref = (uint16_t)(mine_index + 1);
    ex = mine->tx + 1;
    ey = mine->ty + 2;
    for (i = 0; i < sim->count; i++) {
        const WarSimUnit *u = &sim->units[i];

        if (!u->active) {
            continue;
        }
        if (u->owner == owner && is_gold_worker(u) &&
            (u->order == WAR_ORDER_HARVEST || u->order == WAR_ORDER_RETURN) &&
            (u->harvest_flags & WAR_HARVEST_GOLD) != 0 &&
            u->target_ref == mine_ref) {
            assigned++;
        }
        if (u->owner == owner && !u->under_construction && is_gold_depot(u)) {
            int cx;
            int cy;
            int d;

            nearest_footprint_tile(u, ex, ey, &cx, &cy);
            d = tile_distance_chebyshev(ex, ey, cx, cy);
            if (d < best_dist) {
                best_dist = d;
                best_cx = cx;
                best_cy = cy;
            }
        }
    }
    if (out_assigned) {
        *out_assigned = assigned;
    }
    if (out_optimal) {
        if (best_dist == 0x7fffffff || best_cx < 0 || best_cy < 0) {
            *out_optimal = 0;
        } else if (best_dist == 0) {
            *out_optimal = 1;
        } else {
            unsigned char blk[WAR_GRID_SIDE][WAR_GRID_SIDE];
            int px = ex;
            int py = (ey + 1 < WAR_GRID_SIDE) ? (ey + 1) : ey;
            int total_steps = 0;
            int road_steps = 0;

            build_blocked(sim, blk);
            if (px >= 0 && py >= 0 && px < WAR_GRID_SIDE &&
                py < WAR_GRID_SIDE && blk[py][px]) {
                px = ex;
                py = ey;
            }
            if (px >= 0 && py >= 0 && px < WAR_GRID_SIDE &&
                py < WAR_GRID_SIDE) {
                blk[py][px] = 0;
            }
            if (best_cx >= 0 && best_cy >= 0 && best_cx < WAR_GRID_SIDE &&
                best_cy < WAR_GRID_SIDE) {
                blk[best_cy][best_cx] = 0;
            }
            while ((px != best_cx || py != best_cy) && total_steps < 128) {
                int nx = px;
                int ny = py;

                if (!next_path_step_cost_ex(blk, NULL, sim->terrain_flags, 1,
                                            px, py, best_cx, best_cy, &nx, &ny,
                                            NULL) ||
                    (nx == px && ny == py)) {
                    break;
                }
                if (sim->terrain_flags && nx >= 0 && ny >= 0 &&
                    nx < WAR_MAP_SIZE && ny < WAR_MAP_SIZE &&
                    (sim->terrain_flags[ny * WAR_MAP_SIZE + nx] & 0x0003u) !=
                        0) {
                    road_steps++;
                }
                px = nx;
                py = ny;
                total_steps++;
            }
            {
                int off_steps = total_steps - road_steps;
                int one_way_ticks =
                    (total_steps > 0)
                        ? ((road_steps * 16 * 10 + WAR_ROAD_SPEED_Q10 / 2) /
                               WAR_ROAD_SPEED_Q10 +
                           off_steps * 16)
                        : (best_dist * 16);
                int round_trip_ticks = one_way_ticks * 2;

                *out_optimal =
                    (round_trip_ticks + WAR_SIM_HARVEST_TICKS / 2) /
                        WAR_SIM_HARVEST_TICKS +
                    1;
            }
        }
    }
    return 1;
}

int war_sim_player_used_food(const WarSim *sim, uint8_t owner)
{
    int used = 0;
    int i;

    if (!sim) {
        return 0;
    }
    for (i = 0; i < sim->count; i++) {
        const WarSimUnit *unit = &sim->units[i];

        if (!unit->active || unit->owner != owner) {
            continue;
        }
        if (!war_sim_is_building(unit) && unit->type < 0x13 &&
            unit->type != WAR_SIM_CORPSE_TYPE) {
            used++;
        } else if (war_sim_is_building(unit)) {
            int q;

            if (unit->train_queued) {
                used++;
            }
            for (q = 0; q < (int)unit->train_queue_count; q++) {
                if (unit->train_queue[q].kind == 0) {
                    used++;
                }
            }
        }
    }
    return used;
}

int war_sim_can_train_type(const WarSim *sim, uint8_t owner, uint8_t type)
{
    if (!sim) {
        return 0;
    }
    if (type < 32 && (sim->disabled_train_mask & (1u << type)) != 0) {
        return 0;
    }
    switch (type) {
    case 8:
    case 9:
        return war_sim_has_building(sim, owner, 0x2a, 0x2b);
    case 6:
    case 7:
        return war_sim_has_building(sim, owner, 0x2c, 0x2d);
    case 4:
    case 5:
        return war_sim_has_building(sim, owner, 0x2a, 0x2b) &&
               war_sim_has_building(sim, owner, 0x2e, 0x2f);
    default:
        return type < 0x20;
    }
}

int war_sim_can_build_type(const WarSim *sim, uint8_t owner, uint8_t type)
{
    if (!sim) {
        return 0;
    }
    switch (type) {
    case 0x24:
    case 0x25:
    case 0x2c:
    case 0x2d:
    case 0x2e:
    case 0x2f:
        return war_sim_has_building(sim, owner, 0x2a, 0x2b);
    case 0x26:
    case 0x27:
        return war_sim_has_building(sim, owner, 0x2e, 0x2f);
    case 0x28:
    case 0x29:
        return !war_sim_has_building(sim, owner, 0x28, 0x29) &&
               !war_sim_has_building(sim, owner, 0x30, 0x31);
    case 0x20:
    case 0x21:
    case 0x22:
    case 0x23:
    case 0x2a:
    case 0x2b:
    case WAR_SIM_ROAD_TYPE:
    case WAR_SIM_WALL_TYPE:
        return 1;
    default:
        return 0;
    }
}

uint32_t war_sim_lumber_cost(uint8_t type)
{
    static const uint8_t unit_lumber_cost[52] = {
        0, 0, 0, 0, 20, 20, 0, 0, 5, 5, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        30, 30, 50, 50, 50, 50, 30, 30, 40, 40, 50, 50, 40, 40, 40, 40,
        200, 200, 10, 0
    };

    if (type >= 52) {
        return 0;
    }
    return (uint32_t)unit_lumber_cost[type] * 10u;
}

static void select_units(WarSim *sim, const uint16_t *indices, int count)
{
    int i;

    for (i = 0; i < sim->count; i++) {
        sim->units[i].selected = 0;
    }
    sim->selected_count = 0;
    if (!indices || count < 0) {
        return;
    }
    for (i = 0; i < count && i < WAR_SIM_MAX_SELECTED; i++) {
        if (indices[i] >= WAR_SIM_MAX_UNITS || !sim->units[indices[i]].active) {
            continue;
        }
        sim->units[indices[i]].selected = 1;
        sim->selected[sim->selected_count++] = indices[i];
    }
}

int war_sim_coop_unit_role(const WarSimUnit *unit)
{
    if (!unit) {
        return WAR_COOP_ROLE_MELEE;
    }
    if (war_sim_is_building(unit)) {
        return WAR_COOP_ROLE_BUILDINGS;
    }
    if (unit->type == WAR_SIM_WORKER_TYPE ||
        unit->type == WAR_SIM_WORKER_TYPE_ALT) {
        return WAR_COOP_ROLE_WORKERS;
    }
    if (unit->type == 4 || unit->type == 5 ||
        unit->type == 8 || unit->type == 9) {
        return WAR_COOP_ROLE_RANGED;
    }
    if (war_sim_is_caster(unit->type) ||
        unit->type == 0x0eu || unit->type == 0x14u ||
        unit->type == 0x15u || unit->type == 0x18u ||
        unit->type == 0x19u || unit->type == 0x1au) {
        return WAR_COOP_ROLE_CASTERS;
    }
    return WAR_COOP_ROLE_MELEE;
}

int war_sim_coop_seat_can_control(const WarSim *sim, uint8_t seat,
                                  const WarSimUnit *unit)
{
    uint8_t perm;
    int role;

    if (!unit || !unit->active) {
        return 0;
    }
    if (!sim || !sim->coop_mode) {
        return sim ? (unit->owner == (seat & 3u)) : (unit->owner == 0);
    }
    if (unit->owner != 0) {
        return 0;
    }
    seat &= 3u;
    role = war_sim_coop_unit_role(unit);
    if (role < 0 || role >= WAR_COOP_ROLE_COUNT) {
        return 1;
    }
    perm = sim->coop_unit_roles[role];
    if (perm == WAR_COOP_PERM_P1) {
        return seat == 0;
    }
    if (perm == WAR_COOP_PERM_P2) {
        return seat == 1;
    }
    return 1;
}

void war_sim_set_coop_roles(WarSim *sim,
                            const uint8_t roles[WAR_COOP_ROLE_COUNT])
{
    int i;
    int s;

    if (!sim || !roles) {
        return;
    }
    for (i = 0; i < WAR_COOP_ROLE_COUNT; i++) {
        uint8_t v = roles[i];

        sim->coop_unit_roles[i] = v > WAR_COOP_PERM_P2 ? WAR_COOP_PERM_BOTH : v;
    }
    if (!sim->coop_mode) {
        return;
    }
    for (s = 0; s < 4; s++) {
        int out_n = 0;
        uint8_t bit = (uint8_t)(1u << s);

        for (i = 0; i < sim->coop_selected_count[s]; i++) {
            uint16_t idx = sim->coop_selected[s][i];

            if (idx < (uint16_t)sim->count &&
                war_sim_coop_seat_can_control(sim, (uint8_t)s,
                                              &sim->units[idx])) {
                sim->coop_selected[s][out_n++] = idx;
            } else if (idx < (uint16_t)sim->count) {
                sim->units[idx].coop_selected_mask &= (uint8_t)~bit;
            }
        }
        sim->coop_selected_count[s] = out_n;
    }
    {
        int out_n = 0;

        for (i = 0; i < sim->selected_count; i++) {
            uint16_t idx = sim->selected[i];

            if (idx < (uint16_t)sim->count &&
                war_sim_coop_seat_can_control(sim, sim->local_seat,
                                              &sim->units[idx])) {
                sim->selected[out_n++] = idx;
            } else if (idx < (uint16_t)sim->count) {
                sim->units[idx].selected = 0;
            }
        }
        sim->selected_count = out_n;
    }
}

void war_sim_select_for(WarSim *sim, uint8_t seat, const uint16_t *indices,
                        int count)
{
    uint8_t bit;
    int i;

    if (!sim) {
        return;
    }
    if (seat >= 4u) {
        seat = 0;
    }
    bit = (uint8_t)(1u << seat);
    for (i = 0; i < sim->count; i++) {
        sim->units[i].coop_selected_mask &= (uint8_t)~bit;
    }
    sim->coop_selected_count[seat] = 0;
    if (indices && count > 0) {
        for (i = 0; i < count && i < WAR_SIM_MAX_SELECTED; i++) {
            if (indices[i] >= WAR_SIM_MAX_UNITS ||
                !sim->units[indices[i]].active) {
                continue;
            }
            if (sim->coop_mode &&
                !war_sim_coop_seat_can_control(sim, seat,
                                               &sim->units[indices[i]])) {
                continue;
            }
            sim->units[indices[i]].coop_selected_mask |= bit;
            sim->coop_selected[seat][sim->coop_selected_count[seat]++] =
                indices[i];
        }
    }
    if (seat == sim->local_seat) {
        select_units(sim, sim->coop_selected[seat],
                     sim->coop_selected_count[seat]);
    }
}

void war_sim_select(WarSim *sim, const uint16_t *indices, int count)
{
    if (sim) {
        war_sim_select_for(sim, sim->local_seat, indices, count);
    }
}

static int step_toward_amount(int32_t *value, int32_t target, int32_t step)
{
    int32_t delta = target - *value;

    if (step < 1) {
        step = 1;
    }
    if (delta > step) {
        *value += step;
    } else if (delta < -step) {
        *value -= step;
    } else {
        *value = target;
    }
    return delta;
}

static int32_t unit_move_step(const WarSim *sim, WarSimUnit *unit)
{
    int base_q10 = MOVE_STEP * 10;
    int on_road = 0;
    int total_q10;
    int32_t step;
    int utx;
    int uty;

    if (!unit) {
        return MOVE_STEP;
    }
    if (unit->type == 4 || unit->type == 5) {
        base_q10 = 5;
    } else if (unit->type == 6 || unit->type == 7) {
        int bonus = (sim && unit->owner < 5) ? (int)sim->upgrades[unit->owner][2]
                                             : 0;

        if (bonus >= 2) {
            base_q10 = 20;
        } else if (bonus == 1) {
            base_q10 = 17;
        } else {
            base_q10 = 15;
        }
    }
    utx = (int)((unit->px + 8) / WAR_TILE_SIZE);
    uty = (int)((unit->py + 8) / WAR_TILE_SIZE);
    if (utx < 0) {
        utx = 0;
    } else if (utx >= WAR_GRID_SIDE) {
        utx = WAR_GRID_SIDE - 1;
    }
    if (uty < 0) {
        uty = 0;
    } else if (uty >= WAR_GRID_SIDE) {
        uty = WAR_GRID_SIDE - 1;
    }
    if (sim && sim->terrain_flags &&
        (sim->terrain_flags[uty * WAR_MAP_SIZE + utx] & 0x0003u) != 0) {
        on_road = 1;
    }
    if (on_road) {
        base_q10 = (base_q10 * WAR_ROAD_SPEED_Q10 + 5) / 10;
    }
    total_q10 = (int)unit->move_sub + base_q10;
    step = (int32_t)(total_q10 / 10);
    unit->move_sub = (uint8_t)(total_q10 % 10);
    return step;
}

static void set_walk_anim(WarSimUnit *unit)
{
    unit->anim_ip++;
    if (unit->type == 4 || unit->type == 5 || unit->type == 6 ||
        unit->type == 7 || unit->type == 0x15 || unit->type == 0x18 ||
        unit->type == 0x19) {
        static const uint8_t two_step_walk[4] = {0, 15, 0, 15};

        unit->frame = two_step_walk[(unit->anim_ip / 4u) % 4u];
    } else if (unit->type == 0x16) {
        static const uint8_t scorp_walk[4] = {70, 75, 80, 85};

        unit->frame = scorp_walk[(unit->anim_ip / 4u) % 4u];
    } else if (unit->type == 0x17) {
        unit->frame = 0;
    } else {
        static const uint8_t std_walk[4] = {0, 15, 0, 30};

        unit->frame = std_walk[(unit->anim_ip / 4u) % 4u];
    }
}

static void set_work_anim(WarSimUnit *unit)
{
    unit->anim_ip++;
    if (unit->type == 2) {
        static const uint8_t peasant_work[4] = {50, 60, 5, 20};

        unit->frame = peasant_work[(unit->anim_ip / 4u) % 4u];
    } else {
        static const uint8_t peon_work[4] = {20, 35, 50, 60};

        unit->frame = peon_work[(unit->anim_ip / 4u) % 4u];
    }
}

static void set_attack_anim(WarSimUnit *unit)
{
    uint32_t step = (unit->anim_ip / 4u) % 4u;

    unit->anim_ip++;
    switch (unit->type) {
    case 0:
    case 0x0f: {
        static const uint8_t atk[4] = {5, 20, 35, 50};
        unit->frame = atk[step];
        break;
    }
    case 1:
    case 3:
    case 0x0b: {
        static const uint8_t atk[4] = {20, 35, 50, 60};
        unit->frame = atk[step];
        break;
    }
    case 2: {
        static const uint8_t atk[4] = {50, 60, 5, 20};
        unit->frame = atk[step];
        break;
    }
    case 4:
    case 5: {
        static const uint8_t atk[4] = {20, 30, 40, 45};
        unit->frame = atk[step];
        break;
    }
    case 6: {
        static const uint8_t atk[4] = {5, 20, 35, 50};
        unit->frame = atk[step];
        break;
    }
    case 7: {
        static const uint8_t atk[4] = {20, 35, 50, 65};
        unit->frame = atk[step];
        break;
    }
    case 8: {
        static const uint8_t atk[4] = {20, 20, 0, 0};
        unit->frame = atk[step];
        break;
    }
    case 9: {
        static const uint8_t atk[4] = {5, 5, 20, 0};
        unit->frame = atk[step];
        break;
    }
    case 0x0a:
    case 0x0c:
    case 0x15:
    case 0x19: {
        static const uint8_t atk[4] = {20, 35, 50, 0};
        unit->frame = atk[step];
        break;
    }
    case 0x0d:
    case 0x1a: {
        static const uint8_t atk[4] = {5, 20, 35, 50};
        unit->frame = atk[step];
        break;
    }
    case 0x0e:
    case 0x18:
    case 0x1c: {
        static const uint8_t atk[4] = {20, 35, 50, 65};
        unit->frame = atk[step];
        break;
    }
    case 0x16: {
        static const uint8_t atk[4] = {5, 20, 35, 70};
        unit->frame = atk[step];
        break;
    }
    case 0x17: {
        static const uint8_t atk[4] = {5, 15, 25, 15};
        unit->frame = atk[step];
        break;
    }
    case 0x1f: {
        static const uint8_t atk[4] = {20, 35, 45, 50};
        unit->frame = atk[step];
        break;
    }
    default: {
        static const uint8_t atk[4] = {5, 20, 35, 0};
        unit->frame = atk[step];
        break;
    }
    }
}

int war_sim_is_building(const WarSimUnit *unit)
{
    return unit && unit->type >= 0x20 && unit->type <= 0x32;
}

void war_sim_unit_footprint(uint8_t type, int *width, int *height)
{
    if (width) {
        *width = type < 52 ? unit_footprint[type][0] : 1;
    }
    if (height) {
        *height = type < 52 ? unit_footprint[type][1] : 1;
    }
}

static void face_toward(WarSimUnit *unit, int32_t dx, int32_t dy)
{
    int32_t adx;
    int32_t ady;

    if (!unit || (dx == 0 && dy == 0)) {
        return;
    }
    adx = dx < 0 ? -dx : dx;
    ady = dy < 0 ? -dy : dy;
    if (adx * 2 < ady) {
        unit->facing = dy < 0 ? 0 : 4;
    } else if (ady * 2 < adx) {
        unit->facing = dx > 0 ? 2 : 6;
    } else if (dx > 0) {
        unit->facing = dy < 0 ? 1 : 3;
    } else {
        unit->facing = dy < 0 ? 7 : 5;
    }
}

static void build_blocked(const WarSim *sim,
                          unsigned char blocked[WAR_GRID_SIDE][WAR_GRID_SIDE])
{
    int i;

    memset(blocked, 0, WAR_GRID_SIDE * WAR_GRID_SIDE);
    if (sim->terrain_flags) {
        for (int y = 0; y < WAR_MAP_SIZE; y++) {
            for (int x = 0; x < WAR_MAP_SIZE; x++) {
                if ((sim->terrain_flags[y * WAR_MAP_SIZE + x] & 0x03ccu) != 0) {
                    blocked[y][x] = 1;
                }
            }
        }
    }
    for (i = 0; i < sim->count; i++) {
        const WarSimUnit *unit = &sim->units[i];
        int width;
        int height;
        int x0;
        int x1;
        int y0;
        int y1;
        int x;
        int y;

        if (!unit->active || !war_sim_is_building(unit)) {
            continue;
        }
        war_sim_unit_footprint(unit->type, &width, &height);
        x0 = unit->tx;
        x1 = unit->tx + width - 1;
        y0 = unit->ty;
        y1 = unit->ty + height - 1;
        if (x0 < 0) {
            x0 = 0;
        }
        if (y0 < 0) {
            y0 = 0;
        }
        if (x1 >= WAR_GRID_SIDE) {
            x1 = WAR_GRID_SIDE - 1;
        }
        if (y1 >= WAR_GRID_SIDE) {
            y1 = WAR_GRID_SIDE - 1;
        }
        for (y = y0; y <= y1; y++) {
            for (x = x0; x <= x1; x++) {
                blocked[y][x] = 1;
            }
        }
    }
}

static void nearest_free_goal(const unsigned char blocked[WAR_GRID_SIDE][WAR_GRID_SIDE],
                              int goal_x, int goal_y, int *free_x, int *free_y)
{
    int best_score = 0x7fffffff;
    int radius;

    if (goal_x < 0) {
        goal_x = 0;
    }
    if (goal_y < 0) {
        goal_y = 0;
    }
    if (goal_x >= WAR_GRID_SIDE) {
        goal_x = WAR_GRID_SIDE - 1;
    }
    if (goal_y >= WAR_GRID_SIDE) {
        goal_y = WAR_GRID_SIDE - 1;
    }
    *free_x = goal_x;
    *free_y = goal_y;
    if (!blocked[goal_y][goal_x]) {
        return;
    }
    for (radius = 1; radius <= 8; radius++) {
        int dy;
        int dx;

        for (dy = -radius; dy <= radius; dy++) {
            for (dx = -radius; dx <= radius; dx++) {
                int adx = dx < 0 ? -dx : dx;
                int ady = dy < 0 ? -dy : dy;
                int x = goal_x + dx;
                int y = goal_y + dy;
                int score;

                if ((adx != radius && ady != radius) || x < 0 ||
                    y < 0 || x >= WAR_GRID_SIDE || y >= WAR_GRID_SIDE ||
                    blocked[y][x]) {
                    continue;
                }
                score = dx * dx + dy * dy;
                if (score < best_score) {
                    best_score = score;
                    *free_x = x;
                    *free_y = y;
                }
            }
        }
        if (best_score != 0x7fffffff) {
            return;
        }
    }
}

static int path_heuristic_ex(int x0, int y0, int x1, int y1, int prefer_roads)
{
    int dx = x0 < x1 ? (x1 - x0) : (x0 - x1);
    int dy = y0 < y1 ? (y1 - y0) : (y0 - y1);
    int mn = dx < dy ? dx : dy;
    int mx = dx > dy ? dx : dy;

    if (prefer_roads) {
        return 8 * mn + 6 * (mx - mn);
    }
    return 11 * mn + 8 * (mx - mn);
}

static void heap_push(uint16_t *heap, int *heap_n, const int *f_score,
                      uint16_t node)
{
    int i = (*heap_n)++;

    while (i > 0) {
        int p = (i - 1) >> 1;
        uint16_t pn = heap[p];

        if (f_score[pn] < f_score[node] ||
            (f_score[pn] == f_score[node] && pn <= node)) {
            break;
        }
        heap[i] = pn;
        i = p;
    }
    heap[i] = node;
}

static uint16_t heap_pop(uint16_t *heap, int *heap_n, const int *f_score)
{
    uint16_t top = heap[0];
    uint16_t last = heap[--(*heap_n)];
    int i = 0;

    while (1) {
        int l = i * 2 + 1;
        int r = l + 1;
        int s = i;

        if (l < *heap_n &&
            (f_score[heap[l]] < f_score[last] ||
             (f_score[heap[l]] == f_score[last] && heap[l] < last))) {
            s = l;
        }
        if (r < *heap_n) {
            uint16_t cmp = (s == i) ? last : heap[s];

            if (f_score[heap[r]] < f_score[cmp] ||
                (f_score[heap[r]] == f_score[cmp] && heap[r] < cmp)) {
                s = r;
            }
        }
        if (s == i) {
            break;
        }
        heap[i] = heap[s];
        i = s;
    }
    if (*heap_n > 0) {
        heap[i] = last;
    }
    return top;
}

static int next_path_step_cost_ex(
    const unsigned char blocked[WAR_GRID_SIDE][WAR_GRID_SIDE],
    const uint8_t unit_penalty[WAR_GRID_SIDE][WAR_GRID_SIDE],
    const uint16_t *terrain_flags, int prefer_roads, int start_x, int start_y,
    int goal_x, int goal_y, int *next_x, int *next_y, int *out_reached)
{
    static const int dirs[8][3] = {
        {1, 0, 10}, {-1, 0, 10}, {0, 1, 10}, {0, -1, 10},
        {1, 1, 14}, {1, -1, 14}, {-1, 1, 14}, {-1, -1, 14}
    };
    unsigned char closed[WAR_GRID_SIDE * WAR_GRID_SIDE];
    int g_score[WAR_GRID_SIDE * WAR_GRID_SIDE];
    int f_score[WAR_GRID_SIDE * WAR_GRID_SIDE];
    int16_t prev[WAR_GRID_SIDE * WAR_GRID_SIDE];
    uint16_t heap[WAR_GRID_SIDE * WAR_GRID_SIDE];
    int heap_n = 0;
    int start;
    int goal;
    int best_node;
    int best_h;
    int current;
    int i;

    if (out_reached) {
        *out_reached = 0;
    }
    if (start_x < 0 || start_y < 0 || goal_x < 0 || goal_y < 0 ||
        start_x >= WAR_GRID_SIDE || start_y >= WAR_GRID_SIDE ||
        goal_x >= WAR_GRID_SIDE || goal_y >= WAR_GRID_SIDE) {
        return 0;
    }
    if (start_x == goal_x && start_y == goal_y) {
        *next_x = goal_x;
        *next_y = goal_y;
        if (out_reached) {
            *out_reached = 1;
        }
        return 1;
    }
    memset(closed, 0, sizeof(closed));
    memset(prev, 0xff, sizeof(prev));
    for (i = 0; i < WAR_GRID_SIDE * WAR_GRID_SIDE; i++) {
        g_score[i] = 0x3fffffff;
    }
    start = start_y * WAR_GRID_SIDE + start_x;
    goal = goal_y * WAR_GRID_SIDE + goal_x;
    g_score[start] = 0;
    best_h = path_heuristic_ex(start_x, start_y, goal_x, goal_y, prefer_roads);
    f_score[start] = best_h;
    best_node = start;
    heap_push(heap, &heap_n, f_score, (uint16_t)start);
    while (heap_n > 0) {
        int cx;
        int cy;

        current = (int)heap_pop(heap, &heap_n, f_score);
        if (closed[current]) {
            continue;
        }
        closed[current] = 1;
        if (current == goal) {
            best_node = goal;
            if (out_reached) {
                *out_reached = 1;
            }
            break;
        }
        cy = current / WAR_GRID_SIDE;
        cx = current % WAR_GRID_SIDE;
        {
            int h = path_heuristic_ex(cx, cy, goal_x, goal_y, prefer_roads);

            if (h < best_h) {
                best_h = h;
                best_node = current;
            }
        }
        for (i = 0; i < 8; i++) {
            int nx = cx + dirs[i][0];
            int ny = cy + dirs[i][1];
            int index;
            int step_cost;
            int ng;
            int diag = (dirs[i][0] && dirs[i][1]);

            if (nx < 0 || ny < 0 || nx >= WAR_GRID_SIDE ||
                ny >= WAR_GRID_SIDE || blocked[ny][nx]) {
                continue;
            }
            if (diag && (blocked[cy][nx] || blocked[ny][cx])) {
                continue;
            }
            index = ny * WAR_GRID_SIDE + nx;
            if (closed[index]) {
                continue;
            }
            if (terrain_flags &&
                (terrain_flags[ny * WAR_MAP_SIZE + nx] & 0x0003u) != 0) {
                if (prefer_roads) {
                    step_cost = diag ? 8 : 6;
                } else {
                    step_cost = diag ? 11 : 8;
                }
            } else if (prefer_roads) {
                step_cost = diag ? 21 : 15;
            } else {
                step_cost = dirs[i][2];
            }
            if (unit_penalty) {
                step_cost += (int)unit_penalty[ny][nx];
            }
            ng = g_score[current] + step_cost;
            if (ng < g_score[index]) {
                g_score[index] = ng;
                f_score[index] = ng + path_heuristic_ex(nx, ny, goal_x, goal_y,
                                                        prefer_roads);
                prev[index] = (int16_t)current;
                heap_push(heap, &heap_n, f_score, (uint16_t)index);
            }
        }
    }
    if (best_node == start) {
        return 0;
    }
    current = best_node;
    while (current != start) {
        int previous = (int)prev[current];

        if (previous == start) {
            break;
        }
        if (previous < 0) {
            return 0;
        }
        current = previous;
    }
    *next_x = current % WAR_GRID_SIDE;
    *next_y = current / WAR_GRID_SIDE;
    return 1;
}

static int is_slot_referenced(const WarSim *sim, uint16_t ref)
{
    int i;

    if (!sim || ref == 0) {
        return 0;
    }
    for (i = 0; i < sim->selected_count; i++) {
        if ((uint16_t)(sim->selected[i] + 1u) == ref) {
            return 1;
        }
    }
    for (i = 0; i < 4; i++) {
        int j;

        for (j = 0; j < sim->coop_selected_count[i]; j++) {
            if ((uint16_t)(sim->coop_selected[i][j] + 1u) == ref) {
                return 1;
            }
        }
    }
    for (i = 0; i < sim->count; i++) {
        const WarSimUnit *u = &sim->units[i];
        int q;

        if (!u->active) {
            continue;
        }
        if (u->target_ref == ref || u->active_miner_ref == ref ||
            u->rally_target_ref == ref) {
            return 1;
        }
        for (q = 0; q < (int)u->order_queue_count; q++) {
            if (u->order_queue[q].target_ref == ref) {
                return 1;
            }
        }
    }
    return 0;
}

static int alloc_unit_slot(WarSim *sim)
{
    int i;

    if (!sim) {
        return -1;
    }
    sim->tick_cache_ready = 0;
    if (sim->count < WAR_SIM_MAX_UNITS) {
        return sim->count++;
    }
    for (i = 0; i < sim->count; i++) {
        if (!sim->units[i].active &&
            sim->units[i].type == WAR_SIM_CORPSE_TYPE &&
            !is_slot_referenced(sim, (uint16_t)(i + 1))) {
            return i;
        }
    }
    for (i = 0; i < sim->count; i++) {
        if (!sim->units[i].active &&
            !is_slot_referenced(sim, (uint16_t)(i + 1))) {
            return i;
        }
    }
    return -1;
}

static int apply_unit_order(WarSim *sim, WarSimUnit *unit, uint8_t order,
                            int16_t x, int16_t y, uint16_t target_ref,
                            unsigned char move_claimed[WAR_GRID_SIDE][WAR_GRID_SIDE]);

static int spawn_trained_unit(WarSim *sim, WarSimUnit *building, uint8_t type,
                              const unsigned char blocked[WAR_GRID_SIDE][WAR_GRID_SIDE])
{
    int radius;
    int dy;
    int dx;

    if (!sim || !building) {
        return 0;
    }
    for (radius = 1; radius <= 4; radius++) {
        for (dy = -radius; dy <= radius; dy++) {
            for (dx = -radius; dx <= radius; dx++) {
                int adx = dx < 0 ? -dx : dx;
                int ady = dy < 0 ? -dy : dy;
                int x = building->tx + 1 + dx;
                int y = building->ty + 2 + dy;
                WarSimUnit *unit;
                int occupied = 0;
                int slot;
                int i;

                if ((adx != radius && ady != radius) || x < 0 || y < 0 ||
                    x >= WAR_GRID_SIDE || y >= WAR_GRID_SIDE ||
                    blocked[y][x]) {
                    continue;
                }
                for (i = 0; i < sim->count; i++) {
                    if (sim->units[i].active &&
                        sim->units[i].type != WAR_SIM_CORPSE_TYPE &&
                        sim->units[i].tx == x && sim->units[i].ty == y) {
                        occupied = 1;
                        break;
                    }
                }
                if (occupied) {
                    continue;
                }
                slot = alloc_unit_slot(sim);
                if (slot < 0) {
                    return 0;
                }
                unit = &sim->units[slot];
                memset(unit, 0, sizeof(*unit));
                unit->px = (int32_t)x * WAR_TILE_SIZE;
                unit->py = (int32_t)y * WAR_TILE_SIZE;
                unit->tx = (int16_t)x;
                unit->ty = (int16_t)y;
                unit->dest_x = unit->tx;
                unit->dest_y = unit->ty;
                unit->type = type;
                unit->owner = building->owner;
                unit->hp = war_sim_unit_max_hp(type);
                unit->mana = war_sim_is_caster(type) ? 100u : 0u;
                unit->active = 1;
                unit->under_construction = 0;
                if (building->rally_set) {
                    if ((type == WAR_SIM_WORKER_TYPE ||
                         type == WAR_SIM_WORKER_TYPE_ALT) &&
                        (building->rally_kind == WAR_HARVEST_GOLD ||
                         building->rally_kind == WAR_HARVEST_LUMBER)) {
                        WarSimUnit *mine =
                            building->rally_target_ref > 0 &&
                                    building->rally_target_ref <=
                                        WAR_SIM_MAX_UNITS
                                ? &sim->units[building->rally_target_ref - 1]
                                : NULL;

                        if (building->rally_kind == WAR_HARVEST_GOLD &&
                            (!mine || !mine->active || !is_gold_mine(mine) ||
                             mine->gold == 0)) {
                            apply_unit_order(sim, unit, WAR_ORDER_MOVE,
                                             building->rally_x,
                                             building->rally_y, 0, NULL);
                        } else {
                            apply_unit_order(sim, unit, WAR_ORDER_HARVEST,
                                             building->rally_x,
                                             building->rally_y,
                                             building->rally_target_ref, NULL);
                        }
                    } else if (building->rally_target_ref > 0 &&
                               building->rally_target_ref <=
                                   WAR_SIM_MAX_UNITS) {
                        const WarSimUnit *rt =
                            &sim->units[building->rally_target_ref - 1];

                        if (rt->active && !is_gold_mine(rt) &&
                            !war_sim_are_allies(sim, unit->owner, rt->owner)) {
                            apply_unit_order(sim, unit, WAR_ORDER_ATTACK,
                                             building->rally_x,
                                             building->rally_y,
                                             building->rally_target_ref, NULL);
                        } else {
                            apply_unit_order(sim, unit, WAR_ORDER_MOVE,
                                             building->rally_x,
                                             building->rally_y, 0, NULL);
                        }
                    } else {
                        apply_unit_order(sim, unit, WAR_ORDER_MOVE,
                                         building->rally_x, building->rally_y,
                                         0, NULL);
                    }
                }
                return 1;
            }
        }
    }
    return 0;
}

int war_sim_place_custom_unit(WarSim *sim, int anchor_tx, int anchor_ty,
                              uint8_t type, uint8_t owner)
{
    unsigned char blocked[WAR_GRID_SIDE][WAR_GRID_SIDE];
    int radius;
    int dy;
    int dx;

    if (!sim) {
        return 0;
    }
    build_blocked(sim, blocked);
    for (radius = 0; radius <= 6; radius++) {
        for (dy = -radius; dy <= radius; dy++) {
            for (dx = -radius; dx <= radius; dx++) {
                int adx = dx < 0 ? -dx : dx;
                int ady = dy < 0 ? -dy : dy;
                int x = anchor_tx + dx;
                int y = anchor_ty + dy;
                WarSimUnit *unit;
                int occupied = 0;
                int slot;
                int i;

                if ((adx != radius && ady != radius) || x < 0 || y < 0 ||
                    x >= WAR_GRID_SIDE || y >= WAR_GRID_SIDE ||
                    blocked[y][x]) {
                    continue;
                }
                for (i = 0; i < sim->count; i++) {
                    if (sim->units[i].active &&
                        sim->units[i].type != WAR_SIM_CORPSE_TYPE &&
                        sim->units[i].tx == x && sim->units[i].ty == y) {
                        occupied = 1;
                        break;
                    }
                }
                if (occupied) {
                    continue;
                }
                slot = alloc_unit_slot(sim);
                if (slot < 0) {
                    return 0;
                }
                unit = &sim->units[slot];
                memset(unit, 0, sizeof(*unit));
                unit->px = (int32_t)x * WAR_TILE_SIZE;
                unit->py = (int32_t)y * WAR_TILE_SIZE;
                unit->tx = (int16_t)x;
                unit->ty = (int16_t)y;
                unit->dest_x = unit->tx;
                unit->dest_y = unit->ty;
                unit->type = type;
                unit->owner = owner;
                unit->hp = war_sim_unit_max_hp(type);
                unit->mana = war_sim_is_caster(type) ? 100u : 0u;
                unit->active = 1;
                unit->under_construction = 0;
                return 1;
            }
        }
    }
    return 0;
}

static WarSimUnit *find_gold_mine(WarSim *sim, int x, int y)
{
    int i;

    if (!sim) {
        return NULL;
    }
    for (i = 0; i < sim->count; i++) {
        WarSimUnit *unit = &sim->units[i];
        int width;
        int height;

        if (!unit->active || unit->type != WAR_SIM_GOLD_MINE_TYPE) {
            continue;
        }
        war_sim_unit_footprint(unit->type, &width, &height);
        if (x >= unit->tx && x < unit->tx + width &&
            y >= unit->ty && y < unit->ty + height) {
            return unit;
        }
    }
    return NULL;
}

static WarSimUnit *find_gold_mine_ref(WarSim *sim, uint16_t ref)
{
    WarSimUnit *unit;

    if (!sim || ref == 0 || ref > WAR_SIM_MAX_UNITS) {
        return NULL;
    }
    unit = &sim->units[ref - 1];
    if (!unit->active || unit->type != WAR_SIM_GOLD_MINE_TYPE) {
        return NULL;
    }
    return unit;
}

static WarSimUnit *find_depot_for(WarSim *sim, const WarSimUnit *worker,
                                  uint8_t carry_kind)
{
    WarSimUnit *best = NULL;
    int best_distance = 0x7fffffff;
    int i;

    if (!sim || !worker) {
        return NULL;
    }
    for (i = 0; i < sim->count; i++) {
        WarSimUnit *unit = &sim->units[i];
        int cx;
        int cy;
        int dx;
        int dy;
        int distance;

        if (unit->owner != worker->owner ||
            !is_depot_for_carry(unit, carry_kind)) {
            continue;
        }
        nearest_footprint_tile(unit, worker->tx, worker->ty, &cx, &cy);
        dx = cx - worker->tx;
        dy = cy - worker->ty;
        distance = (dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy);
        if (distance < best_distance) {
            best_distance = distance;
            best = unit;
        }
    }
    return best;
}

static WarSimUnit *find_depot(WarSim *sim, const WarSimUnit *worker)
{
    uint8_t kind = worker && worker->carry_kind ? worker->carry_kind
                                                : WAR_HARVEST_GOLD;

    return find_depot_for(sim, worker, kind);
}

static int deduct_player_gold(WarSim *sim, uint8_t owner, uint32_t cost)
{
    int i;

    if (!sim || owner >= 5 || war_sim_player_gold(sim, owner) < cost) {
        return 0;
    }
    if (sim->gold[owner] >= cost) {
        sim->gold[owner] -= cost;
        return 1;
    }
    cost -= sim->gold[owner];
    sim->gold[owner] = 0;
    for (i = 0; i < sim->count && cost > 0; i++) {
        WarSimUnit *unit = &sim->units[i];

        if (!unit->active || !is_gold_depot(unit) || unit->owner != owner) {
            continue;
        }
        if (unit->gold >= cost) {
            unit->gold -= cost;
            cost = 0;
        } else {
            cost -= unit->gold;
            unit->gold = 0;
        }
    }
    return cost == 0;
}

static void credit_player_gold(WarSim *sim, uint8_t owner, uint32_t amount)
{
    int i;

    if (!sim || owner >= 5) {
        return;
    }
    for (i = 0; i < sim->count; i++) {
        WarSimUnit *unit = &sim->units[i];

        if (unit->active && is_gold_depot(unit) && unit->owner == owner) {
            unit->gold += amount;
            return;
        }
    }
    sim->gold[owner] += amount;
}

static int is_ignored_in_set(const WarSim *sim, const WarSimUnit *unit,
                             const WarSimUnit *ignore_unit,
                             const uint16_t *ignore_indices, int ignore_count)
{
    int k;

    if (unit == ignore_unit) {
        return 1;
    }
    if (!sim || !ignore_indices || ignore_count <= 0) {
        return 0;
    }
    for (k = 0; k < ignore_count; k++) {
        uint16_t idx = ignore_indices[k];

        if (idx < (uint16_t)sim->count && &sim->units[idx] == unit) {
            return 1;
        }
    }
    return 0;
}

static int building_placement_free_for_set(const WarSim *sim, uint8_t type,
                                             int x, int y,
                                             const WarSimUnit *ignore_unit,
                                             const uint16_t *ignore_indices,
                                             int ignore_count)
{
    int width;
    int height;
    int tx;
    int ty;
    int i;

    if (!sim) {
        return 0;
    }
    war_sim_unit_footprint(type, &width, &height);
    for (ty = y; ty < y + height; ty++) {
        for (tx = x; tx < x + width; tx++) {
            if (tx < 0 || ty < 0 || tx >= WAR_GRID_SIDE ||
                ty >= WAR_GRID_SIDE) {
                return 0;
            }
            if (sim->terrain_flags &&
                (sim->terrain_flags[ty * WAR_MAP_SIZE + tx] & 0x03ccu) != 0) {
                return 0;
            }
            for (i = 0; i < sim->count; i++) {
                const WarSimUnit *unit = &sim->units[i];
                int uw;
                int uh;
                int ux;
                int uy;

                if (!unit->active ||
                    is_ignored_in_set(sim, unit, ignore_unit, ignore_indices,
                                      ignore_count) ||
                    unit->type == WAR_SIM_CORPSE_TYPE) {
                    continue;
                }
                war_sim_unit_footprint(unit->type, &uw, &uh);
                for (uy = unit->ty; uy < unit->ty + uh; uy++) {
                    for (ux = unit->tx; ux < unit->tx + uw; ux++) {
                        if (ux == tx && uy == ty) {
                            return 0;
                        }
                    }
                }
            }
        }
    }
    return 1;
}

static int building_placement_free_for(const WarSim *sim, uint8_t type,
                                         int x, int y,
                                         const WarSimUnit *ignore_unit)
{
    return building_placement_free_for_set(sim, type, x, y, ignore_unit, NULL,
                                           0);
}

int war_sim_can_place_building(const WarSim *sim, uint8_t type, int x, int y)
{
    return building_placement_free_for(sim, type, x, y, NULL);
}

int war_sim_can_place_building_for(const WarSim *sim, uint8_t type, int x,
                                   int y, const WarSimUnit *ignore_unit)
{
    return building_placement_free_for(sim, type, x, y, ignore_unit);
}

int war_sim_can_place_building_for_set(const WarSim *sim, uint8_t type, int x,
                                       int y, const uint16_t *ignore_indices,
                                       int ignore_count)
{
    return building_placement_free_for_set(sim, type, x, y, NULL,
                                           ignore_indices, ignore_count);
}

static int building_placement_free_ex(const WarSim *sim, uint8_t type, int x,
                                      int y, uint8_t actor_owner,
                                      int allow_own_mobile,
                                      int allow_all_mobile)
{
    int width;
    int height;
    int tx;
    int ty;
    int i;

    if (!sim) {
        return 0;
    }
    war_sim_unit_footprint(type, &width, &height);
    for (ty = y; ty < y + height; ty++) {
        for (tx = x; tx < x + width; tx++) {
            if (tx < 0 || ty < 0 || tx >= WAR_GRID_SIDE ||
                ty >= WAR_GRID_SIDE) {
                return 0;
            }
            if (sim->terrain_flags &&
                (sim->terrain_flags[ty * WAR_MAP_SIZE + tx] & 0x03ccu) != 0) {
                return 0;
            }
            for (i = 0; i < sim->count; i++) {
                const WarSimUnit *unit = &sim->units[i];
                int uw;
                int uh;
                int ux;
                int uy;

                if (!unit->active || unit->type == WAR_SIM_CORPSE_TYPE) {
                    continue;
                }
                if (!war_sim_is_building(unit)) {
                    if (allow_all_mobile) {
                        continue;
                    }
                    if (allow_own_mobile &&
                        (unit->owner == actor_owner ||
                         (sim->coop_mode &&
                          war_sim_are_allies(sim, actor_owner, unit->owner)))) {
                        continue;
                    }
                }
                war_sim_unit_footprint(unit->type, &uw, &uh);
                for (uy = unit->ty; uy < unit->ty + uh; uy++) {
                    for (ux = unit->tx; ux < unit->tx + uw; ux++) {
                        if (ux == tx && uy == ty) {
                            return 0;
                        }
                    }
                }
            }
        }
    }
    return 1;
}

int war_sim_can_place_road(const WarSim *sim, int x, int y)
{
    return building_placement_free_ex(sim, 0x33u, x, y, 0u, 1, 1);
}

int war_sim_can_place_building_displacing(const WarSim *sim, uint8_t type,
                                          uint8_t owner, int x, int y)
{
    return building_placement_free_ex(sim, type, x, y, owner, 1, 0);
}

static WarSimUnit *spawn_building_displacing(WarSim *sim, uint8_t type,
                                             uint8_t owner, int x, int y)
{
    WarSimUnit *unit;
    int slot;

    if (!sim || !building_placement_free_ex(sim, type, x, y, owner, 1, 0)) {
        return NULL;
    }
    slot = alloc_unit_slot(sim);
    if (slot < 0) {
        return NULL;
    }
    unit = &sim->units[slot];
    memset(unit, 0, sizeof(*unit));
    unit->px = (int32_t)x * WAR_TILE_SIZE;
    unit->py = (int32_t)y * WAR_TILE_SIZE;
    unit->tx = (int16_t)x;
    unit->ty = (int16_t)y;
    unit->dest_x = unit->tx;
    unit->dest_y = unit->ty;
    unit->type = type;
    unit->owner = owner;
    unit->hp = 1;
    unit->active = 1;
    unit->under_construction = 1;
    return unit;
}

static WarSimUnit *spawn_building_at_set(WarSim *sim, uint8_t type,
                                         uint8_t owner, int x, int y,
                                         const WarSimUnit *ignore_unit,
                                         const uint16_t *ignore_indices,
                                         int ignore_count)
{
    WarSimUnit *unit;
    int slot;

    if (!sim || !building_placement_free_for_set(sim, type, x, y, ignore_unit,
                                                  ignore_indices, ignore_count)) {
        return NULL;
    }
    slot = alloc_unit_slot(sim);
    if (slot < 0) {
        return NULL;
    }
    unit = &sim->units[slot];
    memset(unit, 0, sizeof(*unit));
    unit->px = (int32_t)x * WAR_TILE_SIZE;
    unit->py = (int32_t)y * WAR_TILE_SIZE;
    unit->tx = (int16_t)x;
    unit->ty = (int16_t)y;
    unit->dest_x = unit->tx;
    unit->dest_y = unit->ty;
    unit->type = type;
    unit->owner = owner;
    unit->hp = 1;
    unit->active = 1;
    unit->under_construction = 1;
    return unit;
}

static WarSimUnit *spawn_building_at(WarSim *sim, uint8_t type, uint8_t owner,
                                     int x, int y,
                                     const WarSimUnit *ignore_unit)
{
    return spawn_building_at_set(sim, type, owner, x, y, ignore_unit, NULL, 0);
}

static int is_tree_tile(const WarSim *sim, int x, int y)
{
    if (!sim || x < 0 || y < 0 || x >= WAR_GRID_SIDE || y >= WAR_GRID_SIDE) {
        return 0;
    }
    if (sim->terrain) {
        return war_terrain_is_tree(sim->terrain, x, y);
    }
    if (sim->terrain_flags) {
        return (sim->terrain_flags[y * WAR_MAP_SIZE + x] & 0x0080u) != 0;
    }
    return 0;
}

static void chop_tree_tile(WarSim *sim, int x, int y)
{
    if (sim && sim->terrain) {
        war_terrain_chop_tree(sim->terrain, x, y);
    }
}

static int find_nearest_tree_for(const WarSim *sim, const WarSimUnit *worker,
                                 int cx, int cy, int *out_x, int *out_y)
{
    const WarSimUnit *depot = NULL;
    int best_score = 0x7fffffff;
    int best_x = 0;
    int best_y = 0;
    int radius;

    if (!sim || !out_x || !out_y) {
        return 0;
    }
    if (worker) {
        depot = find_depot((WarSim *)sim, worker);
    }
    for (radius = 0; radius <= 8; radius++) {
        int dy;
        int dx;

        for (dy = -radius; dy <= radius; dy++) {
            for (dx = -radius; dx <= radius; dx++) {
                int adx = dx < 0 ? -dx : dx;
                int ady = dy < 0 ? -dy : dy;
                int x = cx + dx;
                int y = cy + dy;
                int edge_open = 0;
                int n;
                int score;
                static const int dirs[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};

                if ((adx != radius && ady != radius) || x < 0 || y < 0 ||
                    x >= WAR_GRID_SIDE || y >= WAR_GRID_SIDE ||
                    !is_tree_tile(sim, x, y)) {
                    continue;
                }
                for (n = 0; n < 4; n++) {
                    int nx = x + dirs[n][0];
                    int ny = y + dirs[n][1];

                    if (nx >= 0 && ny >= 0 && nx < WAR_GRID_SIDE &&
                        ny < WAR_GRID_SIDE && !is_tree_tile(sim, nx, ny) &&
                        (!sim->terrain_flags ||
                         (sim->terrain_flags[ny * WAR_MAP_SIZE + nx] &
                          0x03ccu) == 0)) {
                        edge_open = 1;
                        break;
                    }
                }
                score = (dx * dx + dy * dy) * 4 + (edge_open ? 0 : 12);
                if (worker) {
                    int wx = x - worker->tx;
                    int wy = y - worker->ty;
                    int wi;

                    score += (wx * wx + wy * wy) * 3;
                    for (wi = 0; wi < sim->count; wi++) {
                        const WarSimUnit *other = &sim->units[wi];

                        if (other != worker && other->active &&
                            other->order == WAR_ORDER_HARVEST &&
                            (other->harvest_flags & WAR_HARVEST_LUMBER) != 0 &&
                            other->harvest_x == x && other->harvest_y == y) {
                            score += 120;
                        }
                    }
                }
                if (depot) {
                    int ddx = x - depot->tx;
                    int ddy = y - depot->ty;

                    score += (ddx * ddx + ddy * ddy) / 4;
                }
                if (score < best_score) {
                    best_score = score;
                    best_x = x;
                    best_y = y;
                }
            }
        }
        if (best_score != 0x7fffffff && radius >= 2) {
            *out_x = best_x;
            *out_y = best_y;
            return 1;
        }
    }
    if (best_score != 0x7fffffff) {
        *out_x = best_x;
        *out_y = best_y;
        return 1;
    }
    return 0;
}

static void nearest_footprint_tile(const WarSimUnit *target, int from_x,
                                   int from_y, int *out_x, int *out_y);
static void emit_sound(WarSim *sim, uint8_t kind, uint8_t unit_type,
                       uint8_t owner, int16_t tx, int16_t ty);
static int pop_unit_queued_order(WarSim *sim, WarSimUnit *unit);

static void harvest_arrived(WarSim *sim, WarSimUnit *unit)
{
    WarSimUnit *mine;
    WarSimUnit *depot;
    uint32_t amount;

    if (!is_gold_worker(unit)) {
        unit->order = WAR_ORDER_IDLE;
        return;
    }
    if (unit->carry != 0) {
        int dx;
        int dy;

        depot = find_depot_for(sim, unit, unit->carry_kind);
        if (!depot) {
            pop_unit_queued_order(sim, unit);
            return;
        }
        nearest_footprint_tile(depot, unit->tx, unit->ty, &dx, &dy);
        unit->dest_x = (int16_t)dx;
        unit->dest_y = (int16_t)dy;
        unit->order = WAR_ORDER_RETURN;
        return;
    }
    if ((unit->harvest_flags & WAR_HARVEST_LUMBER) != 0) {
        if (!is_tree_tile(sim, unit->harvest_x, unit->harvest_y)) {
            int nx = 0;
            int ny = 0;

            if (unit->order_queue_count == 0 &&
                find_nearest_tree_for(sim, unit, unit->harvest_x,
                                      unit->harvest_y, &nx, &ny)) {
                unit->harvest_x = (int16_t)nx;
                unit->harvest_y = (int16_t)ny;
                unit->dest_x = (int16_t)nx;
                unit->dest_y = (int16_t)ny;
                unit->work_ticks = WAR_SIM_CHOP_TICKS;
                return;
            }
            unit->harvest_flags = WAR_HARVEST_NONE;
            pop_unit_queued_order(sim, unit);
            return;
        }
        face_toward(unit, (int32_t)unit->harvest_x - unit->tx,
                    (int32_t)unit->harvest_y - unit->ty);
        if (unit->work_ticks > 0) {
            if ((unit->work_ticks % 16u) == 1u) {
                if (sim->sound_event_count < WAR_SIM_MAX_SOUND_EVENTS) {
                    WarSimSoundEvent *ev =
                        &sim->sound_events[sim->sound_event_count++];

                    ev->kind = WAR_SND_CHOP;
                    ev->unit_type = unit->type;
                    ev->owner = unit->owner;
                    ev->tx = unit->tx;
                    ev->ty = unit->ty;
                }
            }
            unit->work_ticks--;
            set_work_anim(unit);
            return;
        }
        chop_tree_tile(sim, unit->harvest_x, unit->harvest_y);
        unit->carry = WAR_SIM_LUMBER_LOAD;
        unit->carry_kind = WAR_HARVEST_LUMBER;
        unit->work_ticks = WAR_SIM_CHOP_TICKS;
        set_work_anim(unit);
        depot = find_depot_for(sim, unit, WAR_HARVEST_LUMBER);
        if (!depot) {
            pop_unit_queued_order(sim, unit);
            return;
        }
        {
            int dx;
            int dy;

            nearest_footprint_tile(depot, unit->tx, unit->ty, &dx, &dy);
            unit->dest_x = (int16_t)dx;
            unit->dest_y = (int16_t)dy;
        }
        unit->order = WAR_ORDER_RETURN;
        return;
    }
    mine = find_gold_mine_ref(sim, unit->target_ref);
    if (!mine) {
        mine = find_gold_mine(sim, unit->dest_x, unit->dest_y);
    }
    if (!mine || mine->gold == 0) {
        unit->target_ref = 0;
        unit->harvest_flags = WAR_HARVEST_NONE;
        pop_unit_queued_order(sim, unit);
        return;
    }
    {
        uint16_t unit_ref = (uint16_t)(unit - sim->units + 1);
        uint16_t mine_ref = (uint16_t)(mine - sim->units + 1);

        unit->target_ref = mine_ref;
        unit->harvest_flags = WAR_HARVEST_GOLD;
        if (mine->active_miner_ref != 0 &&
            mine->active_miner_ref != unit_ref) {
            if (mine->active_miner_ref <= WAR_SIM_MAX_UNITS) {
                const WarSimUnit *cur =
                    &sim->units[mine->active_miner_ref - 1];

                if (!cur->active || cur->order != WAR_ORDER_HARVEST ||
                    (cur->harvest_flags & WAR_HARVEST_GOLD) == 0 ||
                    cur->carry != 0 || cur->target_ref != mine_ref ||
                    tile_distance_chebyshev(cur->tx, cur->ty, mine->tx + 1,
                                            mine->ty + 2) > 2) {
                    mine->active_miner_ref = 0;
                }
            } else {
                mine->active_miner_ref = 0;
            }
        }
        if (mine->active_miner_ref != 0 &&
            mine->active_miner_ref != unit_ref) {
            face_toward(unit, (int32_t)(mine->tx + 1) - unit->tx,
                        (int32_t)(mine->ty + 2) - unit->ty);
            unit->frame = 0;
            return;
        }
        mine->active_miner_ref = unit_ref;
        if (unit->work_ticks > 0) {
            face_toward(unit, (int32_t)(mine->tx + 1) - unit->tx,
                        (int32_t)(mine->ty + 2) - unit->ty);
            unit->work_ticks--;
            set_work_anim(unit);
            return;
        }
        mine->active_miner_ref = 0;
    }
    amount = mine->gold < WAR_SIM_GOLD_LOAD ? mine->gold : WAR_SIM_GOLD_LOAD;
    mine->gold -= amount;
    if (mine->gold == 0) {
        mine->active = 0;
        mine->selected = 0;
        mine->coop_selected_mask = 0;
        emit_sound(sim, WAR_SND_BLDG_DESTROY, mine->type, mine->owner,
                   mine->tx, mine->ty);
    }
    unit->carry = (uint16_t)amount;
    unit->carry_kind = WAR_HARVEST_GOLD;
    unit->work_ticks = WAR_SIM_HARVEST_TICKS;
    set_work_anim(unit);
    depot = find_depot_for(sim, unit, WAR_HARVEST_GOLD);
    if (!depot) {
        pop_unit_queued_order(sim, unit);
        return;
    }
    {
        int dx;
        int dy;

        nearest_footprint_tile(depot, unit->tx, unit->ty, &dx, &dy);
        unit->dest_x = (int16_t)dx;
        unit->dest_y = (int16_t)dy;
    }
    unit->order = WAR_ORDER_RETURN;
}

static void return_arrived(WarSim *sim, WarSimUnit *unit)
{
    WarSimUnit *depot;
    uint8_t ckind;
    int i;

    if (!is_gold_worker(unit) || unit->carry == 0) {
        pop_unit_queued_order(sim, unit);
        return;
    }
    ckind = unit->carry_kind ? unit->carry_kind : WAR_HARVEST_GOLD;
    depot = NULL;
    for (i = 0; i < sim->count; i++) {
        WarSimUnit *candidate = &sim->units[i];
        int uw;
        int uh;

        if (candidate->owner != unit->owner ||
            !is_depot_for_carry(candidate, ckind)) {
            continue;
        }
        war_sim_unit_footprint(candidate->type, &uw, &uh);
        if (unit->dest_x >= candidate->tx &&
            unit->dest_x < candidate->tx + uw &&
            unit->dest_y >= candidate->ty &&
            unit->dest_y < candidate->ty + uh) {
            depot = candidate;
            break;
        }
    }
    if (!depot) {
        depot = find_depot_for(sim, unit, ckind);
        if (!depot) {
            pop_unit_queued_order(sim, unit);
            return;
        }
        {
            int dx;
            int dy;

            nearest_footprint_tile(depot, unit->tx, unit->ty, &dx, &dy);
            unit->dest_x = (int16_t)dx;
            unit->dest_y = (int16_t)dy;
        }
        return;
    }
    if (unit->carry_kind == WAR_HARVEST_LUMBER) {
        if (unit->owner < 5) {
            sim->lumber[unit->owner] += unit->carry;
            sim->harvested_lumber[unit->owner] += unit->carry;
        }
    } else {
        depot->gold += unit->carry;
        if (unit->owner < 5) {
            sim->harvested_gold[unit->owner] += unit->carry;
        }
    }
    unit->carry = 0;
    unit->carry_kind = WAR_HARVEST_NONE;
    if (unit->order_queue_count > 0) {
        unit->harvest_flags = WAR_HARVEST_NONE;
        unit->harvest_x = 0;
        unit->harvest_y = 0;
        unit->target_ref = 0;
        pop_unit_queued_order(sim, unit);
        return;
    }
    if ((unit->harvest_flags & WAR_HARVEST_LUMBER) != 0) {
        int nx = unit->harvest_x;
        int ny = unit->harvest_y;

        if (is_tree_tile(sim, nx, ny) ||
            find_nearest_tree_for(sim, unit, nx, ny, &nx, &ny)) {
            unit->harvest_x = (int16_t)nx;
            unit->harvest_y = (int16_t)ny;
            unit->dest_x = (int16_t)nx;
            unit->dest_y = (int16_t)ny;
            unit->work_ticks = WAR_SIM_CHOP_TICKS;
            unit->order = WAR_ORDER_HARVEST;
            return;
        }
        unit->order = WAR_ORDER_IDLE;
        unit->harvest_flags = WAR_HARVEST_NONE;
        return;
    }
    {
        WarSimUnit *mine = find_gold_mine_ref(sim, unit->target_ref);

        if (mine && mine->gold > 0) {
            unit->dest_x = (int16_t)(mine->tx + 1);
            unit->dest_y = (int16_t)(mine->ty + 2);
            unit->work_ticks = WAR_SIM_HARVEST_TICKS;
            unit->order = WAR_ORDER_HARVEST;
            return;
        }
    }
    unit->order = WAR_ORDER_IDLE;
    unit->target_ref = 0;
    unit->harvest_flags = WAR_HARVEST_NONE;
}

static void add_fx(WarSim *sim, uint8_t kind, int32_t x, int32_t y,
                   int32_t tx, int32_t ty, uint8_t total_ticks)
{
    int i;
    int slot = -1;

    if (!sim || kind == WAR_FX_NONE) {
        return;
    }
    for (i = 0; i < WAR_SIM_MAX_EFFECTS; i++) {
        if (!sim->effects[i].active) {
            slot = i;
            break;
        }
    }
    if (slot < 0) {
        slot = (int)(sim->tick % WAR_SIM_MAX_EFFECTS);
    }
    sim->effects[slot].active = 1;
    sim->effects[slot].kind = kind;
    sim->effects[slot].x = x;
    sim->effects[slot].y = y;
    sim->effects[slot].tx = tx;
    sim->effects[slot].ty = ty;
    sim->effects[slot].ticks = 0;
    sim->effects[slot].total_ticks = total_ticks ? total_ticks : 8;
}

static void add_hazard(WarSim *sim, uint8_t kind, uint8_t owner, int16_t tx,
                       int16_t ty, uint8_t duration)
{
    int i;
    int slot = -1;

    if (!sim || kind == WAR_HAZARD_NONE) {
        return;
    }
    for (i = 0; i < WAR_SIM_MAX_HAZARDS; i++) {
        if (!sim->hazards[i].active) {
            slot = i;
            break;
        }
    }
    if (slot < 0) {
        slot = (int)(sim->tick % WAR_SIM_MAX_HAZARDS);
    }
    sim->hazards[slot].active = 1;
    sim->hazards[slot].kind = kind;
    sim->hazards[slot].owner = owner;
    sim->hazards[slot].tx = tx;
    sim->hazards[slot].ty = ty;
    sim->hazards[slot].ticks = duration;
    sim->hazards[slot].tick_mod = 0;
}

static void emit_sound(WarSim *sim, uint8_t kind, uint8_t unit_type,
                       uint8_t owner, int16_t tx, int16_t ty)
{
    WarSimSoundEvent *ev;

    if (!sim || kind == WAR_SND_NONE ||
        sim->sound_event_count >= WAR_SIM_MAX_SOUND_EVENTS) {
        return;
    }
    ev = &sim->sound_events[sim->sound_event_count++];
    ev->kind = kind;
    ev->unit_type = unit_type;
    ev->owner = owner;
    ev->tx = tx;
    ev->ty = ty;
}

static void add_vision(WarSim *sim, uint8_t owner, int16_t tx, int16_t ty,
                       uint16_t duration)
{
    int i;
    int slot = -1;

    if (!sim) {
        return;
    }
    for (i = 0; i < WAR_SIM_MAX_VISION; i++) {
        if (!sim->visions[i].active) {
            slot = i;
            break;
        }
    }
    if (slot < 0) {
        slot = (int)(sim->tick % WAR_SIM_MAX_VISION);
    }
    sim->visions[slot].active = 1;
    sim->visions[slot].owner = owner;
    sim->visions[slot].tx = tx;
    sim->visions[slot].ty = ty;
    sim->visions[slot].ticks = duration;
}

static WarSimUnit *alloc_aux_unit(WarSim *sim)
{
    int slot = alloc_unit_slot(sim);

    if (slot < 0) {
        return NULL;
    }
    return &sim->units[slot];
}

static void spawn_corpse_at(WarSim *sim, const WarSimUnit *dead)
{
    WarSimUnit *corpse;

    if (!sim || !dead || !sim->spawn_corpses ||
        war_sim_is_building(dead) || dead->type >= 0x15) {
        return;
    }
    corpse = alloc_aux_unit(sim);
    if (!corpse) {
        return;
    }
    memset(corpse, 0, sizeof(*corpse));
    corpse->px = dead->px;
    corpse->py = dead->py;
    corpse->tx = dead->tx;
    corpse->ty = dead->ty;
    corpse->dest_x = dead->tx;
    corpse->dest_y = dead->ty;
    corpse->type = WAR_SIM_CORPSE_TYPE;
    corpse->owner = 4;
    corpse->hp = 0;
    corpse->active = 1;
    corpse->corpse_ticks = 400;
}

static int spawn_summon_near(WarSim *sim, uint8_t owner, uint8_t type,
                             int cx, int cy)
{
    unsigned char blocked[WAR_GRID_SIDE][WAR_GRID_SIDE];
    int radius;

    if (!sim) {
        return 0;
    }
    build_blocked(sim, blocked);
    for (radius = 1; radius <= 4; radius++) {
        int dy;
        int dx;

        for (dy = -radius; dy <= radius; dy++) {
            for (dx = -radius; dx <= radius; dx++) {
                int adx = dx < 0 ? -dx : dx;
                int ady = dy < 0 ? -dy : dy;
                int x = cx + dx;
                int y = cy + dy;
                int occupied = 0;
                int i;
                WarSimUnit *unit;

                if ((adx != radius && ady != radius) || x < 0 || y < 0 ||
                    x >= WAR_GRID_SIDE || y >= WAR_GRID_SIDE ||
                    blocked[y][x]) {
                    continue;
                }
                for (i = 0; i < sim->count; i++) {
                    if (sim->units[i].active &&
                        sim->units[i].type != WAR_SIM_CORPSE_TYPE &&
                        sim->units[i].tx == x && sim->units[i].ty == y) {
                        occupied = 1;
                        break;
                    }
                }
                if (occupied) {
                    continue;
                }
                unit = alloc_aux_unit(sim);
                if (!unit) {
                    return 0;
                }
                memset(unit, 0, sizeof(*unit));
                unit->px = (int32_t)x * WAR_TILE_SIZE;
                unit->py = (int32_t)y * WAR_TILE_SIZE;
                unit->tx = (int16_t)x;
                unit->ty = (int16_t)y;
                unit->dest_x = unit->tx;
                unit->dest_y = unit->ty;
                unit->type = type;
                unit->owner = owner;
                unit->hp = war_sim_unit_max_hp(type);
                unit->active = 1;
                add_fx(sim, WAR_FX_SUMMON, unit->px + 8, unit->py + 8,
                       unit->px + 8, unit->py + 8, 12);
                return 1;
            }
        }
    }
    return 0;
}

static void nearest_footprint_tile(const WarSimUnit *target, int from_x,
                                   int from_y, int *out_x, int *out_y)
{
    int w;
    int h;
    int cx;
    int cy;

    war_sim_unit_footprint(target->type, &w, &h);
    cx = from_x;
    if (cx < target->tx) {
        cx = target->tx;
    } else if (cx >= target->tx + w) {
        cx = target->tx + w - 1;
    }
    cy = from_y;
    if (cy < target->ty) {
        cy = target->ty;
    } else if (cy >= target->ty + h) {
        cy = target->ty + h - 1;
    }
    *out_x = cx;
    *out_y = cy;
}

static int tile_distance_chebyshev(int x0, int y0, int x1, int y1)
{
    int dx = x0 - x1;
    int dy = y0 - y1;

    if (dx < 0) {
        dx = -dx;
    }
    if (dy < 0) {
        dy = -dy;
    }
    return dx > dy ? dx : dy;
}

static void apply_damage_to_unit(WarSim *sim, WarSimUnit *target,
                                 uint16_t raw_dmg, uint8_t attacker_owner,
                                 int ignore_armor)
{
    uint16_t dmg = raw_dmg;

    if (!sim || !target || !target->active || is_gold_mine(target) ||
        target->type == WAR_SIM_CORPSE_TYPE) {
        return;
    }
    if (target->unholy_ticks > 0) {
        return;
    }
    if (!ignore_armor) {
        uint8_t arm = unit_base_armor(target->type);

        if (target->owner < 5 && !war_sim_is_building(target)) {
            arm = (uint8_t)(arm + sim->upgrades[target->owner][9] * 2u);
        } else if (war_sim_is_building(target)) {
            arm = 3;
        }
        if (dmg > arm + 1u) {
            dmg = (uint16_t)(dmg - arm);
        } else {
            dmg = 1;
        }
    }
    target->last_attacker = attacker_owner;
    if (target->owner < 5 && target->owner != 4 &&
        attacker_owner != target->owner &&
        sim->under_attack_cooldown[target->owner] == 0) {
        sim->under_attack_cooldown[target->owner] = 320;
        emit_sound(sim, WAR_SND_UNDER_ATTACK, target->type, target->owner,
                   target->tx, target->ty);
    }
    if (target->hp > dmg) {
        target->hp = (uint16_t)(target->hp - dmg);
    } else {
        target->hp = 0;
        target->active = 0;
        target->selected = 0;
        if (is_gold_depot(target) && target->gold > 0 && target->owner < 5) {
            sim->gold[target->owner] += target->gold;
            target->gold = 0;
        }
        if (target->owner < 5) {
            if (target->type < 32) {
                sim->dead_men[target->owner]++;
            } else if (target->type >= 0x20 && target->type <= 0x31) {
                sim->dead_buildings[target->owner]++;
            }
        }
        if (war_sim_is_building(target)) {
            emit_sound(sim, WAR_SND_BLDG_DESTROY, target->type, target->owner,
                       target->tx, target->ty);
        } else {
            emit_sound(sim, WAR_SND_UNIT_DIE, target->type, target->owner,
                       target->tx, target->ty);
        }
        spawn_corpse_at(sim, target);
    }
}

static int cast_spell_execute(WarSim *sim, WarSimUnit *caster,
                              uint8_t spell_id, int16_t x, int16_t y,
                              uint16_t unit_ref)
{
    uint8_t cost = war_sim_spell_mana_cost(spell_id);
    int32_t cx;
    int32_t cy;

    if (!sim || !caster || !caster->active ||
        !war_sim_can_cast_spell(sim, caster, spell_id) ||
        caster->mana < cost) {
        return 0;
    }
    caster->invis_ticks = 0;
    emit_sound(sim, WAR_SND_SPELL_CAST, spell_id, caster->owner, x, y);
    cx = caster->px + 8;
    cy = caster->py + 8;
    if (spell_id == 0x11) {
        WarSimUnit *target;
        uint16_t max_hp;
        uint16_t need;
        uint16_t heal;

        if (unit_ref == 0 || unit_ref > WAR_SIM_MAX_UNITS) {
            return 0;
        }
        target = &sim->units[unit_ref - 1];
        if (!target->active || war_sim_is_building(target) ||
            target->type == WAR_SIM_CORPSE_TYPE) {
            return 0;
        }
        max_hp = war_sim_unit_max_hp(target->type);
        if (target->hp >= max_hp) {
            return 1;
        }
        need = (uint16_t)(max_hp - target->hp);
        heal = need > 40u ? 40u : need;
        if ((uint16_t)caster->mana / 3u < heal) {
            heal = (uint16_t)(caster->mana / 3u);
        }
        if (heal == 0) {
            return 0;
        }
        target->hp = (uint16_t)(target->hp + heal);
        caster->mana = (uint8_t)(caster->mana - (uint8_t)(heal * 3u));
        add_fx(sim, WAR_FX_HEAL, target->px + 8, target->py + 8,
               target->px + 8, target->py + 8, 36);
        return 1;
    }
    if (spell_id == 0x12) {
        caster->mana = (uint8_t)(caster->mana - cost);
        add_vision(sim, caster->owner, x, y, 640);
        add_fx(sim, WAR_FX_VISION, x * WAR_TILE_SIZE + 8,
               y * WAR_TILE_SIZE + 8, x * WAR_TILE_SIZE + 8,
               y * WAR_TILE_SIZE + 8, 48);
        return 1;
    }
    if (spell_id == 0x13) {
        WarSimUnit *target;

        if (unit_ref == 0 || unit_ref > WAR_SIM_MAX_UNITS) {
            return 0;
        }
        target = &sim->units[unit_ref - 1];
        if (!target->active || war_sim_is_building(target) ||
            target->type == WAR_SIM_CORPSE_TYPE) {
            return 0;
        }
        caster->mana = (uint8_t)(caster->mana - cost);
        target->invis_ticks = 1800;
        add_fx(sim, WAR_FX_INVIS, target->px + 8, target->py + 8,
               target->px + 8, target->py + 8, 36);
        return 1;
    }
    if (spell_id == 0x14) {
        int raised = 0;
        int i;

        for (i = 0; i < sim->count && caster->mana >= cost; i++) {
            WarSimUnit *corpse = &sim->units[i];
            int dx;
            int dy;

            if (!corpse->active || corpse->type != WAR_SIM_CORPSE_TYPE) {
                continue;
            }
            dx = corpse->tx - x;
            dy = corpse->ty - y;
            if (dx * dx + dy * dy <= 36) {
                corpse->active = 0;
                corpse->type = 0x1a;
                corpse->owner = caster->owner;
                corpse->hp = war_sim_unit_max_hp(0x1a);
                corpse->corpse_ticks = 0;
                corpse->order = WAR_ORDER_IDLE;
                corpse->dest_x = corpse->tx;
                corpse->dest_y = corpse->ty;
                corpse->active = 1;
                caster->mana = (uint8_t)(caster->mana - cost);
                add_fx(sim, WAR_FX_RAISE, corpse->px + 8, corpse->py + 8,
                       corpse->px + 8, corpse->py + 8, 14);
                raised++;
            }
        }
        if (raised == 0) {
            add_fx(sim, WAR_FX_RAISE, x * WAR_TILE_SIZE + 8,
                   y * WAR_TILE_SIZE + 8, x * WAR_TILE_SIZE + 8,
                   y * WAR_TILE_SIZE + 8, 8);
        }
        return 1;
    }
    if (spell_id == 0x15) {
        WarSimUnit *target;

        if (unit_ref == 0 || unit_ref > WAR_SIM_MAX_UNITS) {
            return 0;
        }
        target = &sim->units[unit_ref - 1];
        if (!target->active || war_sim_is_building(target) ||
            target->type == WAR_SIM_CORPSE_TYPE) {
            return 0;
        }
        caster->mana = (uint8_t)(caster->mana - cost);
        target->unholy_ticks = 880;
        if (target->hp <= 30) {
            target->hp = 1;
        } else {
            target->hp = (uint16_t)(target->hp >> 1);
        }
        add_fx(sim, WAR_FX_UNHOLY, target->px + 8, target->py + 8,
               target->px + 8, target->py + 8, 40);
        return 1;
    }
    if (spell_id == 0x16 || spell_id == 0x18) {
        uint8_t summon_type = spell_id == 0x16 ? 0x15u : 0x1cu;
        int n;

        for (n = 0; n < 4 && caster->mana >= cost; n++) {
            if (spawn_summon_near(sim, caster->owner, summon_type, caster->tx,
                                  caster->ty)) {
                caster->mana = (uint8_t)(caster->mana - cost);
            } else {
                break;
            }
        }
        return 1;
    }
    if (spell_id == 0x17 || spell_id == 0x19) {
        uint8_t summon_type = spell_id == 0x17 ? 0x1fu : 0x18u;

        if (spawn_summon_near(sim, caster->owner, summon_type, caster->tx,
                              caster->ty)) {
            caster->mana = (uint8_t)(caster->mana - cost);
            return 1;
        }
        return 0;
    }
    if (spell_id == 0x1a) {
        caster->mana = (uint8_t)(caster->mana - cost);
        add_hazard(sim, WAR_HAZARD_RAIN_FIRE, caster->owner, x, y, 96);
        add_fx(sim, WAR_FX_FIRE, cx, cy, x * WAR_TILE_SIZE + 8,
               y * WAR_TILE_SIZE + 8, 36);
        return 1;
    }
    if (spell_id == 0x1b) {
        caster->mana = (uint8_t)(caster->mana - cost);
        add_hazard(sim, WAR_HAZARD_POISON_CLOUD, caster->owner, x, y, 240);
        add_fx(sim, WAR_FX_POISON, cx, cy, x * WAR_TILE_SIZE + 8,
               y * WAR_TILE_SIZE + 8, 40);
        return 1;
    }
    return 0;
}

static void build_unit_penalty(const WarSim *sim, const WarSimUnit *self,
                               uint8_t penalty[WAR_GRID_SIDE][WAR_GRID_SIDE],
                               int include_moving)
{
    int i;
    int limit;

    (void)include_moving;
    if (sim && sim->tick_cache_ready) {
        memcpy(penalty, sim->tick_penalty, WAR_GRID_SIDE * WAR_GRID_SIDE);
        return;
    }
    memset(penalty, 0, WAR_GRID_SIDE * WAR_GRID_SIDE);
    if (!sim) {
        return;
    }
    limit = sim->count;
    for (i = 0; i < limit; i++) {
        const WarSimUnit *other = &sim->units[i];
        int add;
        int cur;

        if (!other->active || other == self || war_sim_is_building(other) ||
            other->type == WAR_SIM_CORPSE_TYPE) {
            continue;
        }
        if (other->tx < 0 || other->tx >= WAR_GRID_SIDE ||
            other->ty < 0 || other->ty >= WAR_GRID_SIDE) {
            continue;
        }
        if (other->order == WAR_ORDER_IDLE || other->order == WAR_ORDER_STOP ||
            other->order == WAR_ORDER_ATTACK ||
            other->order == WAR_ORDER_REPAIR ||
            (other->order == WAR_ORDER_HARVEST &&
             other->work_ticks < WAR_SIM_HARVEST_TICKS)) {
            add = 24;
        } else {
            add = 2;
        }
        cur = (int)penalty[other->ty][other->tx] + add;
        if (cur > 80) {
            cur = 80;
        }
        penalty[other->ty][other->tx] = (uint8_t)cur;
    }
}

static int half_tile_blocked_at(const WarSim *sim, const WarSimUnit *self,
                                int32_t cand_px, int32_t cand_py,
                                int ignore_moving)
{
    int i;
    int count;
    int use_cache;

    if (!sim) {
        return 0;
    }
    use_cache = sim->tick_cache_ready ? 1 : 0;
    count = use_cache ? sim->tick_mobile_count : sim->count;
    for (i = 0; i < count; i++) {
        const WarSimUnit *other =
            &sim->units[use_cache ? sim->tick_mobile_idx[i] : i];
        int32_t dx;
        int32_t dy;

        if (other == self) {
            continue;
        }
        if (!use_cache &&
            (!other->active || war_sim_is_building(other) ||
             other->type == WAR_SIM_CORPSE_TYPE)) {
            continue;
        }
        if (ignore_moving &&
            other->order != WAR_ORDER_IDLE && other->order != WAR_ORDER_STOP &&
            other->order != WAR_ORDER_REPAIR &&
            !(other->order == WAR_ORDER_HARVEST &&
              other->work_ticks < WAR_SIM_HARVEST_TICKS)) {
            continue;
        }
        dx = other->px - cand_px;
        if (dx < 0) {
            dx = -dx;
        }
        dy = other->py - cand_py;
        if (dy < 0) {
            dy = -dy;
        }
        if (dx < 8 && dy < 8) {
            if (self) {
                int32_t cdx = other->px - self->px;
                int32_t cdy = other->py - self->py;

                if (cdx < 0) {
                    cdx = -cdx;
                }
                if (cdy < 0) {
                    cdy = -cdy;
                }
                if (cdx < 8 && cdy < 8 && (dx + dy) > (cdx + cdy)) {
                    continue;
                }
            }
            return 1;
        }
    }
    return 0;
}

static int compute_mine_queue_goal(const WarSim *sim, const WarSimUnit *unit,
                                   const unsigned char blocked[WAR_GRID_SIDE][WAR_GRID_SIDE],
                                   int *out_gx, int *out_gy,
                                   int *out_ex, int *out_ey, int *out_rank)
{
    const WarSimUnit *mine = NULL;
    const WarSimUnit *depot = NULL;
    uint16_t unit_ref;
    uint16_t mine_ref;
    int ex;
    int ey;
    int rank = 0;
    int my_dist;
    int lane_x[12];
    int lane_y[12];
    int lane_len = 0;
    int i;

    if (!sim || !unit) {
        return 0;
    }
    mine = find_gold_mine_ref((WarSim *)sim, unit->target_ref);
    if (!mine) {
        mine = find_gold_mine((WarSim *)sim, unit->dest_x, unit->dest_y);
    }
    if (!mine || mine->gold == 0) {
        return 0;
    }
    ex = mine->tx + 1;
    ey = mine->ty + 3;
    if (ex < 0 || ey < 0 || ex >= WAR_GRID_SIDE || ey >= WAR_GRID_SIDE ||
        blocked[ey][ex]) {
        nearest_free_goal(blocked, mine->tx + 1, mine->ty + 2, &ex, &ey);
    }
    *out_ex = ex;
    *out_ey = ey;
    unit_ref = (uint16_t)(unit - sim->units + 1);
    mine_ref = (uint16_t)(mine - sim->units + 1);
    my_dist = tile_distance_chebyshev(unit->tx, unit->ty, ex, ey);
    if (mine->active_miner_ref != unit_ref) {
        for (i = 0; i < sim->count; i++) {
            const WarSimUnit *other = &sim->units[i];
            uint16_t oref = (uint16_t)(i + 1);
            int odist;

            if (!other->active || other == unit ||
                other->order != WAR_ORDER_HARVEST ||
                (other->harvest_flags & WAR_HARVEST_GOLD) == 0 ||
                other->carry != 0 || other->target_ref != mine_ref) {
                continue;
            }
            if (mine->active_miner_ref == oref) {
                rank++;
                continue;
            }
            odist = tile_distance_chebyshev(other->tx, other->ty, ex, ey);
            if (odist < my_dist || (odist == my_dist && i < (int)(unit_ref - 1))) {
                rank++;
            }
        }
    }
    *out_rank = rank;
    if (rank == 0) {
        *out_gx = ex;
        *out_gy = ey;
        return 1;
    }
    lane_x[0] = ex;
    lane_y[0] = ey;
    lane_len = 1;
    depot = find_depot_for((WarSim *)sim, unit, WAR_HARVEST_GOLD);
    if (depot) {
        int dtx;
        int dty;
        unsigned char lane_blk[WAR_GRID_SIDE][WAR_GRID_SIDE];

        nearest_footprint_tile(depot, ex, ey, &dtx, &dty);
        nearest_free_goal(blocked, dtx, dty, &dtx, &dty);
        memcpy(lane_blk, blocked, sizeof(lane_blk));
        while (lane_len < 12) {
            int cx = lane_x[lane_len - 1];
            int cy = lane_y[lane_len - 1];
            int nx = cx;
            int ny = cy;
            int reached = 0;

            lane_blk[cy][cx] = 1;
            if (!next_path_step_cost_ex(lane_blk, NULL, sim->terrain_flags, 1,
                                        cx, cy, dtx, dty, &nx, &ny, &reached)) {
                break;
            }
            if (nx == cx && ny == cy) {
                break;
            }
            lane_x[lane_len] = nx;
            lane_y[lane_len] = ny;
            lane_len++;
            if (nx == dtx && ny == dty) {
                break;
            }
        }
    }
    if (rank < lane_len) {
        *out_gx = lane_x[rank];
        *out_gy = lane_y[rank];
    } else {
        int fallback_idx = lane_len - 1;
        *out_gx = lane_x[fallback_idx];
        *out_gy = lane_y[fallback_idx];
    }
    return 1;
}

static uint8_t sim_explored_team_mask(const WarSim *sim, uint8_t owner)
{
    uint8_t mask = 0;
    int i;

    if (owner >= 4) {
        return 0x0fu;
    }
    if (!sim || !sim->lan_mode) {
        return (uint8_t)(1u << owner);
    }
    for (i = 0; i < 4; i++) {
        if (war_sim_are_allies(sim, owner, (uint8_t)i)) {
            mask |= (uint8_t)(1u << i);
        }
    }
    return mask ? mask : (uint8_t)(1u << owner);
}

static int pick_explore_target(const WarSim *sim, WarSimUnit *unit,
                               const unsigned char blocked[WAR_GRID_SIDE][WAR_GRID_SIDE])
{
    uint8_t team_mask;
    uint8_t visited[WAR_MAP_TILES];
    uint16_t queue[WAR_MAP_TILES];
    int head = 0;
    int tail = 0;
    int sx;
    int sy;
    static const int dirs[8][2] = {
        {1, 0}, {-1, 0}, {0, 1}, {0, -1},
        {1, 1}, {1, -1}, {-1, 1}, {-1, -1}
    };

    if (!sim || !unit) {
        return 0;
    }
    team_mask = sim_explored_team_mask(sim, unit->owner);
    sx = unit->tx;
    sy = unit->ty;
    if (sx < 0) {
        sx = 0;
    } else if (sx >= WAR_GRID_SIDE) {
        sx = WAR_GRID_SIDE - 1;
    }
    if (sy < 0) {
        sy = 0;
    } else if (sy >= WAR_GRID_SIDE) {
        sy = WAR_GRID_SIDE - 1;
    }
    memset(visited, 0, sizeof(visited));
    visited[sy * WAR_GRID_SIDE + sx] = 1;
    queue[tail++] = (uint16_t)(sy * WAR_GRID_SIDE + sx);
    while (head < tail) {
        int cur = (int)queue[head++];
        int cx = cur % WAR_GRID_SIDE;
        int cy = cur / WAR_GRID_SIDE;
        int i;

        if ((sim->explored[cy * WAR_MAP_SIZE + cx] & team_mask) == 0 &&
            !blocked[cy][cx]) {
            unit->dest_x = (int16_t)cx;
            unit->dest_y = (int16_t)cy;
            unit->dest_ox = 0;
            unit->dest_oy = 0;
            unit->stuck_ticks = 0;
            return 1;
        }
        for (i = 0; i < 8; i++) {
            int nx = cx + dirs[i][0];
            int ny = cy + dirs[i][1];
            int idx;

            if (nx < 0 || ny < 0 || nx >= WAR_GRID_SIDE ||
                ny >= WAR_GRID_SIDE || blocked[ny][nx]) {
                continue;
            }
            if (dirs[i][0] && dirs[i][1] &&
                (blocked[cy][nx] || blocked[ny][cx])) {
                continue;
            }
            idx = ny * WAR_GRID_SIDE + nx;
            if (visited[idx]) {
                continue;
            }
            visited[idx] = 1;
            queue[tail++] = (uint16_t)idx;
        }
    }
    return 0;
}

static void build_unit_blocked(const WarSim *sim, const WarSimUnit *self,
                               const unsigned char static_blocked[WAR_GRID_SIDE][WAR_GRID_SIDE],
                               unsigned char out_blocked[WAR_GRID_SIDE][WAR_GRID_SIDE],
                               int stationary_only)
{
    int i;
    int count;
    int use_cache;

    memcpy(out_blocked, static_blocked, WAR_GRID_SIDE * WAR_GRID_SIDE);
    if (!sim) {
        return;
    }
    use_cache = sim->tick_cache_ready ? 1 : 0;
    count = use_cache ? sim->tick_mobile_count : sim->count;
    for (i = 0; i < count; i++) {
        const WarSimUnit *other =
            &sim->units[use_cache ? sim->tick_mobile_idx[i] : i];
        int is_stationary;

        if (other == self) {
            continue;
        }
        if (!use_cache &&
            (!other->active || war_sim_is_building(other) ||
             other->type == WAR_SIM_CORPSE_TYPE)) {
            continue;
        }
        is_stationary =
            other->order == WAR_ORDER_IDLE || other->order == WAR_ORDER_STOP ||
            other->order == WAR_ORDER_ATTACK ||
            other->order == WAR_ORDER_REPAIR ||
            (other->order == WAR_ORDER_HARVEST &&
             other->work_ticks < WAR_SIM_HARVEST_TICKS);
        if (stationary_only && !is_stationary) {
            continue;
        }
        if (other->tx >= 0 && other->tx < WAR_GRID_SIDE &&
            other->ty >= 0 && other->ty < WAR_GRID_SIDE) {
            out_blocked[other->ty][other->tx] = 1;
        }
    }
}

static int nearest_attack_goal(const unsigned char blocked[WAR_GRID_SIDE][WAR_GRID_SIDE],
                               const WarSimUnit *target, int from_x, int from_y,
                               int range, int *out_x, int *out_y)
{
    int fw;
    int fh;
    int min_x;
    int max_x;
    int min_y;
    int max_y;
    int best_score = 0x7fffffff;
    int best_x = from_x;
    int best_y = from_y;
    int y;
    int x;

    war_sim_unit_footprint(target->type, &fw, &fh);
    if (range < 1) {
        range = 1;
    }
    min_x = target->tx - range;
    max_x = target->tx + fw - 1 + range;
    min_y = target->ty - range;
    max_y = target->ty + fh - 1 + range;
    if (min_x < 0) {
        min_x = 0;
    }
    if (min_y < 0) {
        min_y = 0;
    }
    if (max_x >= WAR_GRID_SIDE) {
        max_x = WAR_GRID_SIDE - 1;
    }
    if (max_y >= WAR_GRID_SIDE) {
        max_y = WAR_GRID_SIDE - 1;
    }
    for (y = min_y; y <= max_y; y++) {
        for (x = min_x; x <= max_x; x++) {
            int cx;
            int cy;
            int d;
            int score;

            if (blocked[y][x]) {
                continue;
            }
            nearest_footprint_tile(target, x, y, &cx, &cy);
            d = tile_distance_chebyshev(x, y, cx, cy);
            if (d > range) {
                continue;
            }
            score = (x - from_x) * (x - from_x) + (y - from_y) * (y - from_y);
            if (score < best_score) {
                best_score = score;
                best_x = x;
                best_y = y;
            }
        }
    }
    if (best_score != 0x7fffffff) {
        *out_x = best_x;
        *out_y = best_y;
        return 1;
    }
    return 0;
}

static void trigger_yield_for_blocker(
    WarSim *sim, const WarSimUnit *mover, int32_t cand_px, int32_t cand_py,
    const unsigned char blocked[WAR_GRID_SIDE][WAR_GRID_SIDE])
{
    int i;
    int count;
    int use_cache;

    if (!sim || !mover) {
        return;
    }
    use_cache = sim->tick_cache_ready ? 1 : 0;
    count = use_cache ? sim->tick_mobile_count : sim->count;
    for (i = 0; i < count; i++) {
        WarSimUnit *b = &sim->units[use_cache ? sim->tick_mobile_idx[i] : i];
        int32_t dx;
        int32_t dy;
        static const int8_t offs[8][2] = {
            {0, -12}, {0, 12}, {-12, 0}, {12, 0},
            {-10, -10}, {10, -10}, {-10, 10}, {10, 10}
        };
        int k;

        if (b == mover) {
            continue;
        }
        if (!use_cache &&
            (!b->active || war_sim_is_building(b) ||
             b->type == WAR_SIM_CORPSE_TYPE)) {
            continue;
        }
        if (b->order != WAR_ORDER_IDLE || b->yield_active != 0 ||
            !war_sim_are_allies(sim, mover->owner, b->owner)) {
            continue;
        }
        dx = b->px - cand_px;
        if (dx < 0) {
            dx = -dx;
        }
        dy = b->py - cand_py;
        if (dy < 0) {
            dy = -dy;
        }
        if (dx >= 8 || dy >= 8) {
            continue;
        }
        for (k = 0; k < 8; k++) {
            int32_t wx = b->px + offs[k][0];
            int32_t wy = b->py + offs[k][1];
            int wtx;
            int wty;
            int32_t mdx;
            int32_t mdy;

            if (wx < 0 || wy < 0 ||
                wx > (WAR_GRID_SIDE - 1) * WAR_TILE_SIZE ||
                wy > (WAR_GRID_SIDE - 1) * WAR_TILE_SIZE) {
                continue;
            }
            mdx = wx - cand_px;
            if (mdx < 0) {
                mdx = -mdx;
            }
            mdy = wy - cand_py;
            if (mdy < 0) {
                mdy = -mdy;
            }
            if (mdx < 8 && mdy < 8) {
                continue;
            }
            wtx = (int)((wx + 8) / WAR_TILE_SIZE);
            wty = (int)((wy + 8) / WAR_TILE_SIZE);
            if (wtx < 0 || wty < 0 || wtx >= WAR_GRID_SIDE ||
                wty >= WAR_GRID_SIDE || blocked[wty][wtx]) {
                continue;
            }
            if (!half_tile_blocked_at(sim, b, wx, wy, 0)) {
                b->yield_home_px = b->px;
                b->yield_home_py = b->py;
                b->yield_wait_px = wx;
                b->yield_wait_py = wy;
                b->yield_active = 1;
                b->yield_ticks = 28;
                break;
            }
        }
    }
}

static int move_toward_dest(WarSim *sim, WarSimUnit *unit,
                            const unsigned char blocked[WAR_GRID_SIDE][WAR_GRID_SIDE])
{
    unsigned char eff_blocked[WAR_GRID_SIDE][WAR_GRID_SIDE];
    const unsigned char (*move_blk)[WAR_GRID_SIDE] = blocked;
    unsigned char stat_blocked[WAR_GRID_SIDE][WAR_GRID_SIDE];
    uint8_t unit_penalty[WAR_GRID_SIDE][WAR_GRID_SIDE];
    const WarSimUnit *atk_target = NULL;
    int atk_range = 1;
    int is_gold_harvest =
        (unit->order == WAR_ORDER_HARVEST &&
         (unit->harvest_flags & WAR_HARVEST_GOLD) != 0);
    int mine_queue_ok = 0;
    int mine_ex = 0;
    int mine_ey = 0;
    int mine_rank = 0;
    int cur_tx = (int)((unit->px + 8) / WAR_TILE_SIZE);
    int cur_ty = (int)((unit->py + 8) / WAR_TILE_SIZE);
    int base_goal_x = unit->dest_x;
    int base_goal_y = is_gold_harvest ? (unit->dest_y + 1) : unit->dest_y;
    int goal_x = base_goal_x;
    int goal_y = base_goal_y;
    int next_x = cur_tx;
    int next_y = cur_ty;
    int has_path = 0;
    int reached = 0;
    int32_t goal_px;
    int32_t goal_py;
    int32_t target_x;
    int32_t target_y;
    int32_t step;
    int32_t d_before;
    int32_t d_after;
    int32_t cand_px;
    int32_t cand_py;
    int32_t dx = 0;
    int32_t dy = 0;

    if (cur_tx < 0) {
        cur_tx = 0;
    } else if (cur_tx >= WAR_GRID_SIDE) {
        cur_tx = WAR_GRID_SIDE - 1;
    }
    if (cur_ty < 0) {
        cur_ty = 0;
    } else if (cur_ty >= WAR_GRID_SIDE) {
        cur_ty = WAR_GRID_SIDE - 1;
    }
    if (blocked[cur_ty][cur_tx]) {
        int bi;

        memcpy(eff_blocked, blocked, sizeof(eff_blocked));
        eff_blocked[cur_ty][cur_tx] = 0;
        for (bi = 0; bi < sim->count; bi++) {
            const WarSimUnit *b = &sim->units[bi];
            int bw;
            int bh;

            if (!b->active || !war_sim_is_building(b)) {
                continue;
            }
            war_sim_unit_footprint(b->type, &bw, &bh);
            if (cur_tx >= b->tx && cur_tx < b->tx + bw &&
                cur_ty >= b->ty && cur_ty < b->ty + bh) {
                int bx;
                int by;

                for (by = b->ty; by < b->ty + bh; by++) {
                    for (bx = b->tx; bx < b->tx + bw; bx++) {
                        if (bx >= 0 && by >= 0 && bx < WAR_GRID_SIDE &&
                            by < WAR_GRID_SIDE &&
                            (!sim->terrain_flags ||
                             (sim->terrain_flags[by * WAR_MAP_SIZE + bx] &
                              0x03ccu) == 0)) {
                            eff_blocked[by][bx] = 0;
                        }
                    }
                }
            }
        }
        move_blk = eff_blocked;
    }
    if (base_goal_x < 0) {
        base_goal_x = 0;
    } else if (base_goal_x >= WAR_GRID_SIDE) {
        base_goal_x = WAR_GRID_SIDE - 1;
    }
    if (base_goal_y < 0) {
        base_goal_y = 0;
    } else if (base_goal_y >= WAR_GRID_SIDE) {
        base_goal_y = WAR_GRID_SIDE - 1;
    }
    goal_x = base_goal_x;
    goal_y = base_goal_y;

    if (unit->order == WAR_ORDER_ATTACK && unit->target_ref > 0 &&
        unit->target_ref <= WAR_SIM_MAX_UNITS) {
        const WarSimUnit *cand = &sim->units[unit->target_ref - 1];

        if (cand->active) {
            atk_target = cand;
            atk_range = (int)war_sim_unit_range(unit->type);
        }
    }

    if (is_gold_harvest && unit->carry == 0) {
        mine_queue_ok = compute_mine_queue_goal(
            sim, unit, blocked, &goal_x, &goal_y, &mine_ex, &mine_ey,
            &mine_rank);
    }
    if (!mine_queue_ok) {
        if (atk_target) {
            build_unit_blocked(sim, unit, blocked, stat_blocked, 1);
            if (!nearest_attack_goal(stat_blocked, atk_target, cur_tx, cur_ty,
                                     atk_range, &goal_x, &goal_y)) {
                if (!nearest_attack_goal(blocked, atk_target, cur_tx, cur_ty,
                                         atk_range, &goal_x, &goal_y)) {
                    nearest_free_goal(blocked, base_goal_x, base_goal_y,
                                      &goal_x, &goal_y);
                }
            }
        } else if (unit->order == WAR_ORDER_RETURN ||
                   unit->order == WAR_ORDER_REPAIR) {
            build_unit_blocked(sim, unit, blocked, stat_blocked, 1);
            nearest_free_goal(stat_blocked, base_goal_x, base_goal_y,
                              &goal_x, &goal_y);
            if (stat_blocked[goal_y][goal_x]) {
                nearest_free_goal(blocked, base_goal_x, base_goal_y,
                                  &goal_x, &goal_y);
            }
        } else {
            nearest_free_goal(move_blk, base_goal_x, base_goal_y,
                              &goal_x, &goal_y);
        }
    }

    if (cur_tx == goal_x && cur_ty == goal_y) {
        has_path = 1;
        reached = 1;
        next_x = goal_x;
        next_y = goal_y;
    } else if (tile_distance_chebyshev(cur_tx, cur_ty, goal_x, goal_y) == 1 &&
               !move_blk[goal_y][goal_x] &&
               (cur_tx == goal_x || cur_ty == goal_y ||
                (!move_blk[cur_ty][goal_x] && !move_blk[goal_y][cur_tx]))) {
        has_path = 1;
        reached = 1;
        next_x = goal_x;
        next_y = goal_y;
    } else if (unit->path_ttl > 0 && unit->path_cur_x == cur_tx &&
               unit->path_cur_y == cur_ty && unit->path_goal_x == goal_x &&
               unit->path_goal_y == goal_y && unit->path_next_x >= 0 &&
               unit->path_next_y >= 0 && unit->path_next_x < WAR_GRID_SIDE &&
               unit->path_next_y < WAR_GRID_SIDE &&
               !move_blk[unit->path_next_y][unit->path_next_x] &&
               unit->stuck_ticks < 2u) {
        has_path = 1;
        next_x = unit->path_next_x;
        next_y = unit->path_next_y;
        unit->path_ttl--;
    } else {
        build_unit_penalty(sim, unit, unit_penalty, 1);
        has_path = next_path_step_cost_ex(
            move_blk, unit_penalty, sim->terrain_flags, is_gold_worker(unit),
            cur_tx, cur_ty, goal_x, goal_y, &next_x, &next_y, &reached);
        if (!has_path) {
            has_path = next_path_step_cost_ex(
                move_blk, NULL, sim->terrain_flags, is_gold_worker(unit),
                cur_tx, cur_ty, goal_x, goal_y, &next_x, &next_y, &reached);
        }
        unit->path_cur_x = (int16_t)cur_tx;
        unit->path_cur_y = (int16_t)cur_ty;
        unit->path_goal_x = (int16_t)goal_x;
        unit->path_goal_y = (int16_t)goal_y;
        unit->path_next_x = (int16_t)next_x;
        unit->path_next_y = (int16_t)next_y;
        unit->path_ttl = has_path ? 8u : 0u;
    }

    goal_px = (int32_t)goal_x * WAR_TILE_SIZE;
    goal_py = (int32_t)goal_y * WAR_TILE_SIZE;
    if (goal_x == base_goal_x && goal_y == base_goal_y && !mine_queue_ok) {
        goal_px += (int32_t)unit->dest_ox;
        goal_py += (int32_t)unit->dest_oy;
    }
    if (goal_px < 0) {
        goal_px = 0;
    } else if (goal_px > (WAR_GRID_SIDE - 1) * WAR_TILE_SIZE) {
        goal_px = (WAR_GRID_SIDE - 1) * WAR_TILE_SIZE;
    }
    if (goal_py < 0) {
        goal_py = 0;
    } else if (goal_py > (WAR_GRID_SIDE - 1) * WAR_TILE_SIZE) {
        goal_py = (WAR_GRID_SIDE - 1) * WAR_TILE_SIZE;
    }
    if (cur_tx == goal_x && cur_ty == goal_y && !mine_queue_ok &&
        half_tile_blocked_at(sim, unit, goal_px, goal_py, 1)) {
        static const int8_t slots[8][2] = {
            {-8, 0}, {8, 0}, {0, -8}, {0, 8},
            {-8, -8}, {8, -8}, {-8, 8}, {8, 8}
        };
        int si;

        for (si = 0; si < 8; si++) {
            int32_t spx = (int32_t)goal_x * WAR_TILE_SIZE + slots[si][0];
            int32_t spy = (int32_t)goal_y * WAR_TILE_SIZE + slots[si][1];
            int stx;
            int sty;

            if (spx < 0) {
                spx = 0;
            } else if (spx > (WAR_GRID_SIDE - 1) * WAR_TILE_SIZE) {
                spx = (WAR_GRID_SIDE - 1) * WAR_TILE_SIZE;
            }
            if (spy < 0) {
                spy = 0;
            } else if (spy > (WAR_GRID_SIDE - 1) * WAR_TILE_SIZE) {
                spy = (WAR_GRID_SIDE - 1) * WAR_TILE_SIZE;
            }
            stx = (int)((spx + 8) / WAR_TILE_SIZE);
            sty = (int)((spy + 8) / WAR_TILE_SIZE);
            if (!move_blk[sty][stx] &&
                !half_tile_blocked_at(sim, unit, spx, spy, 1)) {
                goal_px = spx;
                goal_py = spy;
                break;
            }
        }
    }

    if (has_path) {
        if (next_x == goal_x && next_y == goal_y) {
            target_x = goal_px;
            target_y = goal_py;
        } else {
            target_x = (int32_t)next_x * WAR_TILE_SIZE;
            target_y = (int32_t)next_y * WAR_TILE_SIZE;
        }
    } else {
        target_x = (int32_t)cur_tx * WAR_TILE_SIZE;
        target_y = (int32_t)cur_ty * WAR_TILE_SIZE;
    }

    d_before = (unit->px < goal_px ? goal_px - unit->px : unit->px - goal_px) +
               (unit->py < goal_py ? goal_py - unit->py : unit->py - goal_py);
    step = unit_move_step(sim, unit);
    cand_px = unit->px;
    cand_py = unit->py;
    int blocked_step = 0;

    step_toward_amount(&cand_px, target_x, step);
    step_toward_amount(&cand_py, target_y, step);
    {
        int ignore_mov =
            (unit->stuck_ticks >= 10 || unit->order == WAR_ORDER_RETURN ||
             (is_gold_harvest && mine_queue_ok && mine_rank == 0))
                ? 1
                : 0;
        int ntx = (int)((cand_px + 8) / WAR_TILE_SIZE);
        int nty = (int)((cand_py + 8) / WAR_TILE_SIZE);

        if (ntx < 0 || nty < 0 || ntx >= WAR_GRID_SIDE ||
            nty >= WAR_GRID_SIDE ||
            ((ntx != cur_tx || nty != cur_ty) && move_blk[nty][ntx]) ||
            half_tile_blocked_at(sim, unit, cand_px, cand_py, ignore_mov)) {
            blocked_step = 1;
        }
        if (blocked_step && (cand_px != unit->px || cand_py != unit->py)) {
            int32_t vx = cand_px - unit->px;
            int32_t vy = cand_py - unit->py;
            int32_t alt[6][2];
            int max_alt = 6;
            int ai;
            int found_alt = 0;

            trigger_yield_for_blocker(sim, unit, cand_px, cand_py, move_blk);

            alt[0][0] = unit->px + vx;
            alt[0][1] = unit->py;
            alt[1][0] = unit->px;
            alt[1][1] = unit->py + vy;
            if (vx != 0 && vy == 0) {
                alt[2][0] = unit->px;
                alt[2][1] = unit->py - step;
                alt[3][0] = unit->px;
                alt[3][1] = unit->py + step;
            } else if (vy != 0 && vx == 0) {
                alt[2][0] = unit->px - step;
                alt[2][1] = unit->py;
                alt[3][0] = unit->px + step;
                alt[3][1] = unit->py;
            } else {
                alt[2][0] = cand_px - vy;
                alt[2][1] = cand_py + vx;
                alt[3][0] = cand_px + vy;
                alt[3][1] = cand_py - vx;
            }
            alt[4][0] = unit->px + (vy != 0 ? (vy > 0 ? step : -step) : 0);
            alt[4][1] = unit->py + (vx != 0 ? (vx > 0 ? -step : step) : 0);
            alt[5][0] = unit->px - (vy != 0 ? (vy > 0 ? step : -step) : 0);
            alt[5][1] = unit->py - (vx != 0 ? (vx > 0 ? -step : step) : 0);

            for (ai = 0; ai < max_alt; ai++) {
                int32_t apx = alt[ai][0];
                int32_t apy = alt[ai][1];
                int atx;
                int aty;

                if (apx == unit->px && apy == unit->py) {
                    continue;
                }
                if (apx < 0 || apy < 0 ||
                    apx > (WAR_GRID_SIDE - 1) * WAR_TILE_SIZE ||
                    apy > (WAR_GRID_SIDE - 1) * WAR_TILE_SIZE) {
                    continue;
                }
                atx = (int)((apx + 8) / WAR_TILE_SIZE);
                aty = (int)((apy + 8) / WAR_TILE_SIZE);
                if (atx < 0 || aty < 0 || atx >= WAR_GRID_SIDE ||
                    aty >= WAR_GRID_SIDE ||
                    ((atx != cur_tx || aty != cur_ty) && move_blk[aty][atx])) {
                    continue;
                }
                if (!half_tile_blocked_at(sim, unit, apx, apy, ignore_mov)) {
                    cand_px = apx;
                    cand_py = apy;
                    found_alt = 1;
                    break;
                }
            }
            if (!found_alt) {
                if (unit->stuck_ticks >= 20 &&
                    !move_blk[nty < 0 ? 0 : (nty >= WAR_GRID_SIDE ? WAR_GRID_SIDE - 1 : nty)]
                             [ntx < 0 ? 0 : (ntx >= WAR_GRID_SIDE ? WAR_GRID_SIDE - 1 : ntx)]) {
                    /* allow passing through to break deadlock */
                } else {
                    cand_px = unit->px;
                    cand_py = unit->py;
                }
            }
        }
    }
    dx = cand_px - unit->px;
    dy = cand_py - unit->py;
    unit->px = cand_px;
    unit->py = cand_py;
    {
        int new_tx = (int)((unit->px + 8) / WAR_TILE_SIZE);
        int new_ty = (int)((unit->py + 8) / WAR_TILE_SIZE);

        if (new_tx < 0) {
            new_tx = 0;
        } else if (new_tx >= WAR_GRID_SIDE) {
            new_tx = WAR_GRID_SIDE - 1;
        }
        if (new_ty < 0) {
            new_ty = 0;
        } else if (new_ty >= WAR_GRID_SIDE) {
            new_ty = WAR_GRID_SIDE - 1;
        }
        if (new_tx != cur_tx || new_ty != cur_ty) {
            unit->prev_tile_x = (int16_t)cur_tx;
            unit->prev_tile_y = (int16_t)cur_ty;
        }
        unit->tx = (int16_t)new_tx;
        unit->ty = (int16_t)new_ty;
    }
    d_after = (unit->px < goal_px ? goal_px - unit->px : unit->px - goal_px) +
              (unit->py < goal_py ? goal_py - unit->py : unit->py - goal_py);
    if (!blocked_step && d_after < d_before) {
        unit->stuck_ticks = 0;
    } else if (blocked_step || (dx == 0 && dy == 0) ||
               (unit->tx == unit->prev_tile_x &&
                unit->ty == unit->prev_tile_y && d_after >= d_before)) {
        if (unit->stuck_ticks < 255u) {
            unit->stuck_ticks++;
        }
    }
    if (dx != 0 || dy != 0) {
        int32_t gdx = goal_px - (unit->px - dx);
        int32_t gdy = goal_py - (unit->py - dy);

        if (dx * gdx + dy * gdy > 0 || unit->stuck_ticks >= 4u) {
            face_toward(unit, dx, dy);
        }
        set_walk_anim(unit);
    } else {
        unit->frame = 0;
        if (unit->order == WAR_ORDER_MOVE &&
            tile_distance_chebyshev(unit->tx, unit->ty, base_goal_x,
                                    base_goal_y) <= 4 &&
            unit->stuck_ticks >= 16u) {
            return 1;
        }
        if (unit->order == WAR_ORDER_MOVE && !has_path &&
            tile_distance_chebyshev(cur_tx, cur_ty, base_goal_x,
                                    base_goal_y) <= 2) {
            return 1;
        }
    }
    if (unit->order == WAR_ORDER_MOVE && unit->stuck_ticks >= 48u) {
        return 1;
    }
    if (mine_queue_ok && mine_rank > 0) {
        return 0;
    }
    return unit->px == goal_px && unit->py == goal_py;
}

static void repair_arrived(WarSim *sim, WarSimUnit *unit)
{
    WarSimUnit *target;
    uint16_t max_hp;

    if (!is_gold_worker(unit) || unit->target_ref == 0 ||
        unit->target_ref > WAR_SIM_MAX_UNITS) {
        unit->target_ref = 0;
        pop_unit_queued_order(sim, unit);
        return;
    }
    target = &sim->units[unit->target_ref - 1];
    if (!target->active || !war_sim_is_building(target) ||
        target->owner != unit->owner ||
        target->type == WAR_SIM_GOLD_MINE_TYPE) {
        unit->target_ref = 0;
        pop_unit_queued_order(sim, unit);
        return;
    }
    max_hp = war_sim_unit_max_hp(target->type);
    if (target->hp >= max_hp) {
        target->hp = max_hp;
        target->under_construction = 0;
        unit->target_ref = 0;
        pop_unit_queued_order(sim, unit);
        return;
    }
    face_toward(unit, target->px - unit->px, target->py - unit->py);
    set_work_anim(unit);
    if (target->under_construction) {
        uint16_t step = (uint16_t)(max_hp / WAR_SIM_BUILD_TICKS);

        if (step < 2u) {
            step = 2u;
        }
        if (target->hp + step >= max_hp) {
            target->hp = max_hp;
            target->under_construction = 0;
            unit->target_ref = 0;
            emit_sound(sim, WAR_SND_WORK_COMPLETE, target->type, target->owner,
                       target->tx, target->ty);
            pop_unit_queued_order(sim, unit);
        } else {
            target->hp = (uint16_t)(target->hp + step);
        }
        return;
    }
    if ((sim->tick % 4u) != 0) {
        return;
    }
    if (unit->owner >= 5 || sim->lumber[unit->owner] < 1 ||
        war_sim_player_gold(sim, unit->owner) < 1) {
        unit->target_ref = 0;
        pop_unit_queued_order(sim, unit);
        return;
    }
    deduct_player_gold(sim, unit->owner, 1);
    sim->lumber[unit->owner] -= 1;
    if (target->hp + 8u >= max_hp) {
        target->hp = max_hp;
        unit->target_ref = 0;
        pop_unit_queued_order(sim, unit);
    } else {
        target->hp = (uint16_t)(target->hp + 8u);
    }
}

static uint32_t research_cost_at_level(uint8_t row, uint8_t level)
{
    static const uint16_t spell_costs[6] = {
        750, 1500, 3000, 750, 1500, 3000
    };

    if (row >= 10) {
        return 0;
    }
    if (row >= 3 && row <= 8) {
        return level == 0 ? spell_costs[row - 3] : 0;
    }
    if (level == 0) {
        return 750;
    }
    if (level == 1) {
        return 1500;
    }
    return 0;
}

static int building_queued_research_count(const WarSim *sim, uint8_t owner,
                                          uint8_t row)
{
    int count = 0;
    int i;

    if (!sim) {
        return 0;
    }
    for (i = 0; i < sim->count; i++) {
        const WarSimUnit *u = &sim->units[i];
        int q;

        if (!u->active || u->owner != owner || !war_sim_is_building(u)) {
            continue;
        }
        if (u->research_queued && u->research_row == row) {
            count++;
        }
        for (q = 0; q < (int)u->train_queue_count; q++) {
            if (u->train_queue[q].kind == 1 && u->train_queue[q].arg == row) {
                count++;
            }
        }
    }
    return count;
}

static int building_pop_next_prod(WarSimUnit *unit)
{
    int k;

    if (!unit || unit->train_queue_count == 0) {
        unit->order = WAR_ORDER_IDLE;
        return 0;
    }
    {
        uint8_t kind = unit->train_queue[0].kind;
        uint8_t arg = unit->train_queue[0].arg;
        uint8_t qseat = unit->train_queue[0].seat;

        for (k = 1; k < (int)unit->train_queue_count; k++) {
            unit->train_queue[k - 1] = unit->train_queue[k];
        }
        unit->train_queue_count--;
        if (kind == 0) {
            unit->train_type = arg;
            unit->train_ticks = unit_train_duration(arg);
            unit->train_total = unit->train_ticks;
            unit->train_queued = 1;
            unit->train_seat = qseat;
            unit->order = WAR_ORDER_TRAIN;
            unit->target_ref = 0;
        } else {
            unit->research_row = arg;
            unit->research_ticks = research_duration(arg);
            unit->research_total = unit->research_ticks;
            unit->research_queued = 1;
            unit->research_seat = qseat;
            unit->order = WAR_ORDER_RESEARCH;
            unit->target_ref = 0;
        }
    }
    return 1;
}

static void step_yield_unit(WarSim *sim, WarSimUnit *unit,
                            const unsigned char blocked[WAR_GRID_SIDE][WAR_GRID_SIDE])
{
    int32_t tx_px;
    int32_t ty_px;
    int32_t nx;
    int32_t ny;
    int ntx;
    int nty;

    if (!sim || !unit || unit->yield_active == 0) {
        return;
    }
    if (unit->yield_active == 1) {
        int i;
        int count = sim->tick_cache_ready ? sim->tick_mobile_count : sim->count;
        int blocker_near = 0;

        for (i = 0; i < count; i++) {
            const WarSimUnit *other =
                &sim->units[sim->tick_cache_ready ? sim->tick_mobile_idx[i] : i];
            int32_t dx;
            int32_t dy;

            if (other == unit || !other->active ||
                other->order == WAR_ORDER_IDLE ||
                !war_sim_are_allies(sim, unit->owner, other->owner)) {
                continue;
            }
            dx = other->px - unit->yield_home_px;
            if (dx < 0) {
                dx = -dx;
            }
            dy = other->py - unit->yield_home_py;
            if (dy < 0) {
                dy = -dy;
            }
            if (dx < 24 && dy < 24) {
                blocker_near = 1;
                break;
            }
        }
        if (blocker_near) {
            if (unit->yield_ticks < 12) {
                unit->yield_ticks = 12;
            }
        } else if (unit->yield_ticks > 0) {
            unit->yield_ticks--;
        }
        if (unit->yield_ticks == 0) {
            unit->yield_active = 2;
            unit->yield_ticks = 48;
        }
    } else if (unit->yield_active == 2) {
        if (unit->yield_ticks > 0) {
            unit->yield_ticks--;
        }
        if (unit->yield_ticks == 0) {
            unit->yield_active = 0;
            unit->frame = 0;
            return;
        }
    }
    tx_px = unit->yield_active == 1 ? unit->yield_wait_px : unit->yield_home_px;
    ty_px = unit->yield_active == 1 ? unit->yield_wait_py : unit->yield_home_py;
    if (unit->px == tx_px && unit->py == ty_px) {
        unit->frame = 0;
        if (unit->yield_active == 2) {
            unit->yield_active = 0;
            unit->yield_ticks = 0;
        }
        return;
    }
    nx = unit->px;
    ny = unit->py;
    step_toward_amount(&nx, tx_px, 1);
    step_toward_amount(&ny, ty_px, 1);
    ntx = (int)((nx + 8) / WAR_TILE_SIZE);
    nty = (int)((ny + 8) / WAR_TILE_SIZE);
    if (ntx < 0 || nty < 0 || ntx >= WAR_GRID_SIDE || nty >= WAR_GRID_SIDE ||
        blocked[nty][ntx] || half_tile_blocked_at(sim, unit, nx, ny, 0)) {
        nx = unit->px;
        ny = unit->py;
        step_toward_amount(&nx, tx_px, 1);
        ntx = (int)((nx + 8) / WAR_TILE_SIZE);
        nty = (int)((ny + 8) / WAR_TILE_SIZE);
        if (nx == unit->px || ntx < 0 || nty < 0 ||
            ntx >= WAR_GRID_SIDE || nty >= WAR_GRID_SIDE ||
            blocked[nty][ntx] || half_tile_blocked_at(sim, unit, nx, ny, 0)) {
            nx = unit->px;
            ny = unit->py;
            step_toward_amount(&ny, ty_px, 1);
            ntx = (int)((nx + 8) / WAR_TILE_SIZE);
            nty = (int)((ny + 8) / WAR_TILE_SIZE);
            if (ny == unit->py || ntx < 0 || nty < 0 ||
                ntx >= WAR_GRID_SIDE || nty >= WAR_GRID_SIDE ||
                blocked[nty][ntx] ||
                half_tile_blocked_at(sim, unit, nx, ny, 0)) {
                unit->frame = 0;
                return;
            }
        }
    }
    face_toward(unit, nx - unit->px, ny - unit->py);
    set_walk_anim(unit);
    unit->px = nx;
    unit->py = ny;
    unit->tx = (int16_t)ntx;
    unit->ty = (int16_t)nty;
    unit->dest_x = unit->tx;
    unit->dest_y = unit->ty;
    if (unit->yield_active == 2 && unit->px == unit->yield_home_px &&
        unit->py == unit->yield_home_py) {
        unit->yield_active = 0;
        unit->yield_ticks = 0;
        unit->frame = 0;
    }
}

static void update_unit(WarSim *sim, WarSimUnit *unit,
                        const unsigned char blocked[WAR_GRID_SIDE][WAR_GRID_SIDE])
{
    WarSimUnit *target;
    int building;

    if (!unit->active) {
        return;
    }
    if (unit->type == WAR_SIM_CORPSE_TYPE) {
        if (unit->corpse_ticks > 0) {
            unit->corpse_ticks--;
            if (unit->corpse_ticks == 0) {
                unit->active = 0;
            }
        }
        return;
    }
    if (unit->invis_ticks > 0) {
        unit->invis_ticks--;
    }
    if (unit->unholy_ticks > 0) {
        unit->unholy_ticks--;
    }
    if (unit->reveal_ticks > 0) {
        unit->reveal_ticks--;
    }
    if (unit->attack_cooldown > 0) {
        unit->attack_cooldown--;
    }
    if (war_sim_is_caster(unit->type) && unit->mana < 255 &&
        (sim->tick % 16u) == 0) {
        unit->mana++;
    }
    building = war_sim_is_building(unit);
    if (unit->order == WAR_ORDER_IDLE) {
        unit->frame = 0;
    }
    if (unit->order == WAR_ORDER_IDLE &&
        !building && !is_gold_worker(unit) && unit->owner < 4 &&
        (sim->ai_player_mask & (1u << unit->owner)) == 0) {
        if (unit->type == 0x0c && (sim->tick % 16u) == 0 &&
            war_sim_can_cast_spell(sim, unit, 0x11) && unit->mana >= 3) {
            int best_h = -1;
            int worst_def = 0;
            int j;

            for (j = 0; j < sim->count; j++) {
                const WarSimUnit *cand = &sim->units[j];
                uint16_t max_hp;
                int def;

                if (!cand->active || war_sim_is_building(cand) ||
                    cand->type == WAR_SIM_CORPSE_TYPE ||
                    !war_sim_are_allies(sim, unit->owner, cand->owner)) {
                    continue;
                }
                max_hp = war_sim_unit_max_hp(cand->type);
                def = (int)max_hp - (int)cand->hp;
                if (def > worst_def &&
                    tile_distance_chebyshev(unit->tx, unit->ty, cand->tx,
                                            cand->ty) <= 5) {
                    worst_def = def;
                    best_h = j;
                }
            }
            if (best_h >= 0) {
                const WarSimUnit *injured = &sim->units[best_h];

                face_toward(unit, injured->tx - unit->tx,
                            injured->ty - unit->ty);
                cast_spell_execute(sim, unit, 0x11, injured->tx, injured->ty,
                                   (uint16_t)(best_h + 1));
                return;
            }
        }
        if (unit->type == 0x0d && (sim->tick % 16u) == 0 &&
            war_sim_can_cast_spell(sim, unit, 0x14) && unit->mana >= 70) {
            int j;

            for (j = 0; j < sim->count; j++) {
                const WarSimUnit *corpse = &sim->units[j];

                if (!corpse->active || corpse->type != WAR_SIM_CORPSE_TYPE) {
                    continue;
                }
                if (tile_distance_chebyshev(unit->tx, unit->ty, corpse->tx,
                                            corpse->ty) <= 5) {
                    face_toward(unit, corpse->tx - unit->tx,
                                corpse->ty - unit->ty);
                    cast_spell_execute(sim, unit, 0x14, corpse->tx, corpse->ty,
                                       0);
                    return;
                }
            }
        }
        if (sim->ai_enabled || sim->lan_mode) {
            int aggro = 5;
            int best = -1;
            int best_dist = aggro + 1;
            int j;

            for (j = 0; j < sim->count; j++) {
                const WarSimUnit *cand = &sim->units[j];
                int cx;
                int cy;
                int d;

                if (!cand->active ||
                    war_sim_are_allies(sim, unit->owner, cand->owner) ||
                    cand->owner >= 4 || cand->invis_ticks > 0 ||
                    cand->type == WAR_SIM_CORPSE_TYPE || is_gold_mine(cand)) {
                    continue;
                }
                nearest_footprint_tile(cand, unit->tx, unit->ty, &cx, &cy);
                d = tile_distance_chebyshev(unit->tx, unit->ty, cx, cy);
                if (d <= aggro && d < best_dist) {
                    best_dist = d;
                    best = j;
                }
            }
            if (best >= 0) {
                const WarSimUnit *tgt = &sim->units[best];

                unit->order = WAR_ORDER_ATTACK;
                unit->target_ref = (uint16_t)(best + 1);
                unit->dest_x = tgt->tx;
                unit->dest_y = tgt->ty;
                unit->yield_active = 0;
                unit->yield_ticks = 0;
                face_toward(unit, tgt->tx - unit->tx, tgt->ty - unit->ty);
                return;
            }
        }
    }
    if (unit->order == WAR_ORDER_IDLE && !building && unit->yield_active != 0) {
        step_yield_unit(sim, unit, blocked);
        return;
    }
    if (unit->order == WAR_ORDER_TRAIN) {
        if (!building || unit->under_construction || !unit->train_queued ||
            unit->train_ticks <= 0) {
            unit->order = WAR_ORDER_IDLE;
            unit->train_queued = 0;
            unit->train_type = 0;
            unit->train_ticks = 0;
            unit->train_total = 0;
            return;
        }
        if ((sim->tick % 4u) == 0) {
            unit->train_ticks--;
        }
        if (unit->train_ticks == 0) {
            if (!spawn_trained_unit(sim, unit, unit->train_type, blocked)) {
                unit->train_ticks = 1;
                return;
            }
            emit_sound(sim, WAR_SND_TRAIN_COMPLETE, unit->train_type,
                       unit->owner, unit->tx, unit->ty);
            unit->train_queued = 0;
            unit->train_type = 0;
            unit->train_total = 0;
            building_pop_next_prod(unit);
        }
        return;
    }
    if (unit->order == WAR_ORDER_RESEARCH) {
        if (!building || unit->under_construction || !unit->research_queued ||
            unit->research_ticks <= 0) {
            unit->order = WAR_ORDER_IDLE;
            unit->research_queued = 0;
            unit->research_row = 0;
            unit->research_ticks = 0;
            unit->research_total = 0;
            return;
        }
        if ((sim->tick % 4u) == 0) {
            unit->research_ticks--;
        }
        if (unit->research_ticks == 0) {
            if (unit->owner < 5 && unit->research_row < 10) {
                uint8_t cap = (unit->research_row >= 3 &&
                               unit->research_row <= 8)
                                  ? 1
                                  : 2;

                if (sim->upgrades[unit->owner][unit->research_row] < cap) {
                    sim->upgrades[unit->owner][unit->research_row]++;
                }
            }
            emit_sound(sim, WAR_SND_RESEARCH_COMPLETE, unit->type, unit->owner,
                       unit->tx, unit->ty);
            unit->research_queued = 0;
            unit->research_row = 0;
            unit->research_total = 0;
            building_pop_next_prod(unit);
        }
        return;
    }
    if (unit->order == WAR_ORDER_STOP) {
        unit->order = WAR_ORDER_IDLE;
        unit->frame = 0;
        unit->dest_x = unit->tx;
        unit->dest_y = unit->ty;
        unit->target_ref = 0;
        return;
    }
    if (building && (unit->order == WAR_ORDER_MOVE ||
                     unit->order == WAR_ORDER_HARVEST ||
                     unit->order == WAR_ORDER_RETURN ||
                     unit->order == WAR_ORDER_REPAIR)) {
        unit->order = WAR_ORDER_IDLE;
        unit->dest_x = unit->tx;
        unit->dest_y = unit->ty;
        unit->target_ref = 0;
        return;
    }
    if (unit->order == WAR_ORDER_REPAIR) {
        if (unit->target_ref == 0 || unit->target_ref > WAR_SIM_MAX_UNITS) {
            unit->target_ref = 0;
            pop_unit_queued_order(sim, unit);
            return;
        }
        target = &sim->units[unit->target_ref - 1];
        if (!target->active || !war_sim_is_building(target) ||
            target->owner != unit->owner ||
            target->type == WAR_SIM_GOLD_MINE_TYPE) {
            unit->target_ref = 0;
            pop_unit_queued_order(sim, unit);
            return;
        }
        unit->dest_x = target->tx;
        unit->dest_y = target->ty;
    }
    if (unit->order == WAR_ORDER_SPELL) {
        int tx_goal = unit->dest_x;
        int ty_goal = unit->dest_y;
        int dist;
        int range = (unit->spell_id == 0x1a || unit->spell_id == 0x1b ||
                     unit->spell_id == 0x14)
                        ? 6
                        : 4;

        if (building || !war_sim_is_caster(unit->type) ||
            !war_sim_can_cast_spell(sim, unit, unit->spell_id)) {
            unit->target_ref = 0;
            unit->spell_id = 0;
            pop_unit_queued_order(sim, unit);
            return;
        }
        if (war_sim_spell_targets_unit(unit->spell_id)) {
            if (unit->target_ref == 0 || unit->target_ref > WAR_SIM_MAX_UNITS ||
                !sim->units[unit->target_ref - 1].active) {
                unit->target_ref = 0;
                unit->spell_id = 0;
                pop_unit_queued_order(sim, unit);
                return;
            }
            tx_goal = sim->units[unit->target_ref - 1].tx;
            ty_goal = sim->units[unit->target_ref - 1].ty;
            unit->dest_x = (int16_t)tx_goal;
            unit->dest_y = (int16_t)ty_goal;
        }
        dist = tile_distance_chebyshev(unit->tx, unit->ty, tx_goal, ty_goal);
        if (dist <= range) {
            face_toward(unit, tx_goal - unit->tx, ty_goal - unit->ty);
            unit->reveal_ticks = 60u;
            cast_spell_execute(sim, unit, unit->spell_id, (int16_t)tx_goal,
                               (int16_t)ty_goal, unit->target_ref);
            unit->target_ref = 0;
            unit->spell_id = 0;
            pop_unit_queued_order(sim, unit);
            return;
        }
    }
    if (unit->order == WAR_ORDER_ATTACK) {
        int cx;
        int cy;
        int range;
        int dist;

        if (unit->target_ref == 0 && !building) {
            int aggro = 5;
            int best = -1;
            int best_dist = aggro + 1;
            int targeting_wall =
                (sim->terrain && sim->terrain_flags &&
                 unit->dest_x >= 0 && unit->dest_y >= 0 &&
                 unit->dest_x < WAR_GRID_SIDE &&
                 unit->dest_y < WAR_GRID_SIDE &&
                 (sim->terrain_flags[unit->dest_y * WAR_MAP_SIZE +
                                     unit->dest_x] &
                  0x000cu) == 0x000cu);
            int j;

            if (!targeting_wall) {
                for (j = 0; j < sim->count; j++) {
                    const WarSimUnit *cand = &sim->units[j];
                    int d;

                    if (!cand->active ||
                        war_sim_are_allies(sim, unit->owner, cand->owner) ||
                        cand->owner >= 4 || cand->invis_ticks > 0 ||
                        cand->type == WAR_SIM_CORPSE_TYPE ||
                        is_gold_mine(cand)) {
                        continue;
                    }
                    nearest_footprint_tile(cand, unit->tx, unit->ty, &cx, &cy);
                    d = tile_distance_chebyshev(unit->tx, unit->ty, cx, cy);
                    if (d <= aggro && d < best_dist) {
                        best_dist = d;
                        best = j;
                    }
                }
            }
            if (best >= 0) {
                unit->target_ref = (uint16_t)(best + 1);
                face_toward(unit, sim->units[best].tx - unit->tx,
                            sim->units[best].ty - unit->ty);
            } else if (targeting_wall &&
                       tile_distance_chebyshev(unit->tx, unit->ty, unit->dest_x,
                                               unit->dest_y) <=
                           (int)war_sim_unit_range(unit->type)) {
                face_toward(unit, unit->dest_x - unit->tx,
                            unit->dest_y - unit->ty);
                set_attack_anim(unit);
                if (unit->attack_cooldown == 0) {
                    uint16_t dmg = war_sim_unit_damage(sim, unit);

                    emit_sound(sim, WAR_SND_ATTACK, unit->type, unit->owner,
                               unit->tx, unit->ty);
                    war_terrain_damage_wall(sim->terrain, unit->dest_x,
                                            unit->dest_y, (int)dmg);
                    if ((sim->terrain_flags[unit->dest_y * WAR_MAP_SIZE +
                                            unit->dest_x] &
                         0x000cu) != 0x000cu) {
                        pop_unit_queued_order(sim, unit);
                    }
                    unit->attack_cooldown =
                        unit_attack_cooldown_ticks(unit->type);
                }
                return;
            } else {
                if (move_toward_dest(sim, unit, blocked)) {
                    pop_unit_queued_order(sim, unit);
                }
                return;
            }
        }
        if (unit->target_ref == 0 || unit->target_ref > WAR_SIM_MAX_UNITS) {
            unit->target_ref = 0;
            pop_unit_queued_order(sim, unit);
            return;
        }
        target = &sim->units[unit->target_ref - 1];
        if (!target->active || target == unit || is_gold_mine(target) ||
            target->type == WAR_SIM_CORPSE_TYPE ||
            (target->invis_ticks > 0 &&
             !war_sim_are_allies(sim, unit->owner, target->owner))) {
            unit->target_ref = 0;
            pop_unit_queued_order(sim, unit);
            return;
        }
        nearest_footprint_tile(target, unit->tx, unit->ty, &cx, &cy);
        if (!building) {
            unit->dest_x = (int16_t)cx;
            unit->dest_y = (int16_t)cy;
        }
        range = (int)war_sim_unit_range(unit->type);
        dist = tile_distance_chebyshev(unit->tx, unit->ty, cx, cy);
        if (dist <= range) {
            face_toward(unit, cx - unit->tx, cy - unit->ty);
            set_attack_anim(unit);
            if (unit->attack_cooldown == 0) {
                uint16_t dmg = war_sim_unit_damage(sim, unit);
                uint8_t cd = unit_attack_cooldown_ticks(unit->type);

                unit->invis_ticks = 0;
                unit->reveal_ticks = 60u;
                emit_sound(sim, WAR_SND_ATTACK, unit->type, unit->owner,
                           unit->tx, unit->ty);
                if (range > 1) {
                    uint8_t fx_kind =
                        (unit->type == 4 || unit->type == 5)
                            ? WAR_FX_PROJECTILE_BOULDER
                            : (war_sim_is_caster(unit->type) ||
                                       unit->type == 0x18
                                   ? WAR_FX_PROJECTILE_MAGIC
                                   : (unit->type == 9
                                          ? WAR_FX_PROJECTILE_SPEAR
                                          : WAR_FX_PROJECTILE_ARROW));
                    int32_t sx = unit->px + 8;
                    int32_t sy = unit->py + 8;
                    int32_t txp = cx * WAR_TILE_SIZE + 8;
                    int32_t typ = cy * WAR_TILE_SIZE + 8;

                    add_fx(sim, fx_kind, sx, sy, txp, typ, 20);
                    emit_sound(sim, WAR_SND_HIT, unit->type, unit->owner,
                               (int16_t)cx, (int16_t)cy);
                }
                if (sim->ai_enabled && unit->owner >= 1 && unit->owner <= 3) {
                    uint8_t udiff = war_sim_ai_difficulty(sim, unit->owner);

                    if (udiff == WAR_AI_EASY) {
                        cd = (uint8_t)(cd + 16u);
                        if (dmg > 2) {
                            dmg = (uint16_t)(dmg - dmg / 4u);
                        }
                    } else if (udiff == WAR_AI_HARD && cd > 24u) {
                        cd = (uint8_t)(cd - 8u);
                    }
                }
                apply_damage_to_unit(sim, target, dmg, unit->owner, 0);
                if (unit->type == 4 || unit->type == 5) {
                    int s;
                    uint16_t splash = (uint16_t)(dmg / 2u);

                    for (s = 0; s < sim->count; s++) {
                        WarSimUnit *other = &sim->units[s];

                        if (other == target || !other->active ||
                            is_gold_mine(other) ||
                            other->type == WAR_SIM_CORPSE_TYPE) {
                            continue;
                        }
                        if (tile_distance_chebyshev(cx, cy, other->tx,
                                                    other->ty) <= 1) {
                            apply_damage_to_unit(sim, other, splash,
                                                 unit->owner, 0);
                        }
                    }
                }
                if (!target->active) {
                    unit->target_ref = 0;
                    pop_unit_queued_order(sim, unit);
                }
                unit->attack_cooldown = cd;
            }
            return;
        }
        if (building) {
            return;
        }
    } else if (unit->order == WAR_ORDER_EXPLORE) {
        if (building) {
            unit->order = WAR_ORDER_IDLE;
            return;
        }
        {
            uint8_t tmask = sim_explored_team_mask(sim, unit->owner);
            int gx = unit->dest_x;
            int gy = unit->dest_y;

            if (gx < 0 || gy < 0 || gx >= WAR_GRID_SIDE ||
                gy >= WAR_GRID_SIDE ||
                (sim->explored[gy * WAR_MAP_SIZE + gx] & tmask) != 0 ||
                blocked[gy][gx] || unit->stuck_ticks >= 20u) {
                if (!pick_explore_target(sim, unit, blocked)) {
                    unit->order = WAR_ORDER_IDLE;
                    unit->frame = 0;
                    return;
                }
            }
            if (move_toward_dest(sim, unit, blocked)) {
                if (!pick_explore_target(sim, unit, blocked)) {
                    unit->order = WAR_ORDER_IDLE;
                    unit->frame = 0;
                }
            }
        }
        return;
    } else if (unit->order != WAR_ORDER_MOVE &&
               unit->order != WAR_ORDER_HARVEST &&
               unit->order != WAR_ORDER_RETURN &&
               unit->order != WAR_ORDER_REPAIR &&
               unit->order != WAR_ORDER_SPELL) {
        return;
    }
    if (move_toward_dest(sim, unit, blocked)) {
        if (unit->order == WAR_ORDER_HARVEST) {
            harvest_arrived(sim, unit);
        } else if (unit->order == WAR_ORDER_RETURN) {
            return_arrived(sim, unit);
        } else if (unit->order == WAR_ORDER_REPAIR) {
            repair_arrived(sim, unit);
        } else if (unit->order == WAR_ORDER_SPELL) {
            cast_spell_execute(sim, unit, unit->spell_id, unit->dest_x,
                               unit->dest_y, unit->target_ref);
            unit->target_ref = 0;
            unit->spell_id = 0;
            pop_unit_queued_order(sim, unit);
        } else if (unit->order == WAR_ORDER_ATTACK &&
                   unit->target_ref == 0) {
            pop_unit_queued_order(sim, unit);
        } else if (unit->order == WAR_ORDER_MOVE) {
            pop_unit_queued_order(sim, unit);
        }
    }
}

int war_sim_unit_train(WarSim *sim, WarSimUnit *unit, uint8_t train_type)
{
    uint32_t cost;
    uint32_t lumber_cost;

    if (!sim || !unit || !unit->active || !war_sim_is_building(unit) ||
        unit->under_construction || unit->train_queued ||
        unit->research_queued || train_type >= 0x20 ||
        !war_sim_can_train_type(sim, unit->owner, train_type) ||
        war_sim_player_used_food(sim, unit->owner) >=
            war_sim_player_food(sim, unit->owner)) {
        return 0;
    }
    cost = war_sim_gold_cost(train_type);
    lumber_cost = war_sim_lumber_cost(train_type);
    if (war_sim_player_gold(sim, unit->owner) < cost ||
        (lumber_cost > 0 &&
         (unit->owner >= 5 || sim->lumber[unit->owner] < lumber_cost))) {
        return 0;
    }
    deduct_player_gold(sim, unit->owner, cost);
    if (lumber_cost > 0) {
        sim->lumber[unit->owner] -= lumber_cost;
    }
    unit->train_type = train_type;
    unit->train_ticks = unit_train_duration(train_type);
    unit->train_total = unit->train_ticks;
    unit->train_queued = 1;
    unit->order = WAR_ORDER_TRAIN;
    unit->target_ref = 0;
    return 1;
}

int war_sim_unit_research(WarSim *sim, WarSimUnit *unit, uint8_t row)
{
    uint32_t cost;

    if (!sim || !unit || !unit->active || !war_sim_is_building(unit) ||
        unit->under_construction || unit->train_queued ||
        unit->research_queued || row >= 10) {
        return 0;
    }
    cost = war_sim_research_gold_cost(sim, unit->owner, row);
    if (cost == 0 || war_sim_player_gold(sim, unit->owner) < cost) {
        return 0;
    }
    deduct_player_gold(sim, unit->owner, cost);
    unit->research_row = row;
    unit->research_ticks = research_duration(row);
    unit->research_total = unit->research_ticks;
    unit->research_queued = 1;
    unit->order = WAR_ORDER_RESEARCH;
    unit->target_ref = 0;
    return 1;
}

int war_sim_unit_build(WarSim *sim, WarSimUnit *worker, uint8_t type,
                       int16_t x, int16_t y)
{
    uint32_t cost;
    uint32_t lumber_cost;
    WarSimUnit *building_unit;

    if (!sim || !worker || !worker->active || war_sim_is_building(worker) ||
        !war_sim_can_build_type(sim, worker->owner, type)) {
        return 0;
    }
    cost = war_sim_gold_cost(type);
    lumber_cost = war_sim_lumber_cost(type);
    if (war_sim_player_gold(sim, worker->owner) < cost ||
        (lumber_cost > 0 &&
         (worker->owner >= 5 || sim->lumber[worker->owner] < lumber_cost))) {
        return 0;
    }
    building_unit = spawn_building_at(sim, type, worker->owner, x, y, worker);
    if (!building_unit) {
        return 0;
    }
    deduct_player_gold(sim, worker->owner, cost);
    if (lumber_cost > 0) {
        sim->lumber[worker->owner] -= lumber_cost;
    }
    emit_sound(sim, WAR_SND_BLDG_PLACE, type, worker->owner, x, y);
    worker->order = WAR_ORDER_REPAIR;
    worker->dest_x = building_unit->tx;
    worker->dest_y = building_unit->ty;
    worker->target_ref = (uint16_t)(building_unit - sim->units + 1);
    worker->harvest_flags = WAR_HARVEST_NONE;
    worker->harvest_x = 0;
    worker->harvest_y = 0;
    return 1;
}

int war_sim_unit_cast(WarSim *sim, WarSimUnit *caster, uint8_t spell_id,
                      int16_t x, int16_t y, uint16_t unit_ref)
{
    uint8_t cost = war_sim_spell_mana_cost(spell_id);

    if (!sim || !caster || !caster->active || war_sim_is_building(caster) ||
        !war_sim_is_caster(caster->type) ||
        !war_sim_can_cast_spell(sim, caster, spell_id) || caster->mana < cost) {
        return 0;
    }
    if (!war_sim_spell_is_targeted(spell_id) || spell_id == 0x12) {
        return cast_spell_execute(sim, caster, spell_id, x, y, unit_ref);
    }
    if (war_sim_spell_targets_unit(spell_id)) {
        if (unit_ref == 0 || unit_ref > WAR_SIM_MAX_UNITS ||
            !sim->units[unit_ref - 1].active ||
            war_sim_is_building(&sim->units[unit_ref - 1]) ||
            sim->units[unit_ref - 1].type == WAR_SIM_CORPSE_TYPE) {
            return 0;
        }
        if (spell_id != 0x11 &&
            sim->units[unit_ref - 1].owner != caster->owner) {
            return 0;
        }
        x = sim->units[unit_ref - 1].tx;
        y = sim->units[unit_ref - 1].ty;
    }
    caster->order = WAR_ORDER_SPELL;
    caster->spell_id = spell_id;
    caster->target_ref = unit_ref;
    caster->dest_x = x;
    caster->dest_y = y;
    caster->harvest_flags = WAR_HARVEST_NONE;
    caster->harvest_x = 0;
    caster->harvest_y = 0;
    return 1;
}

static void clear_unit_queue(WarSimUnit *unit)
{
    if (!unit) {
        return;
    }
    unit->order_queue_count = 0;
    unit->path_ttl = 0;
    unit->yield_active = 0;
    unit->yield_ticks = 0;
}

static void enqueue_unit_order(WarSimUnit *unit, uint8_t order, int16_t x,
                               int16_t y, uint16_t target_ref)
{
    int idx;

    if (!unit || unit->order_queue_count >= WAR_SIM_ORDER_QUEUE_CAP) {
        return;
    }
    idx = unit->order_queue_count++;
    unit->order_queue[idx].order = order;
    unit->order_queue[idx].x = x;
    unit->order_queue[idx].y = y;
    unit->order_queue[idx].target_ref = target_ref;
}

static int apply_unit_order(WarSim *sim, WarSimUnit *unit, uint8_t order,
                            int16_t x, int16_t y, uint16_t target_ref,
                            unsigned char move_claimed[WAR_GRID_SIDE][WAR_GRID_SIDE])
{
    if (!sim || !unit || !unit->active) {
        return 0;
    }
    if ((order == WAR_ORDER_HARVEST || order == WAR_ORDER_RETURN ||
         order == WAR_ORDER_REPAIR) &&
        !is_gold_worker(unit)) {
        return 0;
    }
    if (order == WAR_ORDER_REPAIR) {
        WarSimUnit *target = NULL;

        if (target_ref != 0 && target_ref <= WAR_SIM_MAX_UNITS) {
            target = &sim->units[target_ref - 1];
        } else {
            int j;

            for (j = 0; j < sim->count; j++) {
                WarSimUnit *cand = &sim->units[j];
                int uw;
                int uh;

                if (!cand->active || !war_sim_is_building(cand) ||
                    cand->owner != unit->owner ||
                    cand->type == WAR_SIM_GOLD_MINE_TYPE) {
                    continue;
                }
                war_sim_unit_footprint(cand->type, &uw, &uh);
                if (x >= cand->tx && x < cand->tx + uw &&
                    y >= cand->ty && y < cand->ty + uh) {
                    target = cand;
                    break;
                }
            }
        }
        if (!target || !target->active || !war_sim_is_building(target) ||
            target->owner != unit->owner ||
            target->type == WAR_SIM_GOLD_MINE_TYPE ||
            target->hp >= war_sim_unit_max_hp(target->type)) {
            return 0;
        }
        unit->order = WAR_ORDER_REPAIR;
        unit->dest_x = target->tx;
        unit->dest_y = target->ty;
        unit->target_ref = (uint16_t)(target - sim->units + 1);
        unit->harvest_flags = WAR_HARVEST_NONE;
        unit->harvest_x = 0;
        unit->harvest_y = 0;
        unit->work_ticks = 0;
        return 1;
    }
    if (order == WAR_ORDER_SPELL) {
        uint8_t spell_id;
        uint16_t unit_ref;
        uint8_t cost;

        if (((uint16_t)x >> 8) >= 0x11u) {
            spell_id = (uint8_t)(((uint16_t)x >> 8) & 0xffu);
            x = (int16_t)(x & 0xff);
            unit_ref = target_ref;
        } else {
            spell_id = (uint8_t)((target_ref >> 8) & 0xffu);
            unit_ref = (uint16_t)(target_ref & 0xffu);
        }
        cost = war_sim_spell_mana_cost(spell_id);

        if (war_sim_is_building(unit) || !war_sim_is_caster(unit->type) ||
            !war_sim_can_cast_spell(sim, unit, spell_id) ||
            unit->mana < cost) {
            return 0;
        }
        if (!war_sim_spell_is_targeted(spell_id) || spell_id == 0x12) {
            cast_spell_execute(sim, unit, spell_id, x, y, unit_ref);
            return 0;
        }
        if (war_sim_spell_targets_unit(spell_id)) {
            if (unit_ref == 0 || unit_ref > WAR_SIM_MAX_UNITS ||
                !sim->units[unit_ref - 1].active ||
                war_sim_is_building(&sim->units[unit_ref - 1]) ||
                sim->units[unit_ref - 1].type == WAR_SIM_CORPSE_TYPE) {
                return 0;
            }
            if (spell_id != 0x11 &&
                sim->units[unit_ref - 1].owner != unit->owner) {
                return 0;
            }
            x = sim->units[unit_ref - 1].tx;
            y = sim->units[unit_ref - 1].ty;
        }
        unit->order = WAR_ORDER_SPELL;
        unit->spell_id = spell_id;
        unit->target_ref = unit_ref;
        unit->dest_x = x;
        unit->dest_y = y;
        unit->harvest_flags = WAR_HARVEST_NONE;
        unit->harvest_x = 0;
        unit->harvest_y = 0;
        return 1;
    }
    if (war_sim_is_building(unit) && order == WAR_ORDER_MOVE) {
        unit->order = WAR_ORDER_IDLE;
        unit->dest_x = unit->tx;
        unit->dest_y = unit->ty;
        unit->target_ref = 0;
        return 1;
    }
    if (order == WAR_ORDER_HARVEST) {
        WarSimUnit *mine = find_gold_mine_ref(sim, target_ref);

        if (!mine && target_ref == 0) {
            mine = find_gold_mine(sim, x, y);
        }
        if (mine && mine->gold > 0) {
            unit->dest_x = (int16_t)(mine->tx + 1);
            unit->dest_y = (int16_t)(mine->ty + 2);
            unit->order = WAR_ORDER_HARVEST;
            unit->target_ref = (uint16_t)(mine - sim->units + 1);
            unit->harvest_flags = WAR_HARVEST_GOLD;
            unit->harvest_x = (int16_t)(mine->tx + 1);
            unit->harvest_y = (int16_t)(mine->ty + 2);
            unit->work_ticks = WAR_SIM_HARVEST_TICKS;
            unit->dest_ox = 0;
            unit->dest_oy = 0;
            unit->stuck_ticks = 0;
            return 1;
        }
        {
            int nx = x;
            int ny = y;

            if (is_tree_tile(sim, nx, ny) ||
                find_nearest_tree_for(sim, unit, nx, ny, &nx, &ny)) {
                unit->dest_x = (int16_t)nx;
                unit->dest_y = (int16_t)ny;
                unit->order = WAR_ORDER_HARVEST;
                unit->target_ref = 0;
                unit->harvest_flags = WAR_HARVEST_LUMBER;
                unit->harvest_x = (int16_t)nx;
                unit->harvest_y = (int16_t)ny;
                unit->work_ticks = WAR_SIM_CHOP_TICKS;
                unit->dest_ox = 0;
                unit->dest_oy = 0;
                unit->stuck_ticks = 0;
                return 1;
            }
        }
        unit->order = WAR_ORDER_IDLE;
        unit->dest_x = unit->tx;
        unit->dest_y = unit->ty;
        unit->target_ref = 0;
        unit->harvest_flags = WAR_HARVEST_NONE;
        unit->harvest_x = 0;
        unit->harvest_y = 0;
        return 0;
    }
    if (order == WAR_ORDER_RETURN) {
        WarSimUnit *depot;
        int dx;
        int dy;

        if (unit->carry == 0) {
            unit->order = WAR_ORDER_IDLE;
            unit->dest_x = unit->tx;
            unit->dest_y = unit->ty;
            unit->target_ref = 0;
            unit->harvest_flags = WAR_HARVEST_NONE;
            return 0;
        }
        depot = find_depot(sim, unit);
        if (!depot) {
            unit->order = WAR_ORDER_IDLE;
            return 0;
        }
        nearest_footprint_tile(depot, unit->tx, unit->ty, &dx, &dy);
        unit->dest_x = (int16_t)dx;
        unit->dest_y = (int16_t)dy;
        unit->order = WAR_ORDER_RETURN;
        unit->work_ticks = 0;
        unit->dest_ox = 0;
        unit->dest_oy = 0;
        unit->stuck_ticks = 0;
        return 1;
    }
    if (order == WAR_ORDER_EXPLORE) {
        unsigned char static_blocked[WAR_GRID_SIDE][WAR_GRID_SIDE];

        if (war_sim_is_building(unit)) {
            return 0;
        }
        unit->order = WAR_ORDER_EXPLORE;
        unit->target_ref = 0;
        unit->harvest_flags = WAR_HARVEST_NONE;
        unit->harvest_x = 0;
        unit->harvest_y = 0;
        unit->dest_ox = 0;
        unit->dest_oy = 0;
        unit->stuck_ticks = 0;
        build_blocked(sim, static_blocked);
        if (!pick_explore_target(sim, unit, static_blocked)) {
            unit->order = WAR_ORDER_IDLE;
            unit->dest_x = unit->tx;
            unit->dest_y = unit->ty;
            return 0;
        }
        return 1;
    }
    if (target_ref != 0 && target_ref <= WAR_SIM_MAX_UNITS) {
        WarSimUnit *target = &sim->units[target_ref - 1];

        if (!target->active ||
            (order == WAR_ORDER_ATTACK && is_gold_mine(target))) {
            return 0;
        }
        x = target->tx;
        y = target->ty;
        if (order == WAR_ORDER_ATTACK) {
            face_toward(unit, x - unit->tx, y - unit->ty);
        }
    } else if (order == WAR_ORDER_MOVE && move_claimed) {
        int gx = x;
        int gy = y;

        nearest_free_goal(move_claimed, x, y, &gx, &gy);
        if (gx >= 0 && gx < WAR_GRID_SIDE && gy >= 0 && gy < WAR_GRID_SIDE) {
            move_claimed[gy][gx] = 1;
        }
        unit->dest_x = (int16_t)gx;
        unit->dest_y = (int16_t)gy;
        unit->order = order;
        unit->target_ref = 0;
        unit->harvest_flags = WAR_HARVEST_NONE;
        unit->harvest_x = 0;
        unit->harvest_y = 0;
        unit->stuck_ticks = 0;
        return 1;
    }
    unit->dest_x = x;
    unit->dest_y = y;
    unit->order = order;
    unit->target_ref = order == WAR_ORDER_ATTACK ? target_ref : 0;
    unit->harvest_flags = WAR_HARVEST_NONE;
    unit->harvest_x = 0;
    unit->harvest_y = 0;
    unit->stuck_ticks = 0;
    return 1;
}

static int pop_unit_queued_order(WarSim *sim, WarSimUnit *unit)
{
    if (!sim || !unit) {
        return 0;
    }
    while (unit->order_queue_count > 0) {
        uint8_t next_order = unit->order_queue[0].order;
        int16_t nx = unit->order_queue[0].x;
        int16_t ny = unit->order_queue[0].y;
        uint16_t nref = unit->order_queue[0].target_ref;
        int k;

        for (k = 1; k < (int)unit->order_queue_count; k++) {
            unit->order_queue[k - 1] = unit->order_queue[k];
        }
        unit->order_queue_count--;
        if (apply_unit_order(sim, unit, next_order, nx, ny, nref, NULL)) {
            return 1;
        }
    }
    unit->order = WAR_ORDER_IDLE;
    unit->target_ref = 0;
    unit->spell_id = 0;
    return 0;
}

static int formation_tier(uint8_t type)
{
    if (type == 4 || type == 5 || type == 2 || type == 3) {
        return 2;
    }
    if (type == 8 || type == 9 || war_sim_is_caster(type) || type == 0x18) {
        return 1;
    }
    return 0;
}

static void cancel_building_prod(WarSim *sim, WarSimUnit *unit, int16_t x,
                                 int16_t y)
{
    if (!sim || !unit || !unit->active || !war_sim_is_building(unit)) {
        return;
    }
    if (y & 0x4000) {
        uint8_t kind = (uint8_t)((y >> 8) & 3);
        uint8_t arg = (uint8_t)(y & 0xff);
        int filter_seat = (x > 0 && sim->coop_mode) ? (int)(x - 1) : -1;
        int q;

        if (kind == 2 && unit->under_construction && unit->type == arg) {
            uint32_t g = war_sim_gold_cost(unit->type) * 3u / 4u;
            uint32_t l = war_sim_lumber_cost(unit->type) * 3u / 4u;

            credit_player_gold(sim, unit->owner, g);
            if (unit->owner < 5) {
                sim->lumber[unit->owner] += l;
            }
            unit->active = 0;
            unit->selected = 0;
            unit->coop_selected_mask = 0;
            unit->under_construction = 0;
            unit->order = WAR_ORDER_IDLE;
            return;
        }
        for (q = (int)unit->train_queue_count - 1; q >= 0; q--) {
            if (unit->train_queue[q].kind == kind &&
                unit->train_queue[q].arg == arg &&
                (filter_seat < 0 ||
                 (int)unit->train_queue[q].seat == filter_seat)) {
                int k;

                for (k = q + 1; k < (int)unit->train_queue_count; k++) {
                    unit->train_queue[k - 1] = unit->train_queue[k];
                }
                unit->train_queue_count--;
                if (kind == 0) {
                    credit_player_gold(sim, unit->owner,
                                       war_sim_gold_cost(arg));
                    if (unit->owner < 5) {
                        sim->lumber[unit->owner] += war_sim_lumber_cost(arg);
                    }
                } else if (unit->owner < 5 && arg < 10) {
                    int lvl = (int)sim->upgrades[unit->owner][arg] +
                              building_queued_research_count(sim, unit->owner,
                                                             arg);

                    credit_player_gold(sim, unit->owner,
                                       research_cost_at_level(arg, (uint8_t)lvl));
                }
                return;
            }
        }
        if (kind == 0 && unit->train_queued && unit->train_type == arg &&
            (filter_seat < 0 || (int)unit->train_seat == filter_seat)) {
            uint32_t g = war_sim_gold_cost(unit->train_type) * 3u / 4u;
            uint32_t l = war_sim_lumber_cost(unit->train_type) * 3u / 4u;

            credit_player_gold(sim, unit->owner, g);
            if (unit->owner < 5) {
                sim->lumber[unit->owner] += l;
            }
            unit->train_queued = 0;
            unit->train_type = 0;
            unit->train_ticks = 0;
            unit->train_total = 0;
            building_pop_next_prod(unit);
            return;
        }
        if (kind == 1 && unit->research_queued && unit->research_row == arg &&
            (filter_seat < 0 || (int)unit->research_seat == filter_seat)) {
            uint32_t g =
                war_sim_research_gold_cost(sim, unit->owner,
                                           unit->research_row) *
                3u / 4u;

            credit_player_gold(sim, unit->owner, g);
            unit->research_queued = 0;
            unit->research_row = 0;
            unit->research_ticks = 0;
            unit->research_total = 0;
            building_pop_next_prod(unit);
            return;
        }
        return;
    }
    if (unit->under_construction) {
        uint32_t g = war_sim_gold_cost(unit->type) * 3u / 4u;
        uint32_t l = war_sim_lumber_cost(unit->type) * 3u / 4u;

        credit_player_gold(sim, unit->owner, g);
        if (unit->owner < 5) {
            sim->lumber[unit->owner] += l;
        }
        unit->active = 0;
        unit->selected = 0;
        unit->coop_selected_mask = 0;
        unit->under_construction = 0;
        unit->order = WAR_ORDER_IDLE;
    } else if (unit->train_queue_count > 0) {
        uint8_t kind = unit->train_queue[unit->train_queue_count - 1].kind;
        uint8_t arg = unit->train_queue[unit->train_queue_count - 1].arg;

        unit->train_queue_count--;
        if (kind == 0) {
            credit_player_gold(sim, unit->owner, war_sim_gold_cost(arg));
            if (unit->owner < 5) {
                sim->lumber[unit->owner] += war_sim_lumber_cost(arg);
            }
        } else if (unit->owner < 5 && arg < 10) {
            int lvl = (int)sim->upgrades[unit->owner][arg] +
                      building_queued_research_count(sim, unit->owner, arg);

            credit_player_gold(sim, unit->owner,
                               research_cost_at_level(arg, (uint8_t)lvl));
        }
    } else if (unit->train_queued) {
        uint32_t g = war_sim_gold_cost(unit->train_type) * 3u / 4u;
        uint32_t l = war_sim_lumber_cost(unit->train_type) * 3u / 4u;

        credit_player_gold(sim, unit->owner, g);
        if (unit->owner < 5) {
            sim->lumber[unit->owner] += l;
        }
        unit->train_queued = 0;
        unit->train_type = 0;
        unit->train_ticks = 0;
        unit->train_total = 0;
        building_pop_next_prod(unit);
    } else if (unit->research_queued) {
        uint32_t g =
            war_sim_research_gold_cost(sim, unit->owner, unit->research_row) *
            3u / 4u;

        credit_player_gold(sim, unit->owner, g);
        unit->research_queued = 0;
        unit->research_row = 0;
        unit->research_ticks = 0;
        unit->research_total = 0;
        building_pop_next_prod(unit);
    }
}

static void evacuate_footprint_units(WarSim *sim, int fx, int fy, int fw, int fh,
                                     const uint16_t *skip_indices,
                                     int skip_count)
{
    unsigned char blocked[WAR_GRID_SIDE][WAR_GRID_SIDE];
    unsigned char claimed[WAR_GRID_SIDE][WAR_GRID_SIDE];
    int i;
    int bx;
    int by;

    if (!sim || fw <= 0 || fh <= 0) {
        return;
    }
    build_blocked(sim, blocked);
    memset(claimed, 0, sizeof(claimed));
    for (by = fy; by < fy + fh; by++) {
        for (bx = fx; bx < fx + fw; bx++) {
            if (bx >= 0 && by >= 0 && bx < WAR_GRID_SIDE &&
                by < WAR_GRID_SIDE) {
                blocked[by][bx] = 1;
            }
        }
    }
    for (i = 0; i < sim->count; i++) {
        const WarSimUnit *other = &sim->units[i];

        if (!other->active || war_sim_is_building(other) ||
            other->type == WAR_SIM_CORPSE_TYPE) {
            continue;
        }
        if (other->tx >= 0 && other->ty >= 0 &&
            other->tx < WAR_GRID_SIDE && other->ty < WAR_GRID_SIDE) {
            claimed[other->ty][other->tx] = 1;
        }
    }
    for (i = 0; i < sim->count; i++) {
        WarSimUnit *u = &sim->units[i];
        int tx;
        int ty;
        int best_x = -1;
        int best_y = -1;
        int best_score = 0x7fffffff;
        int rad;

        if (!u->active || war_sim_is_building(u) ||
            u->type == WAR_SIM_CORPSE_TYPE) {
            continue;
        }
        if (skip_indices && skip_count > 0 &&
            is_ignored_in_set(sim, u, NULL, skip_indices, skip_count)) {
            continue;
        }
        tx = (int)((u->px + 8) / WAR_TILE_SIZE);
        ty = (int)((u->py + 8) / WAR_TILE_SIZE);
        if (tx < fx || tx >= fx + fw || ty < fy || ty >= fy + fh) {
            continue;
        }
        for (rad = 1; rad <= 8 && best_x < 0; rad++) {
            int dy;
            int dx;

            for (dy = -rad; dy <= rad; dy++) {
                for (dx = -rad; dx <= rad; dx++) {
                    int adx = dx < 0 ? -dx : dx;
                    int ady = dy < 0 ? -dy : dy;
                    int cx = tx + dx;
                    int cy = ty + dy;
                    int sc;

                    if ((adx != rad && ady != rad) || cx < 0 || cy < 0 ||
                        cx >= WAR_GRID_SIDE || cy >= WAR_GRID_SIDE ||
                        blocked[cy][cx] || claimed[cy][cx]) {
                        continue;
                    }
                    sc = dx * dx + dy * dy;
                    if (sc < best_score) {
                        best_score = sc;
                        best_x = cx;
                        best_y = cy;
                    }
                }
            }
        }
        if (best_x < 0) {
            nearest_free_goal(blocked, tx, ty, &best_x, &best_y);
        }
        if (best_x >= 0 && best_y >= 0 && !blocked[best_y][best_x]) {
            claimed[best_y][best_x] = 1;
            clear_unit_queue(u);
            u->dest_ox = 0;
            u->dest_oy = 0;
            apply_unit_order(sim, u, WAR_ORDER_MOVE, (int16_t)best_x,
                             (int16_t)best_y, 0, NULL);
        }
    }
}

static void order_selected_units(WarSim *sim, uint8_t seat,
                                 const uint16_t *indices, int count, int16_t x,
                                 int16_t y, uint16_t target_ref, uint8_t order)
{
    unsigned char move_claimed[WAR_GRID_SIDE][WAR_GRID_SIDE];
    int move_claimed_ready = 0;
    int16_t form_x[WAR_SIM_MAX_SELECTED];
    int16_t form_y[WAR_SIM_MAX_SELECTED];
    int8_t form_ox[WAR_SIM_MAX_SELECTED];
    int8_t form_oy[WAR_SIM_MAX_SELECTED];
    int form_ready = 0;
    WarSimUnit *batch_building = NULL;
    int queued = (order & WAR_ORDER_QUEUE_FLAG) != 0;
    int i;

    order = (uint8_t)(order & (uint8_t)~WAR_ORDER_QUEUE_FLAG);
    if (!sim || sim->paused) {
        return;
    }
    if (order == WAR_ORDER_CANCEL && target_ref > 0 &&
        target_ref <= WAR_SIM_MAX_UNITS) {
        cancel_building_prod(sim, &sim->units[target_ref - 1], x, y);
        recompute_player_income(sim);
        return;
    }
    if (order == WAR_ORDER_DEMOLISH) {
        uint8_t actor_owner = seat;

        if (indices && count > 0 && indices[0] < (uint16_t)sim->count &&
            sim->units[indices[0]].active) {
            actor_owner = sim->units[indices[0]].owner;
        } else if (sim->coop_mode) {
            actor_owner = 0;
        }
        if (target_ref > 0 && target_ref <= WAR_SIM_MAX_UNITS) {
            WarSimUnit *b = &sim->units[target_ref - 1];

            if (b->active && war_sim_is_building(b) &&
                b->type != WAR_SIM_GOLD_MINE_TYPE &&
                b->owner == actor_owner) {
                uint32_t num = b->under_construction ? 3u : 1u;
                uint32_t den = b->under_construction ? 4u : 2u;
                uint32_t g = war_sim_gold_cost(b->type) * num / den;
                uint32_t l = war_sim_lumber_cost(b->type) * num / den;

                credit_player_gold(sim, b->owner, g);
                if (b->owner < 5) {
                    sim->lumber[b->owner] += l;
                }
                emit_sound(sim, WAR_SND_BLDG_DESTROY, b->type, b->owner,
                           b->tx, b->ty);
                b->hp = 0;
                b->active = 0;
                b->selected = 0;
                b->coop_selected_mask = 0;
                b->under_construction = 0;
                b->train_queued = 0;
                b->research_queued = 0;
                b->order = WAR_ORDER_IDLE;
                recompute_player_income(sim);
            }
            return;
        }
        if (x < 0 && y < 0 && indices && count > 0) {
            for (i = 0; i < count && i < WAR_SIM_MAX_SELECTED; i++) {
                WarSimUnit *b = &sim->units[indices[i]];

                if (!b->active || !war_sim_is_building(b) ||
                    b->type == WAR_SIM_GOLD_MINE_TYPE ||
                    b->owner != actor_owner) {
                    continue;
                }
                {
                    uint32_t num = b->under_construction ? 3u : 1u;
                    uint32_t den = b->under_construction ? 4u : 2u;
                    uint32_t g = war_sim_gold_cost(b->type) * num / den;
                    uint32_t l = war_sim_lumber_cost(b->type) * num / den;

                    credit_player_gold(sim, b->owner, g);
                    if (b->owner < 5) {
                        sim->lumber[b->owner] += l;
                    }
                    emit_sound(sim, WAR_SND_BLDG_DESTROY, b->type, b->owner,
                               b->tx, b->ty);
                    b->hp = 0;
                    b->active = 0;
                    b->selected = 0;
                    b->coop_selected_mask = 0;
                    b->under_construction = 0;
                    b->train_queued = 0;
                    b->research_queued = 0;
                    b->order = WAR_ORDER_IDLE;
                }
            }
            recompute_player_income(sim);
            return;
        }
        if (sim->terrain && x >= 0 && y >= 0 && x < WAR_GRID_SIDE &&
            y < WAR_GRID_SIDE) {
            if (war_terrain_remove_road_or_wall(sim->terrain, x, y)) {
                emit_sound(sim, WAR_SND_BLDG_DESTROY, WAR_SIM_WALL_TYPE,
                           actor_owner, x, y);
            }
        }
        return;
    }
    if (order == WAR_ORDER_BUILD_LINE && indices && count > 0) {
        const WarSimUnit *actor = &sim->units[indices[0]];
        uint8_t type = (uint8_t)(target_ref & 0xffu);

        if (actor->active && (target_ref & 0xff00u) == WAR_SIM_BUILD_TARGET_FLAG &&
            (type == WAR_SIM_ROAD_TYPE || type == WAR_SIM_WALL_TYPE) &&
            (!sim->coop_mode ||
             war_sim_coop_seat_can_control(sim, seat, actor)) &&
            war_sim_can_build_type(sim, actor->owner, type)) {
            int x0 = (int)(uint8_t)((uint16_t)x & 0xffu);
            int x1 = (int)(uint8_t)(((uint16_t)x >> 8) & 0xffu);
            int y0 = (int)(uint8_t)((uint16_t)y & 0xffu);
            int y1 = (int)(uint8_t)(((uint16_t)y >> 8) & 0xffu);
            int16_t lx[128];
            int16_t ly[128];
            int ntiles = war_sim_road_line_tiles(x0, y0, x1, y1, lx, ly);
            uint32_t cost = war_sim_gold_cost(type);
            int placed = 0;
            int k;

            for (k = 0; k < ntiles; k++) {
                int already_built =
                    sim->terrain_flags &&
                    (type == WAR_SIM_WALL_TYPE
                         ? ((sim->terrain_flags[ly[k] * WAR_MAP_SIZE + lx[k]] &
                             0x000cu) == 0x000cu)
                         : ((sim->terrain_flags[ly[k] * WAR_MAP_SIZE + lx[k]] &
                             0x0003u) != 0));
                int can_place;

                if (already_built) {
                    continue;
                }
                if (war_sim_player_gold(sim, actor->owner) < cost) {
                    break;
                }
                can_place =
                    (type == WAR_SIM_WALL_TYPE)
                        ? war_sim_can_place_building_displacing(
                              sim, 0x33, actor->owner, lx[k], ly[k])
                        : war_sim_can_place_road(sim, lx[k], ly[k]);
                if (!can_place) {
                    continue;
                }
                deduct_player_gold(sim, actor->owner, cost);
                if (sim->terrain) {
                    if (type == WAR_SIM_WALL_TYPE) {
                        war_terrain_place_wall(sim->terrain, lx[k], ly[k]);
                        evacuate_footprint_units(sim, lx[k], ly[k], 1, 1, NULL,
                                                 0);
                    } else {
                        war_terrain_place_road(sim->terrain, lx[k], ly[k]);
                    }
                }
                placed++;
            }
            if (placed > 0) {
                emit_sound(sim, WAR_SND_BLDG_PLACE, type, actor->owner,
                           (int16_t)x0, (int16_t)y0);
            }
        }
        return;
    }
    if (!indices || count <= 0 ||
        (order != WAR_ORDER_STOP && order != WAR_ORDER_MOVE &&
         order != WAR_ORDER_ATTACK && order != WAR_ORDER_TRAIN &&
         order != WAR_ORDER_HARVEST && order != WAR_ORDER_RETURN &&
         order != WAR_ORDER_REPAIR && order != WAR_ORDER_BUILD &&
         order != WAR_ORDER_SPELL && order != WAR_ORDER_RESEARCH &&
         order != WAR_ORDER_CANCEL && order != WAR_ORDER_RALLY &&
         order != WAR_ORDER_EXPLORE)) {
        return;
    }
    if (count > WAR_SIM_MAX_SELECTED) {
        count = WAR_SIM_MAX_SELECTED;
    }
    memset(form_ox, 0, sizeof(form_ox));
    memset(form_oy, 0, sizeof(form_oy));
    if (order == WAR_ORDER_MOVE ||
        (order == WAR_ORDER_ATTACK && target_ref == 0 &&
         !(sim->terrain_flags && x >= 0 && y >= 0 && x < WAR_GRID_SIDE &&
           y < WAR_GRID_SIDE &&
           (sim->terrain_flags[y * WAR_MAP_SIZE + x] & 0x000cu) ==
               0x000cu))) {
        unsigned char static_blocked[WAR_GRID_SIDE][WAR_GRID_SIDE];
        int movers[WAR_SIM_MAX_SELECTED];
        int mover_count = 0;
        int j;

        build_blocked(sim, static_blocked);
        memcpy(move_claimed, static_blocked, sizeof(move_claimed));
        for (j = 0; j < sim->count; j++) {
            const WarSimUnit *other = &sim->units[j];
            int selected_in_batch = 0;
            int k;

            if (!other->active || war_sim_is_building(other) ||
                other->type == WAR_SIM_CORPSE_TYPE) {
                continue;
            }
            for (k = 0; k < count; k++) {
                if (indices[k] == (uint16_t)j) {
                    selected_in_batch = 1;
                    break;
                }
            }
            if (!selected_in_batch &&
                other->tx >= 0 && other->tx < WAR_GRID_SIDE &&
                other->ty >= 0 && other->ty < WAR_GRID_SIDE) {
                move_claimed[other->ty][other->tx] = 1;
            }
        }
        move_claimed_ready = 1;
        for (j = 0; j < count; j++) {
            const WarSimUnit *u = &sim->units[indices[j]];

            if (u->active && !war_sim_is_building(u)) {
                movers[mover_count++] = j;
            }
        }
        if (mover_count > 1 && !queued) {
            unsigned char half_claimed[WAR_GRID_SIDE * 2][WAR_GRID_SIDE * 2];
            uint8_t fmt = sim->formations[seat & 3u];
            int sum_x = 0;
            int sum_y = 0;
            int cx;
            int cy;
            int dx;
            int dy;
            int adx;
            int ady;
            int fx = 0;
            int fy = 1;
            int rx = -1;
            int ry = 0;
            int cols = 2;
            int rows;
            int step_lat = 1;
            int step_fwd = 1;
            int m;

            memset(half_claimed, 0, sizeof(half_claimed));
            for (int hy = 0; hy < WAR_GRID_SIDE; hy++) {
                for (int hx = 0; hx < WAR_GRID_SIDE; hx++) {
                    if (static_blocked[hy][hx]) {
                        half_claimed[hy * 2][hx * 2] = 1;
                        half_claimed[hy * 2][hx * 2 + 1] = 1;
                        half_claimed[hy * 2 + 1][hx * 2] = 1;
                        half_claimed[hy * 2 + 1][hx * 2 + 1] = 1;
                    }
                }
            }
            for (j = 0; j < sim->count; j++) {
                const WarSimUnit *other = &sim->units[j];
                int selected_in_batch = 0;
                int k;

                if (!other->active || war_sim_is_building(other) ||
                    other->type == WAR_SIM_CORPSE_TYPE) {
                    continue;
                }
                for (k = 0; k < count; k++) {
                    if (indices[k] == (uint16_t)j) {
                        selected_in_batch = 1;
                        break;
                    }
                }
                if (!selected_in_batch) {
                    int hx = (int)((other->px + 4) / 8);
                    int hy = (int)((other->py + 4) / 8);

                    if (hx < 0) {
                        hx = 0;
                    } else if (hx >= WAR_GRID_SIDE * 2) {
                        hx = WAR_GRID_SIDE * 2 - 1;
                    }
                    if (hy < 0) {
                        hy = 0;
                    } else if (hy >= WAR_GRID_SIDE * 2) {
                        hy = WAR_GRID_SIDE * 2 - 1;
                    }
                    half_claimed[hy][hx] = 1;
                }
            }
            for (m = 0; m < mover_count; m++) {
                const WarSimUnit *u = &sim->units[indices[movers[m]]];

                sum_x += u->tx;
                sum_y += u->ty;
            }
            cx = sum_x / mover_count;
            cy = sum_y / mover_count;
            dx = (int)x - cx;
            dy = (int)y - cy;
            adx = dx < 0 ? -dx : dx;
            ady = dy < 0 ? -dy : dy;
            if (dx != 0 || dy != 0) {
                if (adx * 2 < ady) {
                    fx = 0;
                    fy = dy > 0 ? 1 : -1;
                } else if (ady * 2 < adx) {
                    fx = dx > 0 ? 1 : -1;
                    fy = 0;
                } else {
                    fx = dx > 0 ? 1 : -1;
                    fy = dy > 0 ? 1 : -1;
                }
            }
            rx = -fy;
            ry = fx;
            if (fmt == WAR_FORMATION_BOX) {
                cols = 2;
                while (cols * cols < mover_count) {
                    cols++;
                }
                rows = (mover_count + cols - 1) / cols;
                /* Put ranged/casters first so they take interior slots */
                for (m = 1; m < mover_count; m++) {
                    int key = movers[m];
                    int t_key = formation_tier(sim->units[indices[key]].type);
                    int p = m - 1;

                    while (p >= 0 &&
                           formation_tier(sim->units[indices[movers[p]]].type) <
                               t_key) {
                        movers[p + 1] = movers[p];
                        p--;
                    }
                    movers[p + 1] = key;
                }
            } else {
                if (fmt == WAR_FORMATION_SPREAD) {
                    step_lat = 4;
                    step_fwd = 4;
                }
                if (mover_count <= 4) {
                    int has_mixed_tiers = 0;
                    int t0 = formation_tier(sim->units[indices[movers[0]]].type);

                    for (m = 1; m < mover_count; m++) {
                        if (formation_tier(
                                sim->units[indices[movers[m]]].type) != t0) {
                            has_mixed_tiers = 1;
                            break;
                        }
                    }
                    if (has_mixed_tiers) {
                        cols = (mover_count <= 2) ? 1 : 2;
                    } else {
                        cols = mover_count;
                    }
                } else if (mover_count <= 9) {
                    cols = 3;
                } else if (mover_count <= 16) {
                    cols = 4;
                } else if (mover_count <= 25) {
                    cols = 5;
                } else if (mover_count <= 36) {
                    cols = 6;
                } else {
                    cols = 7;
                }
                rows = (mover_count + cols - 1) / cols;
                for (m = 1; m < mover_count; m++) {
                    int key = movers[m];
                    int t_key = formation_tier(sim->units[indices[key]].type);
                    int p = m - 1;

                    while (p >= 0 &&
                           formation_tier(sim->units[indices[movers[p]]].type) >
                               t_key) {
                        movers[p + 1] = movers[p];
                        p--;
                    }
                    movers[p + 1] = key;
                }
            }
            for (m = 0; m < count; m++) {
                form_x[m] = x;
                form_y[m] = y;
            }
            {
                int slot_row[WAR_SIM_MAX_SELECTED];
                int slot_col[WAR_SIM_MAX_SELECTED];

                for (m = 0; m < mover_count; m++) {
                    slot_row[m] = m / cols;
                    slot_col[m] = m % cols;
                }
                if (fmt == WAR_FORMATION_BOX && rows >= 3 && cols >= 3) {
                    for (m = 1; m < mover_count; m++) {
                        int kr = slot_row[m];
                        int kc = slot_col[m];
                        int k_in =
                            (kr > 0 && kr < rows - 1 && kc > 0 && kc < cols - 1)
                                ? 0
                                : 1;
                        int p = m - 1;

                        while (p >= 0) {
                            int p_in = (slot_row[p] > 0 &&
                                        slot_row[p] < rows - 1 &&
                                        slot_col[p] > 0 &&
                                        slot_col[p] < cols - 1)
                                           ? 0
                                           : 1;
                            if (p_in <= k_in) {
                                break;
                            }
                            slot_row[p + 1] = slot_row[p];
                            slot_col[p + 1] = slot_col[p];
                            p--;
                        }
                        slot_row[p + 1] = kr;
                        slot_col[p + 1] = kc;
                    }
                }
                for (m = 0; m < mover_count; m++) {
                    int row = slot_row[m];
                    int col = slot_col[m];
                    int row_cnt =
                        (row == rows - 1 && fmt != WAR_FORMATION_BOX)
                            ? (mover_count - row * cols)
                            : cols;
                    int fwd_off = (rows - 1 - 2 * row) * step_fwd;
                    int lat_off = (col - (row_cnt - 1) / 2) * step_lat;
                    int stag = (fmt == WAR_FORMATION_SPREAD && (row & 1)) ? 2 : 0;
                    int shx = (int)x * 2 + fwd_off * fx + (lat_off + stag) * rx;
                    int shy = (int)y * 2 + fwd_off * fy + (lat_off + stag) * ry;
                    int best_hx = shx < 0 ? 0
                                          : (shx >= WAR_GRID_SIDE * 2
                                                 ? WAR_GRID_SIDE * 2 - 1
                                                 : shx);
                    int best_hy = shy < 0 ? 0
                                          : (shy >= WAR_GRID_SIDE * 2
                                                 ? WAR_GRID_SIDE * 2 - 1
                                                 : shy);
                    int found_h = 0;
                    int rad;

                    for (rad = 0; rad <= 16 && !found_h; rad++) {
                        int bscore = 0x7fffffff;
                        int hdy;
                        int hdx;

                        for (hdy = -rad; hdy <= rad; hdy++) {
                            for (hdx = -rad; hdx <= rad; hdx++) {
                                int ahx = hdx < 0 ? -hdx : hdx;
                                int ahy = hdy < 0 ? -hdy : hdy;
                                int hx = best_hx + hdx;
                                int hy = best_hy + hdy;
                                int sc;

                                if ((ahx != rad && ahy != rad) || hx < 0 ||
                                    hy < 0 || hx >= WAR_GRID_SIDE * 2 ||
                                    hy >= WAR_GRID_SIDE * 2 ||
                                    half_claimed[hy][hx]) {
                                    continue;
                                }
                                sc = hdx * hdx + hdy * hdy;
                                if (sc < bscore) {
                                    bscore = sc;
                                    best_hx = hx;
                                    best_hy = hy;
                                    found_h = 1;
                                }
                            }
                        }
                    }
                    half_claimed[best_hy][best_hx] = 1;
                    {
                        int tx = best_hx / 2;
                        int ty = best_hy / 2;
                        int8_t ox = (tx == 0 && !(best_hx & 1))
                                        ? 0
                                        : ((best_hx & 1) ? 4 : -4);
                        int8_t oy = (ty == 0 && !(best_hy & 1))
                                        ? 0
                                        : ((best_hy & 1) ? 4 : -4);

                        form_x[movers[m]] = (int16_t)tx;
                        form_y[movers[m]] = (int16_t)ty;
                        form_ox[movers[m]] = ox;
                        form_oy[movers[m]] = oy;
                    }
                }
            }
            form_ready = 1;
        }
    }
    for (i = 0; i < count; i++) {
        WarSimUnit *unit = &sim->units[indices[i]];
        int16_t ux = form_ready ? form_x[i] : x;
        int16_t uy = form_ready ? form_y[i] : y;

        if (!unit->active) {
            continue;
        }
        if (sim->coop_mode &&
            !war_sim_coop_seat_can_control(sim, seat, unit)) {
            continue;
        }
        if ((order == WAR_ORDER_HARVEST || order == WAR_ORDER_RETURN) &&
            !is_gold_worker(unit)) {
            continue;
        }
        if (order == WAR_ORDER_RALLY) {
            if (!war_sim_is_building(unit) ||
                unit->under_construction ||
                (unit->type != 0x22 && unit->type != 0x23 &&
                 unit->type != 0x24 && unit->type != 0x25 &&
                 unit->type != 0x26 && unit->type != 0x27 &&
                 unit->type != 0x28 && unit->type != 0x29 &&
                 unit->type != 0x30 && unit->type != 0x31) ||
                x < 0 || y < 0 || x >= WAR_GRID_SIDE || y >= WAR_GRID_SIDE) {
                continue;
            }
            {
                WarSimUnit *mine = find_gold_mine_ref(sim, target_ref);

                if (!mine && target_ref == 0) {
                    mine = find_gold_mine(sim, x, y);
                }
                if (mine && mine->gold > 0) {
                    unit->rally_x = (int16_t)(mine->tx + 1);
                    unit->rally_y = (int16_t)(mine->ty + 2);
                    unit->rally_target_ref = (uint16_t)(mine - sim->units + 1);
                    unit->rally_kind = WAR_HARVEST_GOLD;
                } else if (is_tree_tile(sim, x, y)) {
                    unit->rally_x = x;
                    unit->rally_y = y;
                    unit->rally_target_ref = 0;
                    unit->rally_kind = WAR_HARVEST_LUMBER;
                } else {
                    unit->rally_x = x;
                    unit->rally_y = y;
                    unit->rally_target_ref = target_ref;
                    unit->rally_kind = 0;
                }
                unit->rally_set = 1;
            }
            continue;
        }
        if (order == WAR_ORDER_CANCEL) {
            cancel_building_prod(sim, unit, 0, 0);
            continue;
        }
        if (order == WAR_ORDER_TRAIN) {
            uint8_t train_type = (uint8_t)x;
            uint32_t cost = war_sim_gold_cost(train_type);
            uint32_t lumber_cost = war_sim_lumber_cost(train_type);
            int busy = (unit->train_queued || unit->research_queued);

            if (!war_sim_is_building(unit) || unit->under_construction ||
                x < 0 || x >= 0x20 ||
                !war_sim_can_train_type(sim, unit->owner, train_type) ||
                war_sim_player_used_food(sim, unit->owner) >=
                    war_sim_player_food(sim, unit->owner) ||
                war_sim_player_gold(sim, unit->owner) < cost ||
                (lumber_cost > 0 &&
                 (unit->owner >= 5 || sim->lumber[unit->owner] < lumber_cost))) {
                continue;
            }
            if (busy) {
                if (!sim->gameplay_new ||
                    unit->train_queue_count + 1 >= WAR_SIM_TRAIN_QUEUE_CAP) {
                    continue;
                }
                deduct_player_gold(sim, unit->owner, cost);
                if (lumber_cost > 0) {
                    sim->lumber[unit->owner] -= lumber_cost;
                }
                unit->train_queue[unit->train_queue_count].kind = 0;
                unit->train_queue[unit->train_queue_count].arg = train_type;
                unit->train_queue[unit->train_queue_count].seat = seat & 3u;
                unit->train_queue_count++;
                continue;
            }
            deduct_player_gold(sim, unit->owner, cost);
            if (lumber_cost > 0) {
                sim->lumber[unit->owner] -= lumber_cost;
            }
            unit->train_type = train_type;
            unit->train_ticks = unit_train_duration(train_type);
            unit->train_total = unit->train_ticks;
            unit->train_queued = 1;
            unit->train_seat = seat & 3u;
            unit->order = WAR_ORDER_TRAIN;
            unit->target_ref = 0;
            continue;
        }
        if (order == WAR_ORDER_RESEARCH) {
            uint8_t row = (uint8_t)x;
            int busy = (unit->train_queued || unit->research_queued);
            uint8_t cap = (row >= 3 && row <= 8) ? 1 : 2;
            int eff_level;
            uint32_t cost;

            if (!war_sim_is_building(unit) || unit->under_construction ||
                x < 0 || row >= 10 || unit->owner >= 5) {
                continue;
            }
            eff_level = (int)sim->upgrades[unit->owner][row] +
                        building_queued_research_count(sim, unit->owner, row);
            if (eff_level >= (int)cap) {
                continue;
            }
            cost = research_cost_at_level(row, (uint8_t)eff_level);
            if (cost == 0 || war_sim_player_gold(sim, unit->owner) < cost) {
                continue;
            }
            if (busy) {
                if (!sim->gameplay_new ||
                    unit->train_queue_count + 1 >= WAR_SIM_TRAIN_QUEUE_CAP) {
                    continue;
                }
                deduct_player_gold(sim, unit->owner, cost);
                unit->train_queue[unit->train_queue_count].kind = 1;
                unit->train_queue[unit->train_queue_count].arg = row;
                unit->train_queue[unit->train_queue_count].seat = seat & 3u;
                unit->train_queue_count++;
                continue;
            }
            deduct_player_gold(sim, unit->owner, cost);
            unit->research_row = row;
            unit->research_ticks = research_duration(row);
            unit->research_total = unit->research_ticks;
            unit->research_queued = 1;
            unit->research_seat = seat & 3u;
            unit->order = WAR_ORDER_RESEARCH;
            unit->target_ref = 0;
            continue;
        }
        if (order == WAR_ORDER_BUILD) {
            uint8_t type;
            uint32_t cost;
            uint32_t lumber_cost;

            if ((target_ref & 0xff00u) != WAR_SIM_BUILD_TARGET_FLAG) {
                continue;
            }
            type = (uint8_t)(target_ref & 0xffu);
            if (type == WAR_SIM_ROAD_TYPE || type == WAR_SIM_WALL_TYPE) {
                int can_place =
                    (type == WAR_SIM_ROAD_TYPE)
                        ? war_sim_can_place_road(sim, x, y)
                        : war_sim_can_place_building_displacing(
                              sim, 0x33, unit->owner, x, y);

                cost = war_sim_gold_cost(type);
                if (!war_sim_can_build_type(sim, unit->owner, type) ||
                    war_sim_player_gold(sim, unit->owner) < cost ||
                    !can_place) {
                    continue;
                }
                deduct_player_gold(sim, unit->owner, cost);
                if (sim->terrain) {
                    if (type == WAR_SIM_ROAD_TYPE) {
                        war_terrain_place_road(sim->terrain, x, y);
                    } else {
                        war_terrain_place_wall(sim->terrain, x, y);
                        evacuate_footprint_units(sim, x, y, 1, 1, NULL, 0);
                    }
                }
                emit_sound(sim, WAR_SND_BLDG_PLACE, type, unit->owner, x, y);
                continue;
            }
            if (war_sim_is_building(unit) ||
                !war_sim_can_build_type(sim, unit->owner, type)) {
                continue;
            }
            if (!batch_building) {
                int bw = 2;
                int bh = 2;

                cost = war_sim_gold_cost(type);
                lumber_cost = war_sim_lumber_cost(type);
                if (war_sim_player_gold(sim, unit->owner) < cost ||
                    (lumber_cost > 0 &&
                     (unit->owner >= 5 ||
                      sim->lumber[unit->owner] < lumber_cost))) {
                    continue;
                }
                batch_building = spawn_building_displacing(
                    sim, type, unit->owner, x, y);
                if (!batch_building) {
                    continue;
                }
                batch_building->builder_seat = seat & 3u;
                deduct_player_gold(sim, unit->owner, cost);
                if (lumber_cost > 0) {
                    sim->lumber[unit->owner] -= lumber_cost;
                }
                war_sim_unit_footprint(type, &bw, &bh);
                evacuate_footprint_units(sim, x, y, bw, bh,
                                         queued ? NULL : indices,
                                         queued ? 0 : count);
                emit_sound(sim, WAR_SND_BLDG_PLACE, type, unit->owner, x, y);
            }
            {
                uint16_t b_ref = (uint16_t)(batch_building - sim->units + 1);

                if (queued && unit->order != WAR_ORDER_IDLE) {
                    enqueue_unit_order(unit, WAR_ORDER_REPAIR,
                                       batch_building->tx, batch_building->ty,
                                       b_ref);
                } else {
                    clear_unit_queue(unit);
                    apply_unit_order(sim, unit, WAR_ORDER_REPAIR,
                                     batch_building->tx, batch_building->ty,
                                     b_ref, NULL);
                }
            }
            continue;
        }
        if (order == WAR_ORDER_STOP) {
            clear_unit_queue(unit);
            unit->order = WAR_ORDER_STOP;
            unit->harvest_flags = WAR_HARVEST_NONE;
            unit->harvest_x = 0;
            unit->harvest_y = 0;
            continue;
        }
        if (queued && unit->order != WAR_ORDER_IDLE) {
            enqueue_unit_order(unit, order, ux, uy, target_ref);
            continue;
        }
        clear_unit_queue(unit);
        unit->dest_ox = form_ready ? form_ox[i] : 0;
        unit->dest_oy = form_ready ? form_oy[i] : 0;
        apply_unit_order(sim, unit, order, ux, uy, target_ref,
                         (!form_ready && move_claimed_ready) ? move_claimed
                                                             : NULL);
    }
    recompute_player_income(sim);
}

void war_sim_order(WarSim *sim, int16_t x, int16_t y, uint16_t target_ref,
                   uint8_t order)
{
    uint8_t base_order = (uint8_t)(order & (uint8_t)~WAR_ORDER_QUEUE_FLAG);

    if (!sim) {
        return;
    }
    if (base_order == WAR_ORDER_PAUSE) {
        if (sim->coop_mode || sim->lan_mode) {
            sim->paused = sim->paused ? 0u : 1u;
            sim->pause_by = sim->local_seat & 3u;
        }
        return;
    }
    if (base_order == WAR_ORDER_DEBUG_WIN) {
        sim->debug_win_flag = 1;
        return;
    }
    if (base_order == WAR_ORDER_DEBUG_RES) {
        uint8_t owner = (uint8_t)(target_ref & 0xffu);

        if (owner < 5) {
            if (x > 0) {
                sim->gold[owner] += (uint32_t)x;
            }
            if (y > 0) {
                sim->lumber[owner] += (uint32_t)y;
            }
        }
        return;
    }
    if (base_order == WAR_ORDER_COOP_ROLES) {
        uint8_t roles[WAR_COOP_ROLE_COUNT];

        roles[0] = (uint8_t)((uint16_t)x & 3u);
        roles[1] = (uint8_t)(((uint16_t)x >> 2) & 3u);
        roles[2] = (uint8_t)(((uint16_t)x >> 4) & 3u);
        roles[3] = (uint8_t)(((uint16_t)x >> 6) & 3u);
        roles[4] = (uint8_t)((uint16_t)y & 3u);
        war_sim_set_coop_roles(sim, roles);
        return;
    }
    if (base_order == WAR_ORDER_FORMATION) {
        uint8_t s = sim->local_seat & 3u;
        uint8_t fmt = (uint8_t)((uint16_t)x % WAR_FORMATION_COUNT);

        sim->formations[s] = fmt;
        if (y != 0 && sim->selected_count > 1) {
            int sx = 0;
            int sy = 0;
            int n = 0;
            int k;

            for (k = 0; k < sim->selected_count; k++) {
                uint16_t idx = sim->selected[k];

                if (idx < (uint16_t)sim->count && sim->units[idx].active &&
                    !war_sim_is_building(&sim->units[idx])) {
                    sx += sim->units[idx].tx;
                    sy += sim->units[idx].ty;
                    n++;
                }
            }
            if (n > 1) {
                order_selected_units(sim, s, sim->selected, sim->selected_count,
                                     (int16_t)(sx / n), (int16_t)(sy / n), 0,
                                     WAR_ORDER_MOVE);
            }
        }
        return;
    }
    order_selected_units(sim, sim->local_seat & 3u, sim->selected,
                         sim->selected_count, x, y, target_ref, order);
}

void war_sim_order_for(WarSim *sim, uint8_t seat, int16_t x, int16_t y,
                       uint16_t target_ref, uint8_t order)
{
    uint8_t base_order = (uint8_t)(order & (uint8_t)~WAR_ORDER_QUEUE_FLAG);

    if (!sim) {
        return;
    }
    if (seat >= 4u) {
        seat = 0;
    }
    if (base_order == WAR_ORDER_PAUSE) {
        if (sim->coop_mode || sim->lan_mode) {
            sim->paused = sim->paused ? 0u : 1u;
            sim->pause_by = seat;
        }
        return;
    }
    if (base_order == WAR_ORDER_DEBUG_WIN) {
        sim->debug_win_flag = 1;
        return;
    }
    if (base_order == WAR_ORDER_DEBUG_RES) {
        uint8_t owner = (uint8_t)(target_ref & 0xffu);

        if (owner < 5) {
            if (x > 0) {
                sim->gold[owner] += (uint32_t)x;
            }
            if (y > 0) {
                sim->lumber[owner] += (uint32_t)y;
            }
        }
        return;
    }
    if (base_order == WAR_ORDER_COOP_ROLES) {
        uint8_t roles[WAR_COOP_ROLE_COUNT];

        roles[0] = (uint8_t)((uint16_t)x & 3u);
        roles[1] = (uint8_t)(((uint16_t)x >> 2) & 3u);
        roles[2] = (uint8_t)(((uint16_t)x >> 4) & 3u);
        roles[3] = (uint8_t)(((uint16_t)x >> 6) & 3u);
        roles[4] = (uint8_t)((uint16_t)y & 3u);
        war_sim_set_coop_roles(sim, roles);
        return;
    }
    if (base_order == WAR_ORDER_FORMATION) {
        uint8_t fmt = (uint8_t)((uint16_t)x % WAR_FORMATION_COUNT);

        sim->formations[seat] = fmt;
        if (y != 0 && sim->coop_selected_count[seat] > 1) {
            int sx = 0;
            int sy = 0;
            int n = 0;
            int k;

            for (k = 0; k < sim->coop_selected_count[seat]; k++) {
                uint16_t idx = sim->coop_selected[seat][k];

                if (idx < (uint16_t)sim->count && sim->units[idx].active &&
                    !war_sim_is_building(&sim->units[idx])) {
                    sx += sim->units[idx].tx;
                    sy += sim->units[idx].ty;
                    n++;
                }
            }
            if (n > 1) {
                order_selected_units(sim, seat, sim->coop_selected[seat],
                                     sim->coop_selected_count[seat],
                                     (int16_t)(sx / n), (int16_t)(sy / n), 0,
                                     WAR_ORDER_MOVE);
            }
        }
        return;
    }
    order_selected_units(sim, seat, sim->coop_selected[seat],
                         sim->coop_selected_count[seat], x, y, target_ref,
                         order);
}

uint32_t war_sim_checksum(const WarSim *sim)
{
    uint32_t h = 2166136261u;
    int i;

    if (!sim) {
        return 0;
    }
    h = (h ^ sim->tick) * 16777619u;
    h = (h ^ sim->rng_state) * 16777619u;
    h = (h ^ ((uint32_t)sim->paused | ((uint32_t)sim->pause_by << 8))) *
        16777619u;
    if (sim->coop_mode) {
        for (i = 0; i < WAR_COOP_ROLE_COUNT; i++) {
            h = (h ^ sim->coop_unit_roles[i]) * 16777619u;
        }
    }
    for (i = 0; i < 4; i++) {
        h = (h ^ sim->formations[i]) * 16777619u;
    }
    h = (h ^ (uint32_t)sim->count) * 16777619u;
    for (i = 0; i < 5; i++) {
        h = (h ^ sim->gold[i]) * 16777619u;
        h = (h ^ sim->lumber[i]) * 16777619u;
    }
    for (i = 0; i < sim->count; i++) {
        const WarSimUnit *u = &sim->units[i];

        h = (h ^ ((uint32_t)u->active | ((uint32_t)u->owner << 8) |
                  ((uint32_t)u->type << 16) | ((uint32_t)u->order << 24))) *
            16777619u;
        if (u->active) {
            h = (h ^ ((uint32_t)u->px ^ ((uint32_t)u->py << 16))) * 16777619u;
            h = (h ^ ((uint32_t)u->hp ^ ((uint32_t)u->gold << 12))) * 16777619u;
        }
    }
    return h;
}

static void update_effects_and_hazards(WarSim *sim)
{
    int i;

    for (i = 0; i < WAR_SIM_MAX_EFFECTS; i++) {
        WarSimEffect *fx = &sim->effects[i];

        if (!fx->active) {
            continue;
        }
        fx->ticks++;
        if (fx->ticks >= fx->total_ticks) {
            fx->active = 0;
        }
    }
    for (i = 0; i < WAR_SIM_MAX_HAZARDS; i++) {
        WarSimHazard *hz = &sim->hazards[i];

        if (!hz->active) {
            continue;
        }
        if (hz->ticks == 0) {
            hz->active = 0;
            continue;
        }
        hz->ticks--;
        hz->tick_mod++;
        if (hz->kind == WAR_HAZARD_RAIN_FIRE && (hz->tick_mod % 24u) == 1u) {
            int j;

            add_fx(sim, WAR_FX_FIRE,
                   (hz->tx + (int)(war_sim_random(sim, 0) % 3) - 1) *
                           WAR_TILE_SIZE +
                       8,
                   (hz->ty + (int)(war_sim_random(sim, 0) % 3) - 1) *
                           WAR_TILE_SIZE +
                       8,
                   hz->tx * WAR_TILE_SIZE + 8, hz->ty * WAR_TILE_SIZE + 8, 24);
            for (j = 0; j < sim->count; j++) {
                WarSimUnit *u = &sim->units[j];
                int cx;
                int cy;

                if (!u->active || is_gold_mine(u) ||
                    u->type == WAR_SIM_CORPSE_TYPE) {
                    continue;
                }
                nearest_footprint_tile(u, hz->tx, hz->ty, &cx, &cy);
                if (tile_distance_chebyshev(hz->tx, hz->ty, cx, cy) <= 1) {
                    apply_damage_to_unit(sim, u, 25, hz->owner, 1);
                }
            }
        } else if (hz->kind == WAR_HAZARD_POISON_CLOUD &&
                   (hz->tick_mod % 24u) == 1u) {
            int j;

            for (j = 0; j < sim->count; j++) {
                WarSimUnit *u = &sim->units[j];

                if (!u->active || war_sim_is_building(u) ||
                    u->type == WAR_SIM_CORPSE_TYPE) {
                    continue;
                }
                if (tile_distance_chebyshev(hz->tx, hz->ty, u->tx, u->ty) <= 1) {
                    apply_damage_to_unit(sim, u, 4, hz->owner, 1);
                }
            }
        }
        if (hz->ticks == 0) {
            hz->active = 0;
        }
    }
    for (i = 0; i < WAR_SIM_MAX_VISION; i++) {
        WarSimVision *vis = &sim->visions[i];

        if (!vis->active) {
            continue;
        }
        if (vis->ticks > 0) {
            vis->ticks--;
        }
        if (vis->ticks == 0) {
            vis->active = 0;
        }
    }
}

static void rescue_neutral_units(WarSim *sim)
{
    int i;
    int j;

    if (!sim) {
        return;
    }
    for (i = 0; i < sim->count; i++) {
        WarSimUnit *cand = &sim->units[i];

        if (!cand->active || cand->owner != 4 ||
            cand->type == WAR_SIM_GOLD_MINE_TYPE ||
            cand->type == WAR_SIM_CORPSE_TYPE) {
            continue;
        }
        for (j = 0; j < sim->count; j++) {
            const WarSimUnit *rescuer = &sim->units[j];

            if (!rescuer->active || rescuer->owner >= 4 ||
                war_sim_is_building(rescuer) ||
                rescuer->type == WAR_SIM_CORPSE_TYPE ||
                (sim->ai_player_mask & (1u << rescuer->owner)) != 0) {
                continue;
            }
            if (tile_distance_chebyshev(cand->tx, cand->ty, rescuer->tx,
                                        rescuer->ty) <= 2) {
                cand->owner = rescuer->owner;
                break;
            }
        }
    }
}

void war_sim_tick(WarSim *sim)
{
    unsigned char blocked[WAR_GRID_SIDE][WAR_GRID_SIDE];
    int i;

    if (!sim) {
        return;
    }
    sim->tick++;
    if (sim->paused) {
        return;
    }
    sim->income_refresh_ticks++;
    if (sim->income_refresh_ticks >= 33u) {
        sim->income_refresh_ticks = 0;
        recompute_player_income(sim);
    }
    for (i = 0; i < 5; i++) {
        if (sim->under_attack_cooldown[i] > 0) {
            sim->under_attack_cooldown[i]--;
        }
    }
    rescue_neutral_units(sim);
    update_effects_and_hazards(sim);
    if (sim->ai_enabled) {
        war_ai_tick(sim);
    }
    if ((sim->tick % 4u) == 0) {
        update_sim_explored(sim);
    }
    build_blocked(sim, blocked);
    sim->tick_mobile_count = 0;
    memset(sim->tick_penalty, 0, sizeof(sim->tick_penalty));
    for (i = 0; i < sim->count; i++) {
        const WarSimUnit *u = &sim->units[i];

        if (!u->active || war_sim_is_building(u) ||
            u->type == WAR_SIM_CORPSE_TYPE) {
            continue;
        }
        sim->tick_mobile_idx[sim->tick_mobile_count++] = i;
        if (u->tx >= 0 && u->tx < WAR_GRID_SIDE &&
            u->ty >= 0 && u->ty < WAR_GRID_SIDE) {
            int add = (u->order == WAR_ORDER_IDLE ||
                       u->order == WAR_ORDER_STOP ||
                       u->order == WAR_ORDER_ATTACK ||
                       u->order == WAR_ORDER_REPAIR ||
                       (u->order == WAR_ORDER_HARVEST &&
                        u->work_ticks < WAR_SIM_HARVEST_TICKS))
                          ? 24
                          : 2;
            int cur = (int)sim->tick_penalty[u->ty][u->tx] + add;

            if (cur > 80) {
                cur = 80;
            }
            sim->tick_penalty[u->ty][u->tx] = (uint8_t)cur;
        }
    }
    sim->tick_cache_ready = 1;
    for (i = 0; i < sim->count; i++) {
        update_unit(sim, &sim->units[i], blocked);
    }
    sim->tick_cache_ready = 0;
}
