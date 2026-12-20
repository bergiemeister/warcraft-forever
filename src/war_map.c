#include "war_map.h"

#include "war_archive.h"

#include <stdlib.h>
#include <string.h>

#define VIEW_TILES_X 15
#define VIEW_TILES_Y 11
#define VIEW_ORIGIN_X 144
#define VIEW_ORIGIN_Y 24
#define TILE_SCALE 2

static uint16_t rd16(const unsigned char *p)
{
    return (uint16_t)(p[0] | ((uint16_t)p[1] << 8));
}

static unsigned char *load_checked(const unsigned char *war, size_t war_size,
                                   unsigned int id, size_t min_size,
                                   size_t *out_size)
{
    unsigned char *data;
    size_t size = 0;

    if (!id || id > 0xffff) {
        return NULL;
    }
    data = war_load_resource(war, war_size, id, &size);
    if (!data || size < min_size) {
        free(data);
        return NULL;
    }
    *out_size = size;
    return data;
}

static unsigned char palette_color(const WarTerrain *terrain,
                                   unsigned char index, int channel)
{
    size_t i;

    if (!terrain->palette || terrain->palette_size < (size_t)(index + 1) * 3) {
        return 0;
    }
    i = (size_t)index * 3 + (size_t)channel;
    return (unsigned char)(terrain->palette[i] << 2);
}

#define TERRAIN_TEX_W (WAR_MAP_SIZE * 16)
#define TERRAIN_TEX_H (WAR_MAP_SIZE * 16)
#define TERRAIN_CACHE_SLOTS 4

typedef struct {
    const WarTerrain *terrain;
    SDL_Renderer *renderer;
    SDL_Texture *tex;
    uint32_t *pixels;
    uint16_t tiles[WAR_MAP_TILES];
    int initialized;
} TerrainRenderCache;

static TerrainRenderCache terrain_caches[TERRAIN_CACHE_SLOTS];

static void terrain_cache_clear_slot(TerrainRenderCache *c, int destroy_tex)
{
    if (c->tex && destroy_tex) {
        SDL_DestroyTexture(c->tex);
    }
    free(c->pixels);
    memset(c, 0, sizeof(*c));
}

void war_terrain_invalidate_renderer(SDL_Renderer *renderer)
{
    int i;

    if (!renderer) {
        return;
    }
    for (i = 0; i < TERRAIN_CACHE_SLOTS; i++) {
        if (terrain_caches[i].renderer == renderer) {
            terrain_cache_clear_slot(&terrain_caches[i], 1);
        }
    }
}

static void terrain_cache_drop_terrain(const WarTerrain *terrain)
{
    int i;

    if (!terrain) {
        return;
    }
    for (i = 0; i < TERRAIN_CACHE_SLOTS; i++) {
        if (terrain_caches[i].terrain == terrain) {
            terrain_cache_clear_slot(&terrain_caches[i], 1);
        }
    }
}

static void raster_minitile_argb(uint32_t *buf, int stride,
                                 const WarTerrain *terrain,
                                 const uint32_t pal32[256], uint16_t id, int x,
                                 int y)
{
    size_t base = ((id & 0xffe0u) >> 5) * 64;
    unsigned flip_x = (id & 2u) != 0;
    unsigned flip_y = (id & 1u) != 0;
    int row;
    int col;

    if (!terrain->pixels || base + 64 > terrain->pixels_size) {
        return;
    }
    for (row = 0; row < 8; row++) {
        int source_row = flip_y ? 7 - row : row;
        const unsigned char *src = terrain->pixels + base + source_row * 8;
        uint32_t *dst = buf + (size_t)(y + row) * (size_t)stride + (size_t)x;

        for (col = 0; col < 8; col++) {
            int source_col = flip_x ? (7 - col) : col;

            dst[col] = pal32[src[source_col]];
        }
    }
}

static void raster_tile_argb(uint32_t *buf, int stride,
                             const WarTerrain *terrain,
                             const uint32_t pal32[256], uint16_t tile_word,
                             int tx, int ty)
{
    size_t quad = (tile_word & 0x7ffu) * 8;
    uint16_t ids[4];
    int px = tx * 16;
    int py = ty * 16;
    int i;

    if (!terrain->quads || quad + 8 > terrain->quads_size) {
        return;
    }
    for (i = 0; i < 4; i++) {
        ids[i] = rd16(terrain->quads + quad + i * 2);
    }
    raster_minitile_argb(buf, stride, terrain, pal32, ids[0], px, py);
    raster_minitile_argb(buf, stride, terrain, pal32, ids[1], px + 8, py);
    raster_minitile_argb(buf, stride, terrain, pal32, ids[2], px, py + 8);
    raster_minitile_argb(buf, stride, terrain, pal32, ids[3], px + 8, py + 8);
}

static TerrainRenderCache *terrain_cache_acquire(SDL_Renderer *renderer,
                                                 const WarTerrain *terrain)
{
    int i;
    int free_idx = -1;
    TerrainRenderCache *c;
    uint32_t pal32[256];

    for (i = 0; i < TERRAIN_CACHE_SLOTS; i++) {
        if (terrain_caches[i].terrain == terrain &&
            terrain_caches[i].renderer == renderer &&
            terrain_caches[i].tex && terrain_caches[i].pixels) {
            return &terrain_caches[i];
        }
        if (free_idx < 0 && !terrain_caches[i].tex) {
            free_idx = i;
        }
    }
    if (free_idx < 0) {
        free_idx = 0;
        terrain_cache_clear_slot(&terrain_caches[free_idx], 1);
    }
    c = &terrain_caches[free_idx];
    c->pixels = (uint32_t *)calloc((size_t)TERRAIN_TEX_W * TERRAIN_TEX_H,
                                   sizeof(uint32_t));
    if (!c->pixels) {
        return NULL;
    }
    c->tex = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888,
                               SDL_TEXTUREACCESS_STREAMING, TERRAIN_TEX_W,
                               TERRAIN_TEX_H);
    if (!c->tex) {
        free(c->pixels);
        c->pixels = NULL;
        return NULL;
    }
    c->terrain = terrain;
    c->renderer = renderer;
    c->initialized = 0;
    for (i = 0; i < 256; i++) {
        uint8_t r = palette_color(terrain, (unsigned char)i, 0);
        uint8_t g = palette_color(terrain, (unsigned char)i, 1);
        uint8_t b = palette_color(terrain, (unsigned char)i, 2);

        pal32[i] = 0xff000000u | ((uint32_t)r << 16) | ((uint32_t)g << 8) | b;
    }
    for (i = 0; i < WAR_MAP_TILES; i++) {
        c->tiles[i] = terrain->tiles[i];
        raster_tile_argb(c->pixels, TERRAIN_TEX_W, terrain, pal32,
                         terrain->tiles[i], i % WAR_MAP_SIZE, i / WAR_MAP_SIZE);
    }
    SDL_UpdateTexture(c->tex, NULL, c->pixels,
                      TERRAIN_TEX_W * (int)sizeof(uint32_t));
    c->initialized = 1;
    return c;
}

