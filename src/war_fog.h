#ifndef WAR_FOG_H
#define WAR_FOG_H

#include <SDL.h>

#include <stddef.h>
#include <stdint.h>

#include "war_map.h"
#include "war_sim.h"

#define WAR_FOG_MAP_SIZE (WAR_MAP_SIZE * WAR_MAP_SIZE)

typedef struct {
    uint16_t map[WAR_FOG_MAP_SIZE];
    unsigned char visible[WAR_FOG_MAP_SIZE];
    unsigned char *cells;
    size_t cells_size;
    int viewer_owner;
} WarFog;

int war_fog_init(WarFog *fog, const unsigned char *war, size_t war_size,
                 const unsigned char *scenario, size_t scenario_size);
void war_fog_free(WarFog *fog);
void war_fog_reveal_unit(WarFog *fog, uint8_t type, int tile_x, int tile_y,
                         int owner);
void war_fog_rebuild(WarFog *fog, const WarSim *sim, int viewer_owner,
                     int co_op_vision);
int war_fog_in_sight(const WarFog *fog, int tile_x, int tile_y);
int war_fog_visible(const WarFog *fog, int tile_x, int tile_y, int owner);
void war_fog_render(SDL_Renderer *renderer, const WarFog *fog,
                    const WarTerrain *terrain, const uint8_t *palette,
                    int scroll_x, int scroll_y, int origin_x, int origin_y);
void war_fog_render_px(SDL_Renderer *renderer, const WarFog *fog,
                       const WarTerrain *terrain, const uint8_t *palette,
                       int scroll_px, int scroll_py, int origin_x, int origin_y);
void war_fog_render_px_ex(SDL_Renderer *renderer, const WarFog *fog,
                          const WarTerrain *terrain, const uint8_t *palette,
                          int scroll_px, int scroll_py, int origin_x,
                          int origin_y, int view_w, int view_h);
void war_fog_render_px_scaled(SDL_Renderer *renderer, const WarFog *fog,
                              const WarTerrain *terrain, const uint8_t *palette,
                              int scroll_px, int scroll_py, int origin_x,
                              int origin_y, int world_w, int world_h,
                              int scale);
void war_fog_invalidate_renderer(SDL_Renderer *renderer);

#endif
