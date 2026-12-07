#include "war_ai.h"

#include <stddef.h>

static int ai_is_owner(const WarSim *sim, uint8_t owner)
{
    if (!sim || owner == 0 || owner >= 4) {
        return 0;
    }
    return (sim->ai_player_mask & (uint8_t)(1u << owner)) != 0;
}

static int ai_is_worker(const WarSimUnit *u)
{
    return u && !war_sim_is_building(u) &&
           (u->type == WAR_SIM_WORKER_TYPE ||
            u->type == WAR_SIM_WORKER_TYPE_ALT);
}

static int ai_is_combat_unit(const WarSimUnit *u)
{
    return u && u->active && !war_sim_is_building(u) &&
           u->type != WAR_SIM_CORPSE_TYPE && !ai_is_worker(u);
}

static int chebyshev_dist(int x0, int y0, int x1, int y1)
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

static void unit_footprint_nearest(const WarSimUnit *target, int x, int y,
                                   int *ox, int *oy)
{
    int w;
    int h;
    int cx;
    int cy;

    war_sim_unit_footprint(target->type, &w, &h);
    cx = x < target->tx ? target->tx
                        : (x >= target->tx + w ? target->tx + w - 1 : x);
    cy = y < target->ty ? target->ty
                        : (y >= target->ty + h ? target->ty + h - 1 : y);
    *ox = cx;
    *oy = cy;
}

static uint16_t difficulty_wave_interval(uint8_t diff)
{
    switch (diff) {
    case WAR_AI_EASY:
        return 3600;
    case WAR_AI_MEDIUM:
        return 1440;
    case WAR_AI_HARD:
        return 960;
    default:
        return 1800;
    }
}

static uint16_t difficulty_macro_interval(uint8_t diff)
{
    switch (diff) {
    case WAR_AI_EASY:
        return 360;
    case WAR_AI_MEDIUM:
        return 140;
    case WAR_AI_HARD:
        return 80;
    default:
        return 180;
    }
}

static int difficulty_aggro_radius(uint8_t diff)
{
    switch (diff) {
    case WAR_AI_EASY:
        return 3;
    case WAR_AI_MEDIUM:
        return 5;
    case WAR_AI_HARD:
        return 6;
    default:
        return 4;
    }
}

static int difficulty_wave_size(uint8_t diff)
{
    switch (diff) {
    case WAR_AI_EASY:
        return 2;
    case WAR_AI_MEDIUM:
        return 5;
    case WAR_AI_HARD:
        return 8;
    default:
        return 4;
    }
}

static int difficulty_army_cap(uint8_t diff)
{
    switch (diff) {
    case WAR_AI_EASY:
        return 5;
    case WAR_AI_MEDIUM:
        return 12;
    case WAR_AI_HARD:
        return 18;
    default:
        return 8;
    }
}

static int difficulty_worker_cap(uint8_t diff)
{
    switch (diff) {
    case WAR_AI_EASY:
        return 2;
    case WAR_AI_MEDIUM:
        return 4;
    case WAR_AI_HARD:
        return 5;
    default:
        return 3;
    }
}

const char *war_ai_difficulty_name(uint8_t difficulty)
{
    switch (difficulty) {
    case WAR_AI_EASY:
        return "EASY";
    case WAR_AI_MEDIUM:
        return "NORMAL";
    case WAR_AI_HARD:
        return "HARD";
    default:
        return "CLASSIC";
    }
}

void war_ai_reset(WarSim *sim)
{
    int i;

    if (!sim) {
        return;
    }
    sim->ai_retarget_timer = 1;
    sim->ai_wave_timer = difficulty_wave_interval(sim->ai_difficulty);
    sim->ai_macro_timer = 40;
    sim->ai_attack_x = -1;
    sim->ai_attack_y = -1;
    for (i = 0; i < 4; i++) {
        sim->ai_wave_timers[i] =
            difficulty_wave_interval(war_sim_ai_difficulty(sim, (uint8_t)i));
        sim->ai_macro_timers[i] = 40;
    }
    for (i = 0; i < 5; i++) {
        sim->ai_home_x[i] = -1;
        sim->ai_home_y[i] = -1;
    }
}