static void terrain_cache_sync(TerrainRenderCache *c, const WarTerrain *terrain)
{
    int i;
    int dirty = 0;
    int min_tx = WAR_MAP_SIZE;
    int min_ty = WAR_MAP_SIZE;
    int max_tx = -1;
    int max_ty = -1;
    uint32_t pal32[256];

    if (!c || !c->initialized) {
        return;
    }
    for (i = 0; i < WAR_MAP_TILES; i++) {
        if (c->tiles[i] != terrain->tiles[i]) {
            if (!dirty) {
                int p;

                for (p = 0; p < 256; p++) {
                    uint8_t r = palette_color(terrain, (unsigned char)p, 0);
                    uint8_t g = palette_color(terrain, (unsigned char)p, 1);
                    uint8_t b = palette_color(terrain, (unsigned char)p, 2);

                    pal32[p] = 0xff000000u | ((uint32_t)r << 16) |
                               ((uint32_t)g << 8) | b;
                }
                dirty = 1;
            }
            {
                int tx = i % WAR_MAP_SIZE;
                int ty = i / WAR_MAP_SIZE;

                c->tiles[i] = terrain->tiles[i];
                raster_tile_argb(c->pixels, TERRAIN_TEX_W, terrain, pal32,
                                 terrain->tiles[i], tx, ty);
                if (tx < min_tx) min_tx = tx;
                if (tx > max_tx) max_tx = tx;
                if (ty < min_ty) min_ty = ty;
                if (ty > max_ty) max_ty = ty;
            }
        }
    }
    if (dirty) {
        SDL_Rect r;

        r.x = min_tx * 16;
        r.y = min_ty * 16;
        r.w = (max_tx - min_tx + 1) * 16;
        r.h = (max_ty - min_ty + 1) * 16;
        SDL_UpdateTexture(c->tex, &r,
                          c->pixels + (size_t)r.y * TERRAIN_TEX_W + r.x,
                          TERRAIN_TEX_W * (int)sizeof(uint32_t));
    }
}

static void draw_minitile(SDL_Renderer *renderer, const WarTerrain *terrain,
                          uint16_t id, int x, int y, int scale)
{
    size_t base = ((id & 0xffe0u) >> 5) * 64;
    unsigned flip_x = (id & 2u) != 0;
    unsigned flip_y = (id & 1u) != 0;
    int row;
    int col;

    if (!terrain->pixels || base + 64 > terrain->pixels_size) {
        return;
    }
    for (row = 0; row < 8; row++) {
        int source_row = flip_y ? 7 - row : row;
        const unsigned char *src = terrain->pixels + base + source_row * 8;

        for (col = 0; col < 8; col++) {
            int source_col = flip_x ? (7 - col) : col;
            unsigned char index;
            SDL_Rect r;

            index = src[source_col];
            r.x = x + col * scale;
            r.y = y + row * scale;
            r.w = scale;
            r.h = scale;
            SDL_SetRenderDrawColor(renderer,
                                   palette_color(terrain, index, 0),
                                   palette_color(terrain, index, 1),
                                   palette_color(terrain, index, 2), 255);
            SDL_RenderFillRect(renderer, &r);
        }
    }
}

static void draw_tile(SDL_Renderer *renderer, const WarTerrain *terrain,
                      uint16_t tile_word, int x, int y, int scale)
{
    size_t quad = (tile_word & 0x7ffu) * 8;
    uint16_t ids[4];
    int i;

    if (!terrain->quads || quad + 8 > terrain->quads_size) {
        return;
    }
    for (i = 0; i < 4; i++) {
        ids[i] = rd16(terrain->quads + quad + i * 2);
    }
    draw_minitile(renderer, terrain, ids[0], x, y, scale);
    draw_minitile(renderer, terrain, ids[1], x + 8 * scale, y, scale);
    draw_minitile(renderer, terrain, ids[2], x, y + 8 * scale, scale);
    draw_minitile(renderer, terrain, ids[3],
                  x + 8 * scale, y + 8 * scale, scale);
}

static int load_terrain_table_count(const unsigned char *war, size_t war_size,
                                    unsigned int id, uint16_t *out_count)
{
    unsigned char *data;
    size_t size = 0;

    data = load_checked(war, war_size, id, 4, &size);
    if (!data) {
        return 0;
    }
    *out_count = rd16(data + 2);
    if (*out_count > 0) {
        (*out_count)--;
    }
    free(data);
    return 1;
}

