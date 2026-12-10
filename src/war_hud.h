#ifndef WAR_HUD_H
#define WAR_HUD_H

#include <SDL.h>

#include <stddef.h>
#include <stdint.h>

#include "war_fog.h"
#include "war_graphics.h"
#include "war_map.h"
#include "war_score.h"
#include "war_sim.h"

#define WAR_HUD_COUNTER_X 72
#define WAR_HUD_LUMBER_TEXT_X 0x17
#define WAR_HUD_LUMBER_ICON_X 104
#define WAR_HUD_GOLD_TEXT_X 0x87
#define WAR_HUD_GOLD_ICON_X 202
#define WAR_HUD_COUNTER_TEXT_Y 2
#define WAR_HUD_MESSAGE_X 72
#define WAR_HUD_MESSAGE_Y 188
#define WAR_HUD_STATUS_TEXT_X 1
#define WAR_HUD_STATUS_TEXT_Y 5
#define WAR_HUD_COST_LUMBER_ICON_X 0xa3
#define WAR_HUD_COST_LUMBER_ICON_Y 3
#define WAR_HUD_COST_LUMBER_TEXT_X 0xb1
#define WAR_HUD_COST_GOLD_ICON_X 0xc3
#define WAR_HUD_COST_GOLD_ICON_Y 5
#define WAR_HUD_COST_GOLD_TEXT_X 0xd3

typedef struct {
    WarBitmap minimap_panel;
    WarBitmap score_panel;
    WarBitmap status_panel;
    WarBitmap counter_panel;
    WarBitmap message_panel;
    WarBitmap right_strip;
    WarBitmap info_normal;
    WarBitmap info_pressed;
    WarBitmap cost_lumber_icon;
    WarBitmap cost_gold_icon;
    int gold;
    int lumber;
    int race;
    char objectives_text[128];
    int ready;
} WarHud;

int war_hud_init(WarHud *hud, const unsigned char *war, size_t war_size,
                 const unsigned char *scenario, size_t scenario_size);
int war_hud_init_race(WarHud *hud, const unsigned char *war, size_t war_size,
                      const unsigned char *scenario, size_t scenario_size,
                      unsigned int player_race);
void war_hud_free(WarHud *hud);
void war_hud_render(SDL_Renderer *renderer, const WarHud *hud,
                    const WarTerrain *terrain, const WarFog *fog,
                    const WarSim *sim, const WarScore *score,
                    const uint8_t *palette, int scroll_x, int scroll_y);
void war_hud_render_ex(SDL_Renderer *renderer, const WarHud *hud,
                       const WarTerrain *terrain, const WarFog *fog,
                       const WarSim *sim, const WarScore *score,
                       const uint8_t *palette, int scroll_x, int scroll_y,
                       int view_w, int view_h, int world_w, int world_h,
                       int zoom_percent);
int war_hud_minimap_tile(int screen_x, int screen_y, int *tile_x, int *tile_y);
int war_hud_score_panel_hit(int screen_x, int screen_y);
void war_hud_invalidate_renderer(SDL_Renderer *renderer);

#endif