static void ai_update_homes(WarSim *sim)
{
    int i;

    for (i = 0; i < sim->count; i++) {
        const WarSimUnit *u = &sim->units[i];

        if (!u->active || !ai_is_owner(sim, u->owner)) {
            continue;
        }
        if (u->type == WAR_SIM_TOWN_HALL_TYPE ||
            u->type == WAR_SIM_TOWN_HALL_TYPE_ALT ||
            u->type == WAR_SIM_DEPOT_TYPE_A ||
            u->type == WAR_SIM_DEPOT_TYPE_B) {
            sim->ai_home_x[u->owner] = u->tx;
            sim->ai_home_y[u->owner] = u->ty;
        } else if (sim->ai_home_x[u->owner] < 0) {
            sim->ai_home_x[u->owner] = u->tx;
            sim->ai_home_y[u->owner] = u->ty;
        }
    }
}

static void ai_choose_attack_point_for(const WarSim *sim, uint8_t ai_owner,
                                       int16_t *out_x, int16_t *out_y)
{
    int cell[4][4] = {{0}};
    int best_score = 0;
    int best_x = -1;
    int best_y = -1;
    int i;
    int gx;
    int gy;

    for (i = 0; i < sim->count; i++) {
        const WarSimUnit *u = &sim->units[i];
        int cx;
        int cy;

        if (!u->active || u->owner >= 4 ||
            war_sim_are_allies(sim, ai_owner, u->owner) ||
            u->type == WAR_SIM_CORPSE_TYPE) {
            continue;
        }
        cx = u->tx / 16;
        cy = u->ty / 16;
        if (cx < 0) {
            cx = 0;
        } else if (cx > 3) {
            cx = 3;
        }
        if (cy < 0) {
            cy = 0;
        } else if (cy > 3) {
            cy = 3;
        }
        cell[cy][cx] += war_sim_is_building(u) ? 4 : 1;
        if (best_x < 0) {
            best_x = u->tx;
            best_y = u->ty;
        }
    }
    for (gy = 0; gy < 4; gy++) {
        for (gx = 0; gx < 4; gx++) {
            if (cell[gy][gx] > best_score) {
                best_score = cell[gy][gx];
                best_x = gx * 16 + 8;
                best_y = gy * 16 + 8;
            }
        }
    }
    if (out_x) {
        *out_x = (int16_t)best_x;
    }
    if (out_y) {
        *out_y = (int16_t)best_y;
    }
}

static void ai_choose_attack_point(WarSim *sim)
{
    int16_t ax = -1;
    int16_t ay = -1;

    ai_choose_attack_point_for(sim, 1, &ax, &ay);
    if (ax >= 0) {
        sim->ai_attack_x = ax;
        sim->ai_attack_y = ay;
    }
}

static int ai_find_best_target(const WarSim *sim, const WarSimUnit *unit,
                               int max_dist)
{
    int best = -1;
    int best_score = 0x7fffffff;
    int i;

    for (i = 0; i < sim->count; i++) {
        const WarSimUnit *cand = &sim->units[i];
        int cx;
        int cy;
        int d;
        int score;

        if (!cand->active || cand->owner >= 4 ||
            war_sim_are_allies(sim, unit->owner, cand->owner) ||
            cand->invis_ticks > 0 ||
            cand->type == WAR_SIM_CORPSE_TYPE ||
            cand->type == WAR_SIM_GOLD_MINE_TYPE) {
            continue;
        }
        unit_footprint_nearest(cand, unit->tx, unit->ty, &cx, &cy);
        d = chebyshev_dist(unit->tx, unit->ty, cx, cy);
        if (d > max_dist) {
            continue;
        }
        score = d * 4 + (war_sim_is_building(cand) ? 12 : 0);
        if (score < best_score) {
            best_score = score;
            best = i;
        }
    }
    return best;
}

static int ai_has_base(const WarSim *sim, uint8_t owner)
{
    int i;

    if (!sim || owner >= 4) {
        return 0;
    }
    for (i = 0; i < sim->count; i++) {
        const WarSimUnit *u = &sim->units[i];

        if (!u->active || u->owner != owner) {
            continue;
        }
        if (u->type == WAR_SIM_TOWN_HALL_TYPE ||
            u->type == WAR_SIM_TOWN_HALL_TYPE_ALT ||
            u->type == WAR_SIM_DEPOT_TYPE_A ||
            u->type == WAR_SIM_DEPOT_TYPE_B ||
            u->type == 0x22u || u->type == 0x23u ||
            ai_is_worker(u)) {
            return 1;
        }
    }
    return 0;
}

