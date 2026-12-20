#include "war_fog.h"

#include "war_archive.h"

#include <stdlib.h>
#include <string.h>

#define TILE_SCALE 2

static const uint8_t transition_table[11][11] = {
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 1, 2, 2, 4, 0, 0, 4, 0, 0, 1},
    {0, 2, 2, 2, 0, 0, 0, 0, 0, 0, 2},
    {0, 2, 2, 3, 0, 0, 6, 0, 0, 6, 3},
    {0, 4, 0, 0, 4, 0, 0, 4, 0, 0, 4},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 6, 0, 0, 6, 0, 0, 6, 6},
    {0, 4, 0, 0, 4, 0, 0, 7, 8, 8, 7},
    {0, 0, 0, 0, 0, 0, 0, 8, 8, 8, 8},
    {0, 0, 0, 6, 0, 0, 6, 8, 8, 9, 9},
    {0, 1, 2, 3, 4, 0, 6, 7, 8, 9, 10}
};

static const uint8_t shape_5[25] = {
    10, 1, 2, 3, 10,
    1, 0, 0, 0, 3,
    4, 0, 0, 0, 6,
    7, 0, 0, 0, 9,
    10, 7, 8, 9, 10
};

static const uint8_t shape_7[49] = {
    10, 10, 1, 2, 3, 10, 10,
    10, 1, 0, 0, 0, 3, 10,
    1, 0, 0, 0, 0, 0, 3,
    4, 0, 0, 0, 0, 0, 6,
    7, 0, 0, 0, 0, 0, 9,
    10, 7, 0, 0, 0, 9, 10,
    10, 10, 7, 8, 9, 10, 10
};

static const uint8_t shape_8[64] = {
    10, 10, 1, 2, 2, 3, 10, 10,
    10, 1, 0, 0, 0, 0, 3, 10,
    1, 0, 0, 0, 0, 0, 0, 3,
    4, 0, 0, 0, 0, 0, 0, 6,
    4, 0, 0, 0, 0, 0, 0, 6,
    7, 0, 0, 0, 0, 0, 0, 9,
    10, 7, 0, 0, 0, 0, 9, 10,
    10, 10, 7, 8, 8, 9, 10, 10
};

static const uint8_t shape_9[81] = {
    10, 10, 1, 2, 2, 2, 3, 10, 10,
    10, 1, 0, 0, 0, 0, 0, 3, 10,
    1, 0, 0, 0, 0, 0, 0, 0, 3,
    4, 0, 0, 0, 0, 0, 0, 0, 6,
    4, 0, 0, 0, 0, 0, 0, 0, 6,
    4, 0, 0, 0, 0, 0, 0, 0, 6,
    7, 0, 0, 0, 0, 0, 0, 0, 9,
    10, 7, 0, 0, 0, 0, 0, 9, 10,
    10, 10, 7, 8, 8, 8, 9, 10, 10
};

static const uint8_t shape_11[121] = {
    10, 10, 1, 2, 2, 2, 2, 2, 3, 10, 10,
    10, 1, 0, 0, 0, 0, 0, 0, 0, 3, 10,
    1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3,
    4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 6,
    4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 6,
    4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 6,
    4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 6,
    4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 6,
    7, 0, 0, 0, 0, 0, 0, 0, 0, 0, 9,
    10, 7, 0, 0, 0, 0, 0, 0, 0, 9, 10,
    10, 10, 7, 8, 8, 8, 8, 8, 9, 10, 10
};

static const uint8_t unit_sizes[52][2] = {
    {1, 1}, {1, 1}, {1, 1}, {1, 1}, {1, 1}, {1, 1}, {1, 1}, {1, 1},
    {1, 1}, {1, 1}, {1, 1}, {1, 1}, {1, 1}, {1, 1}, {1, 1}, {1, 1},
    {1, 1}, {1, 1}, {1, 1}, {1, 1}, {1, 1}, {1, 1}, {1, 1}, {1, 1},
    {1, 1}, {1, 1}, {1, 1}, {1, 1}, {1, 1}, {1, 1}, {1, 1}, {1, 1},
    {2, 2}, {2, 2}, {3, 3}, {3, 3}, {3, 3}, {3, 3}, {2, 2}, {2, 2},
    {3, 3}, {3, 3}, {3, 3}, {3, 3}, {3, 3}, {3, 2}, {2, 2}, {2, 2},
    {4, 4}, {4, 4}, {3, 3}, {1, 1}
};

