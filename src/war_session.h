#ifndef WAR_SESSION_H
#define WAR_SESSION_H

#include <SDL.h>

#include <stddef.h>
#include <stdint.h>

#include "war_fog.h"
#include "war_graphics.h"
#include "war_hud.h"
#include "war_map.h"
#include "war_mission.h"
#include "war_packet.h"
#include "war_score.h"
#include "war_sim.h"

#define WAR_SESSION_MAX_SPRITES 96
#define WAR_CUSTOM_BASE_SP 0xaa
#define WAR_CUSTOM_BASE_MP 0x95

typedef struct {
    uint8_t player_race;
    uint8_t enemy_race;
    uint8_t map_group;
    uint8_t map_index;
    uint8_t army[7];
    uint8_t difficulty;
    uint32_t seed;
} WarCustomConfig;

typedef struct {
    uint8_t active[4];
    uint8_t is_ai[4];
    uint8_t race[4];
    uint8_t team[4];
    uint8_t army[7];
    uint8_t map_group;
    uint8_t map_index;
    uint8_t difficulty;
    uint32_t seed;
    uint8_t slot_diff[4];
} WarLanConfig;

typedef struct WarSession {
    const unsigned char *war;
    size_t war_size;
    unsigned char *data;
    size_t size;
    unsigned int id;
    WarTerrain terrain;
    WarFog fog;
    WarHud hud;
    WarScenarioUnits units;
    WarSim sim;
    WarMission mission;
    WarScore score;
    WarPacketState packets;
    unsigned char *palette;
    uint8_t player_race;
    uint8_t enemy_race;
    uint8_t lan_races[4];
    uint8_t lan_active[4];
    char player_names[4][16];
    int has_custom_config;
    WarCustomConfig custom_config;
    WarGrp command_icons;
    WarGrp portrait_frames;
    WarGrp arrow_sprite;
    WarGrp magic_sprite;
    WarBitmap button_normal;
    WarBitmap button_pressed;
    uint16_t side_graphics[WAR_SIDE_GRAPHICS_COUNT];
    WarGrp sprites[WAR_SESSION_MAX_SPRITES];
    unsigned int sprite_ids[WAR_SESSION_MAX_SPRITES];
    int sprite_count;
    int terrain_ready;
    int scroll_x;
    int scroll_y;
    int scroll_px;
    int scroll_py;
    int view_w;
    int view_h;
    int zoom_percent;
    int custom_game;
    int net_play_flag;
    int own_campaign;
    int screen_mode;
    uint8_t fog_owner;
    int tick;
} WarSession;

unsigned int war_custom_resolve_scenario(const WarCustomConfig *config,
                                         uint32_t seed);
unsigned int war_lan_resolve_scenario(const WarLanConfig *config,
                                      uint32_t seed);
int war_session_init(WarSession *session, const unsigned char *war,
                     size_t war_size, unsigned int scenario_id,
                     int custom_game, int net_play_flag);
int war_session_init_custom(WarSession *session, const unsigned char *war,
                            size_t war_size, unsigned int scenario_id,
                            int custom_game, int net_play_flag,
                            const WarCustomConfig *config);
int war_session_init_coop(WarSession *session, const unsigned char *war,
                          size_t war_size, unsigned int scenario_id,
                          uint8_t local_seat, uint32_t seed,
                          uint8_t difficulty, int networked);
int war_session_init_lan(WarSession *session, const unsigned char *war,
                         size_t war_size, unsigned int scenario_id,
                         uint8_t local_seat, const WarLanConfig *config,
                         int networked);
int war_session_prepare_ai_economy(WarSession *session);
void war_session_apply_races(WarSession *session, uint8_t player_race,
                             uint8_t enemy_race);
void war_session_shutdown(WarSession *session);
void war_session_frame(WarSession *session);
void war_session_scroll(WarSession *session, int dx, int dy);
void war_session_scroll_px(WarSession *session, int dpx, int dpy);
void war_session_set_view_size(WarSession *session, int view_w, int view_h);
int war_session_view_w(const WarSession *session);
int war_session_view_h(const WarSession *session);
void war_session_set_zoom(WarSession *session, int zoom_percent);
void war_session_zoom_at(WarSession *session, int delta_steps, int screen_x,
                         int screen_y);
int war_session_zoom_percent(const WarSession *session);
int war_session_world_view_w(const WarSession *session);
int war_session_world_view_h(const WarSession *session);
void war_session_screen_to_world_px(const WarSession *session, int sx, int sy,
                                    int *wx, int *wy);
int war_session_view_px_x(const WarSession *session);
int war_session_view_px_y(const WarSession *session);
void war_session_center_on_tile(WarSession *session, int tile_x, int tile_y);
void war_session_click(WarSession *session, int x, int y, int right_button);
void war_session_order_click(WarSession *session, int x, int y,
                             uint16_t target_ref, uint8_t forced_order);
void war_session_order_tile(WarSession *session, int tile_x, int tile_y,
                            uint16_t target_ref, uint8_t forced_order);
void war_session_render_world(SDL_Renderer *renderer, const WarSession *session);
void war_session_render_fog(SDL_Renderer *renderer, const WarSession *session);
void war_session_render_hud(SDL_Renderer *renderer, const WarSession *session);
void war_session_render(SDL_Renderer *renderer, const WarSession *session);

#endif