static int ai_find_depot(const WarSim *sim, uint8_t owner, uint8_t carry_kind,
                         int x, int y)
{
    int best = -1;
    int best_d = 0x7fffffff;
    int i;

    for (i = 0; i < sim->count; i++) {
        const WarSimUnit *u = &sim->units[i];
        int d;

        if (!u->active || u->owner != owner || u->under_construction) {
            continue;
        }
        if (u->type != WAR_SIM_TOWN_HALL_TYPE &&
            u->type != WAR_SIM_TOWN_HALL_TYPE_ALT &&
            u->type != WAR_SIM_DEPOT_TYPE_A &&
            u->type != WAR_SIM_DEPOT_TYPE_B &&
            !(carry_kind == WAR_HARVEST_LUMBER &&
              (u->type == 0x2au || u->type == 0x2bu))) {
            continue;
        }
        d = chebyshev_dist(x, y, u->tx, u->ty);
        if (d < best_d) {
            best_d = d;
            best = i;
        }
    }
    return best;
}

static int ai_find_mine(const WarSim *sim, int x, int y)
{
    int best = -1;
    int best_d = 0x7fffffff;
    int i;

    for (i = 0; i < sim->count; i++) {
        const WarSimUnit *u = &sim->units[i];
        int d;

        if (!u->active || u->type != WAR_SIM_GOLD_MINE_TYPE || u->gold == 0) {
            continue;
        }
        d = chebyshev_dist(x, y, u->tx + 1, u->ty + 2);
        if (d < best_d) {
            best_d = d;
            best = i;
        }
    }
    return best;
}

static int ai_find_tree(const WarSim *sim, int cx, int cy, int *ox, int *oy)
{
    int radius;

    if (!sim->terrain && !sim->terrain_flags) {
        return 0;
    }
    for (radius = 1; radius <= 12; radius++) {
        int dy;
        int dx;

        for (dy = -radius; dy <= radius; dy++) {
            for (dx = -radius; dx <= radius; dx++) {
                int x = cx + dx;
                int y = cy + dy;

                if (x < 0 || y < 0 || x >= WAR_MAP_SIZE || y >= WAR_MAP_SIZE) {
                    continue;
                }
                if ((sim->terrain && war_terrain_is_tree(sim->terrain, x, y)) ||
                    (sim->terrain_flags &&
                     (sim->terrain_flags[y * WAR_MAP_SIZE + x] & 0x0080u) !=
                         0)) {
                    *ox = x;
                    *oy = y;
                    return 1;
                }
            }
        }
    }
    return 0;
}

static void ai_worker_step(WarSim *sim, WarSimUnit *u)
{
    int depot;
    int mine;
    int i;

    if (u->order != WAR_ORDER_IDLE) {
        return;
    }
    if (u->carry > 0) {
        depot = ai_find_depot(sim, u->owner, u->carry_kind, u->tx, u->ty);
        if (depot >= 0) {
            u->order = WAR_ORDER_RETURN;
            u->dest_x = sim->units[depot].tx;
            u->dest_y = sim->units[depot].ty;
            return;
        }
    }
    for (i = 0; i < sim->count; i++) {
        const WarSimUnit *b = &sim->units[i];
        uint16_t max_hp;

        if (!b->active || b->owner != u->owner || !war_sim_is_building(b) ||
            b->type == WAR_SIM_GOLD_MINE_TYPE) {
            continue;
        }
        max_hp = war_sim_unit_max_hp(b->type);
        if (b->under_construction || (b->hp < max_hp && sim->lumber[u->owner] > 0)) {
            u->order = WAR_ORDER_REPAIR;
            u->dest_x = b->tx;
            u->dest_y = b->ty;
            u->target_ref = (uint16_t)(i + 1);
            return;
        }
    }
    uint8_t udiff = war_sim_ai_difficulty(sim, u->owner);

    if ((udiff == WAR_AI_MEDIUM || udiff == WAR_AI_HARD) &&
        sim->lumber[u->owner] < 350 && (u->tx + (int)sim->tick) % 3 == 0) {
        int tx = 0;
        int ty = 0;

        if (ai_find_tree(sim, u->tx, u->ty, &tx, &ty)) {
            u->order = WAR_ORDER_HARVEST;
            u->dest_x = (int16_t)tx;
            u->dest_y = (int16_t)ty;
            u->target_ref = 0;
            u->harvest_flags = WAR_HARVEST_LUMBER;
            u->harvest_x = (int16_t)tx;
            u->harvest_y = (int16_t)ty;
            u->work_ticks = WAR_SIM_CHOP_TICKS;
            return;
        }
    }
    mine = ai_find_mine(sim, u->tx, u->ty);
    if (mine >= 0) {
        u->order = WAR_ORDER_HARVEST;
        u->dest_x = (int16_t)(sim->units[mine].tx + 1);
        u->dest_y = (int16_t)(sim->units[mine].ty + 2);
        u->target_ref = (uint16_t)(mine + 1);
        u->harvest_flags = WAR_HARVEST_GOLD;
        u->harvest_x = u->dest_x;
        u->harvest_y = u->dest_y;
        u->work_ticks = WAR_SIM_HARVEST_TICKS;
    }
}