static const uint16_t owner_mask[2] = {0x001f, 0x1f00};
static const int owner_shift[2] = {0, 8};

static uint16_t rd16(const unsigned char *p)
{
    return (uint16_t)(p[0] | ((uint16_t)p[1] << 8));
}

static const uint8_t *shape_for_type(uint8_t type, int *size)
{
    if (type <= 3 || type == 21 ||
        (type >= 25 && type <= 26) || type >= 50) {
        *size = 5;
        return shape_5;
    }
    if (type == 6 || type == 7 ||
        (type >= 14 && type <= 20) || (type >= 22 && type <= 23) ||
        (type >= 27 && type <= 30)) {
        *size = 7;
        return shape_7;
    }
    if (type >= 32 && type <= 49) {
        *size = 8;
        return shape_8;
    }
    if (type == 8 || type == 9 || type == 12 || type == 13 ||
        type == 24 || type == 31) {
        *size = 9;
        return shape_9;
    }
    if (type == 4 || type == 5 || type == 10 || type == 11) {
        *size = 11;
        return shape_11;
    }
    *size = 5;
    return shape_5;
}

static void update_tile(WarFog *fog, int tile, int owner, int value)
{
    uint16_t word = fog->map[tile];
    int old = (word & owner_mask[owner]) >> owner_shift[owner];

    if (old == 0 || old > 10 || value > 10) {
        return;
    }
    word = (uint16_t)((word & ~owner_mask[owner]) |
                      ((uint16_t)transition_table[old][value] << owner_shift[owner]));
    fog->map[tile] = word;
}

int war_fog_init(WarFog *fog, const unsigned char *war, size_t war_size,
                 const unsigned char *scenario, size_t scenario_size)
{
    unsigned int id;
    size_t i;
    int owner;

    if (!fog || !war || !scenario || scenario_size < 0xd6) {
        return 0;
    }
    memset(fog, 0, sizeof(*fog));
    id = rd16(scenario + 0xd4);
    fog->cells = war_load_resource(war, war_size, id, &fog->cells_size);
    if (!fog->cells || fog->cells_size < 32 * 8) {
        war_fog_free(fog);
        return 0;
    }
    for (i = 0; i < WAR_FOG_MAP_SIZE; i++) {
        fog->map[i] = 0x0a0a;
    }
    owner = 0;
    (void)owner;
    return 1;
}

void war_fog_invalidate_renderer(SDL_Renderer *renderer)
{
    (void)renderer;
}

void war_fog_free(WarFog *fog)
{
    if (!fog) {
        return;
    }
    free(fog->cells);
    memset(fog, 0, sizeof(*fog));
}

static void mark_sight(WarFog *fog, uint8_t type, int tile_x, int tile_y)
{
    const uint8_t *shape;
    int size;
    int row;
    int col;
    int cx;
    int cy;

    if (type >= 52) {
        return;
    }
    shape = shape_for_type(type, &size);
    cx = tile_x + unit_sizes[type][0] / 2;
    cy = tile_y + unit_sizes[type][1] / 2;
    for (row = 0; row < size; row++) {
        int y = cy + row - size / 2;

        if (y < 0 || y >= 64) {
            continue;
        }
        for (col = 0; col < size; col++) {
            int x = cx + col - size / 2;

            if (x >= 0 && x < 64 && shape[row * size + col] < 10) {
                fog->visible[y * 64 + x] = 1;
            }
        }
    }
}

void war_fog_reveal_unit(WarFog *fog, uint8_t type, int tile_x, int tile_y,
                         int owner)
{
    const uint8_t *shape;
    int size;
    int row;
    int col;
    int cx;
    int cy;

    if (!fog || owner < 0 || owner > 1 || type >= 52) {
        return;
    }
    shape = shape_for_type(type, &size);
    cx = tile_x + unit_sizes[type][0] / 2;
    cy = tile_y + unit_sizes[type][1] / 2;
    for (row = 0; row < size; row++) {
        int y = cy + row - size / 2;

        if (y < 0 || y >= 64) {
            continue;
        }
        for (col = 0; col < size; col++) {
            int x = cx + col - size / 2;

            if (x >= 0 && x < 64) {
                update_tile(fog, y * 64 + x, owner, shape[row * size + col]);
            }
        }
    }
}