static int load_terrain_table(const unsigned char *war, size_t war_size,
                              unsigned int id, uint16_t **out_table,
                              size_t *out_len, uint16_t *out_stride,
                              uint16_t *out_count)
{
    unsigned char *data;
    size_t size = 0;
    size_t words;
    uint16_t *table;

    data = load_checked(war, war_size, id, 6, &size);
    if (!data) {
        return 0;
    }
    words = (size - 4) / 2;
    table = (uint16_t *)malloc(words * sizeof(uint16_t));
    if (!table) {
        free(data);
        return 0;
    }
    for (size_t i = 0; i < words; i++) {
        table[i] = rd16(data + 4 + i * 2);
    }
    *out_table = table;
    *out_len = words;
    *out_stride = rd16(data);
    *out_count = rd16(data + 2);
    if (*out_count > 0) {
        (*out_count)--;
    }
    free(data);
    return 1;
}

static void load_terrain_tables(WarTerrain *terrain, const unsigned char *war,
                                size_t war_size, unsigned int pixels_id)
{
    unsigned int b_id;
    unsigned int a_id;
    unsigned int c_id;
    unsigned int d_id;
    uint16_t ca = 0;

    if (pixels_id == 0xc0) {
        b_id = 0xc9;
        a_id = 0xc8;
        c_id = 0xca;
        d_id = 0xcb;
    } else if (pixels_id == 0xc3) {
        b_id = 0xcd;
        a_id = 0xcc;
        c_id = 0xce;
        d_id = 0xcf;
    } else {
        b_id = 0xd1;
        a_id = 0xd0;
        c_id = 0xd2;
        d_id = 0xd3;
    }
    if (!load_terrain_table(war, war_size, b_id, &terrain->table_b,
                            &terrain->table_b_len, &terrain->table_b_stride,
                            &terrain->table_b_count) ||
        !load_terrain_table_count(war, war_size, a_id, &ca) ||
        !load_terrain_table(war, war_size, c_id, &terrain->table_c,
                            &terrain->table_c_len, &terrain->table_c_stride,
                            &terrain->table_c_count) ||
        !load_terrain_table(war, war_size, d_id, &terrain->table_d,
                            &terrain->table_d_len, &terrain->table_d_stride,
                            &terrain->table_d_count)) {
        return;
    }
    terrain->table_b_base = 10u;
    terrain->table_c_base =
        (uint16_t)(10u + terrain->table_b_count + ca);
    terrain->table_d_base =
        (uint16_t)(terrain->table_c_base + terrain->table_c_count);
}

int war_terrain_load(WarTerrain *terrain, const unsigned char *war,
                     size_t war_size, const unsigned char *scenario,
                     size_t scenario_size)
{
    unsigned int tile_id;
    unsigned int flags_id;
    unsigned int quads_id;
    unsigned int pixels_id;
    unsigned int palette_id;
    unsigned char *tile_data;
    unsigned char *flags_data;
    size_t tile_size = 0;
    size_t flags_size = 0;
    int i;

    if (!terrain || !scenario || scenario_size < 0xda) {
        return 0;
    }
    memset(terrain, 0, sizeof(*terrain));
    tile_id = rd16(scenario + 0xd0);
    flags_id = rd16(scenario + 0xd2);
    quads_id = rd16(scenario + 0xd4);
    pixels_id = rd16(scenario + 0xd6);
    palette_id = rd16(scenario + 0xd8);

    tile_data = load_checked(war, war_size, tile_id, WAR_MAP_TILES * 2,
                             &tile_size);
    flags_data = load_checked(war, war_size, flags_id, WAR_MAP_TILES * 2,
                              &flags_size);
    terrain->quads = load_checked(war, war_size, quads_id, 8,
                                  &terrain->quads_size);
    terrain->pixels = load_checked(war, war_size, pixels_id, 64,
                                   &terrain->pixels_size);
    terrain->palette = load_checked(war, war_size, palette_id, 384,
                                    &terrain->palette_size);
    if (!tile_data || !flags_data || !terrain->quads || !terrain->pixels ||
        !terrain->palette) {
        free(tile_data);
        free(flags_data);
        war_terrain_free(terrain);
        return 0;
    }
    (void)tile_size;
    (void)flags_size;
    for (i = 0; i < WAR_MAP_TILES; i++) {
        terrain->tiles[i] = rd16(tile_data + i * 2);
        terrain->flags[i] = rd16(flags_data + i * 2);
        terrain->orig_tiles[i] = terrain->tiles[i];
        terrain->orig_flags[i] = terrain->flags[i];
    }
    free(tile_data);
    free(flags_data);
    load_terrain_tables(terrain, war, war_size, pixels_id);
    return 1;
}

void war_terrain_free(WarTerrain *terrain)
{
    if (!terrain) {
        return;
    }
    terrain_cache_drop_terrain(terrain);
    free(terrain->quads);
    free(terrain->pixels);
    free(terrain->palette);
    free(terrain->table_b);
    free(terrain->table_c);
    free(terrain->table_d);
    memset(terrain, 0, sizeof(*terrain));
}

int war_terrain_is_dungeon(const WarTerrain *terrain)
{
    return terrain && terrain->table_b_count > 33u;
}

int war_terrain_is_tree(const WarTerrain *terrain, int tx, int ty)
{
    int idx;

    if (!terrain || tx < 0 || ty < 0 || tx >= WAR_MAP_SIZE ||
        ty >= WAR_MAP_SIZE) {
        return 0;
    }
    idx = ty * WAR_MAP_SIZE + tx;
    if (terrain->table_d && terrain->table_d_stride > 0 &&
        terrain->table_d_count > 0) {
        uint16_t v = (uint16_t)((terrain->tiles[idx] & 0x7ffu) -
                                terrain->table_d_base);
        size_t entry;

        if (v >= terrain->table_d_count) {
            return 0;
        }
        entry = (size_t)(v + 1u) * terrain->table_d_stride;
        if (entry >= terrain->table_d_len) {
            return 0;
        }
        return (terrain->table_d[entry] & 0xf000u) == 0;
    }
    return (terrain->flags[idx] & 0x0080u) != 0;
}