static int ai_spellcaster_step(WarSim *sim, WarSimUnit *u)
{
    uint8_t udiff = war_sim_ai_difficulty(sim, u->owner);
    int i;

    if (u->order != WAR_ORDER_IDLE || !war_sim_is_caster(u->type)) {
        return 0;
    }
    if (u->type == 0x0c) {
        if (udiff != WAR_AI_EASY &&
            war_sim_can_cast_spell(sim, u, 0x13) && u->mana >= 125) {
            for (i = 0; i < sim->count; i++) {
                const WarSimUnit *f = &sim->units[i];

                if (f->active && f->owner == u->owner &&
                    ai_is_combat_unit(f) && f->invis_ticks == 0 &&
                    f->order == WAR_ORDER_ATTACK &&
                    chebyshev_dist(u->tx, u->ty, f->tx, f->ty) <= 5) {
                    if (war_sim_unit_cast(sim, u, 0x13, f->tx, f->ty,
                                          (uint16_t)(i + 1))) {
                        return 1;
                    }
                }
            }
        }
        if (war_sim_can_cast_spell(sim, u, 0x11) && u->mana >= 15) {
            int best = -1;
            int worst_deficit = 0;

            for (i = 0; i < sim->count; i++) {
                const WarSimUnit *f = &sim->units[i];
                uint16_t max_hp;
                int def;

                if (!f->active || f->owner != u->owner ||
                    war_sim_is_building(f) || f->type == WAR_SIM_CORPSE_TYPE) {
                    continue;
                }
                max_hp = war_sim_unit_max_hp(f->type);
                def = (int)max_hp - (int)f->hp;
                if (def > worst_deficit &&
                    chebyshev_dist(u->tx, u->ty, f->tx, f->ty) <= 6) {
                    worst_deficit = def;
                    best = i;
                }
            }
            if (best >= 0) {
                return war_sim_unit_cast(sim, u, 0x11, sim->units[best].tx,
                                         sim->units[best].ty,
                                         (uint16_t)(best + 1));
            }
        }
    } else if (u->type == 0x0d) {
        if (udiff != WAR_AI_EASY &&
            war_sim_can_cast_spell(sim, u, 0x15) && u->mana >= 125) {
            for (i = 0; i < sim->count; i++) {
                const WarSimUnit *f = &sim->units[i];

                if (f->active && f->owner == u->owner &&
                    ai_is_combat_unit(f) && f->unholy_ticks == 0 &&
                    f->order == WAR_ORDER_ATTACK &&
                    chebyshev_dist(u->tx, u->ty, f->tx, f->ty) <= 5) {
                    if (war_sim_unit_cast(sim, u, 0x15, f->tx, f->ty,
                                          (uint16_t)(i + 1))) {
                        return 1;
                    }
                }
            }
        }
        if (war_sim_can_cast_spell(sim, u, 0x14) && u->mana >= 70) {
            for (i = 0; i < sim->count; i++) {
                const WarSimUnit *c = &sim->units[i];

                if (c->active && c->type == WAR_SIM_CORPSE_TYPE &&
                    chebyshev_dist(u->tx, u->ty, c->tx, c->ty) <= 6) {
                    if (war_sim_unit_cast(sim, u, 0x14, c->tx, c->ty, 0)) {
                        return 1;
                    }
                }
            }
        }
    } else if (u->type == 0x0a || u->type == 0x0b) {
        uint8_t aoe_spell = u->type == 0x0a ? 0x1au : 0x1bu;
        uint8_t minor_spell = u->type == 0x0a ? 0x19u : 0x18u;
        uint8_t major_spell = u->type == 0x0a ? 0x16u : 0x17u;
        int enemy = ai_find_best_target(sim, u, 7);

        if (udiff != WAR_AI_EASY && enemy >= 0 &&
            war_sim_can_cast_spell(sim, u, aoe_spell) &&
            u->mana >= war_sim_spell_mana_cost(aoe_spell)) {
            if (war_sim_unit_cast(sim, u, aoe_spell, sim->units[enemy].tx,
                                  sim->units[enemy].ty, 0)) {
                return 1;
            }
        }
        if (udiff != WAR_AI_EASY &&
            war_sim_can_cast_spell(sim, u, major_spell) &&
            u->mana >= war_sim_spell_mana_cost(major_spell) && enemy >= 0) {
            if (war_sim_unit_cast(sim, u, major_spell, u->tx, u->ty, 0)) {
                return 1;
            }
        }
        if (war_sim_can_cast_spell(sim, u, minor_spell) &&
            u->mana >= war_sim_spell_mana_cost(minor_spell) && enemy >= 0) {
            if (war_sim_unit_cast(sim, u, minor_spell, u->tx, u->ty, 0)) {
                return 1;
            }
        }
    }
    return 0;
}