static void reveal_attacker_spot(WarFog *fog, int tile_x, int tile_y,
                                 int fog_owner)
{
    static const uint8_t spot[9] = {
        1, 2, 3,
        4, 0, 6,
        7, 8, 9
    };
    int dy;
    int dx;

    for (dy = -1; dy <= 1; dy++) {
        int y = tile_y + dy;

        if (y < 0 || y >= 64) {
            continue;
        }
        for (dx = -1; dx <= 1; dx++) {
            int x = tile_x + dx;
            uint8_t val = spot[(dy + 1) * 3 + (dx + 1)];

            if (x >= 0 && x < 64) {
                if (val == 0) {
                    fog->visible[y * 64 + x] = 1;
                }
                update_tile(fog, y * 64 + x, fog_owner, val);
            }
        }
    }
}

void war_fog_rebuild(WarFog *fog, const WarSim *sim, int viewer_owner,
                     int co_op_vision)
{
    int fog_owner;
    uint8_t viewer_allied_mask = 0;

    if (!fog || !sim) {
        return;
    }
    if (viewer_owner < 0 || viewer_owner > 1) {
        viewer_owner = 0;
    }
    fog_owner = viewer_owner == 1 ? 1 : 0;
    fog->viewer_owner = fog_owner;
    for (int o = 0; o < 4; o++) {
        if (o == viewer_owner ||
            (co_op_vision &&
             (sim->lan_mode
                  ? war_sim_are_allies(sim, (uint8_t)viewer_owner, (uint8_t)o)
                  : ((viewer_owner == 0 && o == 1) ||
                     (viewer_owner == 1 && o == 0))))) {
            viewer_allied_mask |= (uint8_t)(1u << o);
        }
    }
    memset(fog->visible, 0, sizeof(fog->visible));
    for (int i = 0; i < sim->count; i++) {
        const WarSimUnit *unit = &sim->units[i];
        int friendly =
            unit->owner == (uint8_t)viewer_owner ||
            (co_op_vision &&
             (sim->lan_mode
                  ? war_sim_are_allies(sim, (uint8_t)viewer_owner, unit->owner)
                  : ((viewer_owner == 0 && unit->owner == 1) ||
                     (viewer_owner == 1 && unit->owner == 0))));

        if (!unit->active || unit->owner == 4) {
            continue;
        }
        if (friendly) {
            if (!(war_sim_is_building(unit) && unit->under_construction)) {
                mark_sight(fog, (uint8_t)unit->type, unit->tx, unit->ty);
                war_fog_reveal_unit(fog, (uint8_t)unit->type, unit->tx, unit->ty,
                                    fog_owner);
            }
        } else if (unit->reveal_ticks > 0 &&
                   (unit->reveal_owner_mask & viewer_allied_mask) != 0) {
            reveal_attacker_spot(fog, unit->tx, unit->ty, fog_owner);
        }
    }
    for (int i = 0; i < WAR_SIM_MAX_VISION; i++) {
        const WarSimVision *vis = &sim->visions[i];
        int friendly;

        if (!vis->active) {
            continue;
        }
        friendly =
            vis->owner == (uint8_t)viewer_owner ||
            (co_op_vision &&
             (sim->lan_mode
                  ? war_sim_are_allies(sim, (uint8_t)viewer_owner, vis->owner)
                  : ((viewer_owner == 0 && vis->owner == 1) ||
                     (viewer_owner == 1 && vis->owner == 0))));
        if (!friendly) {
            continue;
        }
        mark_sight(fog, 0, vis->tx, vis->ty);
        war_fog_reveal_unit(fog, 0, vis->tx, vis->ty, fog_owner);
    }
    if (sim->gameplay_new && sim->terrain_flags) {
        for (int idx = 0; idx < WAR_MAP_TILES; idx++) {
            uint8_t w_owner;
            int friendly;
            int wx;
            int wy;

            if (sim->wall_owner[idx] == 0 ||
                (sim->terrain_flags[idx] & 0x000cu) != 0x000cu) {
                continue;
            }
            w_owner = (uint8_t)((sim->wall_owner[idx] - 1u) & 3u);
            friendly =
                w_owner == (uint8_t)viewer_owner ||
                (co_op_vision &&
                 (sim->lan_mode
                      ? war_sim_are_allies(sim, (uint8_t)viewer_owner, w_owner)
                      : ((viewer_owner == 0 && w_owner == 1) ||
                         (viewer_owner == 1 && w_owner == 0))));
            if (!friendly) {
                continue;
            }
            wx = idx % WAR_MAP_SIZE;
            wy = idx / WAR_MAP_SIZE;
            mark_sight(fog, 0, wx, wy);
            war_fog_reveal_unit(fog, 0, wx, wy, fog_owner);
        }
    }
    for (int i = 0; i < sim->count; i++) {
        const WarSimUnit *unit = &sim->units[i];
        uint16_t mask = owner_mask[fog_owner];
        int width;
        int height;
        int cx;
        int cy;
        int x0;
        int x1;
        int y0;
        int y1;
        int x;
        int y;
        int near = 0;

        if (!unit->active || unit->owner != 4 ||
            unit->type != WAR_SIM_GOLD_MINE_TYPE) {
            continue;
        }
        width = unit_sizes[unit->type][0];
        height = unit_sizes[unit->type][1];
        cx = unit->tx + width / 2;
        cy = unit->ty + height / 2;
        x0 = cx - width / 2;
        x1 = cx + width - width / 2 - 1;
        y0 = cy - height / 2;
        y1 = cy + height - height / 2 - 1;
        for (y = y0; y <= y1; y++) {
            for (x = x0; x <= x1; x++) {
                int index;

                if (x < 0 || x >= 64 || y < 0 || y >= 64) {
                    continue;
                }
                index = y * 64 + x;
                if (fog->visible[index] || (fog->map[index] & mask) !=
                                                (uint16_t)(0x0au << owner_shift[fog_owner])) {
                    near = 1;
                }
            }
        }
        if (!near) {
            continue;
        }
        for (y = y0; y <= y1; y++) {
            for (x = x0; x <= x1; x++) {
                int index;

                if (x < 0 || x >= 64 || y < 0 || y >= 64) {
                    continue;
                }
                index = y * 64 + x;
                fog->map[index] = (uint16_t)(fog->map[index] & ~mask);
            }
        }
    }
}