void war_terrain_chop_tree(WarTerrain *terrain, int tx, int ty)
{
    static const uint16_t footprint_3x3_b[9] = {1, 2, 3, 4, 5, 6, 7, 8, 9};
    int row;
    int col;

    if (!terrain || tx < 0 || ty < 0 || tx >= WAR_MAP_SIZE ||
        ty >= WAR_MAP_SIZE) {
        return;
    }
    if (!terrain->table_d || terrain->table_d_stride == 0 ||
        terrain->table_d_count == 0) {
        terrain->flags[ty * WAR_MAP_SIZE + tx] &= (uint16_t)~0x0080u;
        return;
    }
    for (row = 0; row < 3; row++) {
        int y = ty - 1 + row;

        if (y < 0 || y >= WAR_MAP_SIZE) {
            continue;
        }
        for (col = 0; col < 3; col++) {
            int x = tx - 1 + col;
            int idx;
            uint16_t v;
            size_t entry;
            uint16_t q;
            uint16_t t;

            if (x < 0 || x >= WAR_MAP_SIZE) {
                continue;
            }
            idx = y * WAR_MAP_SIZE + x;
            v = (uint16_t)((terrain->tiles[idx] & 0x7ffu) -
                           terrain->table_d_base);
            if (v >= terrain->table_d_count) {
                continue;
            }
            entry = (size_t)(v + 1u) * terrain->table_d_stride +
                    footprint_3x3_b[row * 3 + col];
            if (entry >= terrain->table_d_len) {
                continue;
            }
            q = terrain->table_d[entry];
            t = (uint16_t)((q & 0x0fffu) + terrain->table_d_base - 1u);
            terrain->tiles[idx] =
                (uint16_t)(t | (terrain->tiles[idx] & 0xf800u));
            if ((q & 0xf000u) != 0) {
                terrain->flags[idx] &= (uint16_t)~0x0080u;
            }
        }
    }
}

static int terrain_flag_test(const WarTerrain *terrain, int x, int y,
                             uint16_t mask)
{
    if (!terrain || x < 0 || y < 0 || x >= WAR_MAP_SIZE || y >= WAR_MAP_SIZE) {
        return 0;
    }
    return (terrain->flags[y * WAR_MAP_SIZE + x] & mask) != 0;
}

static void terrain_autotile_cell(WarTerrain *terrain, int x, int y,
                                  uint16_t flags, uint16_t flag_mask,
                                  const uint16_t autotile_map[16],
                                  const uint16_t *base, size_t base_len,
                                  uint16_t stride, uint16_t first,
                                  uint16_t step)
{
    int idx;
    int n;
    size_t entry;
    uint16_t t;

    if (!terrain || !base || stride == 0 || x < 0 || y < 0 ||
        x >= WAR_MAP_SIZE || y >= WAR_MAP_SIZE) {
        return;
    }
    idx = y * WAR_MAP_SIZE + x;
    if ((terrain->flags[idx] & flag_mask) == 0 && flags == 0) {
        return;
    }
    if (flags != 0) {
        terrain->flags[idx] = (uint16_t)((terrain->flags[idx] & 0xfff0u) |
                                         flags);
    }
    n = terrain_flag_test(terrain, x, y + 1, flag_mask) * 2;
    n = (n | terrain_flag_test(terrain, x + 1, y, flag_mask)) * 2;
    n = (n | terrain_flag_test(terrain, x - 1, y, flag_mask)) * 2;
    n = n | terrain_flag_test(terrain, x, y - 1, flag_mask);
    entry = (size_t)autotile_map[n & 15] * stride + step;
    if (entry >= base_len) {
        return;
    }
    t = (uint16_t)((base[entry] & 0x0fffu) + first - 1u);
    terrain->tiles[idx] = (uint16_t)(t | (terrain->tiles[idx] & 0xf800u));
}

void war_terrain_place_road(WarTerrain *terrain, int tx, int ty)
{
    static const uint16_t road_autotile_map[16] = {
        13, 4, 3, 7, 1, 5, 13, 9, 2, 6, 15, 10, 12, 8, 14, 11
    };

    if (!terrain || !terrain->table_c) {
        if (terrain && tx >= 0 && ty >= 0 && tx < WAR_MAP_SIZE &&
            ty < WAR_MAP_SIZE) {
            terrain->flags[ty * WAR_MAP_SIZE + tx] |= 1u;
        }
        return;
    }
    terrain_autotile_cell(terrain, tx, ty, 1u, 3u, road_autotile_map,
                          terrain->table_c, terrain->table_c_len,
                          terrain->table_c_stride, terrain->table_c_base, 0);
    terrain_autotile_cell(terrain, tx + 1, ty, 0, 3u, road_autotile_map,
                          terrain->table_c, terrain->table_c_len,
                          terrain->table_c_stride, terrain->table_c_base, 0);
    terrain_autotile_cell(terrain, tx - 1, ty, 0, 3u, road_autotile_map,
                          terrain->table_c, terrain->table_c_len,
                          terrain->table_c_stride, terrain->table_c_base, 0);
    terrain_autotile_cell(terrain, tx, ty + 1, 0, 3u, road_autotile_map,
                          terrain->table_c, terrain->table_c_len,
                          terrain->table_c_stride, terrain->table_c_base, 0);
    terrain_autotile_cell(terrain, tx, ty - 1, 0, 3u, road_autotile_map,
                          terrain->table_c, terrain->table_c_len,
                          terrain->table_c_stride, terrain->table_c_base, 0);
}