static void ai_combat_step(WarSim *sim, WarSimUnit *u, int stationary_guard)
{
    int aggro = stationary_guard
                    ? 3
                    : difficulty_aggro_radius(war_sim_ai_difficulty(sim, u->owner));
    int target;
    int i;

    if (u->order != WAR_ORDER_IDLE) {
        return;
    }
    target = ai_find_best_target(sim, u, aggro);
    if (target >= 0) {
        u->order = WAR_ORDER_ATTACK;
        u->target_ref = (uint16_t)(target + 1);
        u->dest_x = sim->units[target].tx;
        u->dest_y = sim->units[target].ty;
        return;
    }
    if (stationary_guard) {
        return;
    }
    for (i = 0; i < sim->count; i++) {
        const WarSimUnit *b = &sim->units[i];

        if (b->active && b->owner == u->owner &&
            (b->type == WAR_SIM_TOWN_HALL_TYPE ||
             b->type == WAR_SIM_TOWN_HALL_TYPE_ALT) &&
            b->hp < war_sim_unit_max_hp(b->type)) {
            int threat = ai_find_best_target(sim, b, 10);

            if (threat >= 0) {
                u->order = WAR_ORDER_ATTACK;
                u->target_ref = (uint16_t)(threat + 1);
                u->dest_x = sim->units[threat].tx;
                u->dest_y = sim->units[threat].ty;
                return;
            }
        }
    }
    if ((u->ai_flags & 1u) != 0 && sim->ai_attack_x >= 0) {
        if (chebyshev_dist(u->tx, u->ty, sim->ai_attack_x, sim->ai_attack_y) >
            3) {
            u->order = WAR_ORDER_MOVE;
            u->dest_x = sim->ai_attack_x;
            u->dest_y = sim->ai_attack_y;
            u->target_ref = 0;
        } else {
            u->ai_flags &= (uint8_t)~1u;
        }
    }
}

static int ai_try_build(WarSim *sim, uint8_t owner, uint8_t btype)
{
    int hx = sim->ai_home_x[owner];
    int hy = sim->ai_home_y[owner];
    WarSimUnit *worker = NULL;
    int r;
    int i;

    if (hx < 0 || hy < 0 || !war_sim_can_build_type(sim, owner, btype)) {
        return 0;
    }
    for (i = 0; i < sim->count; i++) {
        WarSimUnit *u = &sim->units[i];

        if (u->active && u->owner == owner && ai_is_worker(u) &&
            u->order != WAR_ORDER_REPAIR && u->carry == 0) {
            worker = u;
            break;
        }
    }
    if (!worker) {
        return 0;
    }
    for (r = 3; r <= 10; r++) {
        int dy;
        int dx;

        for (dy = -r; dy <= r; dy += 2) {
            for (dx = -r; dx <= r; dx += 2) {
                int x = hx + dx;
                int y = hy + dy;

                if (war_sim_can_place_building_for(sim, btype, x, y, worker)) {
                    if (war_sim_unit_build(sim, worker, btype, (int16_t)x,
                                           (int16_t)y)) {
                        return 1;
                    }
                }
            }
        }
    }
    return 0;
}

