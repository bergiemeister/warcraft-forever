#ifndef WAR_MP_UI_H
#define WAR_MP_UI_H

#include <SDL.h>
#include <stddef.h>
#include <stdint.h>

#include "war_dialog.h"
#include "war_graphics.h"
#include "war_map.h"
#include "war_render.h"
#include "war_session.h"
#include "war_sim.h"

#define WAR_MP_CHAT_MAX_LINES 5
#define WAR_MP_CHAT_TEXT_MAX 36
#define WAR_MP_SCAN_MAX_HOSTS 3
#define WAR_MP_ONLINE_MAX_ROOMS 8

typedef struct {
    uint8_t sender; /* 0 = SYS, 1 = P1, 2 = P2 */
    char text[WAR_MP_CHAT_TEXT_MAX + 1];
} WarMpChatLine;

typedef struct {
    int valid;
    char ip[24];
    uint16_t port;
    char label[40];
    uint32_t last_seen_ms;
} WarMpScanHost;

typedef struct {
    uint8_t p1_ready;
    uint8_t p2_ready;
    char slot_names[4][16];
    int chat_editing;
    char chat_input[WAR_MP_CHAT_TEXT_MAX + 1];
    WarMpChatLine chat[WAR_MP_CHAT_MAX_LINES];
    int chat_count;
    WarMpScanHost scan_hosts[WAR_MP_SCAN_MAX_HOSTS];
    int scan_count;
} WarMpLobbyState;

typedef struct {
    int valid;
    char code[8];
    uint8_t mode; /* 0 = COOP, 1 = SKIRMISH */
    uint8_t players;
    uint8_t max_players;
    uint8_t age_sec;
    char host_name[16];
    char map_label[28];
} WarMpOnlineRoom;

typedef struct {
    uint8_t host_mode; /* 0 = COOP, 1 = SKIRMISH */
    uint8_t host_public; /* 1 = PUBLIC, 0 = PRIVATE */
    int code_editing;
    char join_code[8];
    char status[64];
    WarMpOnlineRoom rooms[WAR_MP_ONLINE_MAX_ROOMS];
    int room_count;
} WarMpOnlineState;

typedef struct {
    int loaded;
    int is_random;
    unsigned int scenario_id;
    int is_lan;
    uint8_t tiles[WAR_MAP_TILES];
    uint8_t palette[WAR_PALETTE_SIZE];
    WarScenarioUnits units;
    int terrain_kind; /* 0 = FOREST, 1 = SWAMP, 2 = DUNGEON */
    char objective_hint[64];
    int mine_count;
    int unit_count;
} WarMpMapPreview;

typedef struct {
    WarGrp icons;
    uint8_t icon_palette[WAR_PALETTE_SIZE];
    int ready;
} WarMpAssets;

void war_mp_lobby_state_reset(WarMpLobbyState *st);
void war_mp_lobby_set_name(WarMpLobbyState *st, int slot, const char *name);
void war_mp_lobby_chat_push(WarMpLobbyState *st, uint8_t sender,
                            const char *text);
void war_mp_lobby_scan_clear(WarMpLobbyState *st);
void war_mp_lobby_scan_add(WarMpLobbyState *st, const char *ip, uint16_t port,
                           const char *label, uint32_t now_ms);
void war_mp_online_state_reset(WarMpOnlineState *st);

int war_mp_assets_init(WarMpAssets *assets, const unsigned char *war,
                       size_t war_size);
void war_mp_assets_free(WarMpAssets *assets);

int war_mp_map_preview_load(WarMpMapPreview *prev, const unsigned char *war,
                            size_t war_size, unsigned int scenario_id,
                            int is_lan, int is_random,
                            const WarLanConfig *lan_cfg);

void war_mp_render_hub(SDL_Renderer *renderer, const WarUiRenderer *ui,
                       const WarMpAssets *assets, const WarDialog *dialog,
                       int hover, int highlight, const char *local_ip,
                       const char *player_name, int name_editing,
                       const char *notice, int scale);

void war_mp_render_mode_select(SDL_Renderer *renderer, const WarUiRenderer *ui,
                               const WarMpAssets *assets,
                               const WarDialog *dialog, int hover,
                               int highlight, int is_online,
                               const char *local_ip, const char *player_name,
                               const char *notice, int scale);

void war_mp_render_online_browser(SDL_Renderer *renderer,
                                  const WarUiRenderer *ui,
                                  const WarMpAssets *assets,
                                  const WarDialog *dialog, int hover,
                                  int highlight, const WarMpOnlineState *st,
                                  const char *player_name, int scale);

void war_mp_render_coop_lobby(
    SDL_Renderer *renderer, const WarUiRenderer *ui, const WarMpAssets *assets,
    const WarDialog *dialog, int hover, int highlight,
    const WarMpLobbyState *st, const WarMpMapPreview *prev, int role_host,
    int hosting, int joining, int connected, unsigned int race,
    unsigned int mission, uint8_t diff, int pop_limit, int speed,
    int gameplay_mode, const char *local_ip, const char *join_ip,
    int ip_editing, unsigned int port, const char *online_code,
    const char *status_text, const char *scan_text, const char *mission_name,
    int scale);

void war_mp_render_lan_lobby(
    SDL_Renderer *renderer, const WarUiRenderer *ui, const WarMpAssets *assets,
    const WarDialog *dialog, int hover, int highlight,
    const WarMpLobbyState *st, const WarMpMapPreview *prev, int role_host,
    int hosting, int joining, int connected, const WarLanConfig *cfg,
    const char *local_ip, const char *join_ip, int ip_editing,
    unsigned int port, const char *online_code, const char *status_text,
    const char *scan_text, const char *map_name, int army_total, int pop_limit,
    int speed, int gameplay_mode, int scale);

void war_mp_render_custom_game(
    SDL_Renderer *renderer, const WarUiRenderer *ui, const WarMpAssets *assets,
    const WarDialog *dialog, int hover, int highlight,
    const WarMpMapPreview *prev, const WarCustomConfig *cfg,
    const char *player_name, const char *map_name, int army_total,
    int zero_warn, int pop_limit, int speed, int gameplay_mode, int scale);

#endif