void war_terrain_place_wall(WarTerrain *terrain, int tx, int ty)
{
    static const uint16_t wall_autotile_map[16] = {
        2, 2, 9, 3, 9, 1, 9, 5, 12, 12, 11, 6, 8, 4, 10, 7
    };
    int idx;

    if (!terrain || tx < 0 || ty < 0 || tx >= WAR_MAP_SIZE ||
        ty >= WAR_MAP_SIZE) {
        return;
    }
    idx = ty * WAR_MAP_SIZE + tx;
    if (!terrain->table_b) {
        terrain->flags[idx] |= 0x000cu;
        terrain->tiles[idx] = (uint16_t)((terrain->tiles[idx] & 0x07ffu) |
                                         0xa000u);
        return;
    }
    terrain_autotile_cell(terrain, tx, ty, 0x0cu, 0x0cu, wall_autotile_map,
                          terrain->table_b, terrain->table_b_len,
                          terrain->table_b_stride, terrain->table_b_base, 0);
    terrain_autotile_cell(terrain, tx + 1, ty, 0, 0x0cu, wall_autotile_map,
                          terrain->table_b, terrain->table_b_len,
                          terrain->table_b_stride, terrain->table_b_base, 0);
    terrain_autotile_cell(terrain, tx - 1, ty, 0, 0x0cu, wall_autotile_map,
                          terrain->table_b, terrain->table_b_len,
                          terrain->table_b_stride, terrain->table_b_base, 0);
    terrain_autotile_cell(terrain, tx, ty + 1, 0, 0x0cu, wall_autotile_map,
                          terrain->table_b, terrain->table_b_len,
                          terrain->table_b_stride, terrain->table_b_base, 0);
    terrain_autotile_cell(terrain, tx, ty - 1, 0, 0x0cu, wall_autotile_map,
                          terrain->table_b, terrain->table_b_len,
                          terrain->table_b_stride, terrain->table_b_base, 0);
    terrain->tiles[idx] = (uint16_t)((terrain->tiles[idx] & 0x07ffu) |
                                     0xa000u);
}

static void terrain_wall_advance(WarTerrain *terrain, int tx, int ty, int depth)
{
    int idx;
    uint16_t i;
    size_t entry;
    uint16_t e;
    uint16_t t;
    uint16_t nt;

    if (!terrain || !terrain->table_b || terrain->table_b_stride < 2 ||
        depth > 8 || tx < 0 || ty < 0 || tx >= WAR_MAP_SIZE ||
        ty >= WAR_MAP_SIZE) {
        return;
    }
    idx = ty * WAR_MAP_SIZE + tx;
    if ((terrain->tiles[idx] & 0x7ffu) < terrain->table_b_base) {
        terrain->flags[idx] &= (uint16_t)~0x001cu;
        return;
    }
    i = (uint16_t)((terrain->tiles[idx] & 0x7ffu) - terrain->table_b_base);
    if (i >= terrain->table_b_count) {
        terrain->flags[idx] &= (uint16_t)~0x001cu;
        return;
    }
    i++;
    entry = (size_t)terrain->table_b_stride * i + 1u;
    if (entry >= terrain->table_b_len) {
        terrain->flags[idx] &= (uint16_t)~0x001cu;
        return;
    }
    e = terrain->table_b[entry];
    t = e & 0x0fffu;
    if (t == 0 || i == t) {
        terrain->flags[idx] &= (uint16_t)~0x001cu;
        return;
    }
    nt = (uint16_t)((t + terrain->table_b_base - 1u) |
                    (terrain->tiles[idx] & 0xf800u));
    terrain->tiles[idx] = nt;
    if ((e & 0x1000u) == 0) {
        terrain->flags[idx] &= (uint16_t)~0x001cu;
    }
    if ((e & 0x2000u) != 0) {
        terrain_wall_advance(terrain, tx, ty - 1, depth + 1);
        terrain_wall_advance(terrain, tx, ty + 1, depth + 1);
    }
}

int war_terrain_damage_wall(WarTerrain *terrain, int tx, int ty, int dmg)
{
    int idx;
    int hp;
    int amount;

    if (!terrain || tx < 0 || ty < 0 || tx >= WAR_MAP_SIZE ||
        ty >= WAR_MAP_SIZE) {
        return 0;
    }
    idx = ty * WAR_MAP_SIZE + tx;
    if ((terrain->flags[idx] & 0x000cu) != 0x000cu) {
        return 0;
    }
    hp = (int)((terrain->tiles[idx] >> 11) & 0x1fu);
    if (hp == 0) {
        hp = 0x14;
    }
    amount = (dmg >> 1) + 1;
    if (amount > 0x14) {
        amount = 0x14;
    }
    hp -= amount;
    if (hp <= 0) {
        terrain->tiles[idx] =
            (uint16_t)((terrain->tiles[idx] & 0x07ffu) | 0xa000u);
        terrain_wall_advance(terrain, tx, ty, 0);
    } else {
        terrain->tiles[idx] =
            (uint16_t)((terrain->tiles[idx] & 0x07ffu) |
                       ((uint16_t)(hp & 0x1f) << 11));
    }
    return 1;
}

