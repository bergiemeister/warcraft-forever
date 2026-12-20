#include "war_ai.h"

#include "war_experience.h"

#include <stddef.h>
#include <string.h>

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
        return 220;
    case WAR_AI_MEDIUM:
        return 75;
    case WAR_AI_HARD:
        return 45;
    default:
        return 140;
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
        return 3;
    case WAR_AI_MEDIUM:
        return 6;
    case WAR_AI_HARD:
        return 8;
    default:
        return 3;
    }
}

static uint32_t difficulty_mine_gold(uint8_t diff)
{
    switch (diff) {
    case WAR_AI_EASY:
        return 18000u;
    case WAR_AI_MEDIUM:
        return 30000u;
    case WAR_AI_HARD:
        return 45000u;
    default:
        return 0u;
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
            (uint16_t)(difficulty_wave_interval(war_sim_ai_difficulty(sim, (uint8_t)i)) +
                       i * 19);
        sim->ai_macro_timers[i] = (uint16_t)(40 + i * 17);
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
    int best_gx = -1;
    int best_gy = -1;

    for (gy = 0; gy < 4; gy++) {
        for (gx = 0; gx < 4; gx++) {
            if (cell[gy][gx] > best_score) {
                best_score = cell[gy][gx];
                best_gx = gx;
                best_gy = gy;
            }
        }
    }
    if (best_gx >= 0) {
        int picked = 0;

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
            if (cx < 0) cx = 0;
            else if (cx > 3) cx = 3;
            if (cy < 0) cy = 0;
            else if (cy > 3) cy = 3;
            if (cx == best_gx && cy == best_gy) {
                best_x = u->tx;
                best_y = u->ty;
                picked = 1;
                if (war_sim_is_building(u)) {
                    break;
                }
            }
        }
        if (!picked) {
            best_x = best_gx * 16 + 8;
            best_y = best_gy * 16 + 8;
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

static int ai_is_hall_type(uint8_t type)
{
    return type == WAR_SIM_TOWN_HALL_TYPE ||
           type == WAR_SIM_TOWN_HALL_TYPE_ALT ||
           type == WAR_SIM_DEPOT_TYPE_A ||
           type == WAR_SIM_DEPOT_TYPE_B;
}

static int ai_is_production_building_type(uint8_t type)
{
    return ai_is_hall_type(type) || (type >= 0x22u && type <= 0x2fu);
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
        if (ai_is_production_building_type(u->type) || ai_is_worker(u)) {
            return 1;
        }
    }
    return 0;
}

static const WarSimUnit *ai_find_base_anchor(const WarSim *sim, uint8_t owner)
{
    const WarSimUnit *fallback = NULL;
    int i;

    if (!sim || owner >= 4) {
        return NULL;
    }
    for (i = 0; i < sim->count; i++) {
        const WarSimUnit *u = &sim->units[i];

        if (!u->active || u->owner != owner) {
            continue;
        }
        if (ai_is_hall_type(u->type)) {
            return u;
        }
        if (!fallback && ai_is_production_building_type(u->type)) {
            fallback = u;
        }
    }
    return fallback;
}

static int ai_alloc_mine_slot(WarSim *sim)
{
    int i;

    if (!sim) {
        return -1;
    }
    if (sim->count < WAR_SIM_MAX_UNITS) {
        return sim->count++;
    }
    for (i = 0; i < sim->count; i++) {
        if (!sim->units[i].active) {
            return i;
        }
    }
    return -1;
}

static void ai_economy_bfs(const WarSim *sim, const WarSimUnit *base,
                           unsigned char blk[WAR_MAP_SIZE][WAR_MAP_SIZE],
                           unsigned char occ[WAR_MAP_SIZE][WAR_MAP_SIZE],
                           int16_t dist[WAR_MAP_SIZE][WAR_MAP_SIZE])
{
    uint16_t qx[WAR_MAP_TILES];
    uint16_t qy[WAR_MAP_TILES];
    int head = 0;
    int tail = 0;
    int bw;
    int bh;
    int dx;
    int dy;
    int i;
    static const int dirs[8][2] = {
        {1, 0}, {-1, 0}, {0, 1}, {0, -1},
        {1, 1}, {1, -1}, {-1, 1}, {-1, -1}
    };

    memset(blk, 0, WAR_MAP_SIZE * WAR_MAP_SIZE);
    memset(occ, 0, WAR_MAP_SIZE * WAR_MAP_SIZE);
    for (dy = 0; dy < WAR_MAP_SIZE; dy++) {
        for (dx = 0; dx < WAR_MAP_SIZE; dx++) {
            dist[dy][dx] = -1;
            if (sim->terrain_flags &&
                (sim->terrain_flags[dy * WAR_MAP_SIZE + dx] & 0x03ccu) != 0) {
                blk[dy][dx] = 1;
            }
        }
    }
    for (i = 0; i < sim->count; i++) {
        const WarSimUnit *u = &sim->units[i];
        int uw;
        int uh;

        if (!u->active || u->type == WAR_SIM_CORPSE_TYPE) {
            continue;
        }
        war_sim_unit_footprint(u->type, &uw, &uh);
        for (dy = 0; dy < uh; dy++) {
            for (dx = 0; dx < uw; dx++) {
                int ux = u->tx + dx;
                int uy = u->ty + dy;

                if (ux >= 0 && uy >= 0 && ux < WAR_MAP_SIZE &&
                    uy < WAR_MAP_SIZE) {
                    occ[uy][ux] = 1;
                    if (war_sim_is_building(u)) {
                        blk[uy][ux] = 1;
                    }
                }
            }
        }
    }
    if (!base) {
        return;
    }
    war_sim_unit_footprint(base->type, &bw, &bh);
    for (dy = -1; dy <= bh; dy++) {
        for (dx = -1; dx <= bw; dx++) {
            int sx = base->tx + dx;
            int sy = base->ty + dy;

            if (sx >= 0 && sy >= 0 && sx < WAR_MAP_SIZE &&
                sy < WAR_MAP_SIZE && !blk[sy][sx] && dist[sy][sx] < 0) {
                dist[sy][sx] = 0;
                qx[tail] = (uint16_t)sx;
                qy[tail] = (uint16_t)sy;
                tail++;
            }
        }
    }
    while (head < tail) {
        int cx = (int)qx[head];
        int cy = (int)qy[head];
        int16_t nd = (int16_t)(dist[cy][cx] + 1);

        head++;
        for (i = 0; i < 8; i++) {
            int nx = cx + dirs[i][0];
            int ny = cy + dirs[i][1];
            int diag = (dirs[i][0] != 0 && dirs[i][1] != 0);

            if (nx < 0 || ny < 0 || nx >= WAR_MAP_SIZE || ny >= WAR_MAP_SIZE ||
                blk[ny][nx] || dist[ny][nx] >= 0) {
                continue;
            }
            if (diag && (blk[cy][nx] || blk[ny][cx])) {
                continue;
            }
            dist[ny][nx] = nd;
            qx[tail] = (uint16_t)nx;
            qy[tail] = (uint16_t)ny;
            tail++;
        }
    }
}

int war_ai_prepare_economy(WarSim *sim)
{
    unsigned char blk[WAR_MAP_SIZE][WAR_MAP_SIZE];
    unsigned char occ[WAR_MAP_SIZE][WAR_MAP_SIZE];
    int16_t dist[WAR_MAP_SIZE][WAR_MAP_SIZE];
    int placed = 0;
    uint8_t owner;

    if (!sim || !sim->ai_enabled) {
        return 0;
    }
    for (owner = 1; owner <= 3; owner++) {
        const WarSimUnit *base;
        uint8_t diff;
        uint32_t mine_gold;
        int bw;
        int bh;
        int base_cx;
        int base_cy;
        int has_near = 0;
        int best_x = -1;
        int best_y = -1;
        int best_score = 0x7fffffff;
        int pass;
        int i;

        if (!ai_is_owner(sim, owner)) {
            continue;
        }
        diff = war_sim_ai_difficulty(sim, owner);
        if (diff == WAR_AI_CLASSIC) {
            continue;
        }
        mine_gold = difficulty_mine_gold(diff);
        if (mine_gold == 0) {
            continue;
        }
        base = ai_find_base_anchor(sim, owner);
        if (!base) {
            continue;
        }
        war_sim_unit_footprint(base->type, &bw, &bh);
        base_cx = base->tx + bw / 2;
        base_cy = base->ty + bh / 2;
        ai_economy_bfs(sim, base, blk, occ, dist);

        for (i = 0; i < sim->count; i++) {
            const WarSimUnit *m = &sim->units[i];
            int ex;
            int ey;
            int cd_self;
            int closer_enemy = 0;
            int j;

            if (!m->active || m->type != WAR_SIM_GOLD_MINE_TYPE || m->gold == 0) {
                continue;
            }
            ex = m->tx + 1;
            ey = m->ty + 3;
            if (ex < 0 || ey < 0 || ex >= WAR_MAP_SIZE || ey >= WAR_MAP_SIZE ||
                dist[ey][ex] < 0 || dist[ey][ex] > 12) {
                continue;
            }
            cd_self = chebyshev_dist(base_cx, base_cy, m->tx + 1, m->ty + 1);
            if (cd_self > 13) {
                continue;
            }
            for (j = 0; j < sim->count; j++) {
                const WarSimUnit *other = &sim->units[j];
                int ow;
                int oh;
                int cd_other;

                if (!other->active || other->owner >= 4 ||
                    war_sim_are_allies(sim, owner, other->owner) ||
                    !ai_is_hall_type(other->type)) {
                    continue;
                }
                war_sim_unit_footprint(other->type, &ow, &oh);
                cd_other = chebyshev_dist(other->tx + ow / 2, other->ty + oh / 2,
                                          m->tx + 1, m->ty + 1);
                if (cd_other + 2 < cd_self) {
                    closer_enemy = 1;
                    break;
                }
            }
            if (!closer_enemy) {
                has_near = 1;
                break;
            }
        }
        if (has_near) {
            continue;
        }

        for (pass = 0; pass < 2 && best_x < 0; pass++) {
            int min_d = (pass == 0) ? 5 : 4;
            int max_d = (pass == 0) ? 9 : 12;
            int my;
            int mx;

            for (my = 1; my <= WAR_MAP_SIZE - 5; my++) {
                for (mx = 1; mx <= WAR_MAP_SIZE - 4; mx++) {
                    int cd = chebyshev_dist(base_cx, base_cy, mx + 1, my + 1);
                    int ex = mx + 1;
                    int ey = my + 3;
                    int dx;
                    int dy;
                    int ok = 1;
                    int touch_bldg = 0;
                    int ring_clear = 0;
                    int min_enemy_d = 64;
                    int score;

                    if (cd < min_d || cd > max_d) {
                        continue;
                    }
                    if (blk[ey][ex] || occ[ey][ex] ||
                        dist[ey][ex] < 0 || dist[ey][ex] > 16) {
                        continue;
                    }
                    for (dy = 0; dy < 3 && ok; dy++) {
                        for (dx = 0; dx < 3; dx++) {
                            int tx = mx + dx;
                            int ty = my + dy;

                            if (occ[ty][tx] || blk[ty][tx] ||
                                (sim->terrain_flags &&
                                 (sim->terrain_flags[ty * WAR_MAP_SIZE + tx] &
                                  0x03cfu) != 0)) {
                                ok = 0;
                                break;
                            }
                        }
                    }
                    if (!ok) {
                        continue;
                    }
                    for (dy = -1; dy <= 3 && !touch_bldg; dy++) {
                        for (dx = -1; dx <= 3; dx++) {
                            int rx = mx + dx;
                            int ry = my + dy;

                            if (dx >= 0 && dx < 3 && dy >= 0 && dy < 3) {
                                continue;
                            }
                            if (rx < 0 || ry < 0 || rx >= WAR_MAP_SIZE ||
                                ry >= WAR_MAP_SIZE) {
                                continue;
                            }
                            if (!blk[ry][rx]) {
                                ring_clear++;
                            } else if (occ[ry][rx]) {
                                touch_bldg = 1;
                                break;
                            }
                        }
                    }
                    if (touch_bldg || ring_clear < 6) {
                        continue;
                    }
                    for (i = 0; i < sim->count; i++) {
                        const WarSimUnit *other = &sim->units[i];
                        int ed;

                        if (!other->active || other->owner >= 4 ||
                            war_sim_are_allies(sim, owner, other->owner) ||
                            !ai_is_production_building_type(other->type)) {
                            continue;
                        }
                        ed = chebyshev_dist(other->tx, other->ty, mx + 1, my + 1);
                        if (ed < min_enemy_d) {
                            min_enemy_d = ed;
                        }
                    }
                    if (pass == 0 && min_enemy_d < 6) {
                        continue;
                    }
                    if (min_enemy_d > 20) {
                        min_enemy_d = 20;
                    }
                    score = (cd > 7 ? (cd - 7) : (7 - cd)) * 20 +
                            (int)dist[ey][ex] * 4 - ring_clear * 2 -
                            min_enemy_d;
                    if (score < best_score) {
                        best_score = score;
                        best_x = mx;
                        best_y = my;
                    }
                }
            }
        }
        if (best_x >= 0) {
            int slot = ai_alloc_mine_slot(sim);

            if (slot >= 0) {
                WarSimUnit *mine = &sim->units[slot];

                memset(mine, 0, sizeof(*mine));
                mine->px = (int32_t)best_x * 16;
                mine->py = (int32_t)best_y * 16;
                mine->tx = (int16_t)best_x;
                mine->ty = (int16_t)best_y;
                mine->dest_x = mine->tx;
                mine->dest_y = mine->ty;
                mine->prev_tile_x = mine->tx;
                mine->prev_tile_y = mine->ty;
                mine->type = WAR_SIM_GOLD_MINE_TYPE;
                mine->owner = 4;
                mine->hp = war_sim_unit_max_hp(WAR_SIM_GOLD_MINE_TYPE);
                mine->gold = mine_gold;
                mine->active = 1;
                mine->under_construction = 0;
                placed++;
            }
        }
    }
    return placed;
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
        if (!ai_is_hall_type(u->type) &&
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

static void ai_bfs_from_point(const WarSim *sim, int sx, int sy,
                              int16_t dist[WAR_MAP_SIZE][WAR_MAP_SIZE])
{
    unsigned char blk[WAR_MAP_SIZE][WAR_MAP_SIZE];
    uint16_t qx[WAR_MAP_TILES];
    uint16_t qy[WAR_MAP_TILES];
    int head = 0;
    int tail = 0;
    int dx;
    int dy;
    int i;
    static const int dirs[8][2] = {
        {1, 0}, {-1, 0}, {0, 1}, {0, -1},
        {1, 1}, {1, -1}, {-1, 1}, {-1, -1}
    };

    memset(blk, 0, sizeof(blk));
    for (dy = 0; dy < WAR_MAP_SIZE; dy++) {
        for (dx = 0; dx < WAR_MAP_SIZE; dx++) {
            dist[dy][dx] = -1;
            if (sim->terrain_flags &&
                (sim->terrain_flags[dy * WAR_MAP_SIZE + dx] & 0x03ccu) != 0) {
                blk[dy][dx] = 1;
            }
        }
    }
    for (i = 0; i < sim->count; i++) {
        const WarSimUnit *u = &sim->units[i];
        int uw;
        int uh;

        if (!u->active || !war_sim_is_building(u)) {
            continue;
        }
        war_sim_unit_footprint(u->type, &uw, &uh);
        for (dy = 0; dy < uh; dy++) {
            for (dx = 0; dx < uw; dx++) {
                int ux = u->tx + dx;
                int uy = u->ty + dy;

                if (ux >= 0 && uy >= 0 && ux < WAR_MAP_SIZE &&
                    uy < WAR_MAP_SIZE) {
                    blk[uy][ux] = 1;
                }
            }
        }
    }
    if (sx < 0 || sy < 0 || sx >= WAR_MAP_SIZE || sy >= WAR_MAP_SIZE) {
        return;
    }
    blk[sy][sx] = 0;
    dist[sy][sx] = 0;
    qx[tail] = (uint16_t)sx;
    qy[tail] = (uint16_t)sy;
    tail++;
    while (head < tail) {
        int cx = (int)qx[head];
        int cy = (int)qy[head];
        int16_t nd = (int16_t)(dist[cy][cx] + 1);

        head++;
        for (i = 0; i < 8; i++) {
            int nx = cx + dirs[i][0];
            int ny = cy + dirs[i][1];
            int diag = (dirs[i][0] != 0 && dirs[i][1] != 0);

            if (nx < 0 || ny < 0 || nx >= WAR_MAP_SIZE || ny >= WAR_MAP_SIZE ||
                blk[ny][nx] || dist[ny][nx] >= 0) {
                continue;
            }
            if (diag && (blk[cy][nx] || blk[ny][cx])) {
                continue;
            }
            dist[ny][nx] = nd;
            qx[tail] = (uint16_t)nx;
            qy[tail] = (uint16_t)ny;
            tail++;
        }
    }
}

static int ai_find_reachable_mine(const WarSim *sim, uint8_t owner,
                                  int fx, int fy, int max_home_dist,
                                  uint8_t diff)
{
    int16_t dist[WAR_MAP_SIZE][WAR_MAP_SIZE];
    int any_mine = 0;
    int best = -1;
    int best_score = 0x7fffffff;
    int hx = (owner < 5 && sim->ai_home_x[owner] >= 0) ? sim->ai_home_x[owner] : fx;
    int hy = (owner < 5 && sim->ai_home_y[owner] >= 0) ? sim->ai_home_y[owner] : fy;
    int i;

    if (!sim) {
        return -1;
    }
    for (i = 0; i < sim->count; i++) {
        const WarSimUnit *u = &sim->units[i];

        if (u->active && u->type == WAR_SIM_GOLD_MINE_TYPE && u->gold > 0) {
            any_mine = 1;
            break;
        }
    }
    if (!any_mine) {
        return -1;
    }
    ai_bfs_from_point(sim, fx, fy, dist);
    for (i = 0; i < sim->count; i++) {
        const WarSimUnit *u = &sim->units[i];
        int ex;
        int ey;
        int path_d = -1;
        int d_home;
        int score;
        int j;

        if (!u->active || u->type != WAR_SIM_GOLD_MINE_TYPE || u->gold == 0) {
            continue;
        }
        d_home = chebyshev_dist(hx, hy, u->tx + 1, u->ty + 2);
        if (max_home_dist > 0 && d_home > max_home_dist) {
            continue;
        }
        ex = u->tx + 1;
        ey = u->ty + 3;
        if (ex >= 0 && ey >= 0 && ex < WAR_MAP_SIZE && ey < WAR_MAP_SIZE &&
            dist[ey][ex] >= 0) {
            path_d = (int)dist[ey][ex];
        } else {
            int dx;

            for (dx = 0; dx <= 2; dx++) {
                int nx = u->tx + dx;
                int ny = ey;

                if (nx >= 0 && ny >= 0 && nx < WAR_MAP_SIZE &&
                    ny < WAR_MAP_SIZE && dist[ny][nx] >= 0 &&
                    (path_d < 0 || (int)dist[ny][nx] < path_d)) {
                    path_d = (int)dist[ny][nx];
                }
            }
        }
        if (path_d < 0) {
            continue;
        }
        score = path_d * 4 + d_home * 2;
        if (diff == WAR_AI_HARD && u->gold < 1000u) {
            score += 24;
        }
        for (j = 0; j < sim->count; j++) {
            const WarSimUnit *other = &sim->units[j];

            if (!other->active || other->owner >= 4 ||
                war_sim_are_allies(sim, owner, other->owner) ||
                !ai_is_hall_type(other->type)) {
                continue;
            }
            if (chebyshev_dist(other->tx + 1, other->ty + 1,
                               u->tx + 1, u->ty + 1) <= 7) {
                score += 40;
                break;
            }
        }
        if (score < best_score) {
            best_score = score;
            best = i;
        }
    }
    return best;
}

static int ai_hard_gold_target(const WarSim *sim, uint8_t owner, int mine)
{
    int opt = 0;

    if (!sim || mine < 0) {
        return 0;
    }
    if (!war_sim_mine_worker_stats(sim, mine, owner, NULL, &opt) || opt <= 0) {
        return 5;
    }
    if (opt < 1) {
        opt = 1;
    } else if (opt > 10) {
        opt = 10;
    }
    return opt;
}

static int ai_is_tree_tile(const WarSim *sim, int x, int y)
{
    if (!sim || x < 0 || y < 0 || x >= WAR_MAP_SIZE || y >= WAR_MAP_SIZE) {
        return 0;
    }
    return (sim->terrain && war_terrain_is_tree(sim->terrain, x, y)) ||
           (sim->terrain_flags &&
            (sim->terrain_flags[y * WAR_MAP_SIZE + x] & 0x0080u) != 0);
}

static int ai_find_tree_near_base(const WarSim *sim, uint8_t owner,
                                  int wx, int wy, int *ox, int *oy)
{
    static const int dirs[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    int depot_idx;
    int cx = wx;
    int cy = wy;
    int best_score = 0x7fffffff;
    int best_x = -1;
    int best_y = -1;
    int radius;

    if (!sim || (!sim->terrain && !sim->terrain_flags)) {
        return 0;
    }
    depot_idx = ai_find_depot(sim, owner, WAR_HARVEST_LUMBER, wx, wy);
    if (depot_idx >= 0) {
        cx = sim->units[depot_idx].tx + 1;
        cy = sim->units[depot_idx].ty + 1;
    } else if (owner < 5 && sim->ai_home_x[owner] >= 0) {
        cx = sim->ai_home_x[owner];
        cy = sim->ai_home_y[owner];
    }
    for (radius = 1; radius <= 24; radius++) {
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

                if ((adx != radius && ady != radius) ||
                    !ai_is_tree_tile(sim, x, y)) {
                    continue;
                }
                for (n = 0; n < 4; n++) {
                    int nx = x + dirs[n][0];
                    int ny = y + dirs[n][1];

                    if (nx >= 0 && ny >= 0 && nx < WAR_MAP_SIZE &&
                        ny < WAR_MAP_SIZE && !ai_is_tree_tile(sim, nx, ny) &&
                        (!sim->terrain_flags ||
                         (sim->terrain_flags[ny * WAR_MAP_SIZE + nx] &
                          0x03ccu) == 0)) {
                        edge_open = 1;
                        break;
                    }
                }
                if (!edge_open) {
                    continue;
                }
                score = radius * 4 + chebyshev_dist(wx, wy, x, y);
                if (score < best_score) {
                    best_score = score;
                    best_x = x;
                    best_y = y;
                }
            }
        }
        if (best_x >= 0 && radius >= 4) {
            break;
        }
    }
    if (best_x >= 0) {
        *ox = best_x;
        *oy = best_y;
        return 1;
    }
    return 0;
}

static void ai_worker_step(WarSim *sim, WarSimUnit *u, int cached_mine)
{
    uint8_t udiff = war_sim_ai_difficulty(sim, u->owner);
    int depot;
    int mine;
    int i;

    if (u->order != WAR_ORDER_IDLE) {
        if (udiff != WAR_AI_CLASSIC && u->order == WAR_ORDER_HARVEST &&
            u->stuck_ticks >= 45u) {
            u->order = WAR_ORDER_IDLE;
            u->target_ref = 0;
            u->harvest_flags = WAR_HARVEST_NONE;
            u->stuck_ticks = 0;
            u->path_ttl = 0;
        } else {
            return;
        }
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
        int already_repaired = 0;
        int j;

        if (!b->active || b->owner != u->owner || !war_sim_is_building(b) ||
            b->type == WAR_SIM_GOLD_MINE_TYPE) {
            continue;
        }
        max_hp = war_sim_unit_max_hp(b->type);
        if (!b->under_construction &&
            !(b->hp < (udiff == WAR_AI_EASY ? (max_hp * 3u) / 4u : max_hp) &&
              sim->lumber[u->owner] > 0)) {
            continue;
        }
        for (j = 0; j < sim->count; j++) {
            const WarSimUnit *other = &sim->units[j];

            if (other != u && other->active && other->owner == u->owner &&
                ai_is_worker(other) && other->order == WAR_ORDER_REPAIR &&
                other->target_ref == (uint16_t)(i + 1)) {
                already_repaired = 1;
                break;
            }
        }
        if (!already_repaired) {
            u->order = WAR_ORDER_REPAIR;
            u->dest_x = b->tx;
            u->dest_y = b->ty;
            u->target_ref = (uint16_t)(i + 1);
            return;
        }
    }

    if (udiff == WAR_AI_CLASSIC) {
        int max_dist = sim->lan_mode ? 0 : 12;

        if (ai_find_depot(sim, u->owner, WAR_HARVEST_GOLD, u->tx, u->ty) < 0) {
            return;
        }
        mine = ai_find_reachable_mine(sim, u->owner, u->tx, u->ty, max_dist,
                                      udiff);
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
        return;
    }

    if (udiff == WAR_AI_EASY && (sim->tick % 4u) != 0) {
        return;
    }

    {
        int has_gold_depot =
            ai_find_depot(sim, u->owner, WAR_HARVEST_GOLD, u->tx, u->ty) >= 0;
        int has_lumber_depot =
            ai_find_depot(sim, u->owner, WAR_HARVEST_LUMBER, u->tx, u->ty) >= 0;
        int total_workers = 0;
        int gold_workers = 0;
        int lumber_workers = 0;
        int target_lumber = 0;
        int assigned_gold = 0;
        int optimal_gold = 0;
        int tree_x = 0;
        int tree_y = 0;
        int has_tree = 0;
        uint32_t cur_gold = war_sim_player_gold(sim, u->owner);
        uint32_t cur_lumber = sim->lumber[u->owner];

        for (i = 0; i < sim->count; i++) {
            const WarSimUnit *w = &sim->units[i];

            if (!w->active || w->owner != u->owner || !ai_is_worker(w)) {
                continue;
            }
            total_workers++;
            if (w->order == WAR_ORDER_HARVEST || w->order == WAR_ORDER_RETURN) {
                if ((w->harvest_flags & WAR_HARVEST_LUMBER) != 0 ||
                    w->carry_kind == WAR_HARVEST_LUMBER) {
                    lumber_workers++;
                } else if ((w->harvest_flags & WAR_HARVEST_GOLD) != 0 ||
                           w->carry_kind == WAR_HARVEST_GOLD) {
                    gold_workers++;
                }
            }
        }
        mine = has_gold_depot
                   ? (cached_mine >= -1
                          ? cached_mine
                          : ai_find_reachable_mine(sim, u->owner, u->tx, u->ty,
                                                   0, udiff))
                   : -1;
        if (has_lumber_depot) {
            has_tree = ai_find_tree_near_base(sim, u->owner, u->tx, u->ty,
                                              &tree_x, &tree_y);
        }
        /* Always ensure at least 1 worker is mining gold, and 1 worker chops lumber once >= 2 workers exist */
        if (mine >= 0 && has_gold_depot && gold_workers == 0) {
            u->order = WAR_ORDER_HARVEST;
            u->dest_x = (int16_t)(sim->units[mine].tx + 1);
            u->dest_y = (int16_t)(sim->units[mine].ty + 2);
            u->target_ref = (uint16_t)(mine + 1);
            u->harvest_flags = WAR_HARVEST_GOLD;
            u->harvest_x = u->dest_x;
            u->harvest_y = u->dest_y;
            u->work_ticks = WAR_SIM_HARVEST_TICKS;
            return;
        }
        if (total_workers >= 2 && lumber_workers == 0 && cur_lumber < 500 &&
            has_tree && has_lumber_depot) {
            u->order = WAR_ORDER_HARVEST;
            u->dest_x = (int16_t)tree_x;
            u->dest_y = (int16_t)tree_y;
            u->target_ref = 0;
            u->harvest_flags = WAR_HARVEST_LUMBER;
            u->harvest_x = (int16_t)tree_x;
            u->harvest_y = (int16_t)tree_y;
            u->work_ticks = WAR_SIM_CHOP_TICKS;
            return;
        }
        if (udiff == WAR_AI_EASY) {
            target_lumber = (total_workers >= 2) ? 1 : 0;
            if (has_tree && has_lumber_depot &&
                (lumber_workers < target_lumber || mine < 0)) {
                u->order = WAR_ORDER_HARVEST;
                u->dest_x = (int16_t)tree_x;
                u->dest_y = (int16_t)tree_y;
                u->target_ref = 0;
                u->harvest_flags = WAR_HARVEST_LUMBER;
                u->harvest_x = (int16_t)tree_x;
                u->harvest_y = (int16_t)tree_y;
                u->work_ticks = WAR_SIM_CHOP_TICKS;
                return;
            }
        } else if (udiff == WAR_AI_MEDIUM) {
            if (total_workers <= 2) {
                target_lumber = (cur_lumber < 500 && total_workers >= 2) ? 1 : 0;
            } else {
                target_lumber = (cur_lumber < 250 && cur_gold >= 400) ? 3 : 2;
            }
            if (has_tree && has_lumber_depot &&
                (lumber_workers < target_lumber || mine < 0)) {
                u->order = WAR_ORDER_HARVEST;
                u->dest_x = (int16_t)tree_x;
                u->dest_y = (int16_t)tree_y;
                u->target_ref = 0;
                u->harvest_flags = WAR_HARVEST_LUMBER;
                u->harvest_x = (int16_t)tree_x;
                u->harvest_y = (int16_t)tree_y;
                u->work_ticks = WAR_SIM_CHOP_TICKS;
                return;
            }
        } else {
            /* HARD: saturate mine to exact optimal worker count from war_sim_mine_worker_stats() */
            int gold_target = 0;

            if (mine >= 0) {
                war_sim_mine_worker_stats(sim, mine, u->owner, &assigned_gold,
                                          NULL);
                gold_target = ai_hard_gold_target(sim, u->owner, mine);
                optimal_gold = gold_target;
            }
            if (total_workers <= 2) {
                target_lumber = (cur_lumber < 500 && cur_gold >= 400 &&
                                 total_workers == 2)
                                    ? 1
                                    : 0;
            } else if (total_workers <= 4) {
                target_lumber = (cur_gold < 400) ? 1 : 2;
            } else {
                target_lumber = (total_workers > gold_target)
                                    ? (total_workers - gold_target)
                                    : 1;
                if (cur_lumber < 250 && cur_gold >= 800 && target_lumber < 3) {
                    target_lumber++;
                }
            }
            if (mine >= 0 && has_gold_depot && assigned_gold < optimal_gold &&
                (lumber_workers >= 1 || total_workers <= 2 ||
                 cur_gold < 400 || !has_tree)) {
                u->order = WAR_ORDER_HARVEST;
                u->dest_x = (int16_t)(sim->units[mine].tx + 1);
                u->dest_y = (int16_t)(sim->units[mine].ty + 2);
                u->target_ref = (uint16_t)(mine + 1);
                u->harvest_flags = WAR_HARVEST_GOLD;
                u->harvest_x = u->dest_x;
                u->harvest_y = u->dest_y;
                u->work_ticks = WAR_SIM_HARVEST_TICKS;
                return;
            }
            if (has_tree && has_lumber_depot &&
                (lumber_workers < target_lumber || mine < 0 ||
                 assigned_gold >= optimal_gold)) {
                u->order = WAR_ORDER_HARVEST;
                u->dest_x = (int16_t)tree_x;
                u->dest_y = (int16_t)tree_y;
                u->target_ref = 0;
                u->harvest_flags = WAR_HARVEST_LUMBER;
                u->harvest_x = (int16_t)tree_x;
                u->harvest_y = (int16_t)tree_y;
                u->work_ticks = WAR_SIM_CHOP_TICKS;
                return;
            }
        }
        if (mine >= 0 && has_gold_depot &&
            (udiff != WAR_AI_HARD || assigned_gold < optimal_gold)) {
            u->order = WAR_ORDER_HARVEST;
            u->dest_x = (int16_t)(sim->units[mine].tx + 1);
            u->dest_y = (int16_t)(sim->units[mine].ty + 2);
            u->target_ref = (uint16_t)(mine + 1);
            u->harvest_flags = WAR_HARVEST_GOLD;
            u->harvest_x = u->dest_x;
            u->harvest_y = u->dest_y;
            u->work_ticks = WAR_SIM_HARVEST_TICKS;
            return;
        }
        if (has_tree && has_lumber_depot) {
            u->order = WAR_ORDER_HARVEST;
            u->dest_x = (int16_t)tree_x;
            u->dest_y = (int16_t)tree_y;
            u->target_ref = 0;
            u->harvest_flags = WAR_HARVEST_LUMBER;
            u->harvest_x = (int16_t)tree_x;
            u->harvest_y = (int16_t)tree_y;
            u->work_ticks = WAR_SIM_CHOP_TICKS;
        }
    }
}

static void ai_exp_pick_spec_ex(WarSim *sim, WarSimUnit *u, uint8_t udiff,
                                int ignore_xp_gate)
{
    WarExpClass cls;
    int spec_cnt[4] = {0, 0, 0, 0};
    uint8_t pick = 1u;
    int i;

    if (!sim || !war_sim_is_new_experience(sim) || !u || !u->active ||
        u->exp_is_skeleton || u->type == 0x1a || u->exp_spec != 0) {
        return;
    }
    cls = war_exp_class_for_type(u->type);
    if (!war_exp_class_has_spec_choice(cls)) {
        return;
    }
    if (!ignore_xp_gate && udiff == WAR_AI_EASY &&
        u->exp_xp < (WAR_EXP_XP_RANK2 / 2u) &&
        u->exp_rank < WAR_EXP_RANK_NORMAL) {
        return;
    }
    for (i = 0; i < sim->count; i++) {
        const WarSimUnit *o = &sim->units[i];

        if (o->active && o->owner == u->owner && !war_sim_is_building(o) &&
            war_exp_class_for_type(o->type) == cls &&
            o->exp_spec >= 1u && o->exp_spec <= 3u) {
            spec_cnt[o->exp_spec]++;
        }
    }
    switch (cls) {
    case WAR_EXP_CLASS_WARRIOR:
        /* Tank (1=Prot) -> Shout buffer (3=Arms) -> Cleave DPS (2=Fury) */
        if (spec_cnt[1] <= spec_cnt[3] && spec_cnt[1] <= spec_cnt[2]) {
            pick = 1u;
        } else if (spec_cnt[3] <= spec_cnt[2]) {
            pick = 3u;
        } else {
            pick = 2u;
        }
        break;
    case WAR_EXP_CLASS_PALADIN:
        /* Healer (1=Holy) -> Aura tank (2=Prot) -> Stunner (3=Ret) */
        if (spec_cnt[1] <= spec_cnt[2] && spec_cnt[1] <= spec_cnt[3]) {
            pick = 1u;
        } else if (spec_cnt[2] <= spec_cnt[3]) {
            pick = 2u;
        } else {
            pick = 3u;
        }
        break;
    case WAR_EXP_CLASS_PRIEST:
        /* Healer (1=Holy) -> Shield/Fort (2=Disc) -> Shadow DPS (3=Shadow) */
        if (spec_cnt[1] <= spec_cnt[2] && spec_cnt[1] <= spec_cnt[3]) {
            pick = 1u;
        } else if (spec_cnt[2] <= spec_cnt[3]) {
            pick = 2u;
        } else {
            pick = 3u;
        }
        break;
    case WAR_EXP_CLASS_MAGE:
        /* 1 Frost (Blizzard), 1 Fire (Flamestrike), extra -> Arcane (no AoE cap conflict) */
        if (spec_cnt[1] == 0) {
            pick = 1u;
        } else if (spec_cnt[2] == 0) {
            pick = 2u;
        } else {
            pick = 3u;
        }
        break;
    case WAR_EXP_CLASS_WARLOCK:
        /* 1 = Affliction (Drain Life / Wither), 2 = Destruction (Ignite / RoF) */
        if (spec_cnt[1] <= spec_cnt[2]) {
            pick = 1u;
        } else {
            pick = 2u;
        }
        break;
    default:
        return;
    }
    war_sim_unit_exp_pick_spec(sim, u, pick);
}

static void ai_exp_pick_spec(WarSim *sim, WarSimUnit *u, uint8_t udiff)
{
    ai_exp_pick_spec_ex(sim, u, udiff, 0);
}

void war_ai_assign_initial_specs(WarSim *sim)
{
    int i;

    if (!sim || !war_sim_is_new_experience(sim)) {
        return;
    }
    for (i = 0; i < sim->count; i++) {
        WarSimUnit *u = &sim->units[i];
        int is_ai_or_enemy;

        if (!u->active || war_sim_is_building(u) || u->owner >= 4 ||
            u->exp_is_skeleton || u->type == 0x1a || u->exp_spec != 0) {
            continue;
        }
        is_ai_or_enemy = ai_is_owner(sim, u->owner) ||
                         (!sim->lan_mode && !sim->coop_mode && u->owner >= 1);
        if (!is_ai_or_enemy) {
            continue;
        }
        ai_exp_pick_spec_ex(sim, u, war_sim_ai_difficulty(sim, u->owner), 1);
    }
}

static int ai_exp_cast_step(WarSim *sim, WarSimUnit *u, uint8_t udiff)
{
    int slot;

    if (!sim || !war_sim_is_new_experience(sim) || !u || !u->active ||
        war_sim_is_building(u) || !war_exp_is_eligible_type(u->type)) {
        return 0;
    }
    if (u->order != WAR_ORDER_IDLE && u->order != WAR_ORDER_MOVE) {
        return 0;
    }
    if (udiff == WAR_AI_EASY && (sim->tick % 32u) != 0) {
        return 0;
    }

    for (slot = 2; slot >= 0; slot--) {
        WarExpAbilityId ab;
        const WarExpAbilityDef *def;
        int reason = 0;
        int j;

        if (!war_sim_can_cast_exp_ability(sim, u, slot, &reason)) {
            continue;
        }
        ab = war_exp_ability_for_unit(u->type, u->exp_spec, u->exp_is_skeleton,
                                      slot);
        def = war_exp_ability_def(ab);
        if (!def) {
            continue;
        }
        /* Proactive Healing / Buffing for allies (supports walking waves too) */
        if (def->target_mode == WAR_EXP_TGT_FRIENDLY ||
            ab == WAR_EXP_AB_HOLY_SHOCK) {
            int best = -1;
            int best_score = 0;
            int reach = (int)def->range + (u->order == WAR_ORDER_IDLE ? 2 : 0);

            for (j = 0; j < sim->count; j++) {
                const WarSimUnit *f = &sim->units[j];
                uint16_t mmax;
                int d;
                int sc = 0;

                if (!f->active || war_sim_is_building(f) ||
                    f->type == WAR_SIM_CORPSE_TYPE ||
                    !war_sim_are_allies(sim, u->owner, f->owner)) {
                    continue;
                }
                d = chebyshev_dist(u->tx, u->ty, f->tx, f->ty);
                if (d > reach) {
                    continue;
                }
                mmax = war_sim_unit_max_hp_for(sim, f);
                if (ab == WAR_EXP_AB_PW_FORTITUDE) {
                    if (f->exp_eff_ticks[WAR_EXP_EFF_FORTITUDE] == 0 &&
                        !f->exp_is_skeleton &&
                        war_exp_is_eligible_type(f->type)) {
                        sc = 15 + (f->hp < mmax ? 15 : 0);
                    }
                } else if (ab == WAR_EXP_AB_PW_SHIELD) {
                    if (f->exp_eff_ticks[WAR_EXP_EFF_SHIELD] == 0 &&
                        (f->hp < mmax || f->order == WAR_ORDER_ATTACK)) {
                        sc = 20 + (int)(mmax - f->hp);
                    }
                } else if (ab == WAR_EXP_AB_PRAYER_OF_HEALING) {
                    if ((uint32_t)f->hp * 100u < (uint32_t)mmax * 85u) {
                        int k;
                        int cnt = 0;

                        for (k = 0; k < sim->count; k++) {
                            const WarSimUnit *f2 = &sim->units[k];

                            if (f2->active && !war_sim_is_building(f2) &&
                                f2->type != WAR_SIM_CORPSE_TYPE &&
                                war_sim_are_allies(sim, u->owner, f2->owner) &&
                                (uint32_t)f2->hp * 100u <
                                    (uint32_t)war_sim_unit_max_hp_for(sim, f2) *
                                        85u &&
                                chebyshev_dist(f->tx, f->ty, f2->tx, f2->ty) <=
                                    (int)def->aoe_radius) {
                                cnt++;
                            }
                        }
                        if (cnt >= 2) {
                            sc = cnt * 24 + (int)(mmax - f->hp);
                        }
                    }
                } else if ((uint32_t)f->hp < (uint32_t)mmax) {
                    if (ab == WAR_EXP_AB_HOLY_SHOCK &&
                        (uint32_t)f->hp * 100u > (uint32_t)mmax * 90u) {
                        continue;
                    }
                    sc = (int)(mmax - f->hp);
                }
                if (sc > best_score) {
                    best_score = sc;
                    best = j;
                }
            }
            if (best >= 0) {
                return war_sim_unit_exp_cast(sim, u, slot, sim->units[best].tx,
                                             sim->units[best].ty,
                                             (uint16_t)(best + 1));
            }
        }
        /* Raise Dead on nearby corpses */
        if (ab == WAR_EXP_AB_RAISE_DEAD_EXP) {
            for (j = 0; j < sim->count; j++) {
                const WarSimUnit *c = &sim->units[j];

                if (c->active && c->type == WAR_SIM_CORPSE_TYPE &&
                    chebyshev_dist(u->tx, u->ty, c->tx, c->ty) <=
                        (int)def->range) {
                    return war_sim_unit_exp_cast(sim, u, slot, c->tx, c->ty, 0);
                }
            }
        }
        /* Ground AoE (Blizzard / Flamestrike / Rain of Fire) on enemy clusters */
        if (def->target_mode == WAR_EXP_TGT_GROUND_AOE &&
            ab != WAR_EXP_AB_RAISE_DEAD_EXP) {
            int best = -1;
            int best_hits = (udiff >= WAR_AI_MEDIUM) ? 1 : 0;

            for (j = 0; j < sim->count; j++) {
                const WarSimUnit *e = &sim->units[j];
                int hits = 0;
                int k;

                if (!e->active || war_sim_is_building(e) || e->owner >= 4 ||
                    e->invis_ticks > 0 || e->type == WAR_SIM_CORPSE_TYPE ||
                    war_sim_are_allies(sim, u->owner, e->owner) ||
                    chebyshev_dist(u->tx, u->ty, e->tx, e->ty) >
                        (int)def->range) {
                    continue;
                }
                for (k = 0; k < sim->count; k++) {
                    const WarSimUnit *e2 = &sim->units[k];

                    if (e2->active && !war_sim_is_building(e2) &&
                        e2->owner < 4 && e2->type != WAR_SIM_CORPSE_TYPE &&
                        !war_sim_are_allies(sim, u->owner, e2->owner) &&
                        chebyshev_dist(e->tx, e->ty, e2->tx, e2->ty) <=
                            (int)def->aoe_radius) {
                        hits++;
                    }
                }
                if (hits > best_hits ||
                    (hits >= 1 && e->hp >= 40 && best < 0 &&
                     udiff == WAR_AI_EASY)) {
                    best_hits = hits;
                    best = j;
                }
            }
            if (best >= 0) {
                return war_sim_unit_exp_cast(sim, u, slot, sim->units[best].tx,
                                             sim->units[best].ty, 0);
            }
        }
        /* Team buffs (Battle Shout / Devotion Aura) when enemy nearby */
        if (ab == WAR_EXP_AB_BATTLE_SHOUT || ab == WAR_EXP_AB_DEVOTION_AURA) {
            if (def->effect_id >= 0 && u->exp_eff_ticks[def->effect_id] == 0) {
                int enemy_near = ai_find_best_target(sim, u, 6);

                if (enemy_near >= 0) {
                    return war_sim_unit_exp_cast(sim, u, slot, u->tx, u->ty, 0);
                }
            }
        }
    }
    return 0;
}

static int ai_spellcaster_step(WarSim *sim, WarSimUnit *u)
{
    uint8_t udiff = war_sim_ai_difficulty(sim, u->owner);
    int i;

    if (war_sim_is_new_experience(sim)) {
        return ai_exp_cast_step(sim, u, udiff);
    }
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

static int ai_find_enemy_wall(const WarSim *sim, uint8_t ai_owner, int ref_x,
                              int ref_y, int max_dist, int *out_x, int *out_y)
{
    int best_d = 0x7fffffff;
    int bx = -1;
    int by = -1;
    int y;
    int x;

    if (!sim || !sim->terrain_flags) {
        return 0;
    }
    for (y = 0; y < WAR_MAP_SIZE; y++) {
        for (x = 0; x < WAR_MAP_SIZE; x++) {
            int idx = y * WAR_MAP_SIZE + x;
            uint8_t w = sim->wall_owner[idx];
            uint8_t wo;
            int d;

            if (w == 0 || (sim->terrain_flags[idx] & 0x000cu) != 0x000cu) {
                continue;
            }
            wo = (uint8_t)((w - 1u) & 3u);
            if (war_sim_are_allies(sim, ai_owner, wo)) {
                continue;
            }
            d = chebyshev_dist(ref_x, ref_y, x, y);
            if (max_dist > 0 && d > max_dist) {
                continue;
            }
            if (d < best_d) {
                best_d = d;
                bx = x;
                by = y;
            }
        }
    }
    if (bx < 0) {
        return 0;
    }
    if (out_x) {
        *out_x = bx;
    }
    if (out_y) {
        *out_y = by;
    }
    return 1;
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
    if (war_sim_is_siege(u->type) &&
        war_sim_ai_difficulty(sim, u->owner) != WAR_AI_CLASSIC) {
        int wx = -1;
        int wy = -1;

        if (ai_find_enemy_wall(sim, u->owner, u->tx, u->ty, 12, &wx, &wy)) {
            u->order = WAR_ORDER_ATTACK;
            u->target_ref = 0;
            u->dest_x = (int16_t)wx;
            u->dest_y = (int16_t)wy;
            return;
        }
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

static int ai_blocks_mine_entrance(const WarSim *sim, uint8_t btype,
                                   int x, int y)
{
    int w;
    int h;
    int i;

    if (!sim) {
        return 0;
    }
    war_sim_unit_footprint(btype, &w, &h);
    for (i = 0; i < sim->count; i++) {
        const WarSimUnit *m = &sim->units[i];
        int ex;
        int ey;

        if (!m->active || m->type != WAR_SIM_GOLD_MINE_TYPE) {
            continue;
        }
        ex = m->tx + 1;
        ey = m->ty + 3;
        if (ex >= x && ex < x + w &&
            ((ey >= y && ey < y + h) || (ey + 1 >= y && ey + 1 < y + h))) {
            return 1;
        }
    }
    return 0;
}

static int ai_try_build_near(WarSim *sim, uint8_t owner, uint8_t btype,
                             int ax, int ay, int min_r, int max_r)
{
    WarSimUnit *worker = NULL;
    int r;
    int i;

    if (ax < 0 || ay < 0 || !war_sim_can_build_type(sim, owner, btype)) {
        return 0;
    }
    for (i = 0; i < sim->count; i++) {
        WarSimUnit *u = &sim->units[i];

        if (u->active && u->owner == owner && ai_is_worker(u) &&
            u->order != WAR_ORDER_REPAIR) {
            if (u->carry == 0) {
                worker = u;
                break;
            }
            if (!worker) {
                worker = u;
            }
        }
    }
    if (!worker) {
        return 0;
    }
    for (r = min_r; r <= max_r; r++) {
        int dy;
        int dx;

        for (dy = -r; dy <= r; dy++) {
            for (dx = -r; dx <= r; dx++) {
                int adx = dx < 0 ? -dx : dx;
                int ady = dy < 0 ? -dy : dy;
                int x = ax + dx;
                int y = ay + dy;

                if ((adx != r && ady != r) ||
                    ai_blocks_mine_entrance(sim, btype, x, y)) {
                    continue;
                }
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

static int ai_try_build(WarSim *sim, uint8_t owner, uint8_t btype)
{
    return ai_try_build_near(sim, owner, btype, sim->ai_home_x[owner],
                             sim->ai_home_y[owner], 3, 10);
}

static void ai_macro_owner(WarSim *sim, uint8_t owner)
{
    uint8_t odiff = war_sim_ai_difficulty(sim, owner);
    int workers = 0;
    int combat = 0;
    int casters = 0;
    int has_town_hall = 0;
    int has_barracks = 0;
    int barracks_count = 0;
    int has_barracks_building = 0;
    int has_lumber_mill = 0;
    int has_blacksmith = 0;
    int has_church = 0;
    int has_tower = 0;
    int has_stable = 0;
    int lumber_mill_count = 0;
    int has_farm_building = 0;
    int has_mill_building = 0;
    int has_hall_building = 0;
    int gold_workers_idle_switch = 0;
    int lumber_workers = 0;
    int is_orc = 0;
    int food;
    int used;
    int worker_cap = difficulty_worker_cap(odiff);
    int army_cap = difficulty_army_cap(odiff);
    int siege_count = 0;
    int desired_siege = 0;
    int enemy_has_walls = 0;
    int allow_worker_train;
    int reserve_for_worker = 0;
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
            if ((u->order == WAR_ORDER_HARVEST || u->order == WAR_ORDER_RETURN) &&
                ((u->harvest_flags & WAR_HARVEST_LUMBER) != 0 ||
                 u->carry_kind == WAR_HARVEST_LUMBER)) {
                lumber_workers++;
            } else if (u->order == WAR_ORDER_HARVEST && u->carry == 0 &&
                       (u->harvest_flags & WAR_HARVEST_GOLD) != 0) {
                gold_workers_idle_switch++;
            }
        } else if (war_sim_is_caster(u->type)) {
            casters++;
            combat++;
        } else if (!war_sim_is_building(u) && u->type < 0x20) {
            combat++;
            if (war_sim_is_siege(u->type)) {
                siege_count++;
            }
        } else if (war_sim_is_building(u) && !u->under_construction) {
            int q;

            if (u->train_queued && war_sim_is_siege(u->train_type)) {
                siege_count++;
            }
            for (q = 0; q < (int)u->train_queue_count; q++) {
                if (u->train_queue[q].kind == 0 &&
                    war_sim_is_siege(u->train_queue[q].arg)) {
                    siege_count++;
                }
            }
        }
        if (ai_is_hall_type(u->type)) {
            if (u->under_construction) {
                has_hall_building = 1;
            } else {
                has_town_hall = 1;
            }
        } else if (u->type == 0x20 || u->type == 0x21) {
            if (u->under_construction) {
                has_farm_building = 1;
            }
        } else if (u->type == 0x22 || u->type == 0x23) {
            if (u->under_construction) {
                has_barracks_building = 1;
            } else {
                has_barracks = 1;
            }
            barracks_count++;
        } else if (u->type == 0x24 || u->type == 0x25) {
            has_church = 1;
        } else if (u->type == 0x26 || u->type == 0x27) {
            has_tower = 1;
        } else if (u->type == 0x2a || u->type == 0x2b) {
            if (u->under_construction) {
                has_mill_building = 1;
            } else {
                has_lumber_mill = 1;
            }
            lumber_mill_count++;
        } else if (u->type == 0x2c || u->type == 0x2d) {
            has_stable = 1;
        } else if (u->type == 0x2e || u->type == 0x2f) {
            has_blacksmith = 1;
        }
    }

    food = war_sim_player_food(sim, owner);
    used = war_sim_player_used_food(sim, owner);

    if (odiff == WAR_AI_HARD && sim->ai_home_x[owner] >= 0) {
        int active_mine = ai_find_reachable_mine(
            sim, owner, sim->ai_home_x[owner], sim->ai_home_y[owner], 0, odiff);

        if (active_mine >= 0) {
            int opt_gold = ai_hard_gold_target(sim, owner, active_mine);
            int desired_lumber = (opt_gold >= 7) ? 2 : 3;
            int dyn_cap = opt_gold + desired_lumber;

            if (dyn_cap < 7) {
                dyn_cap = 7;
            } else if (dyn_cap > 12) {
                dyn_cap = 12;
            }
            worker_cap = dyn_cap;
        }
    }

    /* In Skirmish, ensure AI always assigns at least 1 worker to Lumber once >= 2 workers exist */
    if (sim->lan_mode && odiff != WAR_AI_CLASSIC && workers >= 2 &&
        lumber_workers == 0 && gold_workers_idle_switch > 0 &&
        sim->lumber[owner] < 500u &&
        ai_find_depot(sim, owner, WAR_HARVEST_LUMBER,
                      sim->ai_home_x[owner], sim->ai_home_y[owner]) >= 0) {
        int tx = 0;
        int ty = 0;

        if (ai_find_tree_near_base(sim, owner, sim->ai_home_x[owner],
                                   sim->ai_home_y[owner], &tx, &ty)) {
            for (i = 0; i < sim->count; i++) {
                WarSimUnit *w = &sim->units[i];

                if (w->active && w->owner == owner && ai_is_worker(w) &&
                    w->order == WAR_ORDER_HARVEST && w->carry == 0 &&
                    (w->harvest_flags & WAR_HARVEST_GOLD) != 0) {
                    w->order = WAR_ORDER_HARVEST;
                    w->dest_x = (int16_t)tx;
                    w->dest_y = (int16_t)ty;
                    w->target_ref = 0;
                    w->harvest_flags = WAR_HARVEST_LUMBER;
                    w->harvest_x = (int16_t)tx;
                    w->harvest_y = (int16_t)ty;
                    w->work_ticks = WAR_SIM_CHOP_TICKS;
                    w->path_ttl = 0;
                    lumber_workers++;
                    break;
                }
            }
        }
    }

    /* Classic stays faithful to 1994 maps with 0 starting workers;
       Easy/Normal/Hard actively build & maintain worker economy. */
    allow_worker_train = (odiff != WAR_AI_CLASSIC || workers > 0) &&
                         workers < worker_cap &&
                         (!sim->lan_mode ||
                          (!has_barracks && workers < 3) ||
                          (has_barracks && (workers < 4 || combat >= 3)));
    if (allow_worker_train && has_town_hall &&
        !(sim->lan_mode && has_barracks && combat < 2 &&
          war_sim_player_gold(sim, owner) < 800u)) {
        for (i = 0; i < sim->count && workers < worker_cap; i++) {
            WarSimUnit *b = &sim->units[i];

            if (!b->active || b->owner != owner || b->under_construction ||
                b->train_queued || b->research_queued ||
                !ai_is_hall_type(b->type)) {
                continue;
            }
            if (war_sim_unit_train(sim, b, is_orc ? 3u : 2u)) {
                workers++;
                used++;
            }
        }
    }
    if (odiff != WAR_AI_CLASSIC &&
        !(sim->lan_mode && !has_barracks && !has_barracks_building &&
          workers >= 3) &&
        !(sim->lan_mode && has_barracks && combat < 3) &&
        ((workers < worker_cap && used < food &&
          war_sim_player_gold(sim, owner) < 800u &&
          !(has_barracks && combat < 4)) ||
         (used + 2 >= food && (!sim->lan_mode || has_barracks) &&
          !has_farm_building && (workers < worker_cap || combat < army_cap) &&
          war_sim_player_gold(sim, owner) < 900u))) {
        reserve_for_worker = 1;
    }

    if (odiff == WAR_AI_HARD && !has_town_hall && !has_hall_building &&
        workers > 0) {
        int mine = ai_find_reachable_mine(sim, owner, sim->ai_home_x[owner],
                                          sim->ai_home_y[owner], 0, odiff);
        int ax = mine >= 0 ? sim->units[mine].tx + 1 : sim->ai_home_x[owner];
        int ay = mine >= 0 ? sim->units[mine].ty + 4 : sim->ai_home_y[owner];

        if (ai_try_build_near(sim, owner, is_orc ? 0x29u : 0x28u,
                              ax, ay, 3, 9)) {
            return;
        }
    }

    if ((used >= food ||
         (odiff >= WAR_AI_MEDIUM && used + 2 >= food &&
          (!sim->lan_mode || has_barracks) &&
          (workers < worker_cap || combat < army_cap))) &&
        !has_farm_building &&
        (odiff != WAR_AI_EASY || workers < worker_cap ||
         (sim->lan_mode && combat < army_cap))) {
        if (ai_try_build(sim, owner, is_orc ? 0x21u : 0x20u)) {
            return;
        }
    }
    if (!has_barracks && !has_barracks_building &&
        (odiff != WAR_AI_EASY || sim->lan_mode)) {
        if (ai_try_build(sim, owner, is_orc ? 0x23u : 0x22u)) {
            return;
        }
    }
    if (sim->lan_mode && odiff == WAR_AI_HARD && has_barracks &&
        !has_barracks_building && barracks_count < 2 && workers >= 5 &&
        combat < army_cap && war_sim_player_gold(sim, owner) >= 950u &&
        sim->lumber[owner] >= 550u) {
        if (ai_try_build(sim, owner, is_orc ? 0x23u : 0x22u)) {
            return;
        }
    }
    if (odiff == WAR_AI_HARD && workers >= 4 && !has_mill_building &&
        lumber_mill_count < 3 && !reserve_for_worker &&
        war_sim_player_gold(sim, owner) >= 800u && sim->lumber[owner] >= 450u) {
        int tx = 0;
        int ty = 0;
        int hx = sim->ai_home_x[owner];
        int hy = sim->ai_home_y[owner];

        if (ai_find_tree_near_base(sim, owner, hx, hy, &tx, &ty)) {
            int dep_idx = ai_find_depot(sim, owner, WAR_HARVEST_LUMBER, tx, ty);
            int dep_dist = 999;

            if (dep_idx >= 0) {
                dep_dist = chebyshev_dist(tx, ty, sim->units[dep_idx].tx + 1,
                                          sim->units[dep_idx].ty + 1);
            }
            if (!has_lumber_mill || dep_dist >= 9) {
                if (ai_try_build_near(sim, owner, is_orc ? 0x2bu : 0x2au,
                                      tx, ty, 2, 6)) {
                    return;
                }
            }
        }
    }

    if (reserve_for_worker) {
        return;
    }

    if (odiff != WAR_AI_CLASSIC) {
        int hx = sim->ai_home_x[owner] >= 0 ? sim->ai_home_x[owner] : 32;
        int hy = sim->ai_home_y[owner] >= 0 ? sim->ai_home_y[owner] : 32;

        enemy_has_walls = ai_find_enemy_wall(sim, owner, hx, hy, 0, NULL, NULL);
        if (enemy_has_walls) {
            desired_siege = (odiff == WAR_AI_HARD)
                                ? 3
                                : ((odiff == WAR_AI_MEDIUM) ? 2 : 1);
        }
    }

    if (enemy_has_walls && odiff != WAR_AI_CLASSIC && has_town_hall &&
        has_barracks && workers >= 2 && siege_count < desired_siege) {
        if (!has_lumber_mill && !has_mill_building &&
            ai_try_build(sim, owner, is_orc ? 0x2bu : 0x2au)) {
            return;
        }
        if (has_lumber_mill && !has_blacksmith &&
            sim->lumber[owner] >= 400u &&
            ai_try_build(sim, owner, is_orc ? 0x2fu : 0x2eu)) {
            return;
        }
    }

    if ((war_sim_is_new_experience(sim) || sim->lan_mode) &&
        odiff >= WAR_AI_MEDIUM && has_town_hall && has_barracks &&
        workers >= 4 && war_sim_player_gold(sim, owner) >= 950u) {
        if (!has_lumber_mill && !has_mill_building &&
            ai_try_build(sim, owner, is_orc ? 0x2bu : 0x2au)) {
            return;
        }
        if (has_lumber_mill && !has_blacksmith &&
            sim->lumber[owner] >= 400u &&
            ai_try_build(sim, owner, is_orc ? 0x2fu : 0x2eu)) {
            return;
        }
        if (has_lumber_mill && !has_church &&
            sim->lumber[owner] >= 500u &&
            ai_try_build(sim, owner, is_orc ? 0x25u : 0x24u)) {
            return;
        }
        if (odiff == WAR_AI_HARD && has_blacksmith && !has_tower &&
            sim->lumber[owner] >= 300u &&
            ai_try_build(sim, owner, is_orc ? 0x27u : 0x26u)) {
            return;
        }
        if (has_lumber_mill && !has_stable &&
            sim->lumber[owner] >= 400u &&
            ai_try_build(sim, owner, is_orc ? 0x2du : 0x2cu)) {
            return;
        }
    }

    for (i = 0; i < sim->count; i++) {
        WarSimUnit *b = &sim->units[i];
        int allow_research = (odiff < WAR_AI_MEDIUM || workers >= 3);

        if (!b->active || b->owner != owner || !war_sim_is_building(b) ||
            b->under_construction || b->train_queued || b->research_queued) {
            continue;
        }
        if (odiff != WAR_AI_CLASSIC && workers < worker_cap &&
            !(has_barracks && combat < 4) &&
            war_sim_player_gold(sim, owner) < 900u) {
            break;
        }
        if ((b->type == 0x22 || b->type == 0x23) &&
            (combat < army_cap || siege_count < desired_siege)) {
            uint8_t siege_type = is_orc ? 5u : 4u;
            uint8_t pick = is_orc ? 1u : 0u;

            if (enemy_has_walls && odiff != WAR_AI_CLASSIC &&
                siege_count < desired_siege &&
                war_sim_can_train_type(sim, owner, siege_type)) {
                if (war_sim_unit_train(sim, b, siege_type)) {
                    siege_count++;
                    combat++;
                } else if (siege_count == 0) {
                    continue;
                }
            } else if (combat < army_cap) {
                int roll = (int)(war_sim_random(sim, 0) % 4);

                if (roll == 1 &&
                    war_sim_can_train_type(sim, owner, is_orc ? 9u : 8u)) {
                    pick = is_orc ? 9u : 8u;
                } else if (roll == 2 && odiff >= WAR_AI_MEDIUM &&
                           war_sim_can_train_type(sim, owner,
                                                  is_orc ? 7u : 6u)) {
                    pick = is_orc ? 7u : 6u;
                } else if (roll == 3 && odiff == WAR_AI_HARD &&
                           war_sim_can_train_type(sim, owner, siege_type)) {
                    pick = siege_type;
                }
                if (war_sim_unit_train(sim, b, pick) &&
                    war_sim_is_siege(pick)) {
                    siege_count++;
                }
            }
        } else if (b->type == 0x24 || b->type == 0x25) {
            uint8_t row;

            if (allow_research) {
                for (row = 6; row <= 8; row++) {
                    if (sim->upgrades[owner][row] == 0 &&
                        war_sim_unit_research(sim, b, row)) {
                        break;
                    }
                }
            }
            if (!b->research_queued && casters < 2 && combat < army_cap) {
                war_sim_unit_train(sim, b, b->type == 0x25 ? 0x0du : 0x0cu);
            }
        } else if (b->type == 0x26 || b->type == 0x27) {
            uint8_t row;

            if (allow_research) {
                for (row = 3; row <= 5; row++) {
                    if (sim->upgrades[owner][row] == 0 &&
                        war_sim_unit_research(sim, b, row)) {
                        break;
                    }
                }
            }
            if (!b->research_queued && casters < 2 && combat < army_cap) {
                war_sim_unit_train(sim, b, b->type == 0x27 ? 0x0bu : 0x0au);
            }
        } else if ((b->type == 0x2a || b->type == 0x2b) &&
                   odiff >= WAR_AI_MEDIUM && allow_research) {
            if (sim->upgrades[owner][0] < 2) {
                war_sim_unit_research(sim, b, 0);
            }
        } else if ((b->type == 0x2e || b->type == 0x2f) &&
                   odiff >= WAR_AI_MEDIUM && allow_research) {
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
    uint32_t interval = difficulty_wave_interval(odiff);
    int sent = 0;
    int max_wave = difficulty_wave_size(odiff);
    int keep_defenders = 2;
    int total_idle = 0;
    int16_t ax = -1;
    int16_t ay = -1;
    int i;

    int has_base = ai_has_base(sim, ai_owner);

    if (!has_base && sim->lan_mode) {
        max_wave = 64;
        keep_defenders = 0;
    } else if (sim->tick < interval * 2u) {
        /* Opening wave: send small probe instead of burning starting troops */
        max_wave = odiff == WAR_AI_HARD ? 3 : 2;
        keep_defenders = 1;
    } else if (sim->tick < interval * 4u) {
        /* Mid waves: ramp up gradually while keeping base defense */
        if (odiff == WAR_AI_HARD) {
            max_wave = 5;
        } else if (odiff == WAR_AI_MEDIUM || odiff == WAR_AI_CLASSIC) {
            max_wave = 3;
        }
        keep_defenders = 1;
    } else {
        keep_defenders = (odiff == WAR_AI_EASY) ? 2 : 1;
    }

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
    if (!has_base && sim->lan_mode) {
        keep_defenders = 0;
        if (total_idle > 0) {
            max_wave = total_idle;
        }
    } else if (sim->tick < interval * 2u) {
        keep_defenders = (total_idle >= 6) ? (odiff == WAR_AI_HARD ? 3 : 2) : 1;
    } else if (sim->tick < interval * 4u) {
        keep_defenders = (total_idle >= 5) ? 2 : 1;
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
        if (odiff != WAR_AI_CLASSIC && war_sim_is_siege(u->type)) {
            int wx = -1;
            int wy = -1;

            if (ai_find_enemy_wall(sim, ai_owner, ax, ay, 14, &wx, &wy)) {
                u->dest_x = (int16_t)wx;
                u->dest_y = (int16_t)wy;
            }
        }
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
        if (sim->lan_mode && owner_active_ai[i] &&
            !ai_has_base(sim, (uint8_t)i) &&
            sim->ai_wave_timers[i] > 240u) {
            sim->ai_wave_timers[i] = 180u;
        }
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
        int cached_mine[4] = {-2, -2, -2, -2};

        for (i = 0; i < sim->count; i++) {
            WarSimUnit *u = &sim->units[i];
            int stationary;

            if (!u->active || !ai_is_owner(sim, u->owner) ||
                war_sim_is_building(u) || u->type == WAR_SIM_CORPSE_TYPE) {
                continue;
            }
            stationary = !owner_active_ai[u->owner];
            if (war_sim_is_new_experience(sim) && !ai_is_worker(u)) {
                ai_exp_pick_spec(sim, u, war_sim_ai_difficulty(sim, u->owner));
            }
            if (ai_is_worker(u)) {
                if (u->order == WAR_ORDER_IDLE) {
                    if (cached_mine[u->owner] == -2) {
                        uint8_t udiff = war_sim_ai_difficulty(sim, u->owner);

                        cached_mine[u->owner] =
                            ai_find_reachable_mine(sim, u->owner, u->tx, u->ty,
                                                   0, udiff);
                    }
                    ai_worker_step(sim, u, cached_mine[u->owner]);
                }
            } else if (war_sim_is_caster(u->type)) {
                if (!ai_spellcaster_step(sim, u)) {
                    ai_combat_step(sim, u, stationary);
                }
            } else {
                if (!war_sim_is_new_experience(sim) ||
                    !ai_exp_cast_step(sim, u,
                                      war_sim_ai_difficulty(sim, u->owner))) {
                    ai_combat_step(sim, u, stationary);
                }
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