static void ai_macro_owner(WarSim *sim, uint8_t owner)
{
    uint8_t odiff = war_sim_ai_difficulty(sim, owner);
    int workers = 0;
    int combat = 0;
    int casters = 0;
    int has_barracks = 0;
    int is_orc = 0;
    int food;
    int used;
    int worker_cap = difficulty_worker_cap(odiff);
    int army_cap = difficulty_army_cap(odiff);
    int i;

    for (i = 0; i < sim->count; i++) {
        const WarSimUnit *u = &sim->units[i];

        if (!u->active || u->owner != owner) {
            continue;
        }
        if ((u->type & 1u) != 0 && u->type < 0x32) {
            is_orc = 1;
        }
        if (ai_is_worker(u)) {
            workers++;
        } else if (war_sim_is_caster(u->type)) {
            casters++;
            combat++;
        } else if (!war_sim_is_building(u) && u->type < 0x20) {
            combat++;
        }
        if (u->type == 0x22 || u->type == 0x23) {
            has_barracks = 1;
        }
    }
    food = war_sim_player_food(sim, owner);
    used = war_sim_player_used_food(sim, owner);
    if (used >= food && odiff != WAR_AI_EASY) {
        if (ai_try_build(sim, owner, is_orc ? 0x21u : 0x20u)) {
            return;
        }
    }
    if (!has_barracks && odiff != WAR_AI_EASY) {
        if (ai_try_build(sim, owner, is_orc ? 0x23u : 0x22u)) {
            return;
        }
    }
    for (i = 0; i < sim->count; i++) {
        WarSimUnit *b = &sim->units[i];

        if (!b->active || b->owner != owner || !war_sim_is_building(b) ||
            b->under_construction || b->train_queued || b->research_queued) {
            continue;
        }
        if ((b->type == WAR_SIM_TOWN_HALL_TYPE ||
             b->type == WAR_SIM_TOWN_HALL_TYPE_ALT ||
             b->type == WAR_SIM_DEPOT_TYPE_A ||
             b->type == WAR_SIM_DEPOT_TYPE_B) &&
            workers < worker_cap) {
            war_sim_unit_train(sim, b, is_orc ? 3u : 2u);
        } else if ((b->type == 0x22 || b->type == 0x23) &&
                   combat < army_cap) {
            uint8_t pick = is_orc ? 1u : 0u;
            int roll = (int)(war_sim_random(sim, 0) % 4);

            if (roll == 1 &&
                war_sim_can_train_type(sim, owner, is_orc ? 9u : 8u)) {
                pick = is_orc ? 9u : 8u;
            } else if (roll == 2 && odiff >= WAR_AI_MEDIUM &&
                       war_sim_can_train_type(sim, owner, is_orc ? 7u : 6u)) {
                pick = is_orc ? 7u : 6u;
            } else if (roll == 3 && odiff == WAR_AI_HARD &&
                       war_sim_can_train_type(sim, owner, is_orc ? 5u : 4u)) {
                pick = is_orc ? 5u : 4u;
            }
            war_sim_unit_train(sim, b, pick);
        } else if (b->type == 0x24 || b->type == 0x25) {
            uint8_t row;

            for (row = 6; row <= 8; row++) {
                if (sim->upgrades[owner][row] == 0 &&
                    war_sim_unit_research(sim, b, row)) {
                    break;
                }
            }
            if (!b->research_queued && casters < 2 && combat < army_cap) {
                war_sim_unit_train(sim, b, b->type == 0x25 ? 0x0du : 0x0cu);
            }
        } else if (b->type == 0x26 || b->type == 0x27) {
            uint8_t row;

            for (row = 3; row <= 5; row++) {
                if (sim->upgrades[owner][row] == 0 &&
                    war_sim_unit_research(sim, b, row)) {
                    break;
                }
            }
            if (!b->research_queued && casters < 2 && combat < army_cap) {
                war_sim_unit_train(sim, b, b->type == 0x27 ? 0x0bu : 0x0au);
            }
        } else if ((b->type == 0x2a || b->type == 0x2b) &&
                   odiff >= WAR_AI_MEDIUM) {
            if (sim->upgrades[owner][0] < 2) {
                war_sim_unit_research(sim, b, 0);
            }
        } else if ((b->type == 0x2e || b->type == 0x2f) &&
                   odiff >= WAR_AI_MEDIUM) {
            if (sim->upgrades[owner][1] < 2) {
                war_sim_unit_research(sim, b, 1);
            } else if (sim->upgrades[owner][9] < 2) {
                war_sim_unit_research(sim, b, 9);
            }
        }
    }
}