int war_terrain_remove_road_or_wall(WarTerrain *terrain, int tx, int ty)
{
    static const uint16_t road_autotile_map[16] = {
        13, 4, 3, 7, 1, 5, 13, 9, 2, 6, 15, 10, 12, 8, 14, 11
    };
    static const uint16_t wall_autotile_map[16] = {
        2, 2, 9, 3, 9, 1, 9, 5, 12, 12, 11, 6, 8, 4, 10, 7
    };
    int idx;
    int is_wall;
    int is_road;
    uint16_t clear_tile = 0;

    if (!terrain || tx < 0 || ty < 0 || tx >= WAR_MAP_SIZE ||
        ty >= WAR_MAP_SIZE) {
        return 0;
    }
    idx = ty * WAR_MAP_SIZE + tx;
    is_wall = (terrain->flags[idx] & 0x000cu) == 0x000cu;
    is_road = !is_wall && (terrain->flags[idx] & 0x0003u) != 0;
    if (!is_wall && !is_road) {
        return 0;
    }
    if ((terrain->orig_flags[idx] & 0x03cfu) == 0 &&
        terrain->orig_tiles[idx] != 0) {
        clear_tile = terrain->orig_tiles[idx];
    } else {
        int rad;
        int k;

        for (rad = 1; rad <= 8 && clear_tile == 0; rad++) {
            int dy;
            int dx;

            for (dy = -rad; dy <= rad && clear_tile == 0; dy++) {
                int ny = ty + dy;

                if (ny < 0 || ny >= WAR_MAP_SIZE) {
                    continue;
                }
                for (dx = -rad; dx <= rad; dx++) {
                    int nx = tx + dx;
                    int nidx;

                    if (nx < 0 || nx >= WAR_MAP_SIZE) {
                        continue;
                    }
                    nidx = ny * WAR_MAP_SIZE + nx;
                    if ((terrain->orig_flags[nidx] & 0x03ffu) == 0 &&
                        terrain->orig_tiles[nidx] != 0) {
                        clear_tile = terrain->orig_tiles[nidx];
                        break;
                    }
                }
            }
        }
        for (k = 0; k < WAR_MAP_TILES && clear_tile == 0; k++) {
            if ((terrain->orig_flags[k] & 0x03ffu) == 0 &&
                terrain->orig_tiles[k] != 0) {
                clear_tile = terrain->orig_tiles[k];
                break;
            }
        }
        if (clear_tile == 0) {
            clear_tile = (uint16_t)(terrain->tiles[idx] & 0x07ffu);
        }
    }
    terrain->flags[idx] &= (uint16_t)~0x001fu;
    terrain->tiles[idx] = clear_tile;
    if (is_road && terrain->table_c) {
        terrain_autotile_cell(terrain, tx + 1, ty, 0, 3u, road_autotile_map,
                              terrain->table_c, terrain->table_c_len,
                              terrain->table_c_stride, terrain->table_c_base, 0);
        terrain_autotile_cell(terrain, tx - 1, ty, 0, 3u, road_autotile_map,
                              terrain->table_c, terrain->table_c_len,
                              terrain->table_c_stride, terrain->table_c_base, 0);
        terrain_autotile_cell(terrain, tx, ty + 1, 0, 3u, road_autotile_map,
                              terrain->table_c, terrain->table_c_len,
                              terrain->table_c_stride, terrain->table_c_base, 0);
        terrain_autotile_cell(terrain, tx, ty - 1, 0, 3u, road_autotile_map,
                              terrain->table_c, terrain->table_c_len,
                              terrain->table_c_stride, terrain->table_c_base, 0);
    } else if (is_wall && terrain->table_b) {
        terrain_autotile_cell(terrain, tx + 1, ty, 0, 0x0cu, wall_autotile_map,
                              terrain->table_b, terrain->table_b_len,
                              terrain->table_b_stride, terrain->table_b_base, 0);
        terrain_autotile_cell(terrain, tx - 1, ty, 0, 0x0cu, wall_autotile_map,
                              terrain->table_b, terrain->table_b_len,
                              terrain->table_b_stride, terrain->table_b_base, 0);
        terrain_autotile_cell(terrain, tx, ty + 1, 0, 0x0cu, wall_autotile_map,
                              terrain->table_b, terrain->table_b_len,
                              terrain->table_b_stride, terrain->table_b_base, 0);
        terrain_autotile_cell(terrain, tx, ty - 1, 0, 0x0cu, wall_autotile_map,
                              terrain->table_b, terrain->table_b_len,
                              terrain->table_b_stride, terrain->table_b_base, 0);
    }
    return 1;
}

void war_terrain_render_px_scaled(SDL_Renderer *renderer,
                                  const WarTerrain *terrain, int scroll_px,
                                  int scroll_py, int origin_x, int origin_y,
                                  int world_w, int world_h, int scale)
{
    int max_px;
    int max_py;
    int start_tx;
    int start_ty;
    int off_x;
    int off_y;
    int span_x;
    int span_y;
    int tx;
    int ty;

    if (!renderer || !terrain || scale < 1) {
        return;
    }
    if (world_w <= 0) {
        world_w = VIEW_TILES_X * 16;
    }
    if (world_h <= 0) {
        world_h = VIEW_TILES_Y * 16;
    }
    max_px = WAR_MAP_SIZE * 16 - world_w;
    max_py = WAR_MAP_SIZE * 16 - world_h;
    if (max_px < 0) {
        max_px = 0;
    }
    if (max_py < 0) {
        max_py = 0;
    }
    if (scroll_px < 0) {
        scroll_px = 0;
    } else if (scroll_px > max_px) {
        scroll_px = max_px;
    }
    if (scroll_py < 0) {
        scroll_py = 0;
    } else if (scroll_py > max_py) {
        scroll_py = max_py;
    }
    {
        TerrainRenderCache *c = terrain_cache_acquire(renderer, terrain);

        if (c) {
            SDL_Rect src;
            SDL_Rect dst;

            terrain_cache_sync(c, terrain);
            src.x = scroll_px;
            src.y = scroll_py;
            src.w = world_w;
            src.h = world_h;
            if (src.x + src.w > TERRAIN_TEX_W) {
                src.w = TERRAIN_TEX_W - src.x;
            }
            if (src.y + src.h > TERRAIN_TEX_H) {
                src.h = TERRAIN_TEX_H - src.y;
            }
            dst.x = origin_x;
            dst.y = origin_y;
            dst.w = src.w * scale;
            dst.h = src.h * scale;
            if (src.w > 0 && src.h > 0) {
                SDL_RenderCopy(renderer, c->tex, &src, &dst);
            }
            return;
        }
    }
    start_tx = scroll_px / 16;
    start_ty = scroll_py / 16;
    off_x = scroll_px % 16;
    off_y = scroll_py % 16;
    span_x = (off_x + world_w + 15) / 16;
    span_y = (off_y + world_h + 15) / 16;
    for (ty = 0; ty < span_y && start_ty + ty < WAR_MAP_SIZE; ty++) {
        for (tx = 0; tx < span_x && start_tx + tx < WAR_MAP_SIZE; tx++) {
            uint16_t tile =
                terrain->tiles[(start_ty + ty) * WAR_MAP_SIZE + start_tx + tx];
            draw_tile(renderer, terrain, tile,
                      origin_x + (tx * 16 - off_x) * scale,
                      origin_y + (ty * 16 - off_y) * scale, scale);
        }
    }
}