int war_fog_in_sight(const WarFog *fog, int tile_x, int tile_y)
{
    if (!fog || tile_x < 0 || tile_x >= 64 || tile_y < 0 || tile_y >= 64) {
        return 0;
    }
    return fog->visible[tile_y * 64 + tile_x] != 0;
}

int war_fog_visible(const WarFog *fog, int tile_x, int tile_y, int owner)
{
    if (!fog || tile_x < 0 || tile_x >= 64 || tile_y < 0 || tile_y >= 64 ||
        owner < 0 || owner > 1) {
        return 0;
    }
    return (fog->map[tile_y * 64 + tile_x] & owner_mask[owner]) != 0x0a00u &&
           (fog->map[tile_y * 64 + tile_x] & owner_mask[owner]) != 0x000au;
}

static Uint8 fog_color(const uint8_t *palette, unsigned char index, int channel)
{
    if (!palette) {
        return 0;
    }
    return (Uint8)((palette[(size_t)index * 3 + channel] << 2) |
                   (palette[(size_t)index * 3 + channel] >> 4));
}

static void draw_masked_minitile(SDL_Renderer *renderer,
                                 const WarTerrain *terrain,
                                 const uint8_t *palette, uint16_t id,
                                 int x, int y, int scale)
{
    size_t base = ((id & 0xffe0u) >> 5) * 64;
    unsigned flip_x = (id & 2u) != 0;
    unsigned flip_y = (id & 1u) != 0;
    int row;
    int col;

    if (id == 0 || !terrain || !terrain->pixels ||
        base + 64 > terrain->pixels_size) {
        return;
    }
    for (row = 0; row < 8; row++) {
        int source_row = flip_y ? 7 - row : row;
        const unsigned char *src = terrain->pixels + base + source_row * 8;

        for (col = 0; col < 8; col++) {
            int source_col = flip_x ? 7 - col : col;
            unsigned char index = src[source_col];
            SDL_Rect r;

            if (index == 0) {
                continue;
            }
            r.x = x + col * scale;
            r.y = y + row * scale;
            r.w = scale;
            r.h = scale;
            SDL_SetRenderDrawColor(renderer, fog_color(palette, index, 0),
                                   fog_color(palette, index, 1),
                                   fog_color(palette, index, 2), 255);
            SDL_RenderFillRect(renderer, &r);
        }
    }
}

