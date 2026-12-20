#ifndef WAR_MAP_H
#define WAR_MAP_H

#include <SDL.h>

#include <stddef.h>
#include <stdint.h>

#define WAR_MAP_SIZE 64
#define WAR_MAP_TILES (WAR_MAP_SIZE * WAR_MAP_SIZE)
#define WAR_MAX_UNITS 256

typedef struct {
    uint16_t tiles[WAR_MAP_TILES];
    uint16_t flags[WAR_MAP_TILES];
    uint16_t orig_tiles[WAR_MAP_TILES];
    uint16_t orig_flags[WAR_MAP_TILES];
    unsigned char *quads;
    size_t quads_size;
    unsigned char *pixels;
    size_t pixels_size;
    unsigned char *palette;
    size_t palette_size;
    uint16_t *table_b;
    size_t table_b_len;
    uint16_t table_b_stride;
    uint16_t table_b_count;
    uint16_t table_b_base;
    uint16_t *table_c;
    size_t table_c_len;
    uint16_t table_c_stride;
    uint16_t table_c_count;
    uint16_t table_c_base;
    uint16_t *table_d;
    size_t table_d_len;
    uint16_t table_d_stride;
    uint16_t table_d_count;
    uint16_t table_d_base;
} WarTerrain;

typedef struct {
    uint16_t px;
    uint16_t py;
    uint16_t type;
    uint16_t owner;
    uint32_t gold;
} WarUnit;

typedef struct {
    WarUnit units[WAR_MAX_UNITS];
    int count;
    int custom;
} WarScenarioUnits;

int war_terrain_load(WarTerrain *terrain, const unsigned char *war,
                     size_t war_size, const unsigned char *scenario,
                     size_t scenario_size);
void war_terrain_free(WarTerrain *terrain);
int war_terrain_is_tree(const WarTerrain *terrain, int tx, int ty);
int war_terrain_is_dungeon(const WarTerrain *terrain);
void war_terrain_chop_tree(WarTerrain *terrain, int tx, int ty);
void war_terrain_place_road(WarTerrain *terrain, int tx, int ty);
void war_terrain_place_wall(WarTerrain *terrain, int tx, int ty);
int war_terrain_damage_wall(WarTerrain *terrain, int tx, int ty, int dmg);
int war_terrain_remove_road_or_wall(WarTerrain *terrain, int tx, int ty);
void war_terrain_render(SDL_Renderer *renderer, const WarTerrain *terrain,
                        int scroll_x, int scroll_y);
void war_terrain_render_px(SDL_Renderer *renderer, const WarTerrain *terrain,
                           int scroll_px, int scroll_py);
void war_terrain_render_px_ex(SDL_Renderer *renderer, const WarTerrain *terrain,
                              int scroll_px, int scroll_py, int view_w,
                              int view_h);
void war_terrain_render_px_scaled(SDL_Renderer *renderer,
                                  const WarTerrain *terrain, int scroll_px,
                                  int scroll_py, int origin_x, int origin_y,
                                  int world_w, int world_h, int scale);
void war_terrain_invalidate_renderer(SDL_Renderer *renderer);
int war_scenario_units_parse(WarScenarioUnits *out,
                             const unsigned char *scenario,
                             size_t scenario_size, int custom);
int war_scenario_units_parse_ex(WarScenarioUnits *out,
                                const unsigned char *scenario,
                                size_t scenario_size, int custom,
                                unsigned int player_race,
                                unsigned int enemy_race,
                                uint32_t seed);
int war_scenario_units_parse_lan(WarScenarioUnits *out,
                                 const unsigned char *scenario,
                                 size_t scenario_size,
                                 const uint8_t slot_active[4],
                                 const uint8_t slot_race[4],
                                 uint32_t seed);
void war_units_render(SDL_Renderer *renderer, const WarScenarioUnits *units,
                      int scroll_x, int scroll_y);

#endif