static void ai_launch_wave_owner(WarSim *sim, uint8_t ai_owner)
{
    uint8_t odiff = war_sim_ai_difficulty(sim, ai_owner);
    int sent = 0;
    int max_wave = difficulty_wave_size(odiff);
    int keep_defenders = odiff == WAR_AI_EASY ? 2 : 1;
    int total_idle = 0;
    int16_t ax = -1;
    int16_t ay = -1;
    int i;

    ai_choose_attack_point_for(sim, ai_owner, &ax, &ay);
    if (ax < 0) {
        return;
    }
    sim->ai_attack_x = ax;
    sim->ai_attack_y = ay;
    for (i = 0; i < sim->count; i++) {
        const WarSimUnit *u = &sim->units[i];

        if (ai_is_combat_unit(u) && u->owner == ai_owner &&
            u->order == WAR_ORDER_IDLE) {
            total_idle++;
        }
    }
    for (i = 0; i < sim->count && sent < max_wave; i++) {
        WarSimUnit *u = &sim->units[i];

        if (!ai_is_combat_unit(u) || u->owner != ai_owner ||
            u->order != WAR_ORDER_IDLE) {
            continue;
        }
        if (total_idle - sent <= keep_defenders) {
            break;
        }
        u->ai_flags |= 1u;
        u->order = WAR_ORDER_ATTACK;
        u->dest_x = ax;
        u->dest_y = ay;
        u->target_ref = 0;
        sent++;
    }
}

void war_ai_tick(WarSim *sim)
{
    int owner_active_ai[4] = {0, 0, 0, 0};
    int i;

    if (!sim || !sim->ai_enabled) {
        return;
    }
    for (i = 1; i <= 3; i++) {
        owner_active_ai[i] =
            ai_is_owner(sim, (uint8_t)i) &&
            (sim->lan_mode || (sim->mission_objectives & 1u) != 0 ||
             ai_has_base(sim, (uint8_t)i));
    }
    ai_update_homes(sim);
    if (sim->ai_retarget_timer > 0) {
        sim->ai_retarget_timer--;
    }
    if (sim->ai_retarget_timer == 0) {
        sim->ai_retarget_timer = 3200;
        ai_choose_attack_point(sim);
    }
    if ((sim->tick % 16u) == 0) {
        for (i = 0; i < sim->count; i++) {
            WarSimUnit *u = &sim->units[i];
            int stationary;

            if (!u->active || !ai_is_owner(sim, u->owner) ||
                war_sim_is_building(u) || u->type == WAR_SIM_CORPSE_TYPE) {
                continue;
            }
            stationary = !owner_active_ai[u->owner];
            if (ai_is_worker(u)) {
                ai_worker_step(sim, u);
            } else if (war_sim_is_caster(u->type)) {
                if (!ai_spellcaster_step(sim, u)) {
                    ai_combat_step(sim, u, stationary);
                }
            } else {
                ai_combat_step(sim, u, stationary);
            }
        }
    }
    {
        uint8_t owner;

        for (owner = 1; owner <= 3; owner++) {
            if (!owner_active_ai[owner]) {
                continue;
            }
            if (sim->ai_macro_timers[owner] > 0) {
                sim->ai_macro_timers[owner]--;
            }
            if (sim->ai_macro_timers[owner] == 0) {
                sim->ai_macro_timers[owner] =
                    difficulty_macro_interval(war_sim_ai_difficulty(sim, owner));
                ai_macro_owner(sim, owner);
            }
            if (sim->ai_wave_timers[owner] > 0) {
                sim->ai_wave_timers[owner]--;
            }
            if (sim->ai_wave_timers[owner] == 0) {
                sim->ai_wave_timers[owner] =
                    difficulty_wave_interval(war_sim_ai_difficulty(sim, owner));
                ai_choose_attack_point(sim);
                ai_launch_wave_owner(sim, owner);
            }
        }
    }
    if (sim->ai_macro_timer > 0) {
        sim->ai_macro_timer--;
    }
    if (sim->ai_macro_timer == 0) {
        sim->ai_macro_timer = difficulty_macro_interval(sim->ai_difficulty);
    }
    if (sim->ai_wave_timer > 0) {
        sim->ai_wave_timer--;
    }
    if (sim->ai_wave_timer == 0) {
        sim->ai_wave_timer = difficulty_wave_interval(sim->ai_difficulty);
    }
}