void war_fog_render_px_scaled(SDL_Renderer *renderer, const WarFog *fog,
                              const WarTerrain *terrain, const uint8_t *palette,
                              int scroll_px, int scroll_py, int origin_x,
                              int origin_y, int world_w, int world_h,
                              int scale)
{
    int start_tx;
    int start_ty;
    int off_x;
    int off_y;
    int span_x;
    int span_y;
    int row;
    int col;
    int shift;

    if (!renderer || !fog || scale < 1) {
        return;
    }
    if (world_w <= 0) {
        world_w = 240;
    }
    if (world_h <= 0) {
        world_h = 176;
    }
    if (scroll_px < 0) {
        scroll_px = 0;
    }
    if (scroll_py < 0) {
        scroll_py = 0;
    }
    shift = (fog->viewer_owner == 1) ? 8 : 0;
    start_tx = scroll_px / 16;
    start_ty = scroll_py / 16;
    off_x = scroll_px % 16;
    off_y = scroll_py % 16;
    span_x = (off_x + world_w + 15) / 16;
    span_y = (off_y + world_h + 15) / 16;
    for (row = 0; row < span_y; row++) {
        for (col = 0; col < span_x; col++) {
            int tx = start_tx + col;
            int ty = start_ty + row;
            int cell;
            const unsigned char *quad;
            int x = origin_x + (col * 16 - off_x) * scale;
            int y = origin_y + (row * 16 - off_y) * scale;

            if (tx < 0 || tx >= 64 || ty < 0 || ty >= 64) {
                continue;
            }
            cell = (fog->map[ty * 64 + tx] >> shift) & 0x1f;
            if (cell == 10) {
                SDL_Rect black;

                black.x = x;
                black.y = y;
                black.w = 16 * scale;
                black.h = 16 * scale;
                SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
                SDL_RenderFillRect(renderer, &black);
                continue;
            }
            if (!war_fog_in_sight(fog, tx, ty)) {
                SDL_Rect dither[128];
                int n = 0;
                int ly;
                int lx;

                for (ly = 0; ly < 16; ly++) {
                    for (lx = (ly & 1); lx < 16; lx += 2) {
                        dither[n].x = x + lx * scale;
                        dither[n].y = y + ly * scale;
                        dither[n].w = scale;
                        dither[n].h = scale;
                        n++;
                    }
                }
                SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
                SDL_RenderFillRects(renderer, dither, n);
            }
            if (cell == 0) {
                continue;
            }
            quad = fog->cells + cell * 8;
            draw_masked_minitile(renderer, terrain, palette,
                                 rd16(quad), x, y, scale);
            draw_masked_minitile(renderer, terrain, palette,
                                 rd16(quad + 2), x + 8 * scale, y, scale);
            draw_masked_minitile(renderer, terrain, palette,
                                 rd16(quad + 4), x, y + 8 * scale, scale);
            draw_masked_minitile(renderer, terrain, palette,
                                 rd16(quad + 6), x + 8 * scale,
                                 y + 8 * scale, scale);
        }
    }
}

void war_fog_render_px_ex(SDL_Renderer *renderer, const WarFog *fog,
                          const WarTerrain *terrain, const uint8_t *palette,
                          int scroll_px, int scroll_py, int origin_x,
                          int origin_y, int view_w, int view_h)
{
    int world_w = (view_w > 0 ? view_w : 480) / TILE_SCALE;
    int world_h = (view_h > 0 ? view_h : 352) / TILE_SCALE;

    war_fog_render_px_scaled(renderer, fog, terrain, palette, scroll_px,
                             scroll_py, origin_x, origin_y, world_w, world_h,
                             TILE_SCALE);
}

void war_fog_render_px(SDL_Renderer *renderer, const WarFog *fog,
                       const WarTerrain *terrain, const uint8_t *palette,
                       int scroll_px, int scroll_py, int origin_x, int origin_y)
{
    war_fog_render_px_ex(renderer, fog, terrain, palette, scroll_px, scroll_py,
                         origin_x, origin_y, 480, 352);
}

void war_fog_render(SDL_Renderer *renderer, const WarFog *fog,
                    const WarTerrain *terrain, const uint8_t *palette,
                    int scroll_x, int scroll_y, int origin_x, int origin_y)
{
    war_fog_render_px(renderer, fog, terrain, palette, scroll_x * 16,
                      scroll_y * 16, origin_x, origin_y);
}