void war_terrain_render_px_ex(SDL_Renderer *renderer, const WarTerrain *terrain,
                              int scroll_px, int scroll_py, int view_w,
                              int view_h)
{
    int world_w = (view_w > 0 ? view_w : VIEW_TILES_X * 16 * TILE_SCALE) / TILE_SCALE;
    int world_h = (view_h > 0 ? view_h : VIEW_TILES_Y * 16 * TILE_SCALE) / TILE_SCALE;

    war_terrain_render_px_scaled(renderer, terrain, scroll_px, scroll_py,
                                 VIEW_ORIGIN_X, VIEW_ORIGIN_Y, world_w, world_h,
                                 TILE_SCALE);
}

void war_terrain_render_px(SDL_Renderer *renderer, const WarTerrain *terrain,
                           int scroll_px, int scroll_py)
{
    war_terrain_render_px_ex(renderer, terrain, scroll_px, scroll_py,
                             VIEW_TILES_X * 16 * TILE_SCALE,
                             VIEW_TILES_Y * 16 * TILE_SCALE);
}

void war_terrain_render(SDL_Renderer *renderer, const WarTerrain *terrain,
                        int scroll_x, int scroll_y)
{
    war_terrain_render_px(renderer, terrain, scroll_x * 16, scroll_y * 16);
}

static size_t find_placement_lists(const unsigned char *scenario, size_t size)
{
    size_t pos;

    if (size < 0xe0) {
        return size;
    }
    for (pos = 0xdc; pos + 4 <= size; pos++) {
        if (scenario[pos] == 0xff && scenario[pos + 1] == 0xff &&
            scenario[pos + 2] == 0xff && scenario[pos + 3] == 0xff) {
            return pos + 4;
        }
    }
    return size;
}

static void parse_records(const unsigned char *scenario, size_t size,
                          size_t offset, const unsigned char *owner_map,
                          size_t owner_map_size, WarScenarioUnits *out)
{
    if (offset >= size) {
        return;
    }
    while (offset < size && scenario[offset] != 0xff && offset + 4 <= size) {
        unsigned px = scenario[offset] << 3;
        unsigned py = scenario[offset + 1] << 3;
        unsigned type = scenario[offset + 2];
        unsigned owner_index = scenario[offset + 3];
        uint32_t gold = 0;
        int has_gold = 0;

        offset += 4;
        if (offset + 1 < size && scenario[offset] == 0xfe) {
            gold = (uint32_t)scenario[offset + 1] << 8;
            has_gold = 1;
            offset += 2;
        }
        if (type == 0x32) {
            if (!has_gold) {
                gold = 40000u;
            }
            gold -= gold % 100u;
        }
        if (out->count < WAR_MAX_UNITS && owner_index < owner_map_size) {
            WarUnit *unit = &out->units[out->count++];
            unit->px = (uint16_t)px;
            unit->py = (uint16_t)py;
            unit->type = (uint16_t)type;
            unit->owner = owner_map[owner_index];
            unit->gold = gold;
        }
    }
}

int war_scenario_units_parse_ex(WarScenarioUnits *out,
                                const unsigned char *scenario,
                                size_t scenario_size, int custom,
                                unsigned int player_race,
                                unsigned int enemy_race,
                                uint32_t seed)
{
    static const unsigned char owner_map_a[] = {0, 1, 2, 3, 4, 1, 0, 2, 3, 4};
    static const unsigned char owner_map_b[] = {1, 0, 2, 3, 4};
    static const uint8_t custom_unit_race_swap[52] = {
        1, 0, 3, 2, 5, 4, 7, 6, 9, 8, 11, 10, 13, 12,
        14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31,
        33, 32, 35, 34, 37, 36, 39, 38, 41, 40, 43, 42, 45, 44, 47, 46, 49, 48,
        50, 51
    };
    size_t list;
    size_t second_list;
    size_t cursor;
    uint16_t first;
    size_t records;
    size_t pointer;
    size_t alt_count = 0;
    size_t pick;
    size_t sub_cursor;
    int side = 0;
    int i;

    if (!out || !scenario) {
        return 0;
    }
    memset(out, 0, sizeof(*out));
    out->custom = custom ? 1 : 0;
    list = find_placement_lists(scenario, scenario_size);
    if (list + 2 > scenario_size) {
        return 0;
    }
    first = rd16(scenario + list);
    if (first == 0xffff) {
        return 0;
    }
    if (custom) {
        pointer = (size_t)first;
        if (pointer + 2 > scenario_size) {
            return 0;
        }
        records = rd16(scenario + pointer);
    } else {
        records = (size_t)first;
    }
    parse_records(scenario, scenario_size, records, owner_map_a,
                  sizeof(owner_map_a), out);
    if (!custom) {
        return out->count > 0;
    }

    cursor = list;
    while (cursor + 2 <= scenario_size && rd16(scenario + cursor) != 0xffff) {
        cursor += 2;
    }
    second_list = cursor + 2;
    cursor = second_list;
    while (cursor + 2 <= scenario_size && rd16(scenario + cursor) != 0xffff) {
        alt_count++;
        cursor += 2;
    }
    if (alt_count > 0) {
        pick = (size_t)(seed % (uint32_t)alt_count);
        pointer = (size_t)rd16(scenario + second_list + pick * 2u);
        sub_cursor = pointer;
        while (sub_cursor + 2 <= scenario_size) {
            uint16_t sub = rd16(scenario + sub_cursor);

            if (sub == 0xffff) {
                break;
            }
            parse_records(scenario, scenario_size, (size_t)sub,
                          (side & 1) ? owner_map_b : owner_map_a,
                          (side & 1) ? sizeof(owner_map_b)
                                     : sizeof(owner_map_a),
                          out);
            sub_cursor += 2;
            side++;
        }
    }
    for (i = 0; i < out->count; i++) {
        WarUnit *unit = &out->units[i];
        int swap = (unit->owner == 0 && (player_race & 1u) != 0) ||
                   (unit->owner == 1 && (enemy_race & 1u) != 0);

        if (swap && unit->type < sizeof(custom_unit_race_swap)) {
            unit->type = custom_unit_race_swap[unit->type];
        }
    }
    return out->count > 0;
}

int war_scenario_units_parse(WarScenarioUnits *out,
                             const unsigned char *scenario,
                             size_t scenario_size, int custom)
{
    return war_scenario_units_parse_ex(out, scenario, scenario_size, custom,
                                       0, 0, 0);
}

int war_scenario_units_parse_lan(WarScenarioUnits *out,
                                 const unsigned char *scenario,
                                 size_t scenario_size,
                                 const uint8_t slot_active[4],
                                 const uint8_t slot_race[4],
                                 uint32_t seed)
{
    static const unsigned char owner_map_a[] = {0, 1, 2, 3, 4, 1, 0, 2, 3, 4};
    static const uint8_t custom_unit_race_swap[52] = {
        1, 0, 3, 2, 5, 4, 7, 6, 9, 8, 11, 10, 13, 12,
        14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31,
        33, 32, 35, 34, 37, 36, 39, 38, 41, 40, 43, 42, 45, 44, 47, 46, 49, 48,
        50, 51
    };
    size_t list;
    size_t cursor;
    size_t second_list;
    uint16_t first;
    size_t records;
    size_t pointer;
    uint16_t starts[8];
    int start_count = 0;
    int assigned = 0;
    uint32_t s = seed ? seed : 0x12345678u;
    int i;
    int slot;

    if (!out || !scenario || !slot_active || !slot_race) {
        return 0;
    }
    memset(out, 0, sizeof(*out));
    out->custom = 1;
    list = find_placement_lists(scenario, scenario_size);
    if (list + 2 > scenario_size) {
        return 0;
    }
    first = rd16(scenario + list);
    if (first == 0xffff || (size_t)first + 2 > scenario_size) {
        return 0;
    }
    records = rd16(scenario + (size_t)first);
    parse_records(scenario, scenario_size, records, owner_map_a,
                  sizeof(owner_map_a), out);

    cursor = list;
    while (cursor + 2 <= scenario_size && rd16(scenario + cursor) != 0xffff) {
        cursor += 2;
    }
    second_list = cursor + 2;
    cursor = second_list;
    while (cursor + 2 <= scenario_size && rd16(scenario + cursor) != 0xffff) {
        uint16_t ptr = rd16(scenario + cursor);
        size_t sub_cur = (size_t)ptr;

        while (sub_cur + 2 <= scenario_size) {
            uint16_t sub = rd16(scenario + sub_cur);

            if (sub == 0xffff) {
                break;
            }
            if ((size_t)sub + 3u < scenario_size && scenario[sub] != 0xff &&
                start_count < 8) {
                int dup = 0;

                for (i = 0; i < start_count; i++) {
                    if (starts[i] == sub ||
                        (scenario[starts[i]] == scenario[sub] &&
                         scenario[starts[i] + 1] == scenario[sub + 1])) {
                        dup = 1;
                        break;
                    }
                }
                if (!dup) {
                    starts[start_count++] = sub;
                }
            }
            sub_cur += 2;
        }
        cursor += 2;
    }
    for (i = start_count - 1; i > 0; i--) {
        int j;
        uint16_t tmp;

        s = s * 1664525u + 1013904223u;
        j = (int)((s >> 16) % (uint32_t)(i + 1));
        tmp = starts[i];
        starts[i] = starts[j];
        starts[j] = tmp;
    }
    for (slot = 0; slot < 4; slot++) {
        unsigned char owner_fixed[10];
        int base_count;

        if (!slot_active[slot] || assigned >= start_count) {
            continue;
        }
        for (i = 0; i < 10; i++) {
            owner_fixed[i] = (unsigned char)slot;
        }
        owner_fixed[4] = 4;
        owner_fixed[9] = 4;
        base_count = out->count;
        parse_records(scenario, scenario_size, (size_t)starts[assigned],
                      owner_fixed, sizeof(owner_fixed), out);
        assigned++;
        if (slot_race[slot] & 1u) {
            for (i = base_count; i < out->count; i++) {
                if (out->units[i].owner == (uint16_t)slot &&
                    out->units[i].type < sizeof(custom_unit_race_swap)) {
                    out->units[i].type = custom_unit_race_swap[out->units[i].type];
                }
            }
        }
    }
    (void)pointer;
    return out->count > 0;
}

void war_units_render(SDL_Renderer *renderer, const WarScenarioUnits *units,
                      int scroll_x, int scroll_y)
{
    static const SDL_Color owner_colors[] = {
        {80, 160, 240, 255},
        {240, 80, 64, 255},
        {240, 200, 64, 255},
        {160, 96, 240, 255},
        {200, 200, 200, 255}
    };
    int i;

    if (!renderer || !units) {
        return;
    }
    for (i = 0; i < units->count; i++) {
        const WarUnit *unit = &units->units[i];
        int tile_x = (int)(unit->px / 16);
        int tile_y = (int)(unit->py / 16);
        SDL_Rect r;

        if (tile_x < scroll_x || tile_x >= scroll_x + VIEW_TILES_X ||
            tile_y < scroll_y || tile_y >= scroll_y + VIEW_TILES_Y) {
            continue;
        }
        r.x = VIEW_ORIGIN_X + (int)unit->px * TILE_SCALE + 4;
        r.y = VIEW_ORIGIN_Y + (int)unit->py * TILE_SCALE + 4;
        r.w = 8;
        r.h = 8;
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderFillRect(renderer, &r);
        r.x += 1;
        r.y += 1;
        r.w -= 2;
        r.h -= 2;
        if (unit->owner < sizeof(owner_colors) / sizeof(owner_colors[0])) {
            SDL_Color c = owner_colors[unit->owner];
            SDL_SetRenderDrawColor(renderer, c.r, c.g, c.b, 255);
        } else {
            SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        }
        SDL_RenderFillRect(renderer, &r);
    }
}
