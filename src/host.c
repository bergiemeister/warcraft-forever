#define SDL_MAIN_HANDLED
#include <SDL.h>
#include <SDL_syswm.h>

#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "war_archive.h"
#include "war_ai.h"
#include "war_audio.h"
#include "war_coop.h"
#include "war_dialog.h"
#include "war_experience.h"
#include "war_font.h"
#include "war_gameplay.h"
#include "war_gameplay_hud.h"
#include "war_graphics.h"
#include "war_icon_data.h"
#include "war_input.h"
#include "war_loc.h"
#include "war_mp_ui.h"
#include "war_net.h"
#include "war_relay_proto.h"
#include "war_render.h"
#include "war_save.h"
#include "war_session.h"
#include "war_settings.h"
#include "war_slot.h"
#include "war_vulkan.h"

#define MAIN_MENU_ID 0x105
#define GAME_TYPE_ID 0x17c
#define CAMPAIGN_ID 0x17d
#define COOP_LOBBY_ID 0x249
#define HUMAN_CAMPAIGN_ID 0x77
#define ORC_CAMPAIGN_ID 0x78
#define CUSTOM_GAME_ID 0xaa
#define CAMPAIGN_LAST_HUMAN 0x8d
#define CAMPAIGN_LAST_ORC 0x8e
#define MAX_CAMPAIGN_MISSIONS 12
#define MISSION_BACK_CODE 0x100
#define OPTION_BACK_CODE 0x200
#define OPTION_BACK_Y 110
#define OPTION_GRAPHICS_CODE 1
#define OPTION_AUDIO_CODE 2
#define OPTION_LANGUAGE_CODE 3
#define OPTION_MISC_CODE 4
#define OPTION_KEYBINDINGS_CODE 5
#define OPTION_GAMEPLAY_CODE 6
#define OPTION_RESOLUTION_CODE 0x18
#define OPTION_MODE_BASE 0x10
#define OPTION_SIZE_BASE 0x20
#define OPTION_VOLUME_BASE 0x30
#define AUDIO_SLIDER_X 120
#define AUDIO_SLIDER_W 80
#define AUDIO_SLIDER_ROW_Y(i) (18 + (i) * 22)
#define OPTION_SPEED_CODE 0x70
#define SPEED_SLIDER_X 110
#define SPEED_SLIDER_Y 76
#define SPEED_SLIDER_W 80
#define SPEED_MIN 5
#define SPEED_DEFAULT WAR_SIM_SPEED_DEFAULT
#define SPEED_MAX WAR_SIM_SPEED_MAX
#define SIM_TICK_HZ_CLASSIC WAR_SIM_TICK_HZ_CLASSIC
#define OPTION_SIZE_DEFAULT 4
#define OPTION_LANG_BASE 0x40
#define OPTION_CONTROLS_CODE 0x50
#define OPTION_DIFFICULTY_CODE 0x51
#define OPTION_POP_LIMIT_CODE 0x52
#define OPTION_GAMEPLAY_MODE_CODE 0x53
#define OPTION_GRAPHICS_STYLE_CODE 0x54
#define OPTION_SCROLL_SPEED_CODE 0x55
#define OPTION_GRAPHICS_SCALE_CODE 0x56
#define OPTION_COOP_ROLES_CODE 0x57
#define OPTION_KEY_SCROLL_SPEED_CODE 0x58
#define OPTION_COOP_ROLE_BASE 0x80
#define OPTION_COOP_ROLE_RESET 0x85
#define OPTION_LANG_COUNT 2
#define OPTION_KEYS_ROW_CODE 0x60
#define WAR_FOREVER_TITLE "Warcraft Orc & Humans Forever v0.7.2"
#define UI_SCALE 2
#define DIALOG_ORIGIN_Y 70
#define GEAR_X 298
#define GEAR_Y 184
#define GEAR_W 14
#define GEAR_H 14
#define GEAR_LABEL_X 268
#define GEAR_LABEL_W 44
#define GEAR_HIT_Y 180
#define GEAR_HIT_H 20
#define GAME_DIALOG_X 120
#define GAME_DIALOG_Y 20
#define GAME_OPTIONS_DIALOG_X GAME_DIALOG_X
#define GAME_MENU_INFO_X1 0
#define GAME_MENU_INFO_Y1 184
#define GAME_MENU_INFO_X2 80
#define GAME_MENU_INFO_Y2 200
#define OPTION_WINDOW_W 640
#define OPTION_WINDOW_H 400
#define GAME_MENU_ID_BASE 0x172
#define GAME_MENU_CODE_SAVE 0
#define GAME_MENU_CODE_LOAD 1
#define GAME_MENU_CODE_OPTIONS 2
#define GAME_MENU_CODE_RESTART 3
#define GAME_MENU_CODE_QUIT 4
#define GAME_MENU_CODE_CONTINUE 5
#define GAME_CONFIRM_CODE_YES 1
#define GAME_CONFIRM_CODE_NO 2
#define GAME_QUIT_CODE_DOS 0
#define GAME_QUIT_CODE_CANCEL 1
#define GAME_QUIT_CODE_MENU 2
#define GAME_QUIT_DIALOG_X 17
#define GAME_QUIT_DIALOG_ID_BASE 0x189
#define GAME_OPTION_BUTTON_SCALE 90
#define GAME_DEBUG_CODE_GOLD 1
#define GAME_DEBUG_CODE_LUMBER 2
#define GAME_DEBUG_CODE_WIN 3
#define GAME_DEBUG_CODE_CLOSE 4
#define MISSION_OBJ_START_CODE 1
#define MISSION_OBJ_BACK_CODE 2
#define MISSION_RACE_TOGGLE_CODE 100
#define MISSION_OPTIONS_CODE 101
#define MISSION_DIFF_CODE 102
#define MISSION_MODE_CODE 103
#define MISSION_PLAY_LATEST_CODE 104
#define CUSTOM_OK_CODE 0
#define CUSTOM_CANCEL_CODE 1
#define CUSTOM_GAME_RACE_CODE 2
#define CUSTOM_GAME_ARMY_CODE 3
#define CUSTOM_GAME_MAP_CODE 4
#define CUSTOM_GAME_MODE_CODE 5
#define CUSTOM_GAME_OPTIONS_CODE 6
#define CUSTOM_ARMY_RESET_CODE 7
#define CUSTOM_MAP_PREV_CODE 8
#define CUSTOM_MAP_NEXT_CODE 9
#define NEW_EXP_WARN_OK_CODE 0x180u
#define CUSTOM_RACE_PLAYER_PREV 10
#define CUSTOM_RACE_PLAYER_NEXT 11
#define CUSTOM_RACE_ENEMY_PREV 12
#define CUSTOM_RACE_ENEMY_NEXT 13
#define CUSTOM_RACE_DIFF_PREV 14
#define CUSTOM_RACE_DIFF_NEXT 15
#define CUSTOM_ARMY_DEC_BASE 20
#define CUSTOM_ARMY_INC_BASE 40
#define CUSTOM_MAP_CAT_BASE 60
#define CUSTOM_SLOT_MODE_BASE 70
#define CUSTOM_SLOT_RACE_BASE 75
#define CUSTOM_SLOT_TEAM_BASE 80
#define CUSTOM_SLOT_DIFF_BASE 85
#define CUSTOM_MAP_LIST_X 149
#define CUSTOM_MAP_LIST_Y 24
#define CUSTOM_MAP_LIST_W 83
#define CUSTOM_MAP_LIST_H 75
#define COOP_ROLE_HOST 0
#define COOP_ROLE_JOIN 1
#define COOP_PORT_DEFAULT 25565u
#define COOP_DISCOVERY_PORT 17772u
#define COOP_NET_PKT_HELLO 0x41u
#define COOP_NET_PKT_WELCOME 0x42u
#define COOP_NET_PKT_START 0x43u
#define COOP_NET_PKT_BYE 0x44u
#define COOP_NET_PKT_PROBE 0x45u
#define COOP_NET_PKT_OFFER 0x46u
#define COOP_NET_PKT_CHAT 0x47u
#define COOP_NET_PKT_READY 0x48u
#define COOP_NET_PKT_OBJ_READY 0x49u
#define COOP_NET_PKT_OBJ_ABORT 0x4au
#define COOP_NET_PKT_OBJ_GO 0x4bu
#define MP_CODE_NAME_EDIT 6u
#define COOP_CODE_ROLE_HOST 200u
#define COOP_CODE_ROLE_JOIN 201u
#define COOP_CODE_RACE_PREV 202u
#define COOP_CODE_RACE_NEXT 203u
#define COOP_CODE_DIFF_PREV 204u
#define COOP_CODE_DIFF_NEXT 205u
#define COOP_CODE_MISSION_PREV 206u
#define COOP_CODE_MISSION_NEXT 207u
#define COOP_CODE_PRIMARY 208u
#define COOP_CODE_BACK 209u
#define COOP_CODE_IP_EDIT 210u
#define COOP_CODE_SCAN_LAN 211u
#define COOP_CODE_LOAD 212u
#define COOP_CODE_READY 213u
#define COOP_CODE_CHAT_EDIT 214u
#define COOP_CODE_SCAN_PICK_BASE 215u
#define COOP_CODE_OPTIONS 218u
#define COOP_CODE_ROLES 219u
#define LAN_PORT_DEFAULT 25565u
#define LAN_DISCOVERY_PORT 17774u
#define LAN_NET_PKT_HELLO 0x51u
#define LAN_NET_PKT_WELCOME 0x52u
#define LAN_NET_PKT_START 0x53u
#define LAN_NET_PKT_CLIENT_PREFS 0x54u
#define LAN_NET_PKT_PROBE 0x55u
#define LAN_NET_PKT_OFFER 0x56u
#define LAN_NET_PKT_CHAT 0x57u
#define LAN_NET_PKT_READY 0x58u
#define LAN_CODE_ROLE_HOST 220u
#define LAN_CODE_ROLE_JOIN 221u
#define LAN_CODE_P1_RACE 222u
#define LAN_CODE_P1_TEAM 223u
#define LAN_CODE_P2_RACE 224u
#define LAN_CODE_P2_TEAM 225u
#define LAN_CODE_AI1_CYCLE 226u
#define LAN_CODE_AI2_CYCLE 227u
#define LAN_CODE_DIFF_CYCLE 228u
#define LAN_CODE_ARMY 229u
#define LAN_CODE_MAP 230u
#define LAN_CODE_PRIMARY 231u
#define LAN_CODE_BACK 232u
#define LAN_CODE_IP_EDIT 233u
#define LAN_CODE_SCAN 234u
#define LAN_CODE_SOLO 235u
#define LAN_CODE_LOAD 236u
#define LAN_CODE_READY 237u
#define LAN_CODE_CHAT_EDIT 238u
#define LAN_CODE_SCAN_PICK_BASE 239u
#define LAN_CODE_OPTIONS 242u
#define LAN_CODE_P2_MODE 243u
#define LAN_CODE_AI1_MODE 244u
#define LAN_CODE_AI2_MODE 245u
#define LAN_CODE_P2_DIFF 247u
#define LAN_CODE_AI1_TEAM 248u
#define LAN_CODE_AI2_TEAM 249u
#define LAN_CODE_AI1_DIFF 250u
#define LAN_CODE_AI2_DIFF 251u
#define LAN_CODE_GAME_MODE 252u
#define SAVE_SLOT_CODE_BASE 260u
#define MP_NET_PKT_LOAD_BEGIN 0x60u
#define MP_NET_PKT_LOAD_CHUNK 0x61u
#define MP_NET_PKT_LOAD_ACK 0x62u
#define MP_NET_PKT_LOAD_CANCEL 0x63u
#define MP_NET_PKT_RESTART_REQ 0x64u
#define MP_NET_PKT_RESTART_ACCEPT 0x65u
#define MP_NET_PKT_RESTART_DECLINE 0x66u
#define MP_NET_PKT_RESTART_EXEC 0x67u
#define MP_NET_PKT_RESTART_SYNC 0x68u
#define MP_NET_PKT_PING 0x69u
#define MP_LOAD_CHUNK_BYTES 800u
#define MP_LOAD_MAX_BLOB 98304u
#define MP_LOAD_TIMEOUT_MS 5000u
#define ONLINE_CODE_VIS_TOGGLE 262u
#define ONLINE_CODE_HOST_CREATE 263u
#define ONLINE_CODE_CODE_EDIT 264u
#define ONLINE_CODE_JOIN_CODE 265u
#define ONLINE_CODE_REFRESH 266u
#define ONLINE_CODE_BACK 267u
#define ONLINE_CODE_ROOM_BASE 270u
#define ONLINE_KEEPALIVE_MS 4000u

typedef enum {
    UI_STATE_MAIN = 0,
    UI_STATE_GAME_TYPE,
    UI_STATE_MP_MODE,
    UI_STATE_ONLINE,
    UI_STATE_CAMPAIGN,
    UI_STATE_MISSIONS,
    UI_STATE_MISSION_OBJECTIVES,
    UI_STATE_CUSTOM_GAME,
    UI_STATE_CUSTOM_RACE,
    UI_STATE_CUSTOM_ARMY,
    UI_STATE_CUSTOM_MAP,
    UI_STATE_LOBBY,
    UI_STATE_LAN_GAME,
    UI_STATE_LAN_ARMY,
    UI_STATE_LAN_MAP,
    UI_STATE_OPTIONS,
    UI_STATE_OPTIONS_GRAPHICS,
    UI_STATE_OPTIONS_RESOLUTION,
    UI_STATE_OPTIONS_AUDIO,
    UI_STATE_OPTIONS_GAMEPLAY,
    UI_STATE_OPTIONS_LANGUAGE,
    UI_STATE_OPTIONS_MISC,
    UI_STATE_OPTIONS_KEYS,
    UI_STATE_COOP_ROLES,
    UI_STATE_GAME_MENU,
    UI_STATE_GAME_SAVE,
    UI_STATE_GAME_LOAD,
    UI_STATE_GAME_RESTART,
    UI_STATE_GAME_QUIT,
    UI_STATE_GAME_DEBUG,
    UI_STATE_MISSION_VICTORY_DIALOG,
    UI_STATE_MISSION_DEFEAT_DIALOG,
    UI_STATE_END_SCREEN,
    UI_STATE_NEW_EXP_WARNING
} UiState;

typedef struct {
    int w;
    int h;
} OptionSize;

typedef struct {
    int active;
    int slot;
    int roundtrip;
    char action[16];
    char path[1024];
    uint32_t checksum;
} PendingSave;

typedef struct {
    int active;
    int complete;
    int pending;
    uint8_t pending_result;
    unsigned int race;
    unsigned int scenario;
    unsigned int last_scenario;
    unsigned int next_scenario;
    unsigned int pending_frame;
} CampaignState;

typedef enum {
    BRIEF_PHASE_TEXT = 0,
    BRIEF_PHASE_SLIDE,
    BRIEF_PHASE_MOVIE
} BriefPhase;

#define BRIEF_FRAME_MS 56u
#define BRIEF_CREDIT_MS 64u
#define BRIEF_FADE_FRAMES 8u
#define BRIEF_MAX_LINES 32
#define BRIEF_LINE_PITCH 40
#define BRIEF_GLYPH_HEIGHT 20
#define BRIEF_WRAP_WIDTH 240
#define BRIEF_BAND_LEFT 80
#define BRIEF_BAND_TOP 80
#define BRIEF_BAND_BOTTOM 336
#define BRIEF_TEXT_X 80
#define BRIEF_TEXT_START_Y 340
#define BRIEF_TEXT_TARGET_BOTTOM 180
#define BRIEF_SLIDE_TARGET_BOTTOM 60
#define BRIEF_MAX_GRPS 4

static PendingSave pending_save;
static CampaignState campaign_state;
static WarGameplay gameplay;
static unsigned int mission_unlock_count[2] = {1, 1};
static unsigned int mission_menu_race;
static int mission_unlock_debug;
static WarDialog options_dialog;
static WarDialog graphics_dialog;
static WarDialog resolution_dialog;
static WarDialog audio_dialog;
static WarDialog gameplay_options_dialog;
static WarDialog language_dialog;
static WarDialog misc_dialog;
static WarDialog keys_dialog;
static WarDialog coop_roles_dialog;
static WarDialog game_options_dialog;
static WarDialog game_graphics_dialog;
static WarDialog game_resolution_dialog;
static WarDialog game_audio_dialog;
static WarDialog game_gameplay_options_dialog;
static WarDialog game_language_dialog;
static WarDialog game_misc_dialog;
static WarDialog game_keys_dialog;
static WarDialog game_coop_roles_dialog;
static WarDialog game_menu_dialog;
static WarDialog game_save_dialog;
static WarDialog game_load_dialog;
static WarDialog game_restart_dialog;
static WarDialog game_quit_dialog;
static WarDialog game_debug_dialog;
static WarDialog mission_objectives_dialog;
static WarDialog mission_victory_dialog;
static WarDialog mission_defeat_dialog;
static WarDialog custom_game_dialog;
static WarDialog custom_race_dialog;
static WarDialog custom_army_dialog;
static WarDialog custom_map_dialog;
static UiState game_menu_return_state = UI_STATE_MAIN;
static UiState game_debug_return_state = UI_STATE_MAIN;
static UiState game_save_return_state = UI_STATE_GAME_MENU;
static UiState game_load_return_state = UI_STATE_MAIN;
static UiState options_return_state = UI_STATE_MAIN;
static UiState coop_roles_return_state = UI_STATE_OPTIONS;
static char save_status_notice[64];
typedef struct {
    int active;
    int sending;
    uint8_t transfer_id;
    uint8_t last_done_id;
    uint16_t total_chunks;
    uint16_t next_chunk;
    uint32_t total_size;
    uint32_t checksum;
    uint32_t last_send_ms;
    uint32_t last_progress_ms;
    uint8_t buf[MP_LOAD_MAX_BLOB];
} MpSaveTransfer;
static MpSaveTransfer mp_xfer;
static uint8_t mp_xfer_next_tid;
static int mp_restart_state;
static uint32_t mp_restart_last_tx_ms;
static uint32_t mp_restart_match_id;
static uint32_t mp_restart_req_seq;
static uint32_t mp_restart_handled_seq;
static uint32_t mp_restart_exec_seed;
static unsigned int mp_restart_exec_sc;
static int mp_restart_freeze_sec;
static uint32_t mp_restart_freeze_next_ms;
static uint32_t mp_local_ping_seq;
static uint32_t mp_peer_ping_seq;
static const char *host_data_dir;
static int coop_briefing_pending;
static unsigned int coop_obj_scenario;
static uint32_t coop_obj_seed;
static uint8_t coop_obj_diff;
static uint8_t coop_obj_seat;
static uint8_t coop_obj_ready_self;
static uint8_t coop_obj_ready_peer;
static int coop_obj_go_sent;
static uint32_t coop_obj_last_tx_ms;
static int game_menu_ready;
static int game_menu_race = -1;
static int game_save_ready;
static int game_load_ready;
static int game_restart_ready;
static int game_quit_ready;
static int game_debug_ready;
static int mission_objectives_ready;
static unsigned int mission_objectives_scenario;
static int mission_victory_ready;
static int mission_defeat_ready;
static int custom_game_ready;
static int custom_race_ready;
static int custom_army_ready;
static int custom_map_ready;
static WarLanConfig custom_lan_config = {
    {1, 1, 0, 0},
    {0, 1, 1, 1},
    {0, 1, 1, 0},
    {0, 1, 2, 3},
    {3, 2, 1, 1, 1, 1, 1},
    3,
    0,
    WAR_AI_CLASSIC,
    0,
    {WAR_AI_CLASSIC, WAR_AI_CLASSIC, WAR_AI_CLASSIC, WAR_AI_CLASSIC}
};
static WarLanConfig last_custom_lan_config = {
    {1, 1, 0, 0},
    {0, 1, 1, 1},
    {0, 1, 1, 0},
    {0, 1, 2, 3},
    {3, 2, 1, 1, 1, 1, 1},
    3,
    0,
    WAR_AI_CLASSIC,
    0,
    {WAR_AI_CLASSIC, WAR_AI_CLASSIC, WAR_AI_CLASSIC, WAR_AI_CLASSIC}
};
static int last_session_had_custom;
static uint8_t custom_temp_player_race;
static uint8_t custom_temp_enemy_race;
static uint8_t custom_temp_difficulty;
static uint8_t custom_temp_army[7];
static int custom_army_zero_warn;
static int custom_enemy_warn;
static uint8_t custom_temp_map_group;
static uint8_t custom_temp_map_index;
static int coop_role = COOP_ROLE_HOST;
static unsigned int coop_race = 1;
static unsigned int coop_mission = 1;
static uint8_t coop_difficulty = WAR_AI_CLASSIC;
static uint32_t coop_seed = 0x12345678u;
static uint32_t coop_match_id;
static uint32_t coop_client_match_id;
static int coop_hosting;
static int coop_joining;
static int coop_peer_connected;
static int coop_campaign_session;
static int coop_ip_editing;
static char coop_local_ip[64] = "127.0.0.1";
static char coop_join_ip[64] = "127.0.0.1";
static char coop_status_text[128] = "READY TO HOST";
static char coop_scan_text[128] = "TYPE HOST IP OR CLICK LAN SCAN";
static uint32_t coop_last_beacon_ms;
static uint32_t coop_join_start_ms;
static int coop_join_timeout_shown;
static uint32_t coop_last_sync_log_tick;
static WarNet coop_disc_net;
static int coop_disc_ready;
static int coop_env_auto_done;
static int coop_lobby_dirty;
static int coop_countdown_active;
static int coop_countdown_sec;
static uint32_t coop_countdown_next_ms;
static int coop_opts_snap_speed;
static int coop_opts_snap_pop;
static int coop_opts_snap_gnew;
static uint8_t coop_opts_snap_diff;
static uint8_t coop_unit_roles[WAR_COOP_ROLE_COUNT];
static WarDialog lan_lobby_dialog;
static int lan_lobby_ready;
static WarLanConfig lan_config = {
    {1, 1, 0, 0},
    {0, 0, 1, 1},
    {0, 1, 1, 0},
    {0, 1, 1, 1},
    {3, 2, 1, 1, 1, 1, 1},
    3,
    0,
    WAR_AI_CLASSIC,
    0,
    {WAR_AI_CLASSIC, WAR_AI_CLASSIC, WAR_AI_CLASSIC, WAR_AI_CLASSIC}
};
static int lan_role = COOP_ROLE_HOST;
static int lan_hosting;
static int lan_joining;
static int lan_peer_connected;
static int lan_session_active;
static int lan_ip_editing;
static char lan_join_ip[64] = "127.0.0.1";
static char lan_status_text[128] = "READY TO HOST";
static char lan_scan_text[128] = "TYPE HOST IP OR CLICK LAN SCAN";
static uint32_t lan_seed = 0x12345678u;
static uint32_t lan_match_id;
static uint32_t lan_client_match_id;
static uint32_t lan_last_beacon_ms;
static uint32_t lan_join_start_ms;
static int lan_join_timeout_shown;
static int lan_env_auto_done;
static int lan_lobby_dirty;
static int lan_countdown_active;
static int lan_countdown_sec;
static uint32_t lan_countdown_next_ms;
static int lan_opts_snap_speed;
static int lan_opts_snap_pop;
static int lan_opts_snap_gnew;
static int lan_opts_snap_diff;
static int custom_sub_for_lan;
static uint8_t lan_p2_prefs_seq;
static uint8_t lan_host_ack_prefs_seq;
static WarMpAssets mp_assets;
static WarMpLobbyState coop_lobby_state;
static WarMpLobbyState lan_lobby_state;
static WarMpMapPreview coop_map_preview;
static WarMpMapPreview lan_map_preview;
static uint32_t lan_preview_key;
static WarMpMapPreview custom_map_preview;
static uint32_t custom_preview_key;
static WarMpMapPreview mission_map_preview;
static WarMpLoadSlotInfo load_slot_meta[WAR_SLOT_COUNT];
static WarMpMapPreview load_map_preview;
static char game_type_notice[96];
static WarDialog mp_mode_dialog;
static int mp_mode_ready;
static int mp_mode_is_online;
static char mp_mode_notice[96];
static char option_player_name[WAR_PLAYER_NAME_MAX + 1] = "PLAYER";
static WarDialog online_dialog;
static int online_ready;
static WarMpOnlineState online_state;
static WarNet online_ctrl_net;
static int online_ctrl_ready;
static int online_session_active;
static char online_room_code[8];
static uint32_t online_pending_nonce;
static int online_pending_op; /* 0=none, 1=creating, 2=joining */
static uint32_t online_last_tx_ms;
static uint32_t online_last_list_ms;
static uint32_t online_last_keepalive_ms;
static uint32_t online_list_seq;
static int mp_hub_name_editing;
static int mp_match_speed;
static int mp_match_pop_limit = -1;
static int mp_match_gameplay_new = -1;
static int mp_match_difficulty = -1;
static int options_ready;
static int graphics_ready;
static int resolution_ready;
static int audio_ready;
static int gameplay_options_ready;
static int language_ready;
static int misc_ready;
static int keys_ready;
static int coop_roles_ready;
static int game_options_ready;
static int game_graphics_ready;
static int game_resolution_ready;
static int game_audio_ready;
static int game_gameplay_options_ready;
static int game_language_ready;
static int game_misc_ready;
static int game_keys_ready;
static int game_coop_roles_ready;
static WarDialog new_exp_warn_dialog;
static int new_exp_warn_ready;
static UiState new_exp_warn_return_state = UI_STATE_OPTIONS_GAMEPLAY;
static int option_mode = 2;
static int option_size = OPTION_SIZE_DEFAULT;
static SDL_Texture *option_screen_texture;
static SDL_Surface *vk_frame_surface;
static WarVulkan *vk_presenter;
static int current_logical_w = OPTION_WINDOW_W;
static int current_logical_h = OPTION_WINDOW_H;
static SDL_Rect option_screen_dest = {0, 0, OPTION_WINDOW_W, OPTION_WINDOW_H};
static int option_output_w = OPTION_WINDOW_W;
static int option_output_h = OPTION_WINDOW_H;
static int option_volumes[4] = {80, 70, 80, 80};
static int audio_drag_index = -1;
static int option_speed = SPEED_DEFAULT;
static int speed_drag_index = -1;
static int option_scroll_speed = 50;
static int option_key_scroll_speed = 50;
static int scroll_drag_index = -1;
static int option_building_keys[WAR_BUILDING_BIND_COUNT];
static int keys_capturing_slot = -1;
static int settings_persist_enabled = 1;
static Uint32 sim_last_ms;
static double sim_tick_accumulator;
static int sim_clock_ready;
static int option_language;
static int option_controls_new = 1;
static int option_gameplay_new = 1;
static int option_graphics_new = 1;
static int option_graphics_scale = WAR_GRAPHICS_SCALE_OFF;
static int option_difficulty = WAR_AI_CLASSIC;
static int option_pop_limit = 100;
static const int option_pop_presets[] = {25, 50, 100, 150, 200, 0};
static const OptionSize option_sizes[] = {
    {640, 400}, {960, 600}, {1280, 800}, {1600, 1000},
    {1280, 720}, {1600, 900}, {1920, 1080},
    {1920, 1200}, {2560, 1440}, {2560, 1600}, {3840, 2160}
};
#define OPTION_SIZE_COUNT ((int)(sizeof(option_sizes) / sizeof(option_sizes[0])))
static const int option_size_order[OPTION_SIZE_COUNT] = {
    0, 1, 4, 2, 5, 3, 6, 7, 8, 9, 10
};
static int res_dropdown_open;
static int res_dropdown_scroll;
static const char *const option_mode_names[] = {
    "WINDOWED", "FULLSCREEN", "BORDERLESS"
};
static const char *const option_volume_names[] = {
    "MASTER", "MUSIC", "SOUNDS", "VOICE"
};
static const char *const option_language_names[] = {
    "ENGLISH", "GERMAN"
};
static const char *const option_key_rows[WAR_BUILDING_BIND_COUNT] = {
    "TOWN HALL", "BARRACKS", "LUMBER MILL", "BLACKSMITH",
    "CHURCH/TEMPLE", "TOWER"
};
static WarFlicClip briefing_clip;
static WarBitmap briefing_backdrop;
static WarGrp briefing_grps[BRIEF_MAX_GRPS];
static uint8_t briefing_palette[WAR_PALETTE_SIZE];
static char briefing_text[1024];
static char briefing_lines[BRIEF_MAX_LINES][96];
static int briefing_line_count;
static int briefing_scroll_y;
static int briefing_grp_count;
static int briefing_variant_b;
static int briefing_step_b;
static int briefing_step_c;
static int briefing_step_d;
static int briefing_frame_c;
static int briefing_frame_d;
static int briefing_credit_last_tick;
static int briefing_credit_tick;
static uint32_t briefing_credit_ms;
static int briefing_credit_frames[BRIEF_MAX_GRPS];
static unsigned int briefing_scenario;
static unsigned int briefing_frame_count;
static BriefPhase briefing_phase;
static uint32_t briefing_phase_ms;
static uint32_t briefing_movie_ms;
static uint32_t briefing_last_tick;
static uint32_t briefing_input_lock_until;
static unsigned int briefing_last_logged_frame;
static int briefing_last_logged_scroll;
static int briefing_active;
static WarFlicClip intro_clip;
static int intro_active;
static int intro_scene_index;
static int intro_sfx_played;
static uint32_t intro_scene_ms;
static uint32_t intro_movie_ms;
static uint32_t intro_fade_ms;
static int intro_fading_out;
static uint32_t intro_last_tick;
static uint32_t intro_input_lock_until;
static unsigned int intro_frame_count;
static uint8_t last_mission_result = WAR_MISSION_NONE;
static unsigned int campaign_auto_steps;

#define MISSION_END_DIALOG_X 17
#define MISSION_END_DIALOG_Y 70
#define END_SCREEN_PANEL_X 117
#define END_SCREEN_PANEL_Y 12
#define END_SCREEN_TEXT_X 14
#define END_SCREEN_TEXT_Y 64
#define END_SCREEN_RANK_X 48
#define END_SCREEN_RANK_Y 2
#define END_SCREEN_COUNT_MS 33u

typedef struct {
    int active;
    int victory;
    int race;
    int enemy_race;
    uint8_t palette[WAR_PALETTE_SIZE];
    WarBitmap backdrop;
    WarBitmap banner;
    WarBitmap fallback_panel;
    SDL_Texture *backdrop_tex;
    WarFlicClip clip1;
    WarFlicClip clip2;
    int has_clip1;
    int has_clip2;
    int in_second_clip;
    uint32_t last_tick_ms;
    uint32_t movie_ms;
    uint32_t count_ms;
    uint32_t input_unlock_ms;
    int32_t values[13];
    int32_t targets[13];
    int numbers_done;
    char rank_name[32];
} EndScreenState;

static EndScreenState end_screen;

static const char *save_dir(void);
static void leave_game_session(WarSession *session, int *session_active,
                               int *coop_active, WarGameplay *gameplay,
                               WarNet *net, int *net_ready);

static int path_file_exists(const char *path)
{
    FILE *fp;

    if (!path || !*path) {
        return 0;
    }
    fp = fopen(path, "rb");
    if (!fp) {
        return 0;
    }
    fclose(fp);
    return 1;
}

static void trim_trailing_sep(char *path)
{
    size_t len;

    if (!path) {
        return;
    }
    len = strlen(path);
    while (len > 1 && (path[len - 1] == '\\' || path[len - 1] == '/')) {
        if (len == 3 && path[1] == ':') {
            break;
        }
        path[--len] = '\0';
    }
}

static int is_standalone_layout(const char *base)
{
    char probe[1024];

    if (base && *base) {
        snprintf(probe, sizeof(probe), "%sDATA\\DATA.WAR", base);
        if (path_file_exists(probe)) {
            return 1;
        }
        snprintf(probe, sizeof(probe), "%sWARCRAFT\\DATA\\DATA.WAR", base);
        if (path_file_exists(probe)) {
            return 1;
        }
    }
    return path_file_exists("DATA\\DATA.WAR");
}

static const char *resolve_default_data_dir(char *out, size_t cap)
{
    char *base;
    char probe[1024];

    if (!out || cap == 0) {
        return "..\\local\\test-install\\game\\dos\\WARCRAFT";
    }
    base = SDL_GetBasePath();
    if (base) {
        snprintf(probe, sizeof(probe), "%sDATA\\DATA.WAR", base);
        if (path_file_exists(probe)) {
            snprintf(out, cap, "%s", base);
            trim_trailing_sep(out);
            SDL_free(base);
            return out;
        }
        snprintf(probe, sizeof(probe), "%sWARCRAFT\\DATA\\DATA.WAR", base);
        if (path_file_exists(probe)) {
            snprintf(out, cap, "%sWARCRAFT", base);
            SDL_free(base);
            return out;
        }
        snprintf(probe, sizeof(probe),
                 "%s..\\..\\..\\..\\local\\test-install\\menu-check\\WARCRAFT\\DATA\\DATA.WAR",
                 base);
        if (path_file_exists(probe)) {
            snprintf(out, cap,
                     "%s..\\..\\..\\..\\local\\test-install\\menu-check\\WARCRAFT",
                     base);
            SDL_free(base);
            return out;
        }
        SDL_free(base);
    }
    if (path_file_exists("DATA\\DATA.WAR")) {
        snprintf(out, cap, ".");
        return out;
    }
    snprintf(out, cap, "..\\local\\test-install\\game\\dos\\WARCRAFT");
    return out;
}

static int resolve_settings_path(char *out, size_t cap)
{
    const char *configured = getenv("WAR_NATIVE_SETTINGS_PATH");

    if (!out || cap == 0) {
        return 0;
    }
    if (configured && *configured) {
        snprintf(out, cap, "%s", configured);
        return 1;
    }
    snprintf(out, cap, "%s\\native-settings.cfg", save_dir());
    return 1;
}

static int snap_game_speed(int value)
{
    int snapped = ((value + 2) / 5) * 5;

    if (snapped < 5) {
        snapped = 5;
    }
    if (snapped > SPEED_MAX) {
        snapped = SPEED_MAX;
    }
    return snapped;
}

static int snap_scroll_speed(int value)
{
    int snapped = ((value + 2) / 5) * 5;

    if (snapped < 5) {
        snapped = 5;
    }
    if (snapped > 100) {
        snapped = 100;
    }
    return snapped;
}

static int clamp_gameplay_mode(int mode)
{
    if (mode <= WAR_GAMEPLAY_CLASSIC) {
        return WAR_GAMEPLAY_CLASSIC;
    }
    if (mode >= WAR_GAMEPLAY_NEW_EXPERIENCE) {
        return WAR_GAMEPLAY_NEW_EXPERIENCE;
    }
    return WAR_GAMEPLAY_NEW;
}

static const char *gameplay_mode_label(int mode)
{
    mode = clamp_gameplay_mode(mode);
    if (mode == WAR_GAMEPLAY_NEW_EXPERIENCE) {
        return war_loc_get("ui.options.gameplay_new_exp",
                           "NEW EXP (BETA)");
    }
    if (mode == WAR_GAMEPLAY_CLASSIC) {
        return "CLASSIC";
    }
    return "NEW";
}

static int cycle_gameplay_mode(int mode)
{
    mode = clamp_gameplay_mode(mode);
    if (mode == WAR_GAMEPLAY_NEW) {
        return WAR_GAMEPLAY_NEW_EXPERIENCE;
    }
    if (mode == WAR_GAMEPLAY_NEW_EXPERIENCE) {
        return WAR_GAMEPLAY_CLASSIC;
    }
    return WAR_GAMEPLAY_NEW;
}

static int clamp_difficulty_for_mode(int diff, int gameplay_mode)
{
    if (diff < WAR_AI_CLASSIC || diff > WAR_AI_HARD) {
        diff = WAR_AI_CLASSIC;
    }
    if (gameplay_mode == WAR_GAMEPLAY_NEW_EXPERIENCE &&
        diff == WAR_AI_CLASSIC) {
        return WAR_AI_EASY;
    }
    return diff;
}

static int cycle_difficulty_for_mode(int diff, int dir, int gameplay_mode)
{
    int min_d = (gameplay_mode == WAR_GAMEPLAY_NEW_EXPERIENCE) ? WAR_AI_EASY
                                                               : WAR_AI_CLASSIC;
    int span = WAR_AI_HARD - min_d + 1;
    int d = clamp_difficulty_for_mode(diff, gameplay_mode);

    return min_d + ((d - min_d + (dir < 0 ? span - 1 : 1)) % span);
}

static void sync_new_exp_difficulty_limits(int gameplay_mode)
{
    int i;

    option_difficulty =
        clamp_difficulty_for_mode(option_difficulty, gameplay_mode);
    coop_difficulty = (uint8_t)clamp_difficulty_for_mode((int)coop_difficulty,
                                                         gameplay_mode);
    custom_temp_difficulty = (uint8_t)clamp_difficulty_for_mode(
        (int)custom_temp_difficulty, gameplay_mode);
    custom_lan_config.difficulty = (uint8_t)clamp_difficulty_for_mode(
        (int)custom_lan_config.difficulty, gameplay_mode);
    lan_config.difficulty = (uint8_t)clamp_difficulty_for_mode(
        (int)lan_config.difficulty, gameplay_mode);
    for (i = 0; i < 4; i++) {
        custom_lan_config.slot_diff[i] = (uint8_t)clamp_difficulty_for_mode(
            (int)custom_lan_config.slot_diff[i], gameplay_mode);
        lan_config.slot_diff[i] = (uint8_t)clamp_difficulty_for_mode(
            (int)lan_config.slot_diff[i], gameplay_mode);
    }
}

static int gameplay_mode_locked(void)
{
    return gameplay.session != NULL;
}

static void save_host_settings(void)
{
    WarSettings settings;
    char path[1024];
    int i;

    if (!settings_persist_enabled || !resolve_settings_path(path, sizeof(path))) {
        return;
    }
    war_settings_defaults(&settings);
    settings.speed = snap_game_speed(option_speed);
    settings.scroll_speed = snap_scroll_speed(option_scroll_speed);
    settings.key_scroll_speed = snap_scroll_speed(option_key_scroll_speed);
    settings.controls_new = option_controls_new ? 1 : 0;
    settings.gameplay_new =
        (option_gameplay_new >= 0 &&
         option_gameplay_new <= WAR_GAMEPLAY_NEW_EXPERIENCE)
            ? option_gameplay_new
            : WAR_GAMEPLAY_NEW;
    settings.difficulty =
        clamp_difficulty_for_mode(option_difficulty, settings.gameplay_new);
    settings.pop_limit = option_pop_limit;
    for (i = 0; i < 4; i++) {
        settings.volumes[i] = option_volumes[i];
    }
    settings.language = option_language < 0 || option_language >= OPTION_LANG_COUNT
                            ? 0
                            : option_language;
    settings.graphics_mode = option_mode;
    settings.graphics_size = option_size;
    settings.graphics_new = option_graphics_new ? 1 : 0;
    settings.graphics_scale = option_graphics_scale;
    for (i = 0; i < WAR_BUILDING_BIND_COUNT; i++) {
        settings.building_keys[i] = option_building_keys[i];
    }
    snprintf(settings.player_name, sizeof(settings.player_name), "%s",
             option_player_name[0] ? option_player_name : "PLAYER");
    settings.unlocked_human = (int)mission_unlock_count[0];
    settings.unlocked_orc = (int)mission_unlock_count[1];
    war_settings_save(&settings, path);
}

static void load_host_settings(void)
{
    WarSettings settings;
    char path[1024];
    const char *env_name;
    int i;

    war_settings_defaults(&settings);
    if (resolve_settings_path(path, sizeof(path)) &&
        war_settings_load(&settings, path)) {
        fprintf(stderr, "settings loaded: path=%s speed=%d controls=%s gameplay=%s diff=%s\n",
                path, settings.speed, settings.controls_new ? "NEW" : "CLASSIC",
                gameplay_mode_label(settings.gameplay_new),
                war_ai_difficulty_name((uint8_t)settings.difficulty));
    }
    option_speed = snap_game_speed(settings.speed);
    option_scroll_speed = snap_scroll_speed(settings.scroll_speed);
    option_key_scroll_speed = snap_scroll_speed(settings.key_scroll_speed);
    option_controls_new = settings.controls_new;
    option_gameplay_new = settings.gameplay_new;
    option_difficulty =
        clamp_difficulty_for_mode(settings.difficulty, option_gameplay_new);
    option_pop_limit = settings.pop_limit;
    for (i = 0; i < 4; i++) {
        option_volumes[i] = settings.volumes[i];
    }
    option_language =
        (settings.language >= 0 && settings.language < OPTION_LANG_COUNT)
            ? settings.language
            : 0;
    option_mode = settings.graphics_mode;
    option_size = settings.graphics_size;
    option_graphics_new = settings.graphics_new ? 1 : 0;
    option_graphics_scale = settings.graphics_scale;
    for (i = 0; i < WAR_BUILDING_BIND_COUNT; i++) {
        option_building_keys[i] = settings.building_keys[i];
    }
    snprintf(option_player_name, sizeof(option_player_name), "%s",
             settings.player_name[0] ? settings.player_name : "PLAYER");
    if (settings.unlocked_human >= 1 &&
        settings.unlocked_human <= MAX_CAMPAIGN_MISSIONS) {
        mission_unlock_count[0] = (unsigned int)settings.unlocked_human;
    }
    if (settings.unlocked_orc >= 1 &&
        settings.unlocked_orc <= MAX_CAMPAIGN_MISSIONS) {
        mission_unlock_count[1] = (unsigned int)settings.unlocked_orc;
    }
    env_name = getenv("WAR_NET_NAME");
    if (env_name && *env_name) {
        size_t ni = 0;

        while (env_name[ni] && ni < WAR_PLAYER_NAME_MAX) {
            unsigned char ch = (unsigned char)env_name[ni];

            option_player_name[ni] =
                (ch >= 32 && ch < 127) ? (char)ch : ' ';
            ni++;
        }
        option_player_name[ni] = '\0';
    }
}

static int effective_game_speed(void)
{
    return mp_match_speed > 0 ? mp_match_speed : option_speed;
}

static int effective_pop_limit(void)
{
    return mp_match_pop_limit >= 0 ? mp_match_pop_limit : option_pop_limit;
}

static int effective_gameplay_new(void)
{
    return mp_match_gameplay_new >= 0 ? mp_match_gameplay_new
                                      : option_gameplay_new;
}

static int effective_difficulty(void)
{
    return mp_match_difficulty >= 0 ? mp_match_difficulty : option_difficulty;
}

static int mp_gameplay_options_locked(void)
{
    return gameplay.session != NULL &&
           (gameplay.session->sim.coop_mode || lan_session_active);
}

static int difficulty_option_locked(void)
{
    return gameplay.session != NULL;
}

static void mp_clear_match_overrides(void)
{
    mp_match_speed = 0;
    mp_match_pop_limit = -1;
    mp_match_gameplay_new = -1;
    mp_match_difficulty = -1;
}

static void set_scroll_speed(int value)
{
    value = snap_scroll_speed(value);
    if (value == option_scroll_speed) {
        return;
    }
    option_scroll_speed = value;
    if (gameplay.session) {
        war_gameplay_set_scroll_speed(&gameplay, option_scroll_speed);
        war_gameplay_set_key_scroll_speed(&gameplay, option_key_scroll_speed);
    }
    save_host_settings();
    fprintf(stderr, "scroll speed: %d\n", option_scroll_speed);
}

static void set_key_scroll_speed(int value)
{
    value = snap_scroll_speed(value);
    if (value == option_key_scroll_speed) {
        return;
    }
    option_key_scroll_speed = value;
    if (gameplay.session) {
        war_gameplay_set_key_scroll_speed(&gameplay, option_key_scroll_speed);
    }
    save_host_settings();
    fprintf(stderr, "key scroll speed: %d\n", option_key_scroll_speed);
}

static void reset_sim_clock(void)
{
    sim_clock_ready = 0;
    sim_last_ms = 0;
    sim_tick_accumulator = 0.0;
}

static void set_game_speed(int value)
{
    value = snap_game_speed(value);
    if (value == option_speed) {
        return;
    }
    option_speed = value;
    reset_sim_clock();
    save_host_settings();
    fprintf(stderr, "game speed: %d (%.2f Hz)\n", option_speed,
            war_sim_speed_hz(option_speed));
}

static void advance_session_frame(WarSession *session)
{
    Uint32 now;
    Uint32 elapsed;
    double hz;
    int steps;

    if (!session) {
        return;
    }
    now = SDL_GetTicks();
    if (!sim_clock_ready) {
        if (session->packets.lockstep_enabled &&
            !war_packet_lockstep_can_advance(&session->packets,
                                             session->sim.tick)) {
            return;
        }
        sim_clock_ready = 1;
        sim_last_ms = now;
        war_session_frame(session);
        return;
    }
    elapsed = now - sim_last_ms;
    sim_last_ms = now;
    hz = war_sim_speed_hz(effective_game_speed());
    sim_tick_accumulator += (double)elapsed * hz / 1000.0;
    if (sim_tick_accumulator > 8.0) {
        sim_tick_accumulator = 8.0;
    }
    steps = 0;
    while (sim_tick_accumulator >= 1.0 && steps < 8) {
        if (session->packets.lockstep_enabled &&
            !war_packet_lockstep_can_advance(&session->packets,
                                             session->sim.tick)) {
            sim_tick_accumulator = 0.0;
            break;
        }
        war_session_frame(session);
        sim_tick_accumulator -= 1.0;
        steps++;
    }
}

static int load_menu_dialog(const unsigned char *war, size_t war_size,
                            unsigned int id, const char *name, WarDialog *dialog)
{
    if (!war_dialog_load(war, war_size, id, dialog)) {
        fprintf(stderr, "%s: cannot decode resource %04x\n", name, id);
        return 0;
    }
    if (id == MAIN_MENU_ID) {
        static const char sp_txt[] = "@1S@2ingleplayer";
        static const char replay_txt[] = "Replay introduction";
        static const char quit_txt[] = "Quit to DOS";
        size_t extra = sizeof(sp_txt) + sizeof(replay_txt) + sizeof(quit_txt);
        unsigned char *buf = (unsigned char *)realloc(dialog->data,
                                                     dialog->size + extra);
        int i;

        if (buf) {
            size_t off_sp = dialog->size;
            size_t off_rep = off_sp + sizeof(sp_txt);
            size_t off_quit = off_rep + sizeof(replay_txt);

            memcpy(buf + off_sp, sp_txt, sizeof(sp_txt));
            memcpy(buf + off_rep, replay_txt, sizeof(replay_txt));
            memcpy(buf + off_quit, quit_txt, sizeof(quit_txt));
            dialog->data = buf;
            dialog->size += extra;
            for (i = 0; i < dialog->count; i++) {
                if (dialog->items[i].code == 0) {
                    dialog->items[i].text = (uint32_t)off_sp;
                } else if (dialog->items[i].code == 2) {
                    dialog->items[i].hotkey = 0;
                    dialog->items[i].text = (uint32_t)off_rep;
                } else if (dialog->items[i].code == 3) {
                    dialog->items[i].hotkey = 0;
                    dialog->items[i].text = (uint32_t)off_quit;
                }
            }
        } else {
            for (i = 0; i < dialog->count; i++) {
                if (dialog->items[i].code == 2 || dialog->items[i].code == 3) {
                    dialog->items[i].hotkey = 0;
                }
            }
        }
    }
    war_dialog_set_origin(dialog, 0, DIALOG_ORIGIN_Y);
    fprintf(stderr, "%s: %d items\n", name, dialog->count);
    return 1;
}

static uint32_t add_dialog_string(unsigned char *data, size_t *used,
                                  const char *text)
{
    uint32_t offset = (uint32_t)*used;
    size_t length = strlen(text) + 1;

    memcpy(data + *used, text, length);
    *used += length;
    return offset;
}

static int mission_unlock_all(void)
{
    const char *text = getenv("WAR_NATIVE_TEST_UNLOCK_ALL");

    if (text && *text && strcmp(text, "0") != 0) {
        return 1;
    }
    return mission_unlock_debug == 1;
}

static unsigned int mission_count(unsigned int race)
{
    if (mission_unlock_all()) {
        return MAX_CAMPAIGN_MISSIONS;
    }
    if (race > 1) {
        return 1;
    }
    return mission_unlock_count[race];
}

static void unlock_next_mission(unsigned int race, unsigned int mission)
{
    if (race > 1 || mission == 0 || mission >= MAX_CAMPAIGN_MISSIONS) {
        return;
    }
    if (mission < mission_unlock_count[race]) {
        return;
    }
    mission_unlock_count[race] = mission + 1;
    save_host_settings();
    fprintf(stderr, "mission unlock: race=%s mission=%u now=%u\n",
            race ? "orc" : "human", mission, mission_unlock_count[race]);
}

static const char *const human_mission_names[MAX_CAMPAIGN_MISSIONS] = {
    "WESTFALL",
    "GRAND HAMLET",
    "KYROSS",
    "THE DEADMINES",
    "ELWYNN FOREST",
    "NORTHSHIRE ABBEY",
    "SUNNYGLADE",
    "MEDIVH",
    "BLACK MORASS",
    "TEMPLE OF DAMNED",
    "ROCKARD & STONARD",
    "BLACKROCK SPIRE"
};

static const char *const orc_mission_names[MAX_CAMPAIGN_MISSIONS] = {
    "SWAMP OF SORROWS",
    "THE BORDERLANDS",
    "GRAND HAMLET",
    "THE DEADMINES",
    "REDRIDGE MTS",
    "SUNNYGLADE",
    "BLACK MORASS",
    "NORTHSHIRE ABBEY",
    "NORTHERN ELWYNN",
    "HUMAN HEARTLAND",
    "GOLDSHIRE/MOONBRK",
    "STORMWIND KEEP"
};

static const char *campaign_mission_name(unsigned int race,
                                         unsigned int mission)
{
    char key[32];
    const char *fallback;

    if (mission == 0 || mission > MAX_CAMPAIGN_MISSIONS) {
        return "";
    }
    fallback = race ? orc_mission_names[mission - 1]
                    : human_mission_names[mission - 1];
    snprintf(key, sizeof(key), "mission.name.%s.%02u",
             race ? "orc" : "human", mission);
    return war_loc_get(key, fallback);
}

static void mp_add_item(WarDialog *dialog, unsigned char *data, size_t *used,
                        int x, int y, int w, int h, uint16_t code, int hotkey,
                        const char *label, uint16_t art, uint16_t art_pressed,
                        uint16_t text_scale);

static void build_campaign_dialog(WarDialog *dialog, int *ready)
{
    unsigned char *data;
    size_t used = 0;

    if (!dialog) {
        if (ready) {
            *ready = 0;
        }
        return;
    }
    if (dialog->data) {
        war_dialog_free(dialog);
    } else {
        memset(dialog, 0, sizeof(*dialog));
    }
    data = (unsigned char *)malloc(1024);
    if (!data) {
        if (ready) {
            *ready = 0;
        }
        return;
    }
    memset(data, 0, 1024);
    dialog->data = data;
    dialog->size = 1024;
    dialog->layer = 0;
    dialog->x = 0;
    dialog->y = 0;
    dialog->text_count = 0;

    /* Index 0: Human (left card), Index 1: Orcs (right card), Index 2: Custom Game, Index 3: Back */
    mp_add_item(dialog, data, &used, 12, 32, 144, 92, 1, 'H',
                war_loc_get("ui.campaign.human_btn", "@1H@2uman Campaign"), 0,
                0, 0);
    mp_add_item(dialog, data, &used, 164, 32, 144, 92, 0, 'O',
                war_loc_get("ui.campaign.orc_btn", "@1O@2rc Campaign"), 0, 0,
                0);
    mp_add_item(dialog, data, &used, 12, 132, 296, 34, 2, 'U',
                war_loc_get("ui.campaign.custom_btn", "C@1u@2stom Game"), 0, 0,
                0);
    mp_add_item(dialog, data, &used, 106, 172, 108, 16, 3, 'B',
                war_loc_get("ui.common.back", "@1B@2ack"), 0, 0, 120);
    dialog->size = used;
    if (ready) {
        *ready = 1;
    }
    fprintf(stderr, "choose campaign: %d items\n", dialog->count);
}

static void build_mission_dialog(WarDialog *dialog, unsigned int race)
{
    unsigned char *data;
    size_t used = 0;
    unsigned int count = mission_count(race);
    unsigned int mission;
    char text[64];

    if (!dialog) {
        return;
    }
    if (dialog->data) {
        war_dialog_free(dialog);
    } else {
        memset(dialog, 0, sizeof(*dialog));
    }
    data = (unsigned char *)malloc(2048);
    if (!data) {
        fprintf(stderr, "mission dialog: allocation failed\n");
        return;
    }
    memset(data, 0, 2048);
    dialog->data = data;
    dialog->size = 2048;
    dialog->layer = 0;
    dialog->x = 0;
    dialog->y = 0;
    dialog->text_count = 0;

    for (mission = 1; mission <= count && mission <= MAX_CAMPAIGN_MISSIONS;
         mission++) {
        int ry = 44 + (int)(mission - 1u) * 12;

        snprintf(text, sizeof(text), "@1%02u@2 %s", mission,
                 campaign_mission_name(race, mission));
        mp_add_item(dialog, data, &used, 12, ry, 185, 11, (uint16_t)mission, 0,
                    text, 0, 0, 100);
    }

    /* Header Race toggle & Options button */
    mp_add_item(dialog, data, &used, 138, 7, 52, 13, MISSION_RACE_TOGGLE_CODE,
                'R',
                race ? war_loc_get("ui.race.orc", "Orc")
                     : war_loc_get("ui.race.human", "Human"),
                0, 0, 105);
    mp_add_item(dialog, data, &used, 192, 7, 48, 13, MISSION_OPTIONS_CODE, 'O',
                war_loc_get("ui.main.options", "Options"), 0, 0, 105);

    /* Right column controls: AI Difficulty, Mode, Play Latest, Back */
    snprintf(text, sizeof(text), "AI: %s",
             war_ai_difficulty_name((uint8_t)clamp_difficulty_for_mode(
                 option_difficulty, option_gameplay_new)));
    mp_add_item(dialog, data, &used, 205, 133, 107, 13, MISSION_DIFF_CODE, 'D',
                text, 0, 0, 105);
    snprintf(text, sizeof(text), "MODE:%s",
             option_gameplay_new == WAR_GAMEPLAY_NEW_EXPERIENCE
                 ? "NEW EXP"
                 : (option_gameplay_new == WAR_GAMEPLAY_CLASSIC ? "CLASSIC"
                                                                : "NEW"));
    mp_add_item(dialog, data, &used, 205, 148, 107, 13, MISSION_MODE_CODE, 'G',
                text, 0, 0, 105);
    snprintf(text, sizeof(text),
             war_loc_get("ui.missions.play_fmt", "@1P@2lay %02u"),
             count > 0 ? count : 1u);
    mp_add_item(dialog, data, &used, 205, 164, 107, 14,
                MISSION_PLAY_LATEST_CODE, 'S', text, 0, 0, 115);
    mp_add_item(dialog, data, &used, 205, 180, 107, 13, MISSION_BACK_CODE, 'B',
                war_loc_get("ui.common.back", "@1B@2ack"), 0, 0, 115);

    dialog->size = used;
    fprintf(stderr, "mission menu: race=%s unlocked=%u items=%d all=%d\n",
            race ? "orc" : "human", count, dialog->count,
            mission_unlock_all());
}

static void option_reset_dialog(WarDialog *dialog, unsigned char *data, size_t cap)
{
    if (dialog->data) {
        war_dialog_free(dialog);
    } else {
        memset(dialog, 0, sizeof(*dialog));
    }
    memset(data, 0, cap);
    dialog->data = data;
    dialog->size = cap;
    dialog->layer = 0;
    dialog->x = 0;
    dialog->y = DIALOG_ORIGIN_Y;
}

static void option_add_item(WarDialog *dialog, unsigned char *data, size_t *used,
                            int x, int y, uint16_t code, int hotkey,
                            const char *label, int w)
{
    WarDialogItem *item;

    if (dialog->count >= WAR_DIALOG_MAX_ITEMS) {
        return;
    }
    item = &dialog->items[dialog->count];
    item->kind = 0;
    item->flags = 0;
    item->x = (int16_t)x;
    item->y = (int16_t)y;
    item->result = 0;
    item->code = code;
    item->art = 0;
    item->art_pressed = 0;
    item->text = add_dialog_string(data, used, label);
    item->id = code;
    item->hotkey = (uint16_t)hotkey;
    item->w = (int16_t)w;
    item->h = 14;
    item->text_scale = 0;
    dialog->count++;
}

static int game_option_scaled_dim(int value)
{
    return (value * GAME_OPTION_BUTTON_SCALE + 50) / 100;
}

static void option_add_game_item(WarDialog *dialog, unsigned char *data,
                                 size_t *used, int x, int y, uint16_t code,
                                 int hotkey, const char *label, int w)
{
    WarDialogItem *item;
    int scaled_w = game_option_scaled_dim(w);
    int scaled_h = game_option_scaled_dim(15);

    option_add_item(dialog, data, used, x + (w - scaled_w) / 2,
                    y + (15 - scaled_h) / 2, code, hotkey, label, scaled_w);
    if (!dialog || dialog->count == 0) {
        return;
    }
    item = &dialog->items[dialog->count - 1];
    item->h = (int16_t)scaled_h;
    if (w >= 100) {
        item->art = WAR_UI_BITMAP_GAME_F1;
        item->art_pressed = WAR_UI_BITMAP_GAME_F2;
    } else {
        item->art = WAR_UI_BITMAP_GAME_F3;
        item->art_pressed = WAR_UI_BITMAP_GAME_F4;
    }
}

static void option_add_text_type(WarDialog *dialog, unsigned char *data,
                                 size_t *used, int x, int y, const char *label,
                                 int type)
{
    WarDialogText *text;

    if (dialog->text_count >= WAR_DIALOG_MAX_TEXTS) {
        return;
    }
    text = &dialog->texts[dialog->text_count];
    text->type = (uint16_t)type;
    text->x = (int16_t)x;
    text->y = (int16_t)y;
    text->text = add_dialog_string(data, used, label);
    dialog->text_count++;
}

static void option_add_text(WarDialog *dialog, unsigned char *data, size_t *used,
                            int x, int y, const char *label)
{
    option_add_text_type(dialog, data, used, x, y, label, 0);
}

static const char *option_mark(int selected)
{
    return selected ? "[X]" : "[ ]";
}

static void prepare_game_dialog(WarDialog *dialog);
static void prepare_game_options_dialog(WarDialog *dialog);

static int next_pop_limit(int current)
{
    int n = (int)(sizeof(option_pop_presets) / sizeof(option_pop_presets[0]));
    int i;

    for (i = 0; i < n; i++) {
        if (option_pop_presets[i] == current) {
            return option_pop_presets[(i + 1) % n];
        }
    }
    return option_pop_presets[0];
}

static void format_pop_limit_label(int limit, char *buf, size_t cap)
{
    if (limit <= 0) {
        snprintf(buf, cap, "%s",
                 war_loc_get("ui.options.pop_limit_off", "POP LIMIT: OFF"));
    } else {
        snprintf(buf, cap,
                 war_loc_get("ui.options.pop_limit_fmt", "POP LIMIT: %d"),
                 limit);
    }
}

static void format_speed_label(int speed, char *buf, size_t cap)
{
    if (speed == 30) {
        snprintf(buf, cap, "%s",
                 war_loc_get("ui.options.speed_normal", "30 (NORMAL)"));
    } else {
        snprintf(buf, cap, "%d", speed);
    }
}

static void format_scroll_speed_label(int speed, char *buf, size_t cap)
{
    if (speed == 50) {
        snprintf(buf, cap, "%s",
                 war_loc_get("ui.options.scroll_normal", "50 (NORMAL)"));
    } else {
        snprintf(buf, cap, "%d", speed);
    }
}

static void format_key_label(int key, char *buf, size_t cap)
{
    if (key == 0) {
        snprintf(buf, cap, "%s", war_loc_get("ui.keys.none", "-"));
    } else if (key == ' ') {
        snprintf(buf, cap, "SPACE");
    } else if (key == '\t') {
        snprintf(buf, cap, "TAB");
    } else if (key > 32 && key < 127) {
        snprintf(buf, cap, "%c", (char)key);
    } else {
        snprintf(buf, cap, "#%d", key);
    }
}

static void option_add_styled_item(WarDialog *dialog, unsigned char *data,
                                   size_t *used, int x, int y, uint16_t code,
                                   int hotkey, const char *label, int w)
{
    WarDialogItem *item;

    option_add_item(dialog, data, used, x, y, code, hotkey, label, w);
    if (!dialog || dialog->count == 0) {
        return;
    }
    item = &dialog->items[dialog->count - 1];
    item->h = 15;
    item->text_scale = 0;
    if (w >= 160) {
        item->art = 0xef;
        item->art_pressed = 0xf0;
        item->w = 192;
    } else if (w >= 90) {
        item->art = 0xf1;
        item->art_pressed = 0xf2;
        item->w = 112;
    } else {
        item->art = 0xf3;
        item->art_pressed = 0xf4;
        item->w = 54;
    }
}

static void build_options_dialog(void)
{
    unsigned char *data = (unsigned char *)malloc(1024);
    size_t used = 0;
    int show_coop_roles =
        (options_return_state == UI_STATE_LOBBY) ||
        (gameplay.session && gameplay.session->sim.coop_mode);

    if (!data) {
        fprintf(stderr, "options dialog: allocation failed\n");
        options_ready = 0;
        return;
    }
    option_reset_dialog(&options_dialog, data, 1024);
    options_dialog.y = 0;
    mp_add_item(&options_dialog, data, &used, 10, 30, 148, 42,
                OPTION_GRAPHICS_CODE, 'G',
                war_loc_get("ui.options.graphics", "GRAPHICS"), 0, 0, 0);
    mp_add_item(&options_dialog, data, &used, 162, 30, 148, 42,
                OPTION_AUDIO_CODE, 'A',
                war_loc_get("ui.options.audio", "AUDIO"), 0, 0, 0);
    mp_add_item(&options_dialog, data, &used, 10, 76, 148, 42,
                OPTION_GAMEPLAY_CODE, 'P',
                war_loc_get("ui.options.gameplay", "GAMEPLAY"), 0, 0, 0);
    mp_add_item(&options_dialog, data, &used, 162, 76, 148, 42,
                OPTION_LANGUAGE_CODE, 'L',
                war_loc_get("ui.options.language", "LANGUAGE"), 0, 0, 0);
    mp_add_item(&options_dialog, data, &used, 10, 122, 148, 42,
                OPTION_MISC_CODE, 'O',
                war_loc_get("ui.options.other", "OTHER"), 0, 0, 0);
    if (show_coop_roles) {
        mp_add_item(&options_dialog, data, &used, 162, 122, 148, 42,
                    OPTION_COOP_ROLES_CODE, 'U',
                    war_loc_get("ui.coop.roles_btn", "CO-OP UNITS"), 0, 0, 0);
    }
    mp_add_item(&options_dialog, data, &used, 106, 174, 108, 16,
                OPTION_BACK_CODE, 'B',
                war_loc_get("ui.common.back", "@1B@2ack"), 0, 0, 120);
    options_dialog.size = used;
    options_ready = 1;
    fprintf(stderr, "options menu: %d items\n", options_dialog.count);
}

static const char *graphics_scale_name(int mode)
{
    if (mode == WAR_GRAPHICS_SCALE_INTEGER) {
        return "INTEGER";
    }
    if (mode == WAR_GRAPHICS_SCALE_SHARP) {
        return "SHARP";
    }
    return "OFF";
}

static const char *graphics_scale_loc_value(int mode)
{
    if (mode == WAR_GRAPHICS_SCALE_INTEGER) {
        return war_loc_get("ui.options.scale_integer", "INTEGER");
    }
    if (mode == WAR_GRAPHICS_SCALE_SHARP) {
        return war_loc_get("ui.options.scale_sharp", "SHARP");
    }
    return war_loc_get("ui.options.scale_off", "OFF");
}

static void apply_sdl_scale_mode(SDL_Renderer *renderer, SDL_Texture *tex,
                                 int scale_mode)
{
    if (renderer) {
        SDL_RenderSetIntegerScale(
            renderer,
            scale_mode == WAR_GRAPHICS_SCALE_INTEGER ? SDL_TRUE : SDL_FALSE);
    }
    if (tex) {
        SDL_SetTextureScaleMode(
            tex, scale_mode == WAR_GRAPHICS_SCALE_SHARP
                     ? SDL_ScaleModeBest
                     : SDL_ScaleModeNearest);
    }
}

static void build_graphics_dialog(void)
{
    unsigned char *data = (unsigned char *)malloc(1024);
    size_t used = 0;
    char text[96];

    if (!data) {
        fprintf(stderr, "graphics dialog: allocation failed\n");
        graphics_ready = 0;
        return;
    }
    option_reset_dialog(&graphics_dialog, data, 1024);
    graphics_dialog.y = 0;
    snprintf(text, sizeof(text), "%s %s", option_mark(option_mode == 0),
             war_loc_get("ui.options.windowed", "WINDOWED"));
    mp_add_item(&graphics_dialog, data, &used, 14, 55, 181, 14,
                OPTION_MODE_BASE + 0, 'W', text, 0, 0, 110);
    snprintf(text, sizeof(text), "%s %s", option_mark(option_mode == 1),
             war_loc_get("ui.options.fullscreen", "FULLSCREEN"));
    mp_add_item(&graphics_dialog, data, &used, 14, 71, 181, 14,
                OPTION_MODE_BASE + 1, 'F', text, 0, 0, 110);
    snprintf(text, sizeof(text), "%s %s", option_mark(option_mode == 2),
             war_loc_get("ui.options.borderless", "BORDERLESS"));
    mp_add_item(&graphics_dialog, data, &used, 14, 87, 181, 14,
                OPTION_MODE_BASE + 2, 'D', text, 0, 0, 110);
    snprintf(text, sizeof(text), "%d X %d %s",
             option_sizes[option_size].w, option_sizes[option_size].h,
             res_dropdown_open ? "^" : "v");
    mp_add_item(&graphics_dialog, data, &used, 14, 112, 181, 15,
                OPTION_RESOLUTION_CODE, 'R', text, 0, 0, 115);
    snprintf(text, sizeof(text),
             war_loc_get("ui.options.mode_fmt", "MODE: %s"),
             option_graphics_new ? "NEW" : "CLASSIC");
    mp_add_item(&graphics_dialog, data, &used, 14, 141, 181, 15,
                OPTION_GRAPHICS_STYLE_CODE, 'M', text, 0, 0, 115);
    snprintf(text, sizeof(text),
             war_loc_get("ui.options.scale_fmt", "SCALE: %s"),
             graphics_scale_loc_value(option_graphics_scale));
    mp_add_item(&graphics_dialog, data, &used, 14, 159, 181, 15,
                OPTION_GRAPHICS_SCALE_CODE, 'S', text, 0, 0, 115);
    mp_add_item(&graphics_dialog, data, &used, 205, 178, 107, 16,
                OPTION_BACK_CODE, 'B',
                war_loc_get("ui.common.back", "@1B@2ack"), 0, 0, 120);
    graphics_dialog.size = used;
    graphics_ready = 1;
    fprintf(stderr,
            "graphics menu: mode=%s size=%dx%d style=%s scale=%s items=%d\n",
            option_mode_names[option_mode], option_sizes[option_size].w,
            option_sizes[option_size].h,
            option_graphics_new ? "NEW" : "CLASSIC",
            graphics_scale_name(option_graphics_scale), graphics_dialog.count);
}

static void build_resolution_dialog(void)
{
    unsigned char *data = (unsigned char *)malloc(1024);
    size_t used = 0;
    char text[96];
    int i;

    if (!data) {
        fprintf(stderr, "resolution dialog: allocation failed\n");
        resolution_ready = 0;
        return;
    }
    option_reset_dialog(&resolution_dialog, data, 1024);
    resolution_dialog.y = 0;
    for (i = 0; i < OPTION_SIZE_COUNT && i < 8; i++) {
        snprintf(text, sizeof(text), "%s %dX%d",
                 option_mark(option_size == i),
                 option_sizes[i].w, option_sizes[i].h);
        mp_add_item(&resolution_dialog, data, &used, 14, 46 + i * 17, 181, 15,
                    OPTION_SIZE_BASE + (uint16_t)i, '1' + i, text, 0, 0, 115);
    }
    mp_add_item(&resolution_dialog, data, &used, 205, 178, 107, 16,
                OPTION_BACK_CODE, 'B',
                war_loc_get("ui.common.back", "@1B@2ack"), 0, 0, 120);
    resolution_dialog.size = used;
    resolution_ready = 1;
    fprintf(stderr, "resolution menu: selected=%dx%d items=%d\n",
            option_sizes[option_size].w, option_sizes[option_size].h,
            resolution_dialog.count);
}

static void build_audio_dialog(void)
{
    unsigned char *data = (unsigned char *)malloc(1024);
    size_t used = 0;
    int i;

    if (!data) {
        fprintf(stderr, "audio dialog: allocation failed\n");
        audio_ready = 0;
        return;
    }
    option_reset_dialog(&audio_dialog, data, 1024);
    audio_dialog.y = 0;
    for (i = 0; i < 4; i++) {
        mp_add_item(&audio_dialog, data, &used, 18, 60 + i * 35, 173, 12,
                    OPTION_VOLUME_BASE + (uint16_t)i, '1' + i, "", 0, 0, 0);
    }
    mp_add_item(&audio_dialog, data, &used, 205, 178, 107, 16,
                OPTION_BACK_CODE, 'B',
                war_loc_get("ui.common.back", "@1B@2ack"), 0, 0, 120);
    audio_dialog.size = used;
    audio_ready = 1;
    fprintf(stderr, "audio menu: master=%d music=%d sounds=%d voice=%d items=%d\n",
            option_volumes[0], option_volumes[1], option_volumes[2],
            option_volumes[3], audio_dialog.count);
}

static void build_language_dialog(void)
{
    unsigned char *data = (unsigned char *)malloc(1024);
    size_t used = 0;
    char text[96];
    int i;

    if (!data) {
        fprintf(stderr, "language dialog: allocation failed\n");
        language_ready = 0;
        return;
    }
    option_reset_dialog(&language_dialog, data, 1024);
    language_dialog.y = 0;
    for (i = 0; i < OPTION_LANG_COUNT; i++) {
        snprintf(text, sizeof(text), "%s %s",
                 option_mark(option_language == i), option_language_names[i]);
        mp_add_item(&language_dialog, data, &used, 14, 50 + i * 30, 181, 24,
                    OPTION_LANG_BASE + (uint16_t)i, '1' + i, text, 0, 0, 125);
    }
    mp_add_item(&language_dialog, data, &used, 205, 178, 107, 16,
                OPTION_BACK_CODE, 'B',
                war_loc_get("ui.common.back", "@1B@2ack"), 0, 0, 120);
    language_dialog.size = used;
    language_ready = 1;
    fprintf(stderr, "language menu: selected=%s items=%d\n",
            option_language_names[option_language], language_dialog.count);
}

static void build_gameplay_options_dialog(void)
{
    unsigned char *data = (unsigned char *)malloc(1024);
    size_t used = 0;
    char text[96];

    if (!data) {
        fprintf(stderr, "gameplay options dialog: allocation failed\n");
        gameplay_options_ready = 0;
        return;
    }
    option_reset_dialog(&gameplay_options_dialog, data, 1024);
    gameplay_options_dialog.y = 0;
    snprintf(text, sizeof(text),
             war_loc_get("ui.options.gameplay_fmt", "GAMEPLAY: %s"),
             gameplay_mode_label(option_gameplay_new));
    mp_add_item(&gameplay_options_dialog, data, &used, 14, 48, 181, 22,
                OPTION_GAMEPLAY_MODE_CODE, 'G', text, 0, 0, 115);
    snprintf(text, sizeof(text),
             war_loc_get("ui.options.difficulty_fmt", "DIFFICULTY: %s"),
             war_ai_difficulty_name((uint8_t)option_difficulty));
    mp_add_item(&gameplay_options_dialog, data, &used, 14, 76, 181, 22,
                OPTION_DIFFICULTY_CODE, 'D', text, 0, 0, 115);
    format_pop_limit_label(option_pop_limit, text, sizeof(text));
    mp_add_item(&gameplay_options_dialog, data, &used, 14, 104, 181, 22,
                OPTION_POP_LIMIT_CODE, 'P', text, 0, 0, 115);
    mp_add_item(&gameplay_options_dialog, data, &used, 20, 150, 169, 12,
                OPTION_SPEED_CODE, 'S', "", 0, 0, 0);
    mp_add_item(&gameplay_options_dialog, data, &used, 205, 178, 107, 16,
                OPTION_BACK_CODE, 'B',
                war_loc_get("ui.common.back", "@1B@2ack"), 0, 0, 120);
    gameplay_options_dialog.size = used;
    gameplay_options_ready = 1;
    fprintf(stderr, "gameplay menu: mode=%s diff=%s pop=%d speed=%d items=%d\n",
            gameplay_mode_label(option_gameplay_new),
            war_ai_difficulty_name((uint8_t)option_difficulty),
            option_pop_limit, option_speed, gameplay_options_dialog.count);
}

static void build_misc_dialog(void)
{
    unsigned char *data = (unsigned char *)malloc(1024);
    size_t used = 0;
    char text[96];

    if (!data) {
        fprintf(stderr, "misc dialog: allocation failed\n");
        misc_ready = 0;
        return;
    }
    option_reset_dialog(&misc_dialog, data, 1024);
    misc_dialog.y = 0;
    snprintf(text, sizeof(text),
             war_loc_get("ui.options.controls_fmt", "CONTROLS: %s"),
             option_controls_new ? "NEW" : "CLASSIC");
    mp_add_item(&misc_dialog, data, &used, 14, 48, 181, 22,
                OPTION_CONTROLS_CODE, 'C', text, 0, 0, 115);
    mp_add_item(&misc_dialog, data, &used, 14, 74, 181, 22,
                OPTION_KEYBINDINGS_CODE, 'K',
                war_loc_get("ui.options.keybindings", "KEYBINDINGS"), 0, 0,
                115);
    mp_add_item(&misc_dialog, data, &used, 20, 118, 169, 12,
                OPTION_SCROLL_SPEED_CODE, 'S', "", 0, 0, 0);
    mp_add_item(&misc_dialog, data, &used, 20, 156, 169, 12,
                OPTION_KEY_SCROLL_SPEED_CODE, 'Y', "", 0, 0, 0);
    mp_add_item(&misc_dialog, data, &used, 205, 178, 107, 16,
                OPTION_BACK_CODE, 'B',
                war_loc_get("ui.common.back", "@1B@2ack"), 0, 0, 120);
    misc_dialog.size = used;
    misc_ready = 1;
    fprintf(stderr, "misc menu: controls=%s scroll=%d key_scroll=%d items=%d\n",
            option_controls_new ? "NEW" : "CLASSIC", option_scroll_speed,
            option_key_scroll_speed, misc_dialog.count);
}

static void build_keys_dialog(void)
{
    unsigned char *data = (unsigned char *)malloc(1024);
    size_t used = 0;
    int i;

    if (!data) {
        fprintf(stderr, "keybindings dialog: allocation failed\n");
        keys_ready = 0;
        return;
    }
    option_reset_dialog(&keys_dialog, data, 1024);
    keys_dialog.y = 0;
    for (i = 0; i < WAR_BUILDING_BIND_COUNT; i++) {
        char kkey[32];
        char label[64];
        char kname[16];

        snprintf(kkey, sizeof(kkey), "ui.keys.building_%d", i);
        if (keys_capturing_slot == i) {
            snprintf(label, sizeof(label), "%s",
                     war_loc_get("ui.keys.press_key", "PRESS KEY..."));
        } else {
            format_key_label(option_building_keys[i], kname, sizeof(kname));
            snprintf(label, sizeof(label), "%s: %s",
                     war_loc_get(kkey, option_key_rows[i]), kname);
        }
        mp_add_item(&keys_dialog, data, &used, 14, 46 + i * 24, 181, 20,
                    OPTION_KEYS_ROW_CODE + (uint16_t)i, 0, label, 0, 0, 115);
    }
    mp_add_item(&keys_dialog, data, &used, 205, 178, 107, 16,
                OPTION_BACK_CODE, 'B',
                war_loc_get("ui.common.back", "@1B@2ack"), 0, 0, 120);
    keys_dialog.size = used;
    keys_ready = 1;
    fprintf(stderr, "keybindings menu: %d items\n", keys_dialog.count);
}

static void build_game_options_dialog(void)
{
    unsigned char *data = (unsigned char *)malloc(512);
    size_t used = 0;
    int show_coop_roles =
        (gameplay.session && gameplay.session->sim.coop_mode);
    int y0 = show_coop_roles ? 18 : 22;
    int dy = show_coop_roles ? 15 : 17;

    if (!data) {
        fprintf(stderr, "game options dialog: allocation failed\n");
        game_options_ready = 0;
        return;
    }
    option_reset_dialog(&game_options_dialog, data, 512);
    option_add_text(&game_options_dialog, data, &used, 76, 7,
                    war_loc_get("ui.options.title", "OPTIONS"));
    option_add_game_item(&game_options_dialog, data, &used, 20, y0,
                         OPTION_GRAPHICS_CODE, 'G',
                         war_loc_get("ui.options.graphics", "GRAPHICS"), 112);
    option_add_game_item(&game_options_dialog, data, &used, 20, y0 + dy,
                         OPTION_AUDIO_CODE, 'A',
                         war_loc_get("ui.options.audio", "AUDIO"), 112);
    option_add_game_item(&game_options_dialog, data, &used, 20, y0 + dy * 2,
                         OPTION_GAMEPLAY_CODE, 'P',
                         war_loc_get("ui.options.gameplay", "GAMEPLAY"), 112);
    option_add_game_item(&game_options_dialog, data, &used, 20, y0 + dy * 3,
                         OPTION_LANGUAGE_CODE, 'L',
                         war_loc_get("ui.options.language", "LANGUAGE"), 112);
    option_add_game_item(&game_options_dialog, data, &used, 20, y0 + dy * 4,
                         OPTION_MISC_CODE, 'O',
                         war_loc_get("ui.options.other", "OTHER"), 112);
    if (show_coop_roles) {
        option_add_game_item(&game_options_dialog, data, &used, 20, y0 + dy * 5,
                             OPTION_COOP_ROLES_CODE, 'U',
                             war_loc_get("ui.coop.roles_btn", "CO-OP UNITS"),
                             112);
    }
    option_add_game_item(&game_options_dialog, data, &used, 49, 113,
                         OPTION_BACK_CODE, 'B',
                         war_loc_get("ui.common.back", "BACK"), 54);
    game_options_dialog.size = used;
    prepare_game_options_dialog(&game_options_dialog);
    game_options_ready = 1;
    fprintf(stderr, "game options menu: %d items\n",
            game_options_dialog.count);
}

static void build_game_graphics_dialog(void)
{
    unsigned char *data = (unsigned char *)malloc(1024);
    size_t used = 0;
    char text[96];

    if (!data) {
        fprintf(stderr, "game graphics dialog: allocation failed\n");
        game_graphics_ready = 0;
        return;
    }
    option_reset_dialog(&game_graphics_dialog, data, 1024);
    option_add_text(&game_graphics_dialog, data, &used, 76, 7,
                    war_loc_get("ui.options.graphics", "GRAPHICS"));
    snprintf(text, sizeof(text), "%s %s", option_mark(option_mode == 0),
             war_loc_get("ui.options.windowed", "WINDOWED"));
    option_add_game_item(&game_graphics_dialog, data, &used, 21, 19,
                         OPTION_MODE_BASE + 0, 'W', text, 112);
    snprintf(text, sizeof(text), "%s %s", option_mark(option_mode == 1),
             war_loc_get("ui.options.fullscreen", "FULLSCREEN"));
    option_add_game_item(&game_graphics_dialog, data, &used, 21, 34,
                         OPTION_MODE_BASE + 1, 'F', text, 112);
    snprintf(text, sizeof(text), "%s %s", option_mark(option_mode == 2),
             war_loc_get("ui.options.borderless", "BORDERLESS"));
    option_add_game_item(&game_graphics_dialog, data, &used, 21, 49,
                         OPTION_MODE_BASE + 2, 'D', text, 112);
    snprintf(text, sizeof(text), "%d X %d %s",
             option_sizes[option_size].w, option_sizes[option_size].h,
             res_dropdown_open ? "^" : "v");
    option_add_game_item(&game_graphics_dialog, data, &used, 21, 64,
                         OPTION_RESOLUTION_CODE, 'R', text, 112);
    snprintf(text, sizeof(text),
             war_loc_get("ui.options.mode_fmt", "MODE: %s"),
             option_graphics_new ? "NEW" : "CLASSIC");
    option_add_game_item(&game_graphics_dialog, data, &used, 21, 79,
                         OPTION_GRAPHICS_STYLE_CODE, 'M', text, 112);
    snprintf(text, sizeof(text),
             war_loc_get("ui.options.scale_fmt", "SCALE: %s"),
             graphics_scale_loc_value(option_graphics_scale));
    option_add_game_item(&game_graphics_dialog, data, &used, 21, 94,
                         OPTION_GRAPHICS_SCALE_CODE, 'S', text, 112);
    option_add_game_item(&game_graphics_dialog, data, &used, 49, 113,
                         OPTION_BACK_CODE, 'B',
                         war_loc_get("ui.common.back", "BACK"), 54);
    game_graphics_dialog.size = used;
    prepare_game_options_dialog(&game_graphics_dialog);
    game_graphics_ready = 1;
    fprintf(stderr,
            "game graphics menu: mode=%s size=%dx%d style=%s scale=%s items=%d\n",
            option_mode_names[option_mode], option_sizes[option_size].w,
            option_sizes[option_size].h,
            option_graphics_new ? "NEW" : "CLASSIC",
            graphics_scale_name(option_graphics_scale),
            game_graphics_dialog.count);
}

static void build_game_resolution_dialog(void)
{
    unsigned char *data = (unsigned char *)malloc(1024);
    size_t used = 0;
    char text[96];
    int i;

    if (!data) {
        fprintf(stderr, "game resolution dialog: allocation failed\n");
        game_resolution_ready = 0;
        return;
    }
    option_reset_dialog(&game_resolution_dialog, data, 1024);
    option_add_text(&game_resolution_dialog, data, &used, 76, 7,
                    war_loc_get("ui.options.resolution", "RESOLUTION"));
    for (i = 0; i < OPTION_SIZE_COUNT && i < 8; i++) {
        int column = i < 4 ? 0 : 1;
        int row = i < 4 ? i : i - 4;

        snprintf(text, sizeof(text), "%s%dp",
                 option_mark(option_size == i), option_sizes[i].h);
        option_add_item(&game_resolution_dialog, data, &used,
                        column ? 84 : 12, 28 + row * 20,
                        OPTION_SIZE_BASE + (uint16_t)i, '1' + i, text, 58);
        game_resolution_dialog.items[game_resolution_dialog.count - 1]
            .text_scale = 125;
    }
    option_add_game_item(&game_resolution_dialog, data, &used, 49, 113,
                         OPTION_BACK_CODE, 'B',
                         war_loc_get("ui.common.back", "BACK"), 54);
    game_resolution_dialog.size = used;
    prepare_game_options_dialog(&game_resolution_dialog);
    game_resolution_ready = 1;
    fprintf(stderr, "game resolution menu: selected=%dx%d items=%d\n",
            option_sizes[option_size].w, option_sizes[option_size].h,
            game_resolution_dialog.count);
}

static void build_game_audio_dialog(void)
{
    unsigned char *data = (unsigned char *)malloc(1024);
    size_t used = 0;
    char text[96];
    int i;

    if (!data) {
        fprintf(stderr, "game audio dialog: allocation failed\n");
        game_audio_ready = 0;
        return;
    }
    option_reset_dialog(&game_audio_dialog, data, 1024);
    option_add_text(&game_audio_dialog, data, &used, 76, 7,
                    war_loc_get("ui.options.audio", "AUDIO"));
    option_add_text(&game_audio_dialog, data, &used, 76, 23,
                    war_loc_get("ui.audio.hint", "DRAG / RMB / ARROWS"));
    for (i = 0; i < 4; i++) {
        int y = 37 + i * 18;
        char vkey[32];

        snprintf(vkey, sizeof(vkey), "ui.audio.vol_%d", i);
        option_add_item(&game_audio_dialog, data, &used, 50, y,
                        OPTION_VOLUME_BASE + (uint16_t)i, '1' + i, "", 52);
        option_add_text_type(&game_audio_dialog, data, &used, 10, y,
                             war_loc_get(vkey, option_volume_names[i]), 1);
        snprintf(text, sizeof(text), "%3d", option_volumes[i]);
        option_add_text_type(&game_audio_dialog, data, &used, 116, y,
                             text, 1);
    }
    option_add_game_item(&game_audio_dialog, data, &used, 49, 113,
                         OPTION_BACK_CODE, 'B',
                         war_loc_get("ui.common.back", "BACK"), 54);
    game_audio_dialog.size = used;
    prepare_game_options_dialog(&game_audio_dialog);
    game_audio_ready = 1;
    fprintf(stderr, "game audio menu: master=%d music=%d sounds=%d voice=%d items=%d\n",
            option_volumes[0], option_volumes[1], option_volumes[2],
            option_volumes[3], game_audio_dialog.count);
}

static void build_game_language_dialog(void)
{
    unsigned char *data = (unsigned char *)malloc(1024);
    size_t used = 0;
    char text[96];
    int i;

    if (!data) {
        fprintf(stderr, "game language dialog: allocation failed\n");
        game_language_ready = 0;
        return;
    }
    option_reset_dialog(&game_language_dialog, data, 1024);
    option_add_text(&game_language_dialog, data, &used, 76, 7,
                    war_loc_get("ui.options.language", "LANGUAGE"));
    for (i = 0; i < OPTION_LANG_COUNT; i++) {
        snprintf(text, sizeof(text), "%s %s",
                 option_mark(option_language == i), option_language_names[i]);
        option_add_game_item(&game_language_dialog, data, &used, 20,
                             36 + i * 22,
                             OPTION_LANG_BASE + (uint16_t)i, '1' + i, text, 112);
    }
    option_add_game_item(&game_language_dialog, data, &used, 49, 113,
                         OPTION_BACK_CODE, 'B',
                         war_loc_get("ui.common.back", "BACK"), 54);
    game_language_dialog.size = used;
    prepare_game_options_dialog(&game_language_dialog);
    game_language_ready = 1;
    fprintf(stderr, "game language menu: selected=%s items=%d\n",
            option_language_names[option_language], game_language_dialog.count);
}

static void build_game_gameplay_options_dialog(void)
{
    unsigned char *data = (unsigned char *)malloc(1024);
    size_t used = 0;
    char text[96];
    char speed_buf[32];
    int locked = mp_gameplay_options_locked();
    int mode_locked = locked || gameplay_mode_locked();
    int g_new = mode_locked
                    ? (gameplay.session != NULL
                           ? (int)gameplay.session->sim.gameplay_new
                           : effective_gameplay_new())
                    : option_gameplay_new;
    int g_diff = locked ? effective_difficulty()
                        : (gameplay.session != NULL
                               ? (int)gameplay.session->sim.ai_difficulty
                               : option_difficulty);
    int g_pop = locked ? effective_pop_limit() : option_pop_limit;
    int g_spd = locked ? effective_game_speed() : option_speed;

    if (!data) {
        fprintf(stderr, "game gameplay dialog: allocation failed\n");
        game_gameplay_options_ready = 0;
        return;
    }
    option_reset_dialog(&game_gameplay_options_dialog, data, 1024);
    option_add_text(&game_gameplay_options_dialog, data, &used, 76, 7,
                    locked ? war_loc_get("ui.mp_ui.locked_title",
                                         "GAMEPLAY (LOCKED)")
                           : war_loc_get("ui.options.gameplay", "GAMEPLAY"));
    snprintf(text, sizeof(text),
             war_loc_get("ui.options.game_short_fmt", "GAME: %s"),
             gameplay_mode_label(g_new));
    option_add_game_item(&game_gameplay_options_dialog, data, &used, 20, 20,
                         OPTION_GAMEPLAY_MODE_CODE, 'G', text, 112);
    snprintf(text, sizeof(text),
             war_loc_get("ui.options.diff_short_fmt", "DIFF: %s"),
             war_ai_difficulty_name((uint8_t)g_diff));
    option_add_game_item(&game_gameplay_options_dialog, data, &used, 20, 37,
                         OPTION_DIFFICULTY_CODE, 'D', text, 112);
    format_pop_limit_label(g_pop, text, sizeof(text));
    option_add_game_item(&game_gameplay_options_dialog, data, &used, 20, 54,
                         OPTION_POP_LIMIT_CODE, 'P', text, 112);
    format_speed_label(g_spd, speed_buf, sizeof(speed_buf));
    snprintf(text, sizeof(text),
             war_loc_get("ui.options.speed_fmt", "SPEED: %s"), speed_buf);
    option_add_text_type(&game_gameplay_options_dialog, data, &used, 76, 73,
                         text, 5);
    option_add_item(&game_gameplay_options_dialog, data, &used, 20, 86,
                    OPTION_SPEED_CODE, 'S', "", 112);
    option_add_game_item(&game_gameplay_options_dialog, data, &used, 49, 113,
                         OPTION_BACK_CODE, 'B',
                         war_loc_get("ui.common.back", "BACK"), 54);
    game_gameplay_options_dialog.size = used;
    prepare_game_options_dialog(&game_gameplay_options_dialog);
    game_gameplay_options_ready = 1;
    fprintf(stderr, "game gameplay menu: mode=%s diff=%s pop=%d speed=%d locked=%d items=%d\n",
            gameplay_mode_label(g_new),
            war_ai_difficulty_name((uint8_t)g_diff),
            g_pop, g_spd, locked, game_gameplay_options_dialog.count);
}

static void build_game_misc_dialog(void)
{
    unsigned char *data = (unsigned char *)malloc(1024);
    size_t used = 0;
    char text[96];
    char spd_buf[32];

    if (!data) {
        fprintf(stderr, "game misc dialog: allocation failed\n");
        game_misc_ready = 0;
        return;
    }
    option_reset_dialog(&game_misc_dialog, data, 1024);
    option_add_text(&game_misc_dialog, data, &used, 76, 7,
                    war_loc_get("ui.options.other", "OTHER"));
    snprintf(text, sizeof(text),
             war_loc_get("ui.options.controls_fmt", "CONTROLS: %s"),
             option_controls_new ? "NEW" : "CLASSIC");
    option_add_game_item(&game_misc_dialog, data, &used, 20, 18,
                         OPTION_CONTROLS_CODE, 'C', text, 112);
    option_add_game_item(&game_misc_dialog, data, &used, 20, 36,
                         OPTION_KEYBINDINGS_CODE, 'K',
                         war_loc_get("ui.options.keybindings", "KEYBINDINGS"),
                         112);
    format_scroll_speed_label(option_scroll_speed, spd_buf, sizeof(spd_buf));
    snprintf(text, sizeof(text),
             war_loc_get("ui.options.scroll_speed_fmt", "SCROLL: %s"),
             spd_buf);
    option_add_text_type(&game_misc_dialog, data, &used, 76, 55, text, 5);
    option_add_item(&game_misc_dialog, data, &used, 20, 65,
                    OPTION_SCROLL_SPEED_CODE, 'S', "", 112);
    format_scroll_speed_label(option_key_scroll_speed, spd_buf, sizeof(spd_buf));
    snprintf(text, sizeof(text),
             war_loc_get("ui.options.key_scroll_speed_fmt", "KEY SPD: %s"),
             spd_buf);
    option_add_text_type(&game_misc_dialog, data, &used, 76, 82, text, 5);
    option_add_item(&game_misc_dialog, data, &used, 20, 92,
                    OPTION_KEY_SCROLL_SPEED_CODE, 'Y', "", 112);
    option_add_game_item(&game_misc_dialog, data, &used, 49, 114,
                         OPTION_BACK_CODE, 'B',
                         war_loc_get("ui.common.back", "BACK"), 54);
    game_misc_dialog.size = used;
    prepare_game_options_dialog(&game_misc_dialog);
    game_misc_ready = 1;
    fprintf(stderr, "game misc menu: controls=%s scroll=%d key_scroll=%d items=%d\n",
            option_controls_new ? "NEW" : "CLASSIC", option_scroll_speed,
            option_key_scroll_speed, game_misc_dialog.count);
}

static void build_game_keys_dialog(void)
{
    unsigned char *data = (unsigned char *)malloc(1024);
    size_t used = 0;
    int i;

    if (!data) {
        fprintf(stderr, "game keybindings dialog: allocation failed\n");
        game_keys_ready = 0;
        return;
    }
    option_reset_dialog(&game_keys_dialog, data, 1024);
    option_add_text(&game_keys_dialog, data, &used, 76, 7,
                    war_loc_get("ui.options.keybindings", "KEYBINDINGS"));
    for (i = 0; i < WAR_BUILDING_BIND_COUNT; i++) {
        char kkey[32];
        char label[64];
        char kname[16];

        snprintf(kkey, sizeof(kkey), "ui.keys.building_%d", i);
        if (keys_capturing_slot == i) {
            snprintf(label, sizeof(label), "%s",
                     war_loc_get("ui.keys.press_key", "PRESS KEY..."));
        } else {
            format_key_label(option_building_keys[i], kname, sizeof(kname));
            snprintf(label, sizeof(label), "%s: %s",
                     war_loc_get(kkey, option_key_rows[i]), kname);
        }
        option_add_game_item(&game_keys_dialog, data, &used, 20, 19 + i * 15,
                             OPTION_KEYS_ROW_CODE + (uint16_t)i, 0, label,
                             112);
        if (game_keys_dialog.count > 0) {
            game_keys_dialog.items[game_keys_dialog.count - 1].text_scale = 135;
        }
    }
    option_add_game_item(&game_keys_dialog, data, &used, 49, 113,
                         OPTION_BACK_CODE, 'B',
                         war_loc_get("ui.common.back", "BACK"), 54);
    game_keys_dialog.size = used;
    prepare_game_options_dialog(&game_keys_dialog);
    game_keys_ready = 1;
    fprintf(stderr, "game keybindings menu: %d items\n",
            game_keys_dialog.count);
}

static int options_use_game_layout(void)
{
    return options_return_state == UI_STATE_GAME_MENU;
}

static WarDialog *options_dialog_for_state(UiState state)
{
    int game = options_use_game_layout();

    if (state == UI_STATE_OPTIONS) {
        return game ? &game_options_dialog : &options_dialog;
    }
    if (state == UI_STATE_OPTIONS_GRAPHICS) {
        return game ? &game_graphics_dialog : &graphics_dialog;
    }
    if (state == UI_STATE_OPTIONS_RESOLUTION) {
        return game ? &game_resolution_dialog : &resolution_dialog;
    }
    if (state == UI_STATE_OPTIONS_AUDIO) {
        return game ? &game_audio_dialog : &audio_dialog;
    }
    if (state == UI_STATE_OPTIONS_GAMEPLAY) {
        return game ? &game_gameplay_options_dialog : &gameplay_options_dialog;
    }
    if (state == UI_STATE_OPTIONS_LANGUAGE) {
        return game ? &game_language_dialog : &language_dialog;
    }
    if (state == UI_STATE_OPTIONS_MISC) {
        return game ? &game_misc_dialog : &misc_dialog;
    }
    if (state == UI_STATE_OPTIONS_KEYS) {
        return game ? &game_keys_dialog : &keys_dialog;
    }
    if (state == UI_STATE_COOP_ROLES) {
        return game ? &game_coop_roles_dialog : &coop_roles_dialog;
    }
    return NULL;
}

static void rebuild_options_dialog(void)
{
    if (options_use_game_layout()) {
        build_game_options_dialog();
    } else {
        build_options_dialog();
    }
}

static void rebuild_graphics_dialog(void)
{
    if (options_use_game_layout()) {
        build_game_graphics_dialog();
    } else {
        build_graphics_dialog();
    }
}

static void rebuild_resolution_dialog(void)
{
    if (options_use_game_layout()) {
        build_game_resolution_dialog();
    } else {
        build_resolution_dialog();
    }
}

static void rebuild_audio_dialog(void)
{
    if (options_use_game_layout()) {
        build_game_audio_dialog();
    } else {
        build_audio_dialog();
    }
}

static void rebuild_gameplay_options_dialog(void)
{
    if (options_use_game_layout()) {
        build_game_gameplay_options_dialog();
    } else {
        build_gameplay_options_dialog();
    }
}

static void rebuild_language_dialog(void)
{
    if (options_use_game_layout()) {
        build_game_language_dialog();
    } else {
        build_language_dialog();
    }
}

static void rebuild_misc_dialog(void)
{
    if (options_use_game_layout()) {
        build_game_misc_dialog();
    } else {
        build_misc_dialog();
    }
}

static const char *coop_role_name(int role)
{
    static const char *const keys[WAR_COOP_ROLE_COUNT] = {
        "ui.coop.role_0", "ui.coop.role_1", "ui.coop.role_2",
        "ui.coop.role_3", "ui.coop.role_4"
    };
    static const char *const defs[WAR_COOP_ROLE_COUNT] = {
        "WORKERS", "MELEE", "RANGED", "CASTERS", "BUILDINGS"
    };

    if (role < 0 || role >= WAR_COOP_ROLE_COUNT) {
        return "";
    }
    return war_loc_get(keys[role], defs[role]);
}

static const char *coop_perm_name(uint8_t perm)
{
    if (perm == WAR_COOP_PERM_P1) {
        return war_loc_get("ui.coop.perm_1", "P1");
    }
    if (perm == WAR_COOP_PERM_P2) {
        return war_loc_get("ui.coop.perm_2", "P2");
    }
    return war_loc_get("ui.coop.perm_0", "BOTH");
}

static void build_coop_roles_dialog(void)
{
    unsigned char *data = (unsigned char *)malloc(1024);
    size_t used = 0;
    char label[64];
    int i;

    if (!data) {
        fprintf(stderr, "coop roles dialog: allocation failed\n");
        coop_roles_ready = 0;
        return;
    }
    option_reset_dialog(&coop_roles_dialog, data, 1024);
    coop_roles_dialog.y = 0;
    for (i = 0; i < WAR_COOP_ROLE_COUNT; i++) {
        snprintf(label, sizeof(label), "%s: %s", coop_role_name(i),
                 coop_perm_name(coop_unit_roles[i]));
        mp_add_item(&coop_roles_dialog, data, &used, 14, 46 + i * 24, 181, 20,
                    OPTION_COOP_ROLE_BASE + (uint16_t)i, '1' + i, label, 0, 0,
                    115);
    }
    mp_add_item(&coop_roles_dialog, data, &used, 14, 170, 181, 18,
                OPTION_COOP_ROLE_RESET, 'R',
                war_loc_get("ui.coop.roles_reset", "ALL: BOTH"), 0, 0, 115);
    mp_add_item(&coop_roles_dialog, data, &used, 205, 178, 107, 16,
                OPTION_BACK_CODE, 'B',
                war_loc_get("ui.common.back", "@1B@2ack"), 0, 0, 120);
    coop_roles_dialog.size = used;
    coop_roles_ready = 1;
}

static void build_game_coop_roles_dialog(void)
{
    unsigned char *data = (unsigned char *)malloc(1024);
    size_t used = 0;
    char label[64];
    int host_can_edit = (!gameplay.session ||
                         gameplay.session->sim.local_seat == 0);
    int i;

    if (!data) {
        fprintf(stderr, "game coop roles dialog: allocation failed\n");
        game_coop_roles_ready = 0;
        return;
    }
    option_reset_dialog(&game_coop_roles_dialog, data, 1024);
    option_add_text(&game_coop_roles_dialog, data, &used, 76, 7,
                    host_can_edit
                        ? war_loc_get("ui.coop.roles_title", "CO-OP UNITS")
                        : war_loc_get("ui.coop.roles_host_only", "HOST ONLY"));
    for (i = 0; i < WAR_COOP_ROLE_COUNT; i++) {
        uint8_t p = (gameplay.session && gameplay.session->sim.coop_mode)
                        ? coop_unit_roles[i]
                        : 0u;

        snprintf(label, sizeof(label), "%s: %s", coop_role_name(i),
                 coop_perm_name(p));
        option_add_game_item(&game_coop_roles_dialog, data, &used, 20,
                             18 + i * 15, OPTION_COOP_ROLE_BASE + (uint16_t)i,
                             '1' + i, label, 112);
        if (game_coop_roles_dialog.count > 0) {
            game_coop_roles_dialog.items[game_coop_roles_dialog.count - 1]
                .text_scale = 135;
        }
    }
    option_add_game_item(&game_coop_roles_dialog, data, &used, 16, 113,
                         OPTION_COOP_ROLE_RESET, 'R',
                         war_loc_get("ui.coop.roles_reset_short", "RESET"), 54);
    option_add_game_item(&game_coop_roles_dialog, data, &used, 82, 113,
                         OPTION_BACK_CODE, 'B',
                         war_loc_get("ui.common.back", "BACK"), 54);
    game_coop_roles_dialog.size = used;
    prepare_game_options_dialog(&game_coop_roles_dialog);
    game_coop_roles_ready = 1;
}

static void rebuild_keys_dialog(void)
{
    if (options_use_game_layout()) {
        build_game_keys_dialog();
    } else {
        build_keys_dialog();
    }
}

static void rebuild_coop_roles_dialog(void)
{
    if (options_use_game_layout()) {
        build_game_coop_roles_dialog();
    } else {
        build_coop_roles_dialog();
    }
}

static void option_update_screen_dest(SDL_Window *window)
{
    int out_w = OPTION_WINDOW_W;
    int out_h = OPTION_WINDOW_H;

    if (!window) {
        return;
    }
    SDL_GetWindowSize(window, &out_w, &out_h);
    option_output_w = out_w;
    option_output_h = out_h;
    war_settings_compute_viewport(
        out_w, out_h, current_logical_w, current_logical_h,
        option_graphics_scale, &option_screen_dest.x, &option_screen_dest.y,
        &option_screen_dest.w, &option_screen_dest.h);
}

static int is_gameplay_ui_state(UiState state);
static int is_game_dialog_ui_state(UiState state);

static int desired_logical_width(UiState state, int session_active)
{
    const char *force_wide = getenv("WAR_NATIVE_TEST_WIDESCREEN");
    int ingame = session_active &&
                 (is_gameplay_ui_state(state) ||
                  is_game_dialog_ui_state(state));
    int can_wide = vk_presenter != NULL ||
                   (force_wide && atoi(force_wide) > 0);
    int w;

    if (!option_graphics_new || intro_active || briefing_active || !ingame ||
        !can_wide || option_output_h <= 0 ||
        option_output_w * OPTION_WINDOW_H <=
            option_output_h * OPTION_WINDOW_W) {
        return OPTION_WINDOW_W;
    }
    if (option_graphics_scale == WAR_GRAPHICS_SCALE_INTEGER) {
        int scale_y = option_output_h / OPTION_WINDOW_H;

        if (scale_y < 1) {
            scale_y = 1;
        }
        w = (option_output_w / scale_y) & ~1;
        if (w < OPTION_WINDOW_W) {
            w = OPTION_WINDOW_W;
        } else if (w > 960) {
            w = 960;
        }
        return w;
    }
    w = (option_output_w * OPTION_WINDOW_H + option_output_h / 2) /
        option_output_h;
    w = (w + 1) & ~1;
    if (w < OPTION_WINDOW_W) {
        w = OPTION_WINDOW_W;
    } else if (w > 896) {
        w = 896;
    }
    return w;
}

static void sync_logical_frame_size(SDL_Window *window,
                                    SDL_Renderer **renderer_ptr, int target_w,
                                    WarSession *session, int session_active)
{
    if (target_w < OPTION_WINDOW_W) {
        target_w = OPTION_WINDOW_W;
    }
    if (session_active && session) {
        int view_w = target_w - 160;

        if (view_w < WAR_GAMEPLAY_VIEW_W) {
            view_w = WAR_GAMEPLAY_VIEW_W;
        }
        if (war_session_view_w(session) != view_w) {
            war_session_set_view_size(session, view_w, WAR_GAMEPLAY_VIEW_H);
        }
    }
    if (target_w == current_logical_w) {
        return;
    }
    current_logical_w = target_w;
    current_logical_h = OPTION_WINDOW_H;
    if (vk_presenter && renderer_ptr) {
        SDL_Surface *new_surf = SDL_CreateRGBSurfaceWithFormat(
            0, current_logical_w, current_logical_h, 32,
            SDL_PIXELFORMAT_ABGR8888);
        SDL_Renderer *new_rend =
            new_surf ? SDL_CreateSoftwareRenderer(new_surf) : NULL;

        if (new_surf && new_rend) {
            if (*renderer_ptr) {
                war_graphics_invalidate_renderer(*renderer_ptr);
                war_terrain_invalidate_renderer(*renderer_ptr);
                war_fog_invalidate_renderer(*renderer_ptr);
                war_hud_invalidate_renderer(*renderer_ptr);
                war_gameplay_hud_invalidate_renderer(*renderer_ptr);
                SDL_DestroyRenderer(*renderer_ptr);
            }
            if (vk_frame_surface) {
                SDL_FreeSurface(vk_frame_surface);
            }
            vk_frame_surface = new_surf;
            *renderer_ptr = new_rend;
            war_vulkan_set_frame_size(vk_presenter, current_logical_w,
                                      current_logical_h);
        } else {
            if (new_rend) {
                SDL_DestroyRenderer(new_rend);
            }
            if (new_surf) {
                SDL_FreeSurface(new_surf);
            }
        }
    } else if (option_screen_texture && renderer_ptr && *renderer_ptr) {
        SDL_Texture *new_tex = SDL_CreateTexture(
            *renderer_ptr, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_TARGET,
            current_logical_w, current_logical_h);

        if (new_tex) {
            SDL_DestroyTexture(option_screen_texture);
            option_screen_texture = new_tex;
            apply_sdl_scale_mode(*renderer_ptr, option_screen_texture,
                                 option_graphics_scale);
        }
    }
    if (renderer_ptr && *renderer_ptr) {
        SDL_RenderSetLogicalSize(*renderer_ptr, current_logical_w,
                                 current_logical_h);
    }
    option_update_screen_dest(window);
    fprintf(stderr, "widescreen mode: logical=%dx%d view=%dx%d dest=%d,%d %dx%d\n",
            current_logical_w, current_logical_h,
            session_active && session ? war_session_view_w(session) : 0,
            session_active && session ? war_session_view_h(session) : 0,
            option_screen_dest.x, option_screen_dest.y,
            option_screen_dest.w, option_screen_dest.h);
}

static void render_gameplay_synced(SDL_Window *window,
                                   SDL_Renderer **renderer_ptr,
                                   const WarGameplay *gameplay,
                                   UiState state, WarSession *session,
                                   int session_active)
{
    sync_logical_frame_size(window, renderer_ptr,
                            desired_logical_width(state, session_active),
                            session, session_active);
    war_gameplay_render(*renderer_ptr, gameplay);
}

static void option_begin_render(SDL_Renderer *renderer)
{
    if (!renderer) {
        return;
    }
    if (vk_presenter && vk_frame_surface) {
        SDL_RenderSetLogicalSize(renderer, current_logical_w, current_logical_h);
        SDL_RenderSetViewport(renderer, NULL);
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);
        return;
    }
    if (!option_screen_texture) {
        return;
    }
    SDL_SetRenderTarget(renderer, option_screen_texture);
    SDL_RenderSetLogicalSize(renderer, current_logical_w, current_logical_h);
    SDL_RenderSetViewport(renderer, NULL);
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
}

static void option_present(SDL_Renderer *renderer)
{
    if (!renderer) {
        return;
    }
    if (vk_presenter && vk_frame_surface) {
        if (SDL_MUSTLOCK(vk_frame_surface)) {
            SDL_LockSurface(vk_frame_surface);
        }
        war_vulkan_present(vk_presenter, vk_frame_surface->pixels,
                           vk_frame_surface->pitch, vk_frame_surface->w,
                           vk_frame_surface->h, &option_screen_dest);
        if (SDL_MUSTLOCK(vk_frame_surface)) {
            SDL_UnlockSurface(vk_frame_surface);
        }
        return;
    }
    if (option_screen_texture) {
        SDL_SetRenderTarget(renderer, NULL);
        SDL_RenderSetLogicalSize(renderer, option_output_w, option_output_h);
        SDL_RenderSetViewport(renderer, NULL);
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);
        SDL_RenderCopy(renderer, option_screen_texture, NULL, &option_screen_dest);
    }
    SDL_RenderPresent(renderer);
    if (option_screen_texture) {
        SDL_SetRenderTarget(renderer, option_screen_texture);
        SDL_RenderSetLogicalSize(renderer, current_logical_w, current_logical_h);
    }
}

static void pace_frame(Uint32 frame_start_ms)
{
    Uint32 spent = SDL_GetTicks() - frame_start_ms;

    if (spent < 16u) {
        SDL_Delay(16u - spent);
    }
}

static void update_window_grab(SDL_Window *window)
{
    if (!window) {
        return;
    }
    if (!getenv("WAR_NATIVE_TEST_EXIT_FRAME") &&
        (option_mode == 1 || option_mode == 2)) {
        SDL_SetWindowGrab(window, SDL_TRUE);
    } else {
        SDL_SetWindowGrab(window, SDL_FALSE);
    }
}

static void apply_window_icon(SDL_Window *window)
{
    SDL_Surface *icon_surface;

    if (!window) {
        return;
    }
    icon_surface = SDL_CreateRGBSurfaceWithFormatFrom(
        (void *)war_icon_64x64_rgba, WAR_ICON_WIDTH, WAR_ICON_HEIGHT,
        32, WAR_ICON_WIDTH * 4, SDL_PIXELFORMAT_ABGR8888);
    if (icon_surface) {
        SDL_SetWindowIcon(window, icon_surface);
        SDL_FreeSurface(icon_surface);
    }
#ifdef _WIN32
    {
        SDL_SysWMinfo wm_info;

        SDL_VERSION(&wm_info.version);
        if (SDL_GetWindowWMInfo(window, &wm_info) &&
            wm_info.subsystem == SDL_SYSWM_WINDOWS &&
            wm_info.info.win.window) {
            HWND hwnd = wm_info.info.win.window;
            HINSTANCE hinst = GetModuleHandleW(NULL);
            int sm_w = GetSystemMetrics(SM_CXSMICON);
            int sm_h = GetSystemMetrics(SM_CYSMICON);
            int lg_w = GetSystemMetrics(SM_CXICON);
            int lg_h = GetSystemMetrics(SM_CYICON);
            HANDLE small_icon = LoadImageW(
                hinst, MAKEINTRESOURCEW(1), IMAGE_ICON,
                sm_w > 0 ? sm_w : 16, sm_h > 0 ? sm_h : 16,
                LR_DEFAULTCOLOR | LR_SHARED);
            HANDLE big_icon = LoadImageW(
                hinst, MAKEINTRESOURCEW(1), IMAGE_ICON,
                lg_w > 0 ? lg_w : 32, lg_h > 0 ? lg_h : 32,
                LR_DEFAULTCOLOR | LR_SHARED);

            if (small_icon) {
                SendMessageW(hwnd, WM_SETICON, ICON_SMALL, (LPARAM)small_icon);
            }
            if (big_icon) {
                SendMessageW(hwnd, WM_SETICON, ICON_BIG, (LPARAM)big_icon);
            }
        }
    }
#endif
}

static void apply_graphics_mode(SDL_Window *window, SDL_Renderer *renderer)
{
    SDL_DisplayMode mode;
    int w = option_sizes[option_size].w;
    int h = option_sizes[option_size].h;
    int out_w;
    int out_h;
    int failed = 0;

    if (!window || !renderer) {
        return;
    }
    if (option_mode == 0) {
        SDL_SetWindowFullscreen(window, 0);
        SDL_SetWindowSize(window, w, h);
        SDL_SetWindowPosition(window, SDL_WINDOWPOS_CENTERED,
                              SDL_WINDOWPOS_CENTERED);
    } else if (option_mode == 1) {
        SDL_SetWindowFullscreen(window, 0);
        memset(&mode, 0, sizeof(mode));
        if (SDL_GetDesktopDisplayMode(0, &mode) == 0) {
            mode.w = w;
            mode.h = h;
            if (SDL_SetWindowDisplayMode(window, &mode) != 0) {
                fprintf(stderr, "graphics: display mode %dx%d failed: %s\n",
                        w, h, SDL_GetError());
            }
        }
        if (SDL_SetWindowFullscreen(window, SDL_WINDOW_FULLSCREEN) != 0) {
            fprintf(stderr, "graphics: fullscreen failed: %s\n", SDL_GetError());
            failed = 1;
        }
    } else {
        if (SDL_SetWindowFullscreen(window, SDL_WINDOW_FULLSCREEN_DESKTOP) != 0) {
            fprintf(stderr, "graphics: borderless failed: %s\n", SDL_GetError());
            failed = 1;
        }
    }
    if (failed) {
        option_mode = 0;
        SDL_SetWindowFullscreen(window, 0);
        SDL_SetWindowSize(window, w, h);
        SDL_SetWindowPosition(window, SDL_WINDOWPOS_CENTERED,
                              SDL_WINDOWPOS_CENTERED);
    }
    SDL_RenderSetLogicalSize(renderer, current_logical_w, current_logical_h);
    option_update_screen_dest(window);
    if (vk_presenter) {
        SDL_RenderSetIntegerScale(renderer, SDL_FALSE);
        war_vulkan_set_scale_mode(vk_presenter, option_graphics_scale);
        war_vulkan_resize_surface(vk_presenter);
    } else {
        apply_sdl_scale_mode(renderer, option_screen_texture,
                             option_graphics_scale);
    }
    update_window_grab(window);
    SDL_GetWindowSize(window, &out_w, &out_h);
    fprintf(stderr,
            "graphics applied: mode=%s size=%dx%d window=%dx%d logical=%dx%d scale=%s dest=%d,%d %dx%d\n",
            option_mode_names[option_mode], w, h, out_w, out_h,
            current_logical_w, current_logical_h,
            graphics_scale_name(option_graphics_scale),
            option_screen_dest.x, option_screen_dest.y,
            option_screen_dest.w, option_screen_dest.h);
}

static void res_dropdown_layout(const WarDialog *dialog, int *rx, int *ry,
                                int *rw, int *rh, int *vis_rows)
{
    int game = options_use_game_layout();
    int vis = game ? 3 : 4;
    int x = (dialog ? dialog->x : 0) + (game ? 21 : 14);
    int y = (dialog ? dialog->y : 0) + (game ? 78 : 129);
    int w = game ? 112 : 181;

    if (!game && dialog) {
        int i;

        for (i = 0; i < dialog->count; i++) {
            if (dialog->items[i].code == OPTION_RESOLUTION_CODE) {
                x = dialog->x + dialog->items[i].x;
                y = dialog->y + dialog->items[i].y + dialog->items[i].h + 2;
                w = dialog->items[i].w;
                break;
            }
        }
    }
    if (rx) {
        *rx = x;
    }
    if (ry) {
        *ry = y;
    }
    if (rw) {
        *rw = w;
    }
    if (rh) {
        *rh = vis * 15 + 4;
    }
    if (vis_rows) {
        *vis_rows = vis;
    }
}

static void res_dropdown_clamp_scroll(int vis_rows)
{
    int max_scroll = OPTION_SIZE_COUNT - vis_rows;

    if (max_scroll < 0) {
        max_scroll = 0;
    }
    if (res_dropdown_scroll < 0) {
        res_dropdown_scroll = 0;
    } else if (res_dropdown_scroll > max_scroll) {
        res_dropdown_scroll = max_scroll;
    }
}

static void res_dropdown_center_current(int vis_rows)
{
    int i;
    int pos = 0;

    for (i = 0; i < OPTION_SIZE_COUNT; i++) {
        if (option_size_order[i] == option_size) {
            pos = i;
            break;
        }
    }
    res_dropdown_scroll = pos - vis_rows / 2;
    res_dropdown_clamp_scroll(vis_rows);
}

static void draw_res_dropdown(SDL_Renderer *renderer, const WarDialog *dialog,
                              const WarUiRenderer *ui, int hover_mx,
                              int hover_my)
{
    int rx = 0;
    int ry = 0;
    int rw = 0;
    int rh = 0;
    int vis = 0;
    int r;
    SDL_Rect box;
    SDL_Rect sb;

    if (!renderer || !dialog || !ui || !res_dropdown_open) {
        return;
    }
    res_dropdown_layout(dialog, &rx, &ry, &rw, &rh, &vis);
    res_dropdown_clamp_scroll(vis);
    box.x = rx * UI_SCALE;
    box.y = ry * UI_SCALE;
    box.w = rw * UI_SCALE;
    box.h = rh * UI_SCALE;
    SDL_SetRenderDrawColor(renderer, 16, 12, 8, 255);
    SDL_RenderFillRect(renderer, &box);
    SDL_SetRenderDrawColor(renderer, 224, 192, 88, 255);
    SDL_RenderDrawRect(renderer, &box);

    sb.x = (rx + rw - 11) * UI_SCALE;
    sb.y = ry * UI_SCALE;
    sb.w = 11 * UI_SCALE;
    sb.h = rh * UI_SCALE;
    SDL_SetRenderDrawColor(renderer, 24, 20, 14, 255);
    SDL_RenderFillRect(renderer, &sb);
    SDL_SetRenderDrawColor(renderer, 168, 138, 64, 255);
    SDL_RenderDrawRect(renderer, &sb);
    war_draw_score_text_ui_percent(renderer, "^", (rx + rw - 8) * UI_SCALE,
                                   (ry + 3) * UI_SCALE, 140, ui->palette,
                                   res_dropdown_scroll > 0 ? 1 : 0);
    war_draw_score_text_ui_percent(
        renderer, "v", (rx + rw - 8) * UI_SCALE, (ry + rh - 10) * UI_SCALE, 140,
        ui->palette,
        res_dropdown_scroll < OPTION_SIZE_COUNT - vis ? 1 : 0);
    if (OPTION_SIZE_COUNT > vis) {
        int track_h = rh - 20;
        int thumb_h = track_h * vis / OPTION_SIZE_COUNT;
        int thumb_y;
        SDL_Rect thumb;

        if (thumb_h < 6) {
            thumb_h = 6;
        }
        thumb_y = ry + 10 +
                  (track_h - thumb_h) * res_dropdown_scroll /
                      (OPTION_SIZE_COUNT - vis);
        thumb.x = (rx + rw - 9) * UI_SCALE;
        thumb.y = thumb_y * UI_SCALE;
        thumb.w = 7 * UI_SCALE;
        thumb.h = thumb_h * UI_SCALE;
        SDL_SetRenderDrawColor(renderer, 180, 148, 72, 255);
        SDL_RenderFillRect(renderer, &thumb);
    }

    for (r = 0; r < vis && res_dropdown_scroll + r < OPTION_SIZE_COUNT; r++) {
        int idx = option_size_order[res_dropdown_scroll + r];
        int y = ry + 2 + r * 15;
        int selected = (idx == option_size);
        int hovered = (hover_mx >= rx + 2 && hover_mx < rx + rw - 11 &&
                       hover_my >= y && hover_my < y + 15);
        char label[32];

        if (selected || hovered) {
            SDL_Rect row_r = {(rx + 2) * UI_SCALE, y * UI_SCALE,
                              (rw - 14) * UI_SCALE, 15 * UI_SCALE};

            SDL_SetRenderDrawColor(renderer, selected ? 36 : 48,
                                   selected ? 56 : 40, selected ? 32 : 24, 255);
            SDL_RenderFillRect(renderer, &row_r);
        }
        if (selected) {
            SDL_Rect mark = {(rx + 2) * UI_SCALE, (y + 2) * UI_SCALE,
                             2 * UI_SCALE, 11 * UI_SCALE};

            SDL_SetRenderDrawColor(renderer, 224, 192, 88, 255);
            SDL_RenderFillRect(renderer, &mark);
        }
        snprintf(label, sizeof(label), "%d X %d",
                 option_sizes[idx].w, option_sizes[idx].h);
        war_draw_score_text_ui_percent(renderer, label, (rx + 7) * UI_SCALE,
                                       (y + 2) * UI_SCALE, 180, ui->palette,
                                       selected || hovered ? 1 : 0);
    }
}

static void draw_slider(SDL_Renderer *renderer, const WarDialog *dialog,
                        int x, int y, int w, int min, int max, int value,
                        int hovered)
{
    int span = max > min ? max - min : 1;
    int track_x;
    int track_y;
    int track_w;
    int track_h;
    int filled;
    int handle_x;
    SDL_Rect rect;

    if (!renderer || !dialog) {
        return;
    }
    if (value < min) {
        value = min;
    }
    if (value > max) {
        value = max;
    }
    track_x = (dialog->x + x) * UI_SCALE;
    track_y = (dialog->y + y + 4) * UI_SCALE;
    track_w = w * UI_SCALE;
    track_h = 4 * UI_SCALE;
    filled = track_w * (value - min) / span;
    handle_x = track_x + filled - 2 * UI_SCALE;
    if (handle_x < track_x) {
        handle_x = track_x;
    }
    if (handle_x > track_x + track_w - 4 * UI_SCALE) {
        handle_x = track_x + track_w - 4 * UI_SCALE;
    }
    rect.x = track_x;
    rect.y = track_y;
    rect.w = track_w;
    rect.h = track_h;
    if (!options_use_game_layout()) {
        SDL_SetRenderDrawColor(renderer, 14, 13, 10, 255);
        SDL_RenderFillRect(renderer, &rect);
        SDL_SetRenderDrawColor(renderer, hovered ? 240 : 156,
                               hovered ? 204 : 126, hovered ? 92 : 58, 255);
        SDL_RenderDrawRect(renderer, &rect);
        if (filled > 0) {
            rect.w = filled;
            SDL_SetRenderDrawColor(renderer, 72, 180, 84, 255);
            SDL_RenderFillRect(renderer, &rect);
        }
        rect.x = handle_x;
        rect.y = track_y - 2 * UI_SCALE;
        rect.w = 4 * UI_SCALE;
        rect.h = track_h + 4 * UI_SCALE;
        SDL_SetRenderDrawColor(renderer, hovered ? 255 : 236,
                               hovered ? 244 : 204, hovered ? 128 : 92, 255);
        SDL_RenderFillRect(renderer, &rect);
        return;
    }
    SDL_SetRenderDrawColor(renderer, 12, 28, 12, 255);
    SDL_RenderFillRect(renderer, &rect);
    SDL_SetRenderDrawColor(renderer, 132, 156, 132, 255);
    SDL_RenderDrawRect(renderer, &rect);
    if (filled > 0) {
        rect.w = filled;
        SDL_SetRenderDrawColor(renderer, 72, 140, 72, 255);
        SDL_RenderFillRect(renderer, &rect);
    }
    rect.x = handle_x;
    rect.y = track_y - 2 * UI_SCALE;
    rect.w = 4 * UI_SCALE;
    rect.h = track_h + 4 * UI_SCALE;
    SDL_SetRenderDrawColor(renderer, hovered ? 255 : 232,
                           hovered ? 244 : 216,
                           hovered ? 120 : 96, 255);
    SDL_RenderFillRect(renderer, &rect);
}

static void draw_audio_sliders(SDL_Renderer *renderer, const WarDialog *dialog,
                               int hover)
{
    int i;

    if (!renderer || !dialog) {
        return;
    }
    for (i = 0; i < 4 && i < dialog->count; i++) {
        if (dialog->items[i].code != OPTION_VOLUME_BASE + (uint16_t)i) {
            continue;
        }
        draw_slider(renderer, dialog, dialog->items[i].x,
                    dialog->items[i].y, dialog->items[i].w,
                    0, 100, option_volumes[i], hover == i);
    }
}

static void draw_speed_slider(SDL_Renderer *renderer, const WarDialog *dialog,
                              int hover)
{
    int hovered = hover >= 0 && hover < dialog->count &&
                  dialog->items[hover].code == OPTION_SPEED_CODE;
    int i;

    for (i = 0; i < dialog->count; i++) {
        if (dialog->items[i].code == OPTION_SPEED_CODE) {
            int spd = mp_gameplay_options_locked() ? effective_game_speed()
                                                   : option_speed;

            draw_slider(renderer, dialog, dialog->items[i].x,
                        dialog->items[i].y, dialog->items[i].w,
                        SPEED_MIN, SPEED_MAX, spd, hovered);
            return;
        }
    }
}

static int item_is_speed(const WarDialog *dialog, int index)
{
    return dialog && index >= 0 && index < dialog->count &&
           dialog->items[index].code == OPTION_SPEED_CODE;
}

static void draw_scroll_speed_slider(SDL_Renderer *renderer,
                                     const WarDialog *dialog, int hover)
{
    int i;

    for (i = 0; i < dialog->count; i++) {
        if (dialog->items[i].code == OPTION_SCROLL_SPEED_CODE ||
            dialog->items[i].code == OPTION_KEY_SCROLL_SPEED_CODE) {
            int val = (dialog->items[i].code == OPTION_KEY_SCROLL_SPEED_CODE)
                          ? option_key_scroll_speed
                          : option_scroll_speed;

            draw_slider(renderer, dialog, dialog->items[i].x,
                        dialog->items[i].y, dialog->items[i].w,
                        5, 100, val, hover == i);
        }
    }
}

static int item_is_scroll_speed(const WarDialog *dialog, int index)
{
    return dialog && index >= 0 && index < dialog->count &&
           (dialog->items[index].code == OPTION_SCROLL_SPEED_CODE ||
            dialog->items[index].code == OPTION_KEY_SCROLL_SPEED_CODE);
}

static int gear_hit(int mx, int my)
{
    return mx >= GEAR_LABEL_X && mx < GEAR_LABEL_X + GEAR_LABEL_W &&
           my >= GEAR_HIT_Y && my < GEAR_HIT_Y + GEAR_HIT_H;
}

static int game_menu_info_hit(int mx, int my)
{
    return mx >= GAME_MENU_INFO_X1 && mx <= GAME_MENU_INFO_X2 &&
           my >= GAME_MENU_INFO_Y1 && my <= GAME_MENU_INFO_Y2;
}

static void draw_options_gear(SDL_Renderer *renderer, const WarUiRenderer *ui,
                              int hover)
{
    SDL_Rect rect;
    int x = GEAR_X * UI_SCALE;
    int y = GEAR_Y * UI_SCALE;

    SDL_SetRenderDrawColor(renderer, hover ? 255 : 180,
                           hover ? 230 : 180, hover ? 80 : 160, 255);
    rect.x = x + 5 * UI_SCALE;
    rect.y = y;
    rect.w = 4 * UI_SCALE;
    rect.h = GEAR_H * UI_SCALE;
    SDL_RenderFillRect(renderer, &rect);
    rect.x = x;
    rect.y = y + 5 * UI_SCALE;
    rect.w = GEAR_W * UI_SCALE;
    rect.h = 4 * UI_SCALE;
    SDL_RenderFillRect(renderer, &rect);
    rect.x = x + 2 * UI_SCALE;
    rect.y = y + 2 * UI_SCALE;
    rect.w = 10 * UI_SCALE;
    rect.h = 10 * UI_SCALE;
    SDL_RenderFillRect(renderer, &rect);
    SDL_SetRenderDrawColor(renderer, 24, 28, 32, 255);
    rect.x = x + 5 * UI_SCALE;
    rect.y = y + 5 * UI_SCALE;
    rect.w = 4 * UI_SCALE;
    rect.h = 4 * UI_SCALE;
    SDL_RenderFillRect(renderer, &rect);
    if (ui && ui->palette_ready) {
        war_draw_text_ui(renderer, "OPTIONS",
                         (GEAR_X - 30) * UI_SCALE,
                         (GEAR_Y + 2) * UI_SCALE, 1, ui->palette, hover);
    }
}

static int resolve_byoa_asset_dir(const char *data_dir, char *out, size_t cap)
{
    char cfg_path[1024];
    char line[1024];
    FILE *fp;
    size_t n;
    const char *sep;

    if (!data_dir || !*data_dir || !out || cap == 0) {
        return 0;
    }
    n = strlen(data_dir);
    sep = (n > 0 && (data_dir[n - 1] == '\\' || data_dir[n - 1] == '/'))
              ? ""
              : "\\";
    snprintf(cfg_path, sizeof(cfg_path), "%s%sbyoa-assets.cfg", data_dir, sep);
    fp = fopen(cfg_path, "r");
    if (!fp) {
        return 0;
    }
    while (fgets(line, sizeof(line), fp) != NULL) {
        size_t len = strlen(line);

        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r' ||
                           line[len - 1] == ' ' || line[len - 1] == '\t')) {
            line[--len] = '\0';
        }
        if (strncmp(line, "asset_dir=", 10) == 0 && line[10] != '\0') {
            const char *val = line + 10;
            int is_abs = ((val[0] == '\\' || val[0] == '/') ||
                          (val[0] && val[1] == ':'));

            fclose(fp);
            if (is_abs) {
                snprintf(out, cap, "%s", val);
            } else {
                snprintf(out, cap, "%s%s%s", data_dir, sep, val);
            }
            trim_trailing_sep(out);
            return 1;
        }
    }
    fclose(fp);
    return 0;
}

static void join_data_path(char *out, size_t cap, const char *dir, const char *suffix)
{
    static char cached_dir[1024];
    static char cached_asset_dir[1024];
    static int cached_asset_valid = -1;
    size_t n = strlen(dir);
    const char *sep = (n > 0 && (dir[n - 1] == '\\' || dir[n - 1] == '/')) ? "" : "\\";
    char alt[1280];

    snprintf(out, cap, "%s%s%s", dir, sep, suffix);
    if (path_file_exists(out)) {
        return;
    }
    if (cached_asset_valid < 0 || strcmp(cached_dir, dir) != 0) {
        snprintf(cached_dir, sizeof(cached_dir), "%s", dir);
        cached_asset_valid = resolve_byoa_asset_dir(
            dir, cached_asset_dir, sizeof(cached_asset_dir));
    }
    if (cached_asset_valid > 0 && cached_asset_dir[0]) {
        size_t an = strlen(cached_asset_dir);
        const char *asep = (an > 0 && (cached_asset_dir[an - 1] == '\\' ||
                                       cached_asset_dir[an - 1] == '/'))
                               ? ""
                               : "\\";

        snprintf(alt, sizeof(alt), "%s%s%s", cached_asset_dir, asep, suffix);
        if (path_file_exists(alt) && strlen(alt) < cap) {
            memcpy(out, alt, strlen(alt) + 1u);
        }
    }
}

static void issue_test_command(WarSession *session);
static int start_campaign_session(WarSession *session, int *session_active,
                                   int *coop_active, const unsigned char *war,
                                   size_t war_size, unsigned int scenario);
static WarNetMode net_mode_from_env(void);

static const uint16_t briefing_steps1[20] = {
    0, 0, 0, 20, 0, 10, 0, 10, 0, 0,
    0, 0, 20, 10, 0, 0, 10, 0, 20, 0
};
static const uint16_t briefing_frames1[30] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    1, 1, 1, 0, 0, 0, 0, 1, 1, 0,
    2, 3, 3, 4, 4, 3, 3, 2, 0, 0
};
static const uint16_t briefing_steps2[20] = {
    0, 0, 0, 0, 30, 20, 0, 0, 10, 0,
    20, 30, 0, 0, 0, 0, 10, 0, 0, 0
};
static const uint16_t briefing_frames2[40] = {
    0, 0, 0, 2, 2, 1, 1, 1, 2, 2,
    3, 3, 2, 2, 2, 2, 3, 3, 3, 2,
    4, 4, 2, 2, 3, 3, 4, 4, 2, 2,
    2, 2, 2, 2, 2, 2, 2, 2, 2, 2
};
static const uint16_t briefing_steps3[20] = {
    10, 10, 0, 20, 0, 10, 30, 10, 0, 0,
    10, 10, 30, 0, 0, 20, 10, 0, 0, 20
};
static const uint16_t briefing_frames3[40] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    1, 2, 3, 0, 0, 1, 2, 3, 0, 0,
    4, 4, 0, 0, 0, 0, 4, 4, 4, 0,
    1, 2, 3, 4, 4, 1, 2, 3, 4, 4
};
static const uint16_t briefing_steps4[20] = {
    0, 10, 0, 20, 10, 0, 0, 0, 10, 0,
    0, 10, 20, 0, 10, 0, 0, 30, 40, 50
};
static const uint16_t briefing_frames4[60] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    1, 1, 1, 0, 0, 0, 0, 1, 1, 0,
    2, 2, 0, 2, 0, 0, 0, 0, 0, 0,
    0, 3, 4, 3, 0, 3, 4, 3, 0, 3,
    4, 3, 0, 3, 4, 3, 0, 3, 5, 6,
    7, 8, 9, 10, 11, 12, 13, 14, 15, 16
};

static const unsigned int briefing_grp_ids_orc[3] = {0x1abu, 0x1acu, 0x1adu};
static const int briefing_grp_x_orc[3] = {141, 18, 202};
static const int briefing_grp_y_orc[3] = {68, 67, 52};
static const unsigned int briefing_grp_ids_human[4] = {
    0x1b0u, 0x1b1u, 0x1aeu, 0x1afu
};
static const int briefing_grp_x_human[4] = {21, 275, 83, 207};
static const int briefing_grp_y_human[4] = {17, 21, 37, 29};

static int wrap_text_lines(const char *text, int max_width,
                           char lines[BRIEF_MAX_LINES][96], int cap)
{
    char line[96];
    char candidate[96];
    char word[64];
    int len = 0;
    int count = 0;
    size_t candidate_len;
    size_t copy_len;

    while (*text) {
        int word_len = 0;

        while (*text == ' ' || *text == '\r' || *text == '\n') {
            text++;
        }
        if (!*text) {
            break;
        }
        while (text[word_len] && text[word_len] != ' ' &&
               text[word_len] != '\r' && text[word_len] != '\n') {
            word_len++;
        }
        if (word_len >= (int)sizeof(word)) {
            word_len = (int)sizeof(word) - 1;
        }
        memcpy(word, text, (size_t)word_len);
        word[word_len] = '\0';
        text += word_len;
        candidate_len = 0;
        if (len) {
            memcpy(candidate, line, (size_t)len);
            candidate_len = (size_t)len;
            if (candidate_len + 1 < sizeof(candidate)) {
                candidate[candidate_len++] = ' ';
            }
        }
        copy_len = (size_t)word_len;
        if (copy_len > sizeof(candidate) - candidate_len - 1) {
            copy_len = sizeof(candidate) - candidate_len - 1;
        }
        memcpy(candidate + candidate_len, word, copy_len);
        candidate_len += copy_len;
        candidate[candidate_len] = '\0';
        if (len && war_font_text_width(candidate, 1) > max_width) {
            if (count >= cap) {
                return count;
            }
            line[len] = '\0';
            memcpy(lines[count], line, (size_t)len + 1);
            count++;
            len = 0;
            candidate_len = strlen(word);
            memcpy(candidate, word, candidate_len + 1);
        }
        memcpy(line, candidate, candidate_len + 1);
        len = (int)candidate_len;
    }
    if (len && count < cap) {
        memcpy(lines[count], line, (size_t)len + 1);
        count++;
    }
    return count;
}

static void free_briefing(void)
{
    int i;

    war_flic_free_clip(&briefing_clip);
    war_bitmap_free(&briefing_backdrop);
    for (i = 0; i < briefing_grp_count; i++) {
        war_grp_free(&briefing_grps[i]);
    }
    briefing_active = 0;
    briefing_frame_count = 0;
    briefing_phase = BRIEF_PHASE_TEXT;
    briefing_phase_ms = 0;
    briefing_movie_ms = 0;
    briefing_last_tick = 0;
    briefing_input_lock_until = 0;
    briefing_last_logged_frame = 0;
    briefing_last_logged_scroll = -1;
    briefing_grp_count = 0;
    briefing_variant_b = 0;
    briefing_line_count = 0;
    briefing_scroll_y = BRIEF_TEXT_START_Y;
    briefing_step_b = 0;
    briefing_step_c = 1;
    briefing_step_d = 1;
    briefing_frame_c = 0;
    briefing_frame_d = 0;
    briefing_credit_last_tick = -1;
    briefing_credit_tick = 0;
    briefing_credit_ms = 0;
    for (i = 0; i < BRIEF_MAX_GRPS; i++) {
        briefing_credit_frames[i] = 0;
    }
    briefing_text[0] = '\0';
}

typedef struct {
    const char *flic_name;
    unsigned int voice_id;
    unsigned int sfx_id;
    int sfx_frame;
    int loop_while_voice;
    int wait_voice_start;
    int wait_voice_end;
    uint32_t fade_in_ms;
    uint32_t fade_out_ms;
    unsigned int palette_id;
    uint32_t max_ms;
} IntroScene;

static const IntroScene intro_scenes[] = {
    {"DATA\\HINTRO1.WAR", 0x224u, 0u, -1, 0, 1, 0, 1000u, 0u, 0u, 24000u},
    {"DATA\\HINTRO1.WAR", 0x225u, 0u, -1, 0, 0, 0, 0u, 0u, 0u, 15000u},
    {"DATA\\HINTRO2.WAR", 0u, 0u, -1, 1, 0, 0, 0u, 500u, 0u, 15000u},
    {"DATA\\OINTRO1.WAR", 0x226u, 0u, -1, 0, 0, 0, 1000u, 0u, 0u, 18000u},
    {"DATA\\OINTRO2.WAR", 0u, 0u, -1, 1, 0, 0, 0u, 0u, 0u, 8000u},
    {"DATA\\OINTRO3.WAR", 0u, 0x1dbu, 5, 0, 0, 0, 0u, 0u, 0u, 12000u},
    {"DATA\\CAVE1.WAR", 0x227u, 0u, -1, 0, 0, 0, 0u, 0u, 0u, 15000u},
    {"DATA\\CAVE2.WAR", 0u, 0u, -1, 1, 0, 0, 0u, 0u, 0u, 24000u},
    {"DATA\\CAVE3.WAR", 0x228u, 0u, -1, 0, 0, 0, 0u, 0u, 0u, 10000u},
    {"DATA\\TITLE.WAR", 0u, 0u, -1, 0, 0, 1, 0u, 400u, 0x108u, 22000u}
};

#define INTRO_SCENE_COUNT ((int)(sizeof(intro_scenes) / sizeof(intro_scenes[0])))

static void free_intro(void)
{
    war_flic_free_clip(&intro_clip);
    intro_active = 0;
    intro_scene_index = 0;
    intro_sfx_played = 0;
    intro_scene_ms = 0;
    intro_movie_ms = 0;
    intro_fade_ms = 0;
    intro_fading_out = 0;
    intro_last_tick = 0;
    intro_input_lock_until = 0;
    intro_frame_count = 0;
}

static int intro_enter_scene(const char *data_dir, const unsigned char *war,
                             size_t war_size, int index)
{
    while (index < INTRO_SCENE_COUNT) {
        const IntroScene *sc = &intro_scenes[index];
        int need_load = 1;

        if (sc->loop_while_voice && !war_audio_voice_active()) {
            index++;
            continue;
        }
        if (index == 1 && intro_clip.count > 0) {
            need_load = 0;
        }
        if (need_load) {
            char flic_path[1024];
            int ok = 0;

            war_flic_free_clip(&intro_clip);
            join_data_path(flic_path, sizeof(flic_path), data_dir,
                           sc->flic_name);
            if (sc->palette_id != 0 && war) {
                size_t pal_size = 0;
                unsigned char *pal =
                    war_load_resource(war, war_size, sc->palette_id, &pal_size);

                if (pal && pal_size >= WAR_PALETTE_SIZE) {
                    ok = war_flic_load_clip_ex(&intro_clip, flic_path, pal, 0);
                }
                free(pal);
            }
            if (!ok) {
                ok = war_flic_load_clip(&intro_clip, flic_path);
            }
            if (!ok || intro_clip.count == 0) {
                fprintf(stderr, "intro flic: cannot decode %s\n", flic_path);
                war_flic_free_clip(&intro_clip);
                index++;
                continue;
            }
        }
        intro_scene_index = index;
        intro_clip.current = 0;
        intro_sfx_played = 0;
        intro_scene_ms = 0;
        intro_movie_ms = 0;
        intro_fade_ms = 0;
        intro_fading_out = 0;
        if (sc->voice_id && war) {
            war_audio_stop_voices();
            war_audio_play_voice(war, war_size, sc->voice_id);
        }
        if (sc->sfx_id && sc->sfx_frame == 0 && war) {
            war_audio_play_sfx(war, war_size, sc->sfx_id);
            intro_sfx_played = 1;
        }
        fprintf(stderr, "intro scene %d: %s frames=%u speed=%ums voice=%04x\n",
                index, sc->flic_name, intro_clip.count,
                (unsigned)intro_clip.speed_ms, sc->voice_id);
        return 1;
    }
    return 0;
}

static int start_intro_sequence(const char *data_dir, const unsigned char *war,
                                size_t war_size)
{
    free_intro();
    war_audio_stop_voices();
    war_audio_stop_sfx();
    war_audio_play_music(war, war_size, 0x1fu, 1);
    if (!intro_enter_scene(data_dir, war, war_size, 0)) {
        free_intro();
        return 0;
    }
    intro_active = 1;
    intro_last_tick = SDL_GetTicks();
    intro_input_lock_until = intro_last_tick + 300u;
    fprintf(stderr, "intro start: active=1\n");
    return 1;
}

static void finish_intro_sequence(const unsigned char *war, size_t war_size,
                                  int skipped)
{
    free_intro();
    war_audio_stop_voices();
    war_audio_stop_sfx();
    war_audio_play_music(war, war_size, 0x1fu, 1);
    fprintf(stderr, "intro end: skipped=%d\n", skipped ? 1 : 0);
}

static int advance_intro_sequence(const char *data_dir, const unsigned char *war,
                                  size_t war_size, uint32_t dt)
{
    const IntroScene *sc;
    uint32_t frame_ms;
    int done_scene = 0;

    if (!intro_active || intro_scene_index < 0 ||
        intro_scene_index >= INTRO_SCENE_COUNT) {
        return 0;
    }
    sc = &intro_scenes[intro_scene_index];
    intro_scene_ms += dt;
    if (intro_fading_out) {
        intro_fade_ms += dt;
        if (intro_fade_ms >= sc->fade_out_ms) {
            return intro_enter_scene(data_dir, war, war_size,
                                     intro_scene_index + 1);
        }
        return 1;
    }
    if (sc->fade_in_ms > 0 && intro_fade_ms < sc->fade_in_ms) {
        intro_fade_ms += dt;
        if (intro_fade_ms > sc->fade_in_ms) {
            intro_fade_ms = sc->fade_in_ms;
        }
    }
    frame_ms = intro_clip.speed_ms ? intro_clip.speed_ms : 71u;
    if (sc->wait_voice_start) {
        if ((sc->fade_in_ms == 0 || intro_fade_ms >= sc->fade_in_ms) &&
            (!war_audio_voice_active() || intro_scene_ms >= sc->max_ms)) {
            done_scene = 1;
        }
    } else if (sc->loop_while_voice) {
        intro_movie_ms += dt;
        while (intro_movie_ms >= frame_ms) {
            intro_movie_ms -= frame_ms;
            if (intro_clip.count > 0) {
                intro_clip.current = (intro_clip.current + 1u) % intro_clip.count;
            }
        }
        if (!war_audio_voice_active() || intro_scene_ms >= sc->max_ms) {
            done_scene = 1;
        }
    } else {
        intro_movie_ms += dt;
        while (intro_movie_ms >= frame_ms &&
               intro_clip.current + 1u < intro_clip.count) {
            intro_movie_ms -= frame_ms;
            intro_clip.current++;
            if (sc->sfx_id && !intro_sfx_played &&
                (int)intro_clip.current >= sc->sfx_frame && war) {
                war_audio_play_sfx(war, war_size, sc->sfx_id);
                intro_sfx_played = 1;
            }
        }
        if (intro_clip.current + 1u >= intro_clip.count &&
            intro_movie_ms >= frame_ms) {
            if (sc->wait_voice_end) {
                if (!war_audio_voice_active() || intro_scene_ms >= sc->max_ms) {
                    done_scene = 1;
                }
            } else {
                done_scene = 1;
            }
        }
    }
    if (done_scene) {
        if (sc->fade_out_ms > 0) {
            intro_fading_out = 1;
            intro_fade_ms = 0;
            return 1;
        }
        return intro_enter_scene(data_dir, war, war_size,
                                 intro_scene_index + 1);
    }
    return 1;
}

static void draw_intro_screen(SDL_Renderer *renderer)
{
    const IntroScene *sc;
    WarFlicFrame *frame;
    int draw_x;
    int draw_y;
    int fade_alpha = 255;

    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    if (!intro_active || intro_scene_index < 0 ||
        intro_scene_index >= INTRO_SCENE_COUNT || intro_clip.count == 0) {
        return;
    }
    sc = &intro_scenes[intro_scene_index];
    if (intro_clip.current >= intro_clip.count) {
        intro_clip.current = intro_clip.count - 1u;
    }
    frame = &intro_clip.frames[intro_clip.current];
    draw_x = (640 - (int)frame->width * 2) / 2;
    draw_y = (400 - (int)frame->height * 2) / 2;
    war_flic_draw_at(renderer, frame, draw_x, draw_y, 2);

    if (intro_fading_out && sc->fade_out_ms > 0) {
        uint32_t rem = intro_fade_ms >= sc->fade_out_ms
                           ? 0u
                           : (sc->fade_out_ms - intro_fade_ms);

        fade_alpha = (int)(rem * 255u / sc->fade_out_ms);
    } else if (sc->fade_in_ms > 0 && intro_fade_ms < sc->fade_in_ms) {
        fade_alpha = (int)(intro_fade_ms * 255u / sc->fade_in_ms);
    }
    if (fade_alpha < 255) {
        SDL_Rect veil = {0, 0, 640, 400};

        if (fade_alpha < 0) {
            fade_alpha = 0;
        }
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, (Uint8)(255 - fade_alpha));
        SDL_RenderFillRect(renderer, &veil);
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
    }
}


static int start_campaign_briefing(const char *data_dir,
                                   const unsigned char *war, size_t war_size,
                                   unsigned int scenario)
{
    char name[64];
    char flic_path[1024];
    unsigned char *text;
    unsigned char *palette;
    size_t text_size = 0;
    size_t palette_size = 0;
    unsigned int level = (scenario - HUMAN_CAMPAIGN_ID) / 2;
    unsigned int text_id;
    unsigned int backdrop_id;
    const unsigned int *grp_ids;
    size_t i;
    int orc = (int)((scenario - HUMAN_CAMPAIGN_ID) & 1u);

    free_briefing();
    briefing_scenario = scenario;
    text_id = (orc ? 0x1b2u : 0x1beu) + level;
    snprintf(name, sizeof(name), "DATA\\%s%02d.WAR",
             orc ? "OMAP" : "HMAP", (int)level + 1);
    join_data_path(flic_path, sizeof(flic_path), data_dir, name);
    if (!war_flic_load_clip(&briefing_clip, flic_path)) {
        fprintf(stderr, "briefing flic: cannot decode %s\n", flic_path);
        return 0;
    }
    text = war_load_resource(war, war_size, text_id, &text_size);
    if (text && text_size) {
        size_t count = text_size < sizeof(briefing_text) - 1
                           ? text_size : sizeof(briefing_text) - 1;
        for (i = 0; i < count && text[i]; i++) {
            briefing_text[i] = (char)text[i];
        }
        briefing_text[i] = '\0';
    }
    free(text);
    {
        char bkey[32];
        const char *loc_brief;

        snprintf(bkey, sizeof(bkey), "briefing.%s.%02u",
                 orc ? "orc" : "human", level + 1u);
        loc_brief = war_loc_get(bkey, briefing_text);
        if (loc_brief && loc_brief != briefing_text && loc_brief[0]) {
            snprintf(briefing_text, sizeof(briefing_text), "%s", loc_brief);
        }
    }

    backdrop_id = orc ? 0x1a8u : 0x1a7u;
    if (!war_bitmap_load(&briefing_backdrop, war, war_size, backdrop_id)) {
        fprintf(stderr, "briefing backdrop: cannot decode %04x\n", backdrop_id);
    }
    palette = war_load_resource(war, war_size, orc ? 0x1aau : 0x1a9u, &palette_size);
    if (palette && palette_size >= WAR_PALETTE_SIZE) {
        memcpy(briefing_palette, palette, WAR_PALETTE_SIZE);
    } else if (briefing_clip.count) {
        memcpy(briefing_palette, briefing_clip.frames[0].palette, WAR_PALETTE_SIZE);
    }
    free(palette);

    grp_ids = orc ? briefing_grp_ids_orc : briefing_grp_ids_human;
    briefing_grp_count = orc ? 3 : 4;
    briefing_variant_b = orc ? 0 : 1;
    for (i = 0; i < (size_t)briefing_grp_count; i++) {
        if (!war_grp_load(&briefing_grps[i], war, war_size, grp_ids[i])) {
            fprintf(stderr, "briefing grp: cannot decode %04x\n", grp_ids[i]);
        }
    }
    briefing_line_count = wrap_text_lines(briefing_text, BRIEF_WRAP_WIDTH,
                                          briefing_lines, BRIEF_MAX_LINES);
    briefing_scroll_y = BRIEF_TEXT_START_Y;
    briefing_step_b = 0;
    briefing_step_c = 1;
    briefing_step_d = 1;
    briefing_frame_c = briefing_variant_b ? briefing_steps3[0] : briefing_steps1[0];
    briefing_frame_d = briefing_variant_b ? briefing_steps4[0] : briefing_steps2[0];
    briefing_credit_last_tick = -1;
    briefing_credit_tick = 0;
    briefing_credit_ms = 0;
    for (i = 0; i < (size_t)BRIEF_MAX_GRPS; i++) {
        briefing_credit_frames[i] = 0;
    }
    briefing_active = 1;
    briefing_phase = BRIEF_PHASE_TEXT;
    briefing_phase_ms = 0;
    briefing_movie_ms = 0;
    briefing_last_tick = SDL_GetTicks();
    briefing_input_lock_until = SDL_GetTicks() + 300u;
    briefing_last_logged_frame = 0;
    briefing_last_logged_scroll = -1;
    war_audio_play_music(war, war_size, 0x1du, 1);
    if (level < 12) {
        war_audio_stop_voices();
        war_audio_play_voice(war, war_size, (orc ? 0x235u : 0x229u) + level);
    }
    fprintf(stderr,
            "briefing start: race=%s scenario=%04x level=%u flic=%s text=%04x bytes=%u "
            "frames=%u speed=%ums backdrop=%04x palette=%04x grps=%d lines=%d\n",
            orc ? "orc" : "human", scenario, level, flic_path, text_id,
            (unsigned)strlen(briefing_text), briefing_clip.count,
            (unsigned)briefing_clip.speed_ms, backdrop_id,
            orc ? 0x1aau : 0x1a9u, briefing_grp_count, briefing_line_count);
    return 1;
}

static void finish_campaign_briefing(WarSession *session, int *session_active,
                                     int *coop_active, const unsigned char *war,
                                     size_t war_size, int start_mission)
{
    unsigned int scenario = briefing_scenario;

    war_audio_stop_voices();
    free_briefing();
    fprintf(stderr, "briefing done: scenario=%04x start=%d\n", scenario,
            start_mission);
    if (start_mission) {
        if (!start_campaign_session(session, session_active, coop_active,
                                    war, war_size, scenario)) {
            fprintf(stderr, "campaign session: %04x failed\n", scenario);
        }
        issue_test_command(session);
    }
}

static uint16_t host_rd16(const unsigned char *p)
{
    return (uint16_t)(p[0] | ((uint16_t)p[1] << 8));
}

static int build_mission_objectives_dialog(const unsigned char *war,
                                           size_t war_size,
                                           unsigned int scenario)
{
    unsigned char *scen_data;
    size_t scen_size = 0;
    unsigned char *buf;
    size_t used = 0;
    unsigned int race;
    unsigned int level;
    uint16_t lumber = 0;
    uint16_t gold = 0;
    uint16_t objectives = 0;
    uint16_t tileset = 0;
    int own_units = 0;
    int own_bld = 0;
    int mines = 0;
    WarScenarioUnits units;
    const char *terrain_name = war_loc_get("ui.terrain.forest_upper", "FOREST");
    const char *goal_summary = war_loc_get("ui.obj.goal_destroy",
                                           "GOAL: DESTROY ALL ENEMIES");
    char title[64];
    char obj_joined[160];
    char line[128];
    int i;

    if (!war || scenario < HUMAN_CAMPAIGN_ID || scenario > CAMPAIGN_LAST_ORC) {
        mission_objectives_ready = 0;
        return 0;
    }
    scen_data = war_load_resource(war, war_size, scenario, &scen_size);
    if (!scen_data || scen_size < 0x98) {
        free(scen_data);
        mission_objectives_ready = 0;
        return 0;
    }
    buf = (unsigned char *)malloc(2048);
    if (!buf) {
        free(scen_data);
        mission_objectives_ready = 0;
        return 0;
    }
    race = (scenario - HUMAN_CAMPAIGN_ID) & 1u;
    level = (scenario - HUMAN_CAMPAIGN_ID) / 2u + 1u;
    lumber = host_rd16(scen_data + 0x3e);
    gold = host_rd16(scen_data + 0x40);
    objectives = host_rd16(scen_data + 0x8e);
    if (scen_size >= 0xd8) {
        tileset = host_rd16(scen_data + 0xd6);
    }
    if (tileset == 0xc3u) {
        terrain_name = war_loc_get("ui.terrain.swamp_upper", "SWAMP");
    } else if (tileset == 0xc6u) {
        terrain_name = war_loc_get("ui.terrain.dungeon_upper", "DUNGEON");
    }
    if (objectives & 0x01u) {
        goal_summary = war_loc_get("ui.obj.goal_build",
                                   "@1GOAL: BUILD 2 TOWN HALLS & 6+ FOOD@2");
    } else if (objectives & 0x10u) {
        goal_summary = war_loc_get("ui.obj.goal_leave1",
                                   "@1GOAL: DESTROY ARMY, LEAVE 1 BLDG@2");
    } else if (objectives & 0x04u) {
        goal_summary = war_loc_get("ui.obj.goal_rescue",
                                   "@1GOAL: RESCUE & REACH EXIT@2");
    } else {
        goal_summary = war_loc_get("ui.obj.goal_all",
                                   "@1GOAL: DESTROY ALL ENEMIES@2");
    }

    memset(&units, 0, sizeof(units));
    if (war_scenario_units_parse(&units, scen_data, scen_size, 0)) {
        for (i = 0; i < units.count; i++) {
            const WarUnit *u = &units.units[i];

            if (u->type == WAR_SIM_GOLD_MINE_TYPE) {
                mines++;
            } else if (u->owner == 0) {
                if (u->type < 32) {
                    own_units++;
                } else if (u->type >= 0x20 && u->type <= 0x31) {
                    own_bld++;
                }
            }
        }
    }

    option_reset_dialog(&mission_objectives_dialog, buf, 2048);
    snprintf(title, sizeof(title), "@1%s %02u: %s@2",
             race ? war_loc_get("hud.faction.orc", "ORC")
                  : war_loc_get("hud.faction.human", "HUMAN"),
             level, campaign_mission_name(race, level));
    option_add_text(&mission_objectives_dialog, buf, &used, 160, -48, title);
    option_add_text(&mission_objectives_dialog, buf, &used, 160, 10,
                    war_loc_get("ui.obj.title", "@1MISSION OBJECTIVES@2"));

    {
        uint16_t obj_off = host_rd16(scen_data + 0x94);
        size_t pos = obj_off;
        size_t out = 0;
        int need_space = 0;
        char okey[32];
        const char *loc_obj = NULL;

        while (obj_off > 0 && pos < scen_size && scen_data[pos] != '\0' &&
               out + 2 < sizeof(obj_joined)) {
            unsigned char ch = scen_data[pos++];

            if (ch == ' ' || ch == '\n' || ch == '\r' || ch == '\t') {
                if (out > 0) {
                    need_space = 1;
                }
                continue;
            }
            if (need_space && out + 1 < sizeof(obj_joined)) {
                obj_joined[out++] = ' ';
                need_space = 0;
            }
            if (out + 1 < sizeof(obj_joined)) {
                obj_joined[out++] = (char)toupper(ch);
            }
        }
        obj_joined[out] = '\0';
        snprintf(okey, sizeof(okey), "obj.summary.%s.%02u",
                 race ? "orc" : "human", level);
        loc_obj = war_loc_get(okey, obj_joined);
        if (loc_obj && loc_obj[0] != '\0') {
            option_add_text_type(&mission_objectives_dialog, buf, &used, 160,
                                 26, loc_obj, 5);
        }
    }
    option_add_text_type(&mission_objectives_dialog, buf, &used, 160, 38,
                         goal_summary, 5);

    snprintf(line, sizeof(line),
             war_loc_get("ui.obj.terrain_fmt",
                         "TERRAIN: %s   GOLD: %u   LUMBER: %u"),
             terrain_name, (unsigned)gold, (unsigned)lumber);
    option_add_text_type(&mission_objectives_dialog, buf, &used, 160, 56,
                         line, 5);
    snprintf(line, sizeof(line),
             war_loc_get("ui.obj.forces_fmt",
                         "FORCES: %d UNITS, %d BLDG   MINES: %d"),
             own_units, own_bld, mines);
    option_add_text_type(&mission_objectives_dialog, buf, &used, 160, 68,
                         line, 5);
    if (coop_briefing_pending) {
        char p1_buf[48];
        const char *n0 = coop_lobby_state.slot_names[0][0]
                             ? coop_lobby_state.slot_names[0]
                             : "P1";
        const char *n1 = coop_lobby_state.slot_names[1][0]
                             ? coop_lobby_state.slot_names[1]
                             : "P2";
        int p1_r = coop_obj_seat == 0 ? coop_obj_ready_self : coop_obj_ready_peer;
        int p2_r = coop_obj_seat == 0 ? coop_obj_ready_peer : coop_obj_ready_self;

        snprintf(p1_buf, sizeof(p1_buf), "%s:%s   %s:%s", n0,
                 p1_r ? "READY" : "WAIT", n1, p2_r ? "READY" : "WAIT");
        option_add_text_type(&mission_objectives_dialog, buf, &used, 160, 84,
                             p1_buf, 5);
    } else {
        option_add_text_type(&mission_objectives_dialog, buf, &used, 160, 84,
                             war_loc_get("ui.obj.ingame_hint",
                                         "INGAME: F8 GOALS"),
                             5);
    }

    option_add_item(&mission_objectives_dialog, buf, &used, 40, 104,
                    MISSION_OBJ_START_CODE, 'S',
                    coop_briefing_pending && coop_obj_ready_self
                        ? war_loc_get("ui.mp_ui.waiting_p2", "Waiting P2...")
                        : war_loc_get("ui.obj.start_mission",
                                      "@1S@2tart Mission"),
                    112);
    if (mission_objectives_dialog.count >= 1) {
        WarDialogItem *it = &mission_objectives_dialog.items[0];
        it->art = 0xf1u;
        it->art_pressed = 0xf2u;
        it->w = 112;
        it->h = 15;
        it->text_scale = 0;
    }
    option_add_item(&mission_objectives_dialog, buf, &used, 168, 104,
                    MISSION_OBJ_BACK_CODE, 'B',
                    war_loc_get("ui.obj.back", "@1B@2ack"), 112);
    if (mission_objectives_dialog.count >= 2) {
        WarDialogItem *it = &mission_objectives_dialog.items[1];
        it->art = 0xf1u;
        it->art_pressed = 0xf2u;
        it->w = 112;
        it->h = 15;
        it->text_scale = 0;
    }
    mission_objectives_dialog.size = used;
    mission_objectives_scenario = scenario;
    mission_objectives_ready = 1;
    free(scen_data);
    fprintf(stderr,
            "mission objectives screen: scenario=%04x terrain=%s gold=%u lumber=%u units=%d bld=%d mines=%d\n",
            scenario, terrain_name, (unsigned)gold, (unsigned)lumber,
            own_units, own_bld, mines);
    return 1;
}

static void custom_add_art_button(WarDialog *dialog, unsigned char *data,
                                  size_t *used, int x, int y, uint16_t code,
                                  int hotkey, const char *label, int w,
                                  uint16_t art, uint16_t art_pressed)
{
    WarDialogItem *item;

    option_add_item(dialog, data, used, x, y, code, hotkey, label, w);
    if (!dialog || dialog->count == 0) {
        return;
    }
    item = &dialog->items[dialog->count - 1];
    item->art = art;
    item->art_pressed = art_pressed;
    item->w = (int16_t)w;
    item->h = 15;
    item->text_scale = 0;
}

static const char *custom_map_entry_name(uint8_t group, uint8_t index,
                                         char *buf, size_t cap)
{
    static const char *const random_keys[5] = {
        "ui.custom.map_random_town", "ui.custom.map_random_map",
        "ui.custom.map_forest", "ui.custom.map_swamp",
        "ui.custom.map_dungeon"
    };
    static const char *const random_names[5] = {
        "Random Town", "Random Map", "Forest", "Swamp", "Dungeon"
    };

    if (group == 0) {
        snprintf(buf, cap, "%s %u",
                 war_loc_get("ui.custom.map_forest", "Forest"),
                 (unsigned)(index % 7u) + 1u);
    } else if (group == 1) {
        snprintf(buf, cap, "%s %u",
                 war_loc_get("ui.custom.map_swamp", "Swamp"),
                 (unsigned)(index % 7u) + 1u);
    } else if (group == 2) {
        snprintf(buf, cap, "%s %u",
                 war_loc_get("ui.custom.map_dungeon", "Dungeon"),
                 (unsigned)(index % 7u) + 1u);
    } else {
        uint8_t ri = index < 5u ? index : 0u;

        snprintf(buf, cap, "%s",
                 war_loc_get(random_keys[ri], random_names[ri]));
    }
    return buf;
}

static int custom_map_group_count(uint8_t group)
{
    return group >= 3u ? 5 : 7;
}

static int custom_army_total(const uint8_t army[7])
{
    int total = 0;
    int i;

    for (i = 0; i < 7; i++) {
        if (army[i] > 1u) {
            total += (int)(army[i] - 1u);
        }
    }
    return total;
}

static void mp_add_item(WarDialog *dialog, unsigned char *data, size_t *used,
                        int x, int y, int w, int h, uint16_t code, int hotkey,
                        const char *label, uint16_t art, uint16_t art_pressed,
                        uint16_t text_scale);
static const char *lan_diff_short_label(uint8_t d);

static int custom_is_dungeon_map(const WarLanConfig *cfg)
{
    if (!cfg) {
        return 0;
    }
    return cfg->map_group == 2 ||
           (cfg->map_group == 3 && cfg->map_index == 4);
}

static int custom_has_enemy_ai(const WarLanConfig *cfg)
{
    int slot;

    if (!cfg) {
        return 0;
    }
    for (slot = 1; slot < 4; slot++) {
        if (cfg->active[slot] &&
            (cfg->team[slot] & 3u) != (cfg->team[0] & 3u)) {
            return 1;
        }
    }
    return 0;
}

static void custom_enforce_map_slot_limits(WarLanConfig *cfg)
{
    if (!cfg) {
        return;
    }
    cfg->active[0] = 1;
    cfg->is_ai[0] = 0;
    if (custom_is_dungeon_map(cfg)) {
        cfg->active[3] = 0;
    }
}

static void build_custom_game_dialog(void)
{
    unsigned char *data = (unsigned char *)malloc(2048);
    size_t used = 0;
    char line[64];
    char tb[16];
    int is_dungeon;
    int slot;
    int row;

    if (!data) {
        fprintf(stderr, "custom game dialog: allocation failed\n");
        custom_game_ready = 0;
        return;
    }
    sync_new_exp_difficulty_limits(option_gameplay_new);
    custom_enforce_map_slot_limits(&custom_lan_config);
    custom_lan_config.difficulty = (uint8_t)option_difficulty;
    is_dungeon = custom_is_dungeon_map(&custom_lan_config);
    option_reset_dialog(&custom_game_dialog, data, 2048);
    custom_game_dialog.x = 0;
    custom_game_dialog.y = 0;

    /* Header Options button */
    mp_add_item(&custom_game_dialog, data, &used, 154, 7, 48, 13,
                CUSTOM_GAME_OPTIONS_CODE, 'O',
                war_loc_get("ui.main.options", "Options"), 0, 0, 110);

    /* 4-Slot Matchup Panel: Slot 0 (YOU) + Slots 1..3 (AI 1..3) */
    for (slot = 0; slot < 4; slot++) {
        int ry = 29 + slot * 16;

        if (slot == 0) {
            mp_add_item(&custom_game_dialog, data, &used, 104, ry, 32, 13,
                        (uint16_t)(CUSTOM_SLOT_RACE_BASE + slot), 'Y',
                        custom_lan_config.race[0]
                            ? war_loc_get("ui.race.orc", "Orc")
                            : war_loc_get("ui.race.human", "Human"),
                        0, 0, 105);
            snprintf(tb, sizeof(tb), "T%u",
                     (unsigned)(custom_lan_config.team[0] & 3u) + 1u);
            mp_add_item(&custom_game_dialog, data, &used, 138, ry, 20, 13,
                        (uint16_t)(CUSTOM_SLOT_TEAM_BASE + slot), 0, tb, 0, 0,
                        105);
            continue;
        }
        if (slot == 3 && is_dungeon) {
            continue;
        }
        mp_add_item(&custom_game_dialog, data, &used, 74, ry, 28, 13,
                    (uint16_t)(CUSTOM_SLOT_MODE_BASE + slot), 0,
                    custom_lan_config.active[slot]
                        ? war_loc_get("ui.mp_ui.slot_ai", "AI")
                        : war_loc_get("ui.mp_ui.slot_closed", "Closed"),
                    0, 0, 100);
        if (custom_lan_config.active[slot]) {
            mp_add_item(&custom_game_dialog, data, &used, 104, ry, 32, 13,
                        (uint16_t)(CUSTOM_SLOT_RACE_BASE + slot), 0,
                        custom_lan_config.race[slot]
                            ? war_loc_get("ui.race.orc", "Orc")
                            : war_loc_get("ui.race.human", "Human"),
                        0, 0, 105);
            snprintf(tb, sizeof(tb), "T%u",
                     (unsigned)(custom_lan_config.team[slot] & 3u) + 1u);
            mp_add_item(&custom_game_dialog, data, &used, 138, ry, 20, 13,
                        (uint16_t)(CUSTOM_SLOT_TEAM_BASE + slot), 0, tb, 0, 0,
                        105);
            mp_add_item(&custom_game_dialog, data, &used, 160, ry, 36, 13,
                        (uint16_t)(CUSTOM_SLOT_DIFF_BASE + slot), 0,
                        lan_diff_short_label(custom_lan_config.slot_diff[slot]),
                        0, 0, 100);
        }
    }

    /* Starting Army Panel: Default reset + 7 inline +/- row steppers */
    mp_add_item(&custom_game_dialog, data, &used, 152, 97, 44, 10,
                CUSTOM_ARMY_RESET_CODE, 'R',
                war_loc_get("ui.custom.army_default", "Default"), 0, 0, 95);
    for (row = 0; row < 7; row++) {
        int ry = 110 + row * 12;

        mp_add_item(&custom_game_dialog, data, &used, 139, ry, 15, 11,
                    (uint16_t)(CUSTOM_ARMY_DEC_BASE + row), 0, "-", 0, 0, 105);
        mp_add_item(&custom_game_dialog, data, &used, 179, ry, 15, 11,
                    (uint16_t)(CUSTOM_ARMY_INC_BASE + row), 0, "+", 0, 0, 105);
    }

    /* Right column: Map < / Set Map / >, Mode, Start Game, Back */
    mp_add_item(&custom_game_dialog, data, &used, 205, 133, 18, 13,
                CUSTOM_MAP_PREV_CODE, 0, "<", 0, 0, 115);
    mp_add_item(&custom_game_dialog, data, &used, 225, 133, 67, 13,
                CUSTOM_GAME_MAP_CODE, 'M',
                war_loc_get("ui.custom.set_map", "Set @1M@2ap"), 0, 0, 105);
    mp_add_item(&custom_game_dialog, data, &used, 294, 133, 18, 13,
                CUSTOM_MAP_NEXT_CODE, 0, ">", 0, 0, 115);

    snprintf(line, sizeof(line), "MODE:%s",
             option_gameplay_new == WAR_GAMEPLAY_NEW_EXPERIENCE
                 ? "NEW EXP"
                 : (option_gameplay_new == WAR_GAMEPLAY_CLASSIC ? "CLASSIC"
                                                                : "NEW"));
    mp_add_item(&custom_game_dialog, data, &used, 205, 148, 107, 13,
                CUSTOM_GAME_MODE_CODE, 'G', line, 0, 0, 105);
    mp_add_item(&custom_game_dialog, data, &used, 205, 164, 107, 14,
                CUSTOM_OK_CODE, 'S',
                war_loc_get("ui.custom.start_game", "@1S@2tart Game"), 0, 0,
                120);
    mp_add_item(&custom_game_dialog, data, &used, 205, 180, 107, 13,
                CUSTOM_CANCEL_CODE, 'B',
                war_loc_get("ui.common.back", "@1B@2ack"), 0, 0, 115);

    custom_game_dialog.size = used;
    custom_game_ready = 1;
    fprintf(stderr,
            "custom game menu: slots=%u,%u,%u,%u map=%u:%u army=%d\n",
            (unsigned)custom_lan_config.active[0],
            (unsigned)custom_lan_config.active[1],
            (unsigned)custom_lan_config.active[2],
            (unsigned)custom_lan_config.active[3],
            (unsigned)custom_lan_config.map_group,
            (unsigned)custom_lan_config.map_index,
            custom_army_total(custom_lan_config.army));
}

static void build_new_exp_warning_dialog(void)
{
    unsigned char *data = (unsigned char *)malloc(1024);
    size_t used = 0;

    if (!data) {
        new_exp_warn_ready = 0;
        return;
    }
    option_reset_dialog(&new_exp_warn_dialog, data, 1024);
    option_add_text(&new_exp_warn_dialog, data, &used, 160, 14,
                    war_loc_get("ui.newexp.warn_title",
                                "NEW EXPERIENCE (BETA)"));
    option_add_text_type(
        &new_exp_warn_dialog, data, &used, 160, 36,
        war_loc_get("ui.newexp.warn_line1",
                    "WARNING: BETA / NOT YET BALANCED"),
        5);
    option_add_text_type(
        &new_exp_warn_dialog, data, &used, 160, 54,
        war_loc_get("ui.newexp.warn_line2",
                    "ADDS WOW-INSPIRED CLASSES, SPECS & XP."),
        5);
    option_add_text_type(
        &new_exp_warn_dialog, data, &used, 160, 70,
        war_loc_get("ui.newexp.warn_line3",
                    "VALUES & BALANCE ARE EXPERIMENTAL."),
        5);
    option_add_styled_item(&new_exp_warn_dialog, data, &used, 133, 98,
                           NEW_EXP_WARN_OK_CODE, 'O',
                           war_loc_get("ui.common.ok", "@1O@2k"), 54);
    new_exp_warn_dialog.size = used;
    new_exp_warn_ready = 1;
}

static void open_new_exp_warning(UiState *ui_state)
{
    new_exp_warn_return_state = *ui_state;
    build_new_exp_warning_dialog();
    if (new_exp_warn_ready) {
        *ui_state = UI_STATE_NEW_EXP_WARNING;
    }
}

static void build_custom_race_dialog(void)
{
    unsigned char *data = (unsigned char *)malloc(1024);
    size_t used = 0;

    if (!data) {
        fprintf(stderr, "custom race dialog: allocation failed\n");
        custom_race_ready = 0;
        return;
    }
    custom_temp_difficulty = (uint8_t)clamp_difficulty_for_mode(
        (int)custom_temp_difficulty, option_gameplay_new);
    option_reset_dialog(&custom_race_dialog, data, 1024);
    option_add_text(&custom_race_dialog, data, &used, 160, 10,
                    war_loc_get("ui.custom.race_title", "Set Player Races"));
    option_add_text_type(&custom_race_dialog, data, &used, 138, 39,
                         war_loc_get("ui.custom.your_race", "@1Y@2our Race:"),
                         2);
    option_add_text_type(&custom_race_dialog, data, &used, 138, 58,
                         war_loc_get("ui.custom.enemy_race", "@1E@2nemy Race:"),
                         2);
    option_add_text_type(&custom_race_dialog, data, &used, 138, 77,
                         war_loc_get("ui.custom.difficulty", "@1D@2ifficulty:"),
                         2);

    custom_add_art_button(&custom_race_dialog, data, &used, 143, 35,
                          CUSTOM_RACE_PLAYER_PREV, 0, "", 15, 0xf6u, 0xf7u);
    option_add_text(&custom_race_dialog, data, &used, 188, 39,
                    custom_temp_player_race
                        ? war_loc_get("ui.race.orc", "Orc")
                        : war_loc_get("ui.race.human", "Human"));
    custom_add_art_button(&custom_race_dialog, data, &used, 218, 35,
                          CUSTOM_RACE_PLAYER_NEXT, 'Y', "", 15, 0xf8u, 0xf9u);

    custom_add_art_button(&custom_race_dialog, data, &used, 143, 54,
                          CUSTOM_RACE_ENEMY_PREV, 0, "", 15, 0xf6u, 0xf7u);
    option_add_text(&custom_race_dialog, data, &used, 188, 58,
                    custom_temp_enemy_race
                        ? war_loc_get("ui.race.orc", "Orc")
                        : war_loc_get("ui.race.human", "Human"));
    custom_add_art_button(&custom_race_dialog, data, &used, 218, 54,
                          CUSTOM_RACE_ENEMY_NEXT, 'E', "", 15, 0xf8u, 0xf9u);

    custom_add_art_button(&custom_race_dialog, data, &used, 143, 73,
                          CUSTOM_RACE_DIFF_PREV, 0, "", 15, 0xf6u, 0xf7u);
    option_add_text(&custom_race_dialog, data, &used, 188, 77,
                    war_ai_difficulty_name(custom_temp_difficulty));
    custom_add_art_button(&custom_race_dialog, data, &used, 218, 73,
                          CUSTOM_RACE_DIFF_NEXT, 'D', "", 15, 0xf8u, 0xf9u);

    custom_add_art_button(&custom_race_dialog, data, &used, 85, 103,
                          CUSTOM_OK_CODE, 'O',
                          war_loc_get("ui.common.ok", "@1O@2k"), 54,
                          0xf3u, 0xf4u);
    custom_add_art_button(&custom_race_dialog, data, &used, 178, 103,
                          CUSTOM_CANCEL_CODE, 'C',
                          war_loc_get("ui.common.cancel", "@1C@2ancel"), 54,
                          0xf3u, 0xf4u);
    custom_race_dialog.size = used;
    custom_race_ready = 1;
}

static void build_custom_army_dialog(void)
{
    static const char *const human_labels[7] = {
        "Peasants", "Footmen", "Archers", "Knights",
        "Catapults", "Clerics", "Conjurers"
    };
    static const char *const orc_labels[7] = {
        "Peons", "Grunts", "Spearmen", "Raiders",
        "Catapults", "Necrolytes", "Warlocks"
    };
    int is_new_exp = (option_gameplay_new == WAR_GAMEPLAY_NEW_EXPERIENCE);
    int is_orc = (custom_sub_for_lan ? lan_config.race[0]
                                     : custom_lan_config.race[0]) != 0;
    int tx_x = is_new_exp ? 128 : 122;
    int dec_x = is_new_exp ? 131 : 126;
    int val_x = is_new_exp ? 154 : 150;
    int inc_x = is_new_exp ? 162 : 159;
    unsigned char *data = (unsigned char *)malloc(1536);
    size_t used = 0;
    const char *const *labels = is_orc ? orc_labels : human_labels;
    char text[32];
    int row;

    if (!data) {
        fprintf(stderr, "custom army dialog: allocation failed\n");
        custom_army_ready = 0;
        return;
    }
    option_reset_dialog(&custom_army_dialog, data, 1536);
    option_add_text(&custom_army_dialog, data, &used, 210, 20,
                    war_loc_get("ui.custom.army_set", "Set"));
    option_add_text(&custom_army_dialog, data, &used, 210, 30,
                    war_loc_get("ui.custom.army_word", "Army"));

    for (row = 0; row < 7; row++) {
        int y = 7 + row * 17;
        uint8_t val = custom_temp_army[row];
        char akey[40];
        const char *row_label;

        if (is_new_exp && row != 0 && row != 4) {
            static const uint8_t hum_types[7] = {
                0x02, 0x00, 0x08, 0x06, 0x04, 0x0c, 0x0a
            };
            static const uint8_t orc_types[7] = {
                0x03, 0x01, 0x09, 0x07, 0x05, 0x0d, 0x0b
            };
            static char nexp_army_buf[48];
            uint8_t utype = is_orc ? orc_types[row] : hum_types[row];

            war_exp_format_unit_name(utype, 0, 0, nexp_army_buf,
                                     sizeof(nexp_army_buf));
            row_label = nexp_army_buf[0] ? nexp_army_buf : labels[row];
        } else {
            snprintf(akey, sizeof(akey), "ui.custom.army_%s_%d",
                     is_orc ? "orc" : "human", row);
            row_label = war_loc_get(akey, labels[row]);
        }
        option_add_text_type(&custom_army_dialog, data, &used, tx_x, y + 4,
                             row_label, 2);
        custom_add_art_button(&custom_army_dialog, data, &used, dec_x, y,
                              (uint16_t)(CUSTOM_ARMY_DEC_BASE + row), 0, "",
                              15, 0xf6u, 0xf7u);
        if (val == 0) {
            snprintf(text, sizeof(text), "%s",
                     war_loc_get("ui.custom.off", "Off"));
        } else {
            snprintf(text, sizeof(text), "%u", (unsigned)(val - 1u));
        }
        option_add_text(&custom_army_dialog, data, &used, val_x, y + 4, text);
        custom_add_art_button(&custom_army_dialog, data, &used, inc_x, y,
                              (uint16_t)(CUSTOM_ARMY_INC_BASE + row), 0, "",
                              15, 0xf8u, 0xf9u);
    }

    custom_add_art_button(&custom_army_dialog, data, &used, 183, 48,
                          CUSTOM_OK_CODE, 'O',
                          war_loc_get("ui.common.ok", "@1O@2k"), 54,
                          0xf3u, 0xf4u);
    custom_add_art_button(&custom_army_dialog, data, &used, 183, 68,
                          CUSTOM_CANCEL_CODE, 'C',
                          war_loc_get("ui.common.cancel", "@1C@2ancel"), 54,
                          0xf3u, 0xf4u);
    snprintf(text, sizeof(text),
             war_loc_get("ui.custom.total_fmt", "Total: %d"),
             custom_army_total(custom_temp_army));
    option_add_text(&custom_army_dialog, data, &used, 210, 92, text);
    if (custom_army_zero_warn) {
        option_add_text_type(&custom_army_dialog, data, &used, 210, 108,
                             war_loc_get("ui.custom.total_zero",
                                         "@1TOTAL IS ZERO!@2"),
                             5);
    }
    custom_army_dialog.size = used;
    custom_army_ready = 1;
}

static void build_custom_map_dialog(void)
{
    static const char *const cat_keys[4] = {
        "ui.custom.cat_forest", "ui.custom.cat_swamp",
        "ui.custom.cat_dungeon", "ui.custom.cat_random"
    };
    static const char *const cat_act_keys[4] = {
        "ui.custom.cat_forest_act", "ui.custom.cat_swamp_act",
        "ui.custom.cat_dungeon_act", "ui.custom.cat_random_act"
    };
    static const char *const cat_labels[4] = {
        "@1F@2orest", "@1S@2wamp", "@1D@2ungeon", "@1R@2andom"
    };
    static const char *const cat_active_labels[4] = {
        "@1Forest@2", "@1Swamp@2", "@1Dungeon@2", "@1Random@2"
    };
    static const int cat_keys_hk[4] = {'F', 'S', 'D', 'R'};
    unsigned char *data = (unsigned char *)malloc(1024);
    size_t used = 0;
    int i;

    if (!data) {
        fprintf(stderr, "custom map dialog: allocation failed\n");
        custom_map_ready = 0;
        return;
    }
    option_reset_dialog(&custom_map_dialog, data, 1024);
    option_add_text(&custom_map_dialog, data, &used, 160, 10,
                    war_loc_get("ui.custom.map_title", "Set Map"));
    for (i = 0; i < 4; i++) {
        int active = (int)custom_temp_map_group == i;

        custom_add_art_button(&custom_map_dialog, data, &used, 85, 24 + i * 20,
                              (uint16_t)(CUSTOM_MAP_CAT_BASE + i),
                              cat_keys_hk[i],
                              active ? war_loc_get(cat_act_keys[i],
                                                   cat_active_labels[i])
                                     : war_loc_get(cat_keys[i], cat_labels[i]),
                              54, 0xf3u, 0xf4u);
    }
    custom_add_art_button(&custom_map_dialog, data, &used, 85, 103,
                          CUSTOM_OK_CODE, 'O',
                          war_loc_get("ui.common.ok", "@1O@2k"), 54,
                          0xf3u, 0xf4u);
    custom_add_art_button(&custom_map_dialog, data, &used, 178, 103,
                          CUSTOM_CANCEL_CODE, 'C',
                          war_loc_get("ui.common.cancel", "@1C@2ancel"), 54,
                          0xf3u, 0xf4u);
    custom_map_dialog.size = used;
    custom_map_ready = 1;
}

static void draw_custom_map_list(SDL_Renderer *renderer, const WarUiRenderer *ui,
                                 int scale)
{
    const WarBitmap *box;
    int count;
    int i;

    if (!renderer || !ui) {
        return;
    }
    box = war_ui_bitmap(ui, 0xfau);
    if (box) {
        war_bitmap_draw_ui(renderer, box, CUSTOM_MAP_LIST_X * scale,
                           (DIALOG_ORIGIN_Y + CUSTOM_MAP_LIST_Y) * scale,
                           ui->palette, scale);
    }
    count = custom_map_group_count(custom_temp_map_group);
    for (i = 0; i < count; i++) {
        char name[32];
        int y = DIALOG_ORIGIN_Y + CUSTOM_MAP_LIST_Y + 4 + i * 10;
        int selected = (i == (int)custom_temp_map_index);

        custom_map_entry_name(custom_temp_map_group, (uint8_t)i, name,
                              sizeof(name));
        if (selected) {
            SDL_Rect r;

            r.x = (CUSTOM_MAP_LIST_X + 3) * scale;
            r.y = (y - 1) * scale;
            r.w = (CUSTOM_MAP_LIST_W - 6) * scale;
            r.h = 9 * scale;
            SDL_SetRenderDrawColor(renderer, 36, 48, 32, 255);
            SDL_RenderFillRect(renderer, &r);
        }
        war_draw_text_ui(renderer, name, (CUSTOM_MAP_LIST_X + 5) * scale,
                         y * scale, scale, ui->palette, selected);
    }
}

static int start_custom_game_session(WarSession *session, int *session_active,
                                     int *coop_active, WarGameplay *gameplay,
                                     const unsigned char *war, size_t war_size,
                                     const WarLanConfig *cfg)
{
    WarLanConfig resolved = *cfg;
    unsigned int scenario;
    uint32_t seed;
    int si;

    custom_enforce_map_slot_limits(&resolved);
    resolved.difficulty = (uint8_t)clamp_difficulty_for_mode(
        (int)resolved.difficulty, option_gameplay_new);
    for (si = 0; si < 4; si++) {
        resolved.slot_diff[si] = (uint8_t)clamp_difficulty_for_mode(
            (int)resolved.slot_diff[si], option_gameplay_new);
    }
    if (resolved.seed == 0) {
        seed = (uint32_t)SDL_GetTicks() ^ 0x5a17c391u;
        if (seed == 0) {
            seed = 0x12345678u;
        }
        resolved.seed = seed;
    }
    scenario = war_lan_resolve_scenario(&resolved, resolved.seed);
    war_session_shutdown(session);
    reset_sim_clock();
    *session_active = war_session_init_lan(session, war, war_size, scenario,
                                           0, &resolved, 0);
    *coop_active = 0;
    coop_campaign_session = 0;
    lan_session_active = 0;
    if (*session_active) {
        last_custom_lan_config = resolved;
        last_session_had_custom = 1;
        snprintf(session->player_names[0], sizeof(session->player_names[0]),
                 "%s", option_player_name);
        snprintf(session->player_names[1], sizeof(session->player_names[1]),
                 "AI 1");
        snprintf(session->player_names[2], sizeof(session->player_names[2]),
                 "AI 2");
        snprintf(session->player_names[3], sizeof(session->player_names[3]),
                 "AI 3");
        war_sim_set_pop_limit(&session->sim, (uint16_t)option_pop_limit);
        war_gameplay_enter(gameplay, session, option_controls_new);
        war_gameplay_set_gameplay_mode(gameplay, option_gameplay_new);
        war_gameplay_set_graphics_mode(gameplay, option_graphics_new);
        war_gameplay_set_scroll_speed(gameplay, option_scroll_speed);
        war_gameplay_set_key_scroll_speed(gameplay, option_key_scroll_speed);
        war_gameplay_set_building_keys(gameplay, option_building_keys);
    }
    campaign_state.active = 0;
    campaign_state.complete = 0;
    campaign_state.pending = 0;
    last_mission_result = WAR_MISSION_NONE;
    fprintf(stderr,
            "custom game session: scenario=%04x slots=%u,%u,%u,%u ok=%d\n",
            scenario, (unsigned)resolved.active[0],
            (unsigned)resolved.active[1], (unsigned)resolved.active[2],
            (unsigned)resolved.active[3], *session_active);
    return *session_active;
}

static uint32_t coop_rd32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static uint16_t coop_rd16(const uint8_t *p)
{
    return (uint16_t)(p[0] | ((uint16_t)p[1] << 8));
}

static void coop_wr32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v & 0xffu);
    p[1] = (uint8_t)((v >> 8) & 0xffu);
    p[2] = (uint8_t)((v >> 16) & 0xffu);
    p[3] = (uint8_t)((v >> 24) & 0xffu);
}

static void coop_wr16(uint8_t *p, uint16_t v)
{
    p[0] = (uint8_t)(v & 0xffu);
    p[1] = (uint8_t)((v >> 8) & 0xffu);
}

static unsigned int coop_port_from_env(void)
{
    const char *port_text = getenv("WAR_NET_PORT");
    unsigned int p = port_text && *port_text
                         ? (unsigned int)strtoul(port_text, NULL, 0)
                         : COOP_PORT_DEFAULT;

    return p ? p : COOP_PORT_DEFAULT;
}

static unsigned int coop_scenario_id(unsigned int race, unsigned int mission)
{
    if (mission < 1u) {
        mission = 1u;
    }
    if (mission > MAX_CAMPAIGN_MISSIONS) {
        mission = MAX_CAMPAIGN_MISSIONS;
    }
    return HUMAN_CAMPAIGN_ID + (mission - 1u) * 2u + (race & 1u);
}

static void coop_send_bye(WarNet *net, int net_ready, uint8_t seat)
{
    uint8_t pkt[4] = {COOP_NET_PKT_BYE, seat, 0, 0};

    if (net && net_ready && net->ready && net->peer_len > 0) {
        war_net_send(net, pkt, sizeof(pkt));
    }
}

static void coop_close_net(WarNet *net, int *net_ready, uint8_t seat)
{
    coop_send_bye(net, net_ready ? *net_ready : 0, seat);
    if (net_ready && *net_ready) {
        war_net_free(net);
        *net_ready = 0;
    }
    if (coop_disc_ready) {
        war_net_free(&coop_disc_net);
        coop_disc_ready = 0;
    }
    coop_hosting = 0;
    coop_joining = 0;
    coop_peer_connected = 0;
    coop_ip_editing = 0;
    coop_countdown_active = 0;
    coop_countdown_sec = 0;
    coop_lobby_state.p1_ready = 0;
    coop_lobby_state.p2_ready = 0;
    coop_lobby_state.chat_editing = 0;
    memset(coop_unit_roles, 0, sizeof(coop_unit_roles));
    online_session_active = 0;
    online_room_code[0] = '\0';
    mp_clear_match_overrides();
}

static void mp_send_ready_pkt(WarNet *net, int net_ready, uint8_t pkt_type,
                              uint8_t seat, uint8_t ready)
{
    uint8_t pkt[4] = {pkt_type, seat, (uint8_t)(ready ? 1u : 0u), 0};

    if (net && net_ready && net->ready && net->peer_len > 0) {
        war_net_send(net, pkt, sizeof(pkt));
    }
}

static void mp_send_chat_pkt(WarNet *net, int net_ready, uint8_t pkt_type,
                             uint8_t sender, const char *text)
{
    uint8_t pkt[4 + WAR_MP_CHAT_TEXT_MAX];
    size_t len = 0;

    if (!net || !net_ready || !net->ready || net->peer_len == 0 || !text ||
        !*text) {
        return;
    }
    len = strlen(text);
    if (len > WAR_MP_CHAT_TEXT_MAX) {
        len = WAR_MP_CHAT_TEXT_MAX;
    }
    memset(pkt, 0, sizeof(pkt));
    pkt[0] = pkt_type;
    pkt[1] = sender;
    pkt[2] = (uint8_t)len;
    memcpy(pkt + 3, text, len);
    war_net_send(net, pkt, 3u + len);
}

static void mp_send_sys_chat(WarNet *net, int net_ready, WarMpLobbyState *st,
                             uint8_t pkt_type, const char *fmt, ...)
{
    char msg[64];
    va_list ap;

    if (!st || !fmt) {
        return;
    }
    va_start(ap, fmt);
    vsnprintf(msg, sizeof(msg), fmt, ap);
    va_end(ap);
    msg[WAR_MP_CHAT_TEXT_MAX] = '\0';
    war_mp_lobby_chat_push(st, 0u, msg);
    mp_send_chat_pkt(net, net_ready, pkt_type, 0u, msg);
}

static void coop_cancel_countdown(WarNet *net, int net_ready, int announce)
{
    if (coop_countdown_active) {
        coop_countdown_active = 0;
        coop_countdown_sec = 0;
        if (announce) {
            mp_send_sys_chat(net, net_ready, &coop_lobby_state,
                             COOP_NET_PKT_CHAT, "COUNTDOWN CANCELLED!");
        }
    }
}

static void lan_cancel_countdown(WarNet *net, int net_ready, int announce)
{
    if (lan_countdown_active) {
        lan_countdown_active = 0;
        lan_countdown_sec = 0;
        if (announce) {
            mp_send_sys_chat(net, net_ready, &lan_lobby_state,
                             LAN_NET_PKT_CHAT, "COUNTDOWN CANCELLED!");
        }
    }
}

static void ensure_coop_preview(const unsigned char *war, size_t war_size)
{
    unsigned int sc = coop_scenario_id(coop_race, coop_mission);

    if (!war) {
        return;
    }
    if (!coop_map_preview.loaded || coop_map_preview.scenario_id != sc ||
        coop_map_preview.is_lan != 0) {
        war_mp_map_preview_load(&coop_map_preview, war, war_size, sc, 0, 0,
                                NULL);
    }
}

static void ensure_mission_preview(const unsigned char *war, size_t war_size,
                                   unsigned int race, unsigned int mission)
{
    unsigned int sc;

    if (!war || mission < 1u || mission > MAX_CAMPAIGN_MISSIONS) {
        return;
    }
    sc = HUMAN_CAMPAIGN_ID + (mission - 1u) * 2u + (race & 1u);
    if (!mission_map_preview.loaded || mission_map_preview.scenario_id != sc ||
        mission_map_preview.is_lan != 0) {
        war_mp_map_preview_load(&mission_map_preview, war, war_size, sc, 0, 0,
                                NULL);
    }
}

static void ensure_load_preview(const unsigned char *war, size_t war_size,
                                unsigned int sc)
{
    if (!war || sc == 0u) {
        return;
    }
    if (!load_map_preview.loaded || load_map_preview.scenario_id != sc ||
        load_map_preview.is_lan != 0) {
        war_mp_map_preview_load(&load_map_preview, war, war_size, sc, 0, 0,
                                NULL);
    }
}

static void ensure_custom_preview(const unsigned char *war, size_t war_size)
{
    unsigned int sc = 0;
    int is_rnd = (custom_lan_config.map_group >= 3);
    uint32_t key;

    if (!war) {
        return;
    }
    if (!is_rnd) {
        sc = war_lan_resolve_scenario(&custom_lan_config, 1u);
    }
    key = ((uint32_t)sc & 0xffffu) |
          ((uint32_t)(is_rnd ? 1u : 0u) << 16) |
          ((uint32_t)(custom_lan_config.race[0] & 1u) << 17) |
          ((uint32_t)(custom_lan_config.race[1] & 1u) << 18) |
          ((uint32_t)(custom_lan_config.race[2] & 1u) << 19) |
          ((uint32_t)(custom_lan_config.race[3] & 1u) << 20) |
          ((uint32_t)(custom_lan_config.active[1] & 1u) << 21) |
          ((uint32_t)(custom_lan_config.active[2] & 1u) << 22) |
          ((uint32_t)(custom_lan_config.active[3] & 1u) << 23) |
          ((uint32_t)(custom_lan_config.team[0] & 3u) << 24) |
          ((uint32_t)(custom_lan_config.team[1] & 3u) << 26) |
          ((uint32_t)(custom_lan_config.team[2] & 3u) << 28) |
          ((uint32_t)(custom_lan_config.team[3] & 3u) << 30);
    if (!custom_map_preview.loaded || custom_preview_key != key) {
        custom_preview_key = key;
        war_mp_map_preview_load(&custom_map_preview, war, war_size, sc, 1,
                                is_rnd, &custom_lan_config);
    }
}

static void ensure_lan_preview(const unsigned char *war, size_t war_size)
{
    unsigned int sc = 0;
    int is_rnd = (lan_config.map_group >= 3);
    uint32_t key;

    if (!war) {
        return;
    }
    if (!is_rnd) {
        sc = war_lan_resolve_scenario(&lan_config, 1u);
    }
    key = ((uint32_t)sc & 0xffffu) |
          ((uint32_t)(is_rnd ? 1u : 0u) << 16) |
          ((uint32_t)(lan_config.race[0] & 1u) << 17) |
          ((uint32_t)(lan_config.race[1] & 1u) << 18) |
          ((uint32_t)(lan_config.race[2] & 1u) << 19) |
          ((uint32_t)(lan_config.race[3] & 1u) << 20) |
          ((uint32_t)(lan_config.active[1] & 1u) << 21) |
          ((uint32_t)(lan_config.is_ai[1] & 1u) << 22) |
          ((uint32_t)(lan_config.active[2] & 1u) << 23) |
          ((uint32_t)(lan_config.active[3] & 1u) << 24);
    if (!lan_map_preview.loaded || lan_preview_key != key) {
        lan_preview_key = key;
        war_mp_map_preview_load(&lan_map_preview, war, war_size, sc, 1, is_rnd,
                                &lan_config);
    }
}

static void mp_add_item(WarDialog *dialog, unsigned char *data, size_t *used,
                        int x, int y, int w, int h, uint16_t code, int hotkey,
                        const char *label, uint16_t art, uint16_t art_pressed,
                        uint16_t text_scale)
{
    WarDialogItem *it;

    option_add_item(dialog, data, used, x, y, code, hotkey, label, w);
    if (!dialog || dialog->count == 0) {
        return;
    }
    it = &dialog->items[dialog->count - 1];
    it->h = (int16_t)h;
    it->art = art;
    it->art_pressed = art_pressed;
    it->text_scale = text_scale;
}

static void build_multiplayer_dialog(WarDialog *dialog, int *ready,
                                   const char *notice)
{
    unsigned char *data;
    size_t used = 0;

    if (!dialog) {
        return;
    }
    data = (unsigned char *)malloc(768);
    if (!data) {
        if (ready) {
            *ready = 0;
        }
        return;
    }
    option_reset_dialog(dialog, data, 768);
    dialog->x = 0;
    dialog->y = 0;
    if (notice && *notice) {
        snprintf(game_type_notice, sizeof(game_type_notice), "%s", notice);
    } else {
        game_type_notice[0] = '\0';
    }
    mp_add_item(dialog, data, &used, 12, 72, 144, 86, 1, 'L',
                war_loc_get("ui.mp.lan", "@1L@2AN"), 0, 0, 0);
    mp_add_item(dialog, data, &used, 164, 72, 144, 86, 2, 'O',
                war_loc_get("ui.mp.online", "@1O@2nline"), 0, 0, 0);
    mp_add_item(dialog, data, &used, 102, 49, 116, 14, MP_CODE_NAME_EDIT, 0,
                "", 0, 0, 0);
    mp_add_item(dialog, data, &used, 104, 176, 112, 16, 4, 'C',
                war_loc_get("ui.common.cancel", "@1C@2ancel"), 0xf1u, 0xf2u,
                0);
    dialog->size = used;
    if (ready) {
        *ready = 1;
    }
    fprintf(stderr, "multiplayer: %d items\n", dialog->count);
}

static void build_mp_mode_dialog(WarDialog *dialog, int *ready, int is_online,
                                 const char *notice)
{
    unsigned char *data;
    size_t used = 0;

    if (!dialog) {
        return;
    }
    data = (unsigned char *)malloc(768);
    if (!data) {
        if (ready) {
            *ready = 0;
        }
        return;
    }
    option_reset_dialog(dialog, data, 768);
    dialog->x = 0;
    dialog->y = 0;
    if (notice && *notice) {
        snprintf(mp_mode_notice, sizeof(mp_mode_notice), "%s", notice);
    } else {
        mp_mode_notice[0] = '\0';
    }
    if (!is_online) {
        mp_add_item(dialog, data, &used, 12, 42, 144, 108, 1, 'C',
                    war_loc_get("ui.mp.coop_game", "@1Coop @2Game"), 0, 0, 0);
        mp_add_item(dialog, data, &used, 164, 42, 144, 108, 2, 'S',
                    war_loc_get("ui.mp.skirmish", "@1S@2kirmish"), 0, 0, 0);
        mp_add_item(dialog, data, &used, 104, 174, 112, 16, 4, 'B',
                    war_loc_get("ui.obj.back", "@1B@2ack"), 0xf1u, 0xf2u, 0);
    } else {
        mp_add_item(dialog, data, &used, 12, 34, 144, 84, 1, 'C',
                    war_loc_get("ui.mp.coop_game", "@1Coop @2Game"), 0, 0, 0);
        mp_add_item(dialog, data, &used, 164, 34, 144, 84, 2, 'S',
                    war_loc_get("ui.mp.skirmish", "@1S@2kirmish"), 0, 0, 0);
        mp_add_item(dialog, data, &used, 12, 124, 296, 36, 3, 'R',
                    war_loc_get("ui.mp.ranked_soon", "@1R@2anked (Soon)"), 0,
                    0, 0);
        mp_add_item(dialog, data, &used, 104, 174, 112, 16, 4, 'B',
                    war_loc_get("ui.obj.back", "@1B@2ack"), 0xf1u, 0xf2u, 0);
    }
    dialog->size = used;
    if (ready) {
        *ready = 1;
    }
}

static void build_coop_lobby_dialog(WarDialog *dialog, int *ready)
{
    unsigned char *data;
    size_t used = 0;
    char line[128];

    if (!dialog) {
        return;
    }
    data = (unsigned char *)malloc(1536);
    if (!data) {
        if (ready) {
            *ready = 0;
        }
        return;
    }
    coop_difficulty = (uint8_t)clamp_difficulty_for_mode((int)coop_difficulty,
                                                         option_gameplay_new);
    option_reset_dialog(dialog, data, 1536);
    dialog->x = 0;
    dialog->y = 0;

    if (!online_session_active) {
        mp_add_item(dialog, data, &used, 84, 7, 26, 13, COOP_CODE_ROLE_HOST,
                    'H', war_loc_get("ui.mp_ui.host_tab", "Host"), 0, 0, 115);
        mp_add_item(dialog, data, &used, 112, 7, 28, 13, COOP_CODE_ROLE_JOIN,
                    'J', war_loc_get("ui.mp_ui.join_tab", "Join"), 0, 0, 115);
    }

    if (coop_role == COOP_ROLE_HOST) {
        const char *primary_label =
            war_loc_get("ui.mp_lobby.start_host", "@1S@2tart Host");

        mp_add_item(dialog, data, &used, online_session_active ? 84 : 142, 7,
                    online_session_active ? 34 : 32, 13, COOP_CODE_OPTIONS, 'O',
                    war_loc_get("ui.main.options", "Options"), 0, 0, 105);
        mp_add_item(dialog, data, &used, online_session_active ? 120 : 176, 7,
                    online_session_active ? 34 : 34, 13, COOP_CODE_ROLES, 'U',
                    war_loc_get("ui.coop.lobby_roles", "Units"), 0, 0, 105);

        mp_add_item(dialog, data, &used, 41, 78, 10, 13, COOP_CODE_RACE_PREV,
                    0, "<", 0, 0, 105);
        mp_add_item(dialog, data, &used, 87, 78, 10, 13, COOP_CODE_RACE_NEXT,
                    'R', ">", 0, 0, 105);
        mp_add_item(dialog, data, &used, 121, 78, 10, 13, COOP_CODE_DIFF_PREV,
                    0, "<", 0, 0, 105);
        mp_add_item(dialog, data, &used, 183, 78, 10, 13, COOP_CODE_DIFF_NEXT,
                    'D', ">", 0, 0, 105);
        mp_add_item(dialog, data, &used, 41, 94, 10, 13,
                    COOP_CODE_MISSION_PREV, 0, "<", 0, 0, 105);
        mp_add_item(dialog, data, &used, 183, 94, 10, 13,
                    COOP_CODE_MISSION_NEXT, 'M', ">", 0, 0, 105);

        mp_add_item(dialog, data, &used, 11, 176, 184, 14, COOP_CODE_CHAT_EDIT,
                    0, "", 0, 0, 0);

        if (coop_hosting) {
            if (!coop_peer_connected) {
                primary_label = war_loc_get("ui.mp_ui.waiting_p2",
                                            "Waiting P2...");
            } else if (coop_lobby_state.p1_ready && coop_lobby_state.p2_ready) {
                primary_label = war_loc_get("ui.coop.start_mission",
                                            "@1S@2tart Mission");
            } else {
                primary_label = war_loc_get("ui.mp_ui.need_ready", "Need Ready");
            }
        }
        mp_add_item(dialog, data, &used, 204, 137, 108, 16, COOP_CODE_PRIMARY,
                    'S', primary_label, 0, 0, 125);
        if (coop_hosting && coop_peer_connected) {
            mp_add_item(dialog, data, &used, 204, 156, 52, 16, COOP_CODE_LOAD,
                        'L', war_loc_get("ui.mp_lobby.load", "@1L@2oad"), 0, 0,
                        120);
            mp_add_item(dialog, data, &used, 260, 156, 52, 16, COOP_CODE_READY,
                        'Y',
                        coop_lobby_state.p1_ready
                            ? war_loc_get("ui.mp_ui.ready", "Ready")
                            : war_loc_get("ui.mp_ui.ready_q", "Ready?"),
                        0, 0, 120);
        } else {
            mp_add_item(dialog, data, &used, 204, 156, 108, 16, COOP_CODE_READY,
                        'Y',
                        coop_lobby_state.p1_ready
                            ? war_loc_get("ui.mp_ui.ready", "Ready")
                            : war_loc_get("ui.mp_ui.ready_q", "Ready?"),
                        0, 0, 125);
        }
        mp_add_item(dialog, data, &used, 204, 175, 108, 16, COOP_CODE_BACK,
                    'B', war_loc_get("ui.obj.back", "@1B@2ack"), 0, 0, 125);
    } else {
        const char *join_label =
            war_loc_get("ui.mp_lobby.connect", "@1C@2onnect");

        if (!coop_peer_connected && !online_session_active) {
            snprintf(line, sizeof(line), "%s%s", coop_join_ip,
                     coop_ip_editing ? "_" : "");
            mp_add_item(dialog, data, &used, 33, 79, 93, 14,
                        COOP_CODE_IP_EDIT, 0, line, 0, 0, 115);
            mp_add_item(dialog, data, &used, 130, 79, 64, 14,
                        COOP_CODE_SCAN_LAN, 'L',
                        war_loc_get("ui.mp_lobby.lan_scan", "@1L@2AN Scan"), 0,
                        0, 115);
                {
                    int h;

                    for (h = 0; h < coop_lobby_state.scan_count && h < 1; h++) {
                        snprintf(line, sizeof(line), "%.40s",
                                 coop_lobby_state.scan_hosts[h].label);
                        mp_add_item(dialog, data, &used, 12, 96, 182, 14,
                                    (uint16_t)(COOP_CODE_SCAN_PICK_BASE + h), 0,
                                    line, 0, 0, 105);
                    }
                }
        }
        mp_add_item(dialog, data, &used, 11, 176, 184, 14, COOP_CODE_CHAT_EDIT,
                    0, "", 0, 0, 0);
        if (coop_joining) {
            join_label = coop_peer_connected
                             ? war_loc_get("ui.mp_lobby.disconnect",
                                           "Disconnect")
                             : war_loc_get("ui.mp_lobby.cancel_join",
                                           "Cancel Join");
        }
        mp_add_item(dialog, data, &used, 204, 137, 108, 16, COOP_CODE_PRIMARY,
                    'C', join_label, 0, 0, 125);
        if (coop_peer_connected) {
            mp_add_item(dialog, data, &used, online_session_active ? 104 : 144,
                        7, online_session_active ? 46 : 44, 13,
                        COOP_CODE_ROLES, 'U',
                        war_loc_get("ui.coop.lobby_roles", "Units"), 0, 0, 105);
            mp_add_item(dialog, data, &used, 204, 156, 108, 16, COOP_CODE_READY,
                        'Y',
                        coop_lobby_state.p2_ready
                            ? war_loc_get("ui.mp_ui.ready", "Ready")
                            : war_loc_get("ui.mp_ui.ready_q", "Ready?"),
                        0, 0, 125);
        }
        mp_add_item(dialog, data, &used, 204, 175, 108, 16, COOP_CODE_BACK,
                    'B', war_loc_get("ui.obj.back", "@1B@2ack"), 0, 0, 125);
    }
    dialog->size = used;
    if (ready) {
        *ready = 1;
    }
}

static void coop_send_control_pkt(WarNet *net, int net_ready, uint8_t type,
                                  uint8_t race, uint8_t mission,
                                  uint16_t scenario, uint32_t seed,
                                  uint8_t difficulty, uint8_t speed,
                                  uint32_t match_id)
{
    uint8_t pkt[59];
    int ri;

    if (!net || !net_ready || !net->ready || net->peer_len == 0) {
        return;
    }
    memset(pkt, 0, sizeof(pkt));
    pkt[0] = type;
    pkt[1] = 1;
    pkt[2] = race;
    pkt[3] = mission;
    coop_wr16(pkt + 4, scenario);
    coop_wr32(pkt + 6, seed);
    pkt[10] = difficulty;
    pkt[11] = speed;
    coop_wr32(pkt + 12, match_id);
    coop_wr16(pkt + 16, (uint16_t)option_pop_limit);
    pkt[18] = (uint8_t)clamp_gameplay_mode(option_gameplay_new);
    pkt[19] = coop_lobby_state.p1_ready;
    pkt[20] = coop_lobby_state.p2_ready;
    snprintf((char *)(pkt + 22), 16, "%s", coop_lobby_state.slot_names[0]);
    snprintf((char *)(pkt + 38), 16, "%s", coop_lobby_state.slot_names[1]);
    for (ri = 0; ri < WAR_COOP_ROLE_COUNT; ri++) {
        pkt[54 + ri] = coop_unit_roles[ri];
    }
    war_net_send(net, pkt, sizeof(pkt));
}

static int start_coop_campaign_session(WarSession *session, int *session_active,
                                       int *coop_active, WarGameplay *gameplay,
                                       const unsigned char *war,
                                       size_t war_size, unsigned int scenario,
                                       uint8_t local_seat, uint32_t seed,
                                       uint8_t difficulty, int networked)
{
    int pop = networked && local_seat != 0 ? effective_pop_limit()
                                           : option_pop_limit;
    int gnew = networked && local_seat != 0 ? effective_gameplay_new()
                                            : option_gameplay_new;
    uint8_t eff_diff =
        (uint8_t)clamp_difficulty_for_mode((int)difficulty, gnew);

    if (!networked || local_seat == 0) {
        mp_match_speed = option_speed;
        mp_match_pop_limit = option_pop_limit;
        mp_match_gameplay_new = option_gameplay_new;
        mp_match_difficulty = (int)eff_diff;
    }
    war_session_shutdown(session);
    reset_sim_clock();
    *session_active = war_session_init_coop(session, war, war_size, scenario,
                                            local_seat, seed, eff_diff,
                                            networked);
    *coop_active = *session_active;
    coop_campaign_session = *session_active;
    coop_lobby_state.p1_ready = 0;
    coop_lobby_state.p2_ready = 0;
    coop_countdown_active = 0;
    coop_countdown_sec = 0;
    if (*session_active) {
        last_session_had_custom = 0;
        snprintf(session->player_names[0], sizeof(session->player_names[0]),
                 "%s",
                 coop_lobby_state.slot_names[0][0]
                     ? coop_lobby_state.slot_names[0]
                     : "P1");
        snprintf(session->player_names[1], sizeof(session->player_names[1]),
                 "%s",
                 coop_lobby_state.slot_names[1][0]
                     ? coop_lobby_state.slot_names[1]
                     : "P2");
        war_sim_set_pop_limit(&session->sim, (uint16_t)pop);
        war_sim_set_coop_roles(&session->sim, coop_unit_roles);
        if (networked) {
            uint8_t ep =
                (uint8_t)(((seed ^ (seed >> 8) ^ mp_restart_match_id) % 63u) +
                          1u);

            war_packet_set_epoch(&session->packets, ep);
        }
        mp_local_ping_seq = 0;
        mp_peer_ping_seq = 0;
        war_gameplay_enter(gameplay, session, option_controls_new);
        war_gameplay_set_gameplay_mode(gameplay, gnew);
        war_gameplay_set_graphics_mode(gameplay, option_graphics_new);
        war_gameplay_set_scroll_speed(gameplay, option_scroll_speed);
    war_gameplay_set_key_scroll_speed(gameplay, option_key_scroll_speed);
        war_gameplay_set_key_scroll_speed(gameplay, option_key_scroll_speed);
        war_gameplay_set_building_keys(gameplay, option_building_keys);
    }
    campaign_state.active = *session_active;
    campaign_state.complete = 0;
    campaign_state.pending = 0;
    campaign_state.race = (scenario - HUMAN_CAMPAIGN_ID) & 1u;
    campaign_state.scenario = scenario;
    campaign_state.last_scenario = campaign_state.race ? CAMPAIGN_LAST_ORC
                                                       : CAMPAIGN_LAST_HUMAN;
    campaign_state.next_scenario = scenario;
    campaign_state.pending_frame = 0;
    last_mission_result = WAR_MISSION_NONE;
    fprintf(stderr,
            "co-op campaign start: seat=%u scenario=%04x race=%s mission=%u "
            "seed=%08x diff=%s net=%d ok=%d\n",
            (unsigned)local_seat, scenario,
            campaign_state.race ? "orc" : "human",
            (scenario - HUMAN_CAMPAIGN_ID) / 2u + 1u, seed,
            war_ai_difficulty_name(difficulty), networked, *session_active);
    return *session_active;
}

static void coop_begin_host(WarNet *net, int *net_ready, WarDialog *lobby,
                            int *lobby_ready)
{
    unsigned int port = coop_port_from_env();

    coop_close_net(net, net_ready, 0);
    coop_role = COOP_ROLE_HOST;
    *net_ready = war_net_init(net, WAR_NET_MODE_HOST, NULL, port, port);
    if (!*net_ready) {
        snprintf(coop_status_text, sizeof(coop_status_text),
                 war_loc_get("ui.coop.port_busy_fmt", "HOST PORT %u BUSY"),
                 port);
        build_coop_lobby_dialog(lobby, lobby_ready);
        return;
    }
    coop_disc_ready = war_net_init(&coop_disc_net, WAR_NET_MODE_HOST, NULL,
                                   COOP_DISCOVERY_PORT, COOP_DISCOVERY_PORT);
    coop_hosting = 1;
    coop_peer_connected = 0;
    war_mp_lobby_set_name(&coop_lobby_state, 0, option_player_name);
    war_mp_lobby_set_name(&coop_lobby_state, 1, "P2");
    snprintf(coop_status_text, sizeof(coop_status_text),
             war_loc_get("ui.coop.hosting_fmt",
                         "HOSTING ON %s:%u - WAITING FOR P2"),
             coop_local_ip, port);
    build_coop_lobby_dialog(lobby, lobby_ready);
    fprintf(stderr, "co-op host listening on %s:%u\n", coop_local_ip, port);
}

static void coop_begin_join(WarNet *net, int *net_ready, WarDialog *lobby,
                            int *lobby_ready)
{
    unsigned int port = coop_port_from_env();
    const char *local_text = getenv("WAR_NET_LOCAL_PORT");
    unsigned int local_port =
        local_text && *local_text ? (unsigned int)strtoul(local_text, NULL, 0)
                                  : 0u;

    coop_close_net(net, net_ready, 1);
    coop_role = COOP_ROLE_JOIN;
    *net_ready =
        war_net_init(net, WAR_NET_MODE_CLIENT, coop_join_ip, port, local_port);
    if (!*net_ready) {
        snprintf(coop_status_text, sizeof(coop_status_text),
                 "SOCKET INIT FAILED");
        build_coop_lobby_dialog(lobby, lobby_ready);
        return;
    }
    coop_joining = 1;
    coop_peer_connected = 0;
    coop_last_beacon_ms = 0;
    coop_join_start_ms = SDL_GetTicks();
    coop_join_timeout_shown = 0;
    war_mp_lobby_set_name(&coop_lobby_state, 0, "P1");
    war_mp_lobby_set_name(&coop_lobby_state, 1, option_player_name);
    snprintf(coop_status_text, sizeof(coop_status_text),
             war_loc_get("ui.coop.connecting_fmt", "CONNECTING TO %s:%u..."),
             coop_join_ip, port);
    build_coop_lobby_dialog(lobby, lobby_ready);
    fprintf(stderr, "co-op client connecting to %s:%u\n", coop_join_ip, port);
}

static void coop_trigger_scan(WarDialog *lobby, int *lobby_ready)
{
    uint8_t probe[4] = {COOP_NET_PKT_PROBE, 1, 0, 0};

    if (!coop_disc_ready) {
        coop_disc_ready = war_net_init(&coop_disc_net, WAR_NET_MODE_CLIENT,
                                       "127.0.0.1", COOP_DISCOVERY_PORT, 0u);
        if (coop_disc_ready) {
            war_net_enable_broadcast(&coop_disc_net);
        }
    }
    if (coop_disc_ready) {
        war_net_send_to(&coop_disc_net, probe, sizeof(probe),
                        "255.255.255.255", COOP_DISCOVERY_PORT);
        war_net_send_to(&coop_disc_net, probe, sizeof(probe), "127.0.0.1",
                        COOP_DISCOVERY_PORT);
        snprintf(coop_scan_text, sizeof(coop_scan_text), "SCANNING LAN...");
    } else {
        snprintf(coop_scan_text, sizeof(coop_scan_text), "LAN SCAN UNAVAILABLE");
    }
    build_coop_lobby_dialog(lobby, lobby_ready);
}

static unsigned int lan_port_from_env(void)
{
    const char *port_text = getenv("WAR_NET_PORT");
    unsigned int p = port_text && *port_text
                         ? (unsigned int)strtoul(port_text, NULL, 0)
                         : LAN_PORT_DEFAULT;

    return p ? p : LAN_PORT_DEFAULT;
}

static const char *lan_diff_short_label(uint8_t d)
{
    switch (d) {
    case WAR_AI_EASY:
        return "Easy";
    case WAR_AI_MEDIUM:
        return "Norm";
    case WAR_AI_HARD:
        return "Hard";
    default:
        return "Clsc";
    }
}

static void lan_cycle_slot_mode(WarLanConfig *cfg, int index)
{
    if (!cfg || index < 1 || index >= 4) {
        return;
    }
    if (index == 1) {
        /* Open -> AI -> Closed -> Open */
        if (cfg->active[1] && !cfg->is_ai[1]) {
            cfg->active[1] = 1;
            cfg->is_ai[1] = 1;
        } else if (cfg->active[1] && cfg->is_ai[1]) {
            cfg->active[1] = 0;
            cfg->is_ai[1] = 0;
        } else {
            cfg->active[1] = 1;
            cfg->is_ai[1] = 0;
        }
    } else {
        /* AI <-> Closed */
        if (cfg->active[index]) {
            cfg->active[index] = 0;
            cfg->is_ai[index] = 1;
        } else {
            cfg->active[index] = 1;
            cfg->is_ai[index] = 1;
        }
    }
}

static void lan_send_config_pkt(WarNet *net, int net_ready, uint8_t type,
                                const WarLanConfig *cfg, uint16_t scenario,
                                uint32_t seed, uint8_t speed, uint32_t match_id)
{
    uint8_t pkt[82];
    int i;

    if (!net || !net_ready || !net->ready || net->peer_len == 0 || !cfg) {
        return;
    }
    memset(pkt, 0, sizeof(pkt));
    pkt[0] = type;
    pkt[1] = 1;
    for (i = 0; i < 4; i++) {
        pkt[2 + i] = cfg->active[i];
        pkt[6 + i] = cfg->is_ai[i];
        pkt[10 + i] = cfg->race[i];
        pkt[14 + i] = cfg->team[i];
    }
    for (i = 0; i < 7; i++) {
        pkt[18 + i] = cfg->army[i];
    }
    pkt[25] = cfg->map_group;
    pkt[26] = cfg->map_index;
    pkt[27] = cfg->difficulty;
    pkt[28] = speed;
    pkt[29] = lan_host_ack_prefs_seq;
    coop_wr16(pkt + 30, scenario);
    coop_wr32(pkt + 32, seed);
    coop_wr32(pkt + 36, match_id);
    coop_wr16(pkt + 40, (uint16_t)option_pop_limit);
    pkt[42] = (uint8_t)clamp_gameplay_mode(option_gameplay_new);
    pkt[43] = lan_lobby_state.p1_ready;
    pkt[44] = lan_lobby_state.p2_ready;
    for (i = 0; i < 4; i++) {
        pkt[46 + i] = cfg->slot_diff[i];
    }
    snprintf((char *)(pkt + 50), 16, "%s", lan_lobby_state.slot_names[0]);
    snprintf((char *)(pkt + 66), 16, "%s", lan_lobby_state.slot_names[1]);
    war_net_send(net, pkt, sizeof(pkt));
}

static void lan_unpack_config_pkt(const uint8_t *pkt, size_t size,
                                  WarLanConfig *cfg, uint8_t *speed,
                                  uint16_t *scenario, uint32_t *seed,
                                  uint32_t *match_id)
{
    int i;
    int gmode = WAR_GAMEPLAY_NEW;

    if (size >= 43) {
        gmode = clamp_gameplay_mode((int)pkt[42]);
    }
    for (i = 0; i < 4; i++) {
        cfg->active[i] = pkt[2 + i];
        cfg->is_ai[i] = pkt[6 + i];
        cfg->race[i] = pkt[10 + i] & 1u;
        cfg->team[i] = pkt[14 + i] & 3u;
    }
    for (i = 0; i < 7; i++) {
        cfg->army[i] = pkt[18 + i];
    }
    cfg->map_group = pkt[25];
    cfg->map_index = pkt[26];
    cfg->difficulty =
        (uint8_t)clamp_difficulty_for_mode((int)(pkt[27] & 3u), gmode);
    if (size >= 50) {
        for (i = 0; i < 4; i++) {
            cfg->slot_diff[i] =
                (uint8_t)clamp_difficulty_for_mode((int)(pkt[46 + i] & 3u),
                                                   gmode);
        }
    } else {
        for (i = 0; i < 4; i++) {
            cfg->slot_diff[i] = cfg->difficulty;
        }
    }
    if (speed) {
        *speed = pkt[28];
    }
    if (scenario) {
        *scenario = coop_rd16(pkt + 30);
    }
    if (seed) {
        *seed = coop_rd32(pkt + 32);
    }
    if (match_id) {
        *match_id = coop_rd32(pkt + 36);
    }
}

static void build_lan_lobby_dialog(WarDialog *dialog, int *ready)
{
    unsigned char *data;
    size_t used = 0;
    char line[128];
    char tb[16];

    if (!dialog) {
        return;
    }
    data = (unsigned char *)malloc(2048);
    if (!data) {
        if (ready) {
            *ready = 0;
        }
        return;
    }
    if (lan_role == COOP_ROLE_HOST) {
        sync_new_exp_difficulty_limits(option_gameplay_new);
        lan_config.difficulty = (uint8_t)option_difficulty;
    }
    option_reset_dialog(dialog, data, 2048);
    dialog->x = 0;
    dialog->y = 0;

    if (!online_session_active) {
        mp_add_item(dialog, data, &used, 88, 7, 28, 13, LAN_CODE_ROLE_HOST, 'H',
                    war_loc_get("ui.mp_ui.host_tab", "Host"), 0, 0, 115);
        mp_add_item(dialog, data, &used, 118, 7, 34, 13, LAN_CODE_ROLE_JOIN, 'J',
                    war_loc_get("ui.mp_ui.join_tab", "Join"), 0, 0, 115);
    }

    if (lan_role == COOP_ROLE_HOST) {
        const char *primary_label =
            war_loc_get("ui.mp_lobby.start_host", "@1S@2tart Host");
        int has_ai_slot = (lan_config.active[1] && lan_config.is_ai[1]) ||
                          lan_config.active[2] || lan_config.active[3];

        mp_add_item(dialog, data, &used, online_session_active ? 104 : 154, 7,
                    online_session_active ? 46 : 40, 13, LAN_CODE_OPTIONS, 'O',
                    war_loc_get("ui.main.options", "Options"), 0, 0, 110);

        /* Row 0 (P1): Race & Team */
        mp_add_item(dialog, data, &used, 104, 29, 32, 13, LAN_CODE_P1_RACE, 0,
                    lan_config.race[0]
                        ? war_loc_get("ui.race.orc", "Orc")
                        : war_loc_get("ui.race.human", "Human"),
                    0, 0, 105);
        snprintf(tb, sizeof(tb), "T%u", (unsigned)(lan_config.team[0] & 3u) + 1u);
        mp_add_item(dialog, data, &used, 138, 29, 20, 13, LAN_CODE_P1_TEAM, 0,
                    tb, 0, 0, 105);

        /* Row 1 (Slot 2): Host can ONLY change if P2 is NOT connected! */
        if (!lan_peer_connected) {
            const char *p2mode = !lan_config.active[1]
                                     ? war_loc_get("ui.mp_ui.slot_closed",
                                                   "Closed")
                                     : (lan_config.is_ai[1]
                                            ? war_loc_get("ui.mp_ui.slot_ai",
                                                          "AI")
                                            : war_loc_get("ui.mp_ui.slot_open",
                                                          "Open"));

            mp_add_item(dialog, data, &used, 74, 45, 28, 13, LAN_CODE_P2_MODE,
                        0, p2mode, 0, 0, 100);
            if (lan_config.active[1] && lan_config.is_ai[1]) {
                mp_add_item(dialog, data, &used, 104, 45, 32, 13,
                            LAN_CODE_P2_RACE, 0,
                            lan_config.race[1]
                                ? war_loc_get("ui.race.orc", "Orc")
                                : war_loc_get("ui.race.human", "Human"),
                            0, 0, 105);
                snprintf(tb, sizeof(tb), "T%u",
                         (unsigned)(lan_config.team[1] & 3u) + 1u);
                mp_add_item(dialog, data, &used, 138, 45, 20, 13,
                            LAN_CODE_P2_TEAM, 0, tb, 0, 0, 105);
                mp_add_item(dialog, data, &used, 160, 45, 38, 13,
                            LAN_CODE_P2_DIFF, 0,
                            lan_diff_short_label(lan_config.slot_diff[1]), 0,
                            0, 100);
            }
        }

        /* Row 2 (Slot 3 / AI 1) */
        mp_add_item(dialog, data, &used, 74, 61, 28, 13, LAN_CODE_AI1_MODE, 0,
                    lan_config.active[2]
                        ? war_loc_get("ui.mp_ui.slot_ai", "AI")
                        : war_loc_get("ui.mp_ui.slot_closed", "Closed"),
                    0, 0, 100);
        if (lan_config.active[2]) {
            mp_add_item(dialog, data, &used, 104, 61, 32, 13,
                        LAN_CODE_AI1_CYCLE, 0,
                        lan_config.race[2]
                            ? war_loc_get("ui.race.orc", "Orc")
                            : war_loc_get("ui.race.human", "Human"),
                        0, 0, 105);
            snprintf(tb, sizeof(tb), "T%u",
                     (unsigned)(lan_config.team[2] & 3u) + 1u);
            mp_add_item(dialog, data, &used, 138, 61, 20, 13, LAN_CODE_AI1_TEAM,
                        0, tb, 0, 0, 105);
            mp_add_item(dialog, data, &used, 160, 61, 38, 13, LAN_CODE_AI1_DIFF,
                        0, lan_diff_short_label(lan_config.slot_diff[2]), 0, 0,
                        100);
        }

        /* Row 3 (Slot 4 / AI 2) */
        mp_add_item(dialog, data, &used, 74, 77, 28, 13, LAN_CODE_AI2_MODE, 0,
                    lan_config.active[3]
                        ? war_loc_get("ui.mp_ui.slot_ai", "AI")
                        : war_loc_get("ui.mp_ui.slot_closed", "Closed"),
                    0, 0, 100);
        if (lan_config.active[3]) {
            mp_add_item(dialog, data, &used, 104, 77, 32, 13,
                        LAN_CODE_AI2_CYCLE, 0,
                        lan_config.race[3]
                            ? war_loc_get("ui.race.orc", "Orc")
                            : war_loc_get("ui.race.human", "Human"),
                        0, 0, 105);
            snprintf(tb, sizeof(tb), "T%u",
                     (unsigned)(lan_config.team[3] & 3u) + 1u);
            mp_add_item(dialog, data, &used, 138, 77, 20, 13, LAN_CODE_AI2_TEAM,
                        0, tb, 0, 0, 105);
            mp_add_item(dialog, data, &used, 160, 77, 38, 13, LAN_CODE_AI2_DIFF,
                        0, lan_diff_short_label(lan_config.slot_diff[3]), 0, 0,
                        100);
        }

        snprintf(line, sizeof(line), "Army(%d)",
                 custom_army_total(lan_config.army));
        mp_add_item(dialog, data, &used, 12, 101, 56, 13, LAN_CODE_ARMY, 'A',
                    line, 0, 0, 100);
        mp_add_item(dialog, data, &used, 70, 101, 56, 13, LAN_CODE_MAP, 'M',
                    war_loc_get("ui.custom.set_map", "Set @1M@2ap"), 0, 0, 100);
        snprintf(line, sizeof(line), "MODE:%s",
                 option_gameplay_new == WAR_GAMEPLAY_NEW_EXPERIENCE
                     ? "EXP"
                     : (option_gameplay_new == WAR_GAMEPLAY_CLASSIC ? "CLSC"
                                                                    : "NEW"));
        mp_add_item(dialog, data, &used, 128, 101, 69, 13, LAN_CODE_GAME_MODE,
                    'G', line, 0, 0, 100);

        mp_add_item(dialog, data, &used, 11, 176, 187, 14, LAN_CODE_CHAT_EDIT,
                    0, "", 0, 0, 0);

        if (lan_hosting) {
            if (!lan_peer_connected) {
                primary_label = war_loc_get("ui.mp_ui.waiting_p2",
                                            "Waiting P2...");
            } else if (lan_lobby_state.p1_ready && lan_lobby_state.p2_ready) {
                primary_label = war_loc_get("ui.lan.start_match",
                                            "@1S@2tart Match");
            } else {
                primary_label = war_loc_get("ui.mp_ui.need_ready", "Need Ready");
            }
        }
        mp_add_item(dialog, data, &used, 205, 137, 107, 16, LAN_CODE_PRIMARY,
                    'S', primary_label, 0, 0, 125);
        if (!lan_peer_connected && has_ai_slot) {
            mp_add_item(dialog, data, &used, 205, 156, 52, 16, LAN_CODE_SOLO,
                        'V', war_loc_get("ui.lan.vs_ai", "vs AI"), 0, 0, 120);
            mp_add_item(dialog, data, &used, 260, 156, 52, 16, LAN_CODE_READY,
                        'Y',
                        lan_lobby_state.p1_ready
                            ? war_loc_get("ui.mp_ui.ready", "Ready")
                            : war_loc_get("ui.mp_ui.ready_q", "Ready?"),
                        0, 0, 120);
        } else if (lan_hosting && lan_peer_connected) {
            mp_add_item(dialog, data, &used, 205, 156, 52, 16, LAN_CODE_LOAD,
                        'L', war_loc_get("ui.mp_lobby.load", "@1L@2oad"), 0, 0,
                        120);
            mp_add_item(dialog, data, &used, 260, 156, 52, 16, LAN_CODE_READY,
                        'Y',
                        lan_lobby_state.p1_ready
                            ? war_loc_get("ui.mp_ui.ready", "Ready")
                            : war_loc_get("ui.mp_ui.ready_q", "Ready?"),
                        0, 0, 120);
        } else {
            mp_add_item(dialog, data, &used, 205, 156, 107, 16, LAN_CODE_READY,
                        'Y',
                        lan_lobby_state.p1_ready
                            ? war_loc_get("ui.mp_ui.ready", "Ready")
                            : war_loc_get("ui.mp_ui.ready_q", "Ready?"),
                        0, 0, 125);
        }
        mp_add_item(dialog, data, &used, 205, 175, 107, 16, LAN_CODE_BACK, 'B',
                    war_loc_get("ui.obj.back", "@1B@2ack"), 0, 0, 125);
    } else if (lan_peer_connected) {
        /* Connected P2 picks ONLY their own Race, Team, Ready, Chat */
        mp_add_item(dialog, data, &used, 104, 45, 32, 13, LAN_CODE_P2_RACE, 'R',
                    lan_config.race[1]
                        ? war_loc_get("ui.race.orc", "Orc")
                        : war_loc_get("ui.race.human", "Human"),
                    0, 0, 105);
        snprintf(tb, sizeof(tb), "T%u", (unsigned)(lan_config.team[1] & 3u) + 1u);
        mp_add_item(dialog, data, &used, 138, 45, 20, 13, LAN_CODE_P2_TEAM, 'T',
                    tb, 0, 0, 105);
        mp_add_item(dialog, data, &used, 11, 176, 187, 14, LAN_CODE_CHAT_EDIT,
                    0, "", 0, 0, 0);
        mp_add_item(dialog, data, &used, 205, 137, 107, 16, LAN_CODE_PRIMARY,
                    'C',
                    war_loc_get("ui.mp_lobby.disconnect", "Disconnect"), 0, 0,
                    125);
        mp_add_item(dialog, data, &used, 205, 156, 107, 16, LAN_CODE_READY, 'Y',
                    lan_lobby_state.p2_ready
                        ? war_loc_get("ui.mp_ui.ready", "Ready")
                        : war_loc_get("ui.mp_ui.ready_q", "Ready?"),
                    0, 0, 125);
        mp_add_item(dialog, data, &used, 205, 175, 107, 16, LAN_CODE_BACK, 'B',
                    war_loc_get("ui.obj.back", "@1B@2ack"), 0, 0, 125);
    } else {
        const char *join_label =
            war_loc_get("ui.mp_lobby.connect", "@1C@2onnect");

        if (!online_session_active) {
            snprintf(line, sizeof(line), "%s%s", lan_join_ip,
                     lan_ip_editing ? "_" : "");
            mp_add_item(dialog, data, &used, 33, 101, 95, 13, LAN_CODE_IP_EDIT,
                        0, line, 0, 0, 105);
            mp_add_item(dialog, data, &used, 132, 101, 65, 13, LAN_CODE_SCAN,
                        'L',
                        war_loc_get("ui.mp_lobby.lan_scan", "@1L@2AN Scan"),
                        0, 0, 105);
            if (lan_lobby_state.scan_count > 0) {
                snprintf(line, sizeof(line), "%.40s",
                         lan_lobby_state.scan_hosts[0].label);
                mp_add_item(dialog, data, &used, 12, 115, 185, 10,
                            LAN_CODE_SCAN_PICK_BASE, 0, line, 0, 0, 95);
            }
        }
        mp_add_item(dialog, data, &used, 11, 176, 187, 14, LAN_CODE_CHAT_EDIT,
                    0, "", 0, 0, 0);
        if (lan_joining) {
            join_label = war_loc_get("ui.mp_lobby.cancel_join", "Cancel Join");
        }
        mp_add_item(dialog, data, &used, 205, 137, 107, 16, LAN_CODE_PRIMARY,
                    'C', join_label, 0, 0, 125);
        mp_add_item(dialog, data, &used, 205, 175, 107, 16, LAN_CODE_BACK, 'B',
                    war_loc_get("ui.obj.back", "@1B@2ack"), 0, 0, 125);
    }
    dialog->size = used;
    if (ready) {
        *ready = 1;
    }
}

static void lan_close_net(WarNet *net, int *net_ready, uint8_t seat)
{
    coop_send_bye(net, net_ready ? *net_ready : 0, seat);
    if (net_ready && *net_ready) {
        war_net_free(net);
        *net_ready = 0;
    }
    if (coop_disc_ready) {
        war_net_free(&coop_disc_net);
        coop_disc_ready = 0;
    }
    lan_hosting = 0;
    lan_joining = 0;
    lan_peer_connected = 0;
    lan_ip_editing = 0;
    lan_countdown_active = 0;
    lan_countdown_sec = 0;
    lan_p2_prefs_seq = 0;
    lan_host_ack_prefs_seq = 0;
    lan_lobby_state.p1_ready = 0;
    lan_lobby_state.p2_ready = 0;
    lan_lobby_state.chat_editing = 0;
    online_session_active = 0;
    online_room_code[0] = '\0';
    mp_clear_match_overrides();
}

static void lan_send_client_prefs(WarNet *net, int net_ready)
{
    uint8_t pkt[20];

    memset(pkt, 0, sizeof(pkt));
    pkt[0] = LAN_NET_PKT_CLIENT_PREFS;
    pkt[1] = lan_p2_prefs_seq;
    pkt[2] = (uint8_t)(lan_config.race[1] & 1u);
    pkt[3] = (uint8_t)(lan_config.team[1] & 3u);
    snprintf((char *)(pkt + 4), 16, "%s", option_player_name);
    if (net && net_ready && net->ready && net->peer_len > 0) {
        war_net_send(net, pkt, sizeof(pkt));
    }
}

static int start_lan_game_session(WarSession *session, int *session_active,
                                  int *coop_active, WarGameplay *gameplay,
                                  const unsigned char *war, size_t war_size,
                                  unsigned int scenario, uint8_t local_seat,
                                  const WarLanConfig *cfg, int networked)
{
    int pop = networked && local_seat != 0 ? effective_pop_limit()
                                           : option_pop_limit;
    int gnew = networked && local_seat != 0 ? effective_gameplay_new()
                                            : option_gameplay_new;
    WarLanConfig eff_cfg;
    const WarLanConfig *use_cfg = cfg;

    if (cfg) {
        int si;

        eff_cfg = *cfg;
        eff_cfg.difficulty = (uint8_t)clamp_difficulty_for_mode(
            (int)eff_cfg.difficulty, gnew);
        for (si = 0; si < 4; si++) {
            eff_cfg.slot_diff[si] = (uint8_t)clamp_difficulty_for_mode(
                (int)eff_cfg.slot_diff[si], gnew);
        }
        use_cfg = &eff_cfg;
    }
    if (!networked || local_seat == 0) {
        mp_match_speed = option_speed;
        mp_match_pop_limit = option_pop_limit;
        mp_match_gameplay_new = option_gameplay_new;
        mp_match_difficulty =
            use_cfg ? (int)use_cfg->difficulty : option_difficulty;
    }
    war_session_shutdown(session);
    reset_sim_clock();
    *session_active = war_session_init_lan(session, war, war_size, scenario,
                                           local_seat, use_cfg, networked);
    *coop_active = 0;
    coop_campaign_session = 0;
    lan_session_active = *session_active;
    lan_lobby_state.p1_ready = 0;
    lan_lobby_state.p2_ready = 0;
    lan_countdown_active = 0;
    lan_countdown_sec = 0;
    if (*session_active) {
        last_session_had_custom = 0;
        snprintf(session->player_names[0], sizeof(session->player_names[0]),
                 "%s",
                 lan_lobby_state.slot_names[0][0]
                     ? lan_lobby_state.slot_names[0]
                     : option_player_name);
        if (networked && lan_lobby_state.slot_names[1][0]) {
            snprintf(session->player_names[1], sizeof(session->player_names[1]),
                     "%s", lan_lobby_state.slot_names[1]);
        } else if (cfg && cfg->active[1] && cfg->is_ai[1]) {
            snprintf(session->player_names[1], sizeof(session->player_names[1]),
                     "AI");
        }
        war_sim_set_pop_limit(&session->sim, (uint16_t)pop);
        if (networked) {
            uint32_t s = cfg ? cfg->seed : 0u;
            uint8_t ep = (uint8_t)(((s ^ mp_restart_match_id) % 63u) + 1u);

            war_packet_set_epoch(&session->packets, ep);
        }
        mp_local_ping_seq = 0;
        mp_peer_ping_seq = 0;
        war_gameplay_enter(gameplay, session, option_controls_new);
        war_gameplay_set_gameplay_mode(gameplay, gnew);
        war_gameplay_set_graphics_mode(gameplay, option_graphics_new);
        war_gameplay_set_scroll_speed(gameplay, option_scroll_speed);
    war_gameplay_set_key_scroll_speed(gameplay, option_key_scroll_speed);
        war_gameplay_set_key_scroll_speed(gameplay, option_key_scroll_speed);
        war_gameplay_set_building_keys(gameplay, option_building_keys);
    }
    campaign_state.active = 0;
    campaign_state.complete = 0;
    campaign_state.pending = 0;
    last_mission_result = WAR_MISSION_NONE;
    fprintf(stderr,
            "lan game start: seat=%u scenario=%04x net=%d ok=%d\n",
            (unsigned)local_seat, scenario, networked, *session_active);
    return *session_active;
}

static void lan_begin_host(WarNet *net, int *net_ready, WarDialog *dlg,
                           int *ready)
{
    unsigned int port = lan_port_from_env();

    lan_close_net(net, net_ready, 0);
    lan_role = COOP_ROLE_HOST;
    *net_ready = war_net_init(net, WAR_NET_MODE_HOST, NULL, port, port);
    if (!*net_ready) {
        snprintf(lan_status_text, sizeof(lan_status_text),
                 war_loc_get("ui.lan.port_busy_fmt", "PORT %u BUSY"), port);
        build_lan_lobby_dialog(dlg, ready);
        return;
    }
    coop_disc_ready = war_net_init(&coop_disc_net, WAR_NET_MODE_HOST, NULL,
                                   LAN_DISCOVERY_PORT, LAN_DISCOVERY_PORT);
    lan_hosting = 1;
    lan_peer_connected = 0;
    war_mp_lobby_set_name(&lan_lobby_state, 0, option_player_name);
    war_mp_lobby_set_name(&lan_lobby_state, 1, "P2");
    snprintf(lan_status_text, sizeof(lan_status_text), "WAITING FOR P2");
    build_lan_lobby_dialog(dlg, ready);
    fprintf(stderr, "lan host listening on %s:%u\n", coop_local_ip, port);
}

static void lan_begin_join(WarNet *net, int *net_ready, WarDialog *dlg,
                           int *ready)
{
    unsigned int port = lan_port_from_env();
    const char *local_text = getenv("WAR_NET_LOCAL_PORT");
    unsigned int local_port =
        local_text && *local_text ? (unsigned int)strtoul(local_text, NULL, 0)
                                  : 0u;

    lan_close_net(net, net_ready, 1);
    lan_role = COOP_ROLE_JOIN;
    *net_ready =
        war_net_init(net, WAR_NET_MODE_CLIENT, lan_join_ip, port, local_port);
    if (!*net_ready) {
        snprintf(lan_status_text, sizeof(lan_status_text), "SOCKET ERROR");
        build_lan_lobby_dialog(dlg, ready);
        return;
    }
    lan_joining = 1;
    lan_peer_connected = 0;
    lan_last_beacon_ms = 0;
    lan_join_start_ms = SDL_GetTicks();
    lan_join_timeout_shown = 0;
    war_mp_lobby_set_name(&lan_lobby_state, 0, "P1");
    war_mp_lobby_set_name(&lan_lobby_state, 1, option_player_name);
    snprintf(lan_status_text, sizeof(lan_status_text),
             war_loc_get("ui.lan.connecting_fmt", "CONNECTING %s:%u"),
             lan_join_ip, port);
    build_lan_lobby_dialog(dlg, ready);
    fprintf(stderr, "lan client connecting to %s:%u\n", lan_join_ip, port);
}

static void lan_trigger_scan(WarDialog *dlg, int *ready)
{
    uint8_t probe[4] = {LAN_NET_PKT_PROBE, 1, 0, 0};

    if (!coop_disc_ready) {
        coop_disc_ready = war_net_init(&coop_disc_net, WAR_NET_MODE_CLIENT,
                                       "127.0.0.1", LAN_DISCOVERY_PORT, 0u);
        if (coop_disc_ready) {
            war_net_enable_broadcast(&coop_disc_net);
        }
    }
    if (coop_disc_ready) {
        war_net_send_to(&coop_disc_net, probe, sizeof(probe),
                        "255.255.255.255", LAN_DISCOVERY_PORT);
        war_net_send_to(&coop_disc_net, probe, sizeof(probe), "127.0.0.1",
                        LAN_DISCOVERY_PORT);
        snprintf(lan_scan_text, sizeof(lan_scan_text), "SCANNING LAN...");
    } else {
        snprintf(lan_scan_text, sizeof(lan_scan_text), "LAN SCAN UNAVAILABLE");
    }
    build_lan_lobby_dialog(dlg, ready);
}

static int mp_xfer_handle_pkt(const uint8_t *pkt, size_t size, WarSession *session,
                              int *session_active, int *coop_active,
                              WarGameplay *gameplay, WarNet *net,
                              const unsigned char *war, size_t war_size,
                              UiState *ui_state);
static int mp_xfer_tick(WarNet *net);
static void free_end_screen(void);
static void build_slot_dialog(WarDialog *dialog, int *ready, int is_save,
                              int in_game, const char *notice);

static void lan_launch_match(WarSession *session, int *session_active,
                             int *coop_active, WarGameplay *gameplay,
                             WarNet *net, int net_ready, UiState *ui_state,
                             const unsigned char *war, size_t war_size)
{
    const char *seed_env = getenv("WAR_NATIVE_SEED");
    unsigned int sc;
    int k;

    lan_countdown_active = 0;
    lan_countdown_sec = 0;
    lan_lobby_state.p1_ready = 0;
    lan_lobby_state.p2_ready = 0;
    mp_restart_state = 0;
    mp_restart_req_seq = 0;
    mp_restart_handled_seq = 0;
    mp_restart_match_id = 0;
    mp_restart_freeze_sec = 0;
    lan_seed = seed_env && *seed_env ? (uint32_t)strtoul(seed_env, NULL, 0)
                                     : (SDL_GetTicks() ^ 0x517cc1b7u);
    if (lan_seed == 0) {
        lan_seed = 0x12345678u;
    }
    lan_config.seed = lan_seed;
    lan_config.active[0] = 1;
    lan_config.active[1] = 1;
    lan_config.is_ai[0] = 0;
    lan_config.is_ai[1] = 0;
    sync_new_exp_difficulty_limits(option_gameplay_new);
    sc = war_lan_resolve_scenario(&lan_config, lan_seed);
    lan_match_id++;
    for (k = 0; k < 3; k++) {
        lan_send_config_pkt(net, net_ready, LAN_NET_PKT_START, &lan_config,
                            (uint16_t)sc, lan_seed, (uint8_t)option_speed,
                            lan_match_id);
    }
    start_lan_game_session(session, session_active, coop_active, gameplay, war,
                           war_size, sc, 0, &lan_config, 1);
    if (ui_state) {
        *ui_state = UI_STATE_MAIN;
    }
}

static void coop_launch_match(WarSession *session, int *session_active,
                              int *coop_active, WarGameplay *gameplay,
                              WarNet *net, int net_ready, UiState *ui_state,
                              const unsigned char *war, size_t war_size)
{
    const char *seed_env = getenv("WAR_NATIVE_SEED");
    unsigned int sc = coop_scenario_id(coop_race, coop_mission);
    int k;

    coop_countdown_active = 0;
    coop_countdown_sec = 0;
    coop_lobby_state.p1_ready = 0;
    coop_lobby_state.p2_ready = 0;
    mp_restart_state = 0;
    mp_restart_req_seq = 0;
    mp_restart_handled_seq = 0;
    mp_restart_match_id = 0;
    mp_restart_freeze_sec = 0;
    coop_seed = seed_env && *seed_env ? (uint32_t)strtoul(seed_env, NULL, 0)
                                      : (SDL_GetTicks() ^ 0x6a09e667u);
    if (coop_seed == 0) {
        coop_seed = 0x12345678u;
    }
    sync_new_exp_difficulty_limits(option_gameplay_new);
    coop_match_id++;
    for (k = 0; k < 3; k++) {
        coop_send_control_pkt(net, net_ready, COOP_NET_PKT_START,
                              (uint8_t)(coop_race & 1u), (uint8_t)coop_mission,
                              (uint16_t)sc, coop_seed, coop_difficulty,
                              (uint8_t)option_speed, coop_match_id);
    }
    if (net_mode_from_env() == WAR_NET_MODE_NONE && host_data_dir &&
        start_campaign_briefing(host_data_dir, war, war_size, sc)) {
        coop_briefing_pending = 1;
        coop_obj_scenario = sc;
        coop_obj_seed = coop_seed;
        coop_obj_diff = coop_difficulty;
        coop_obj_seat = 0u;
        coop_obj_ready_self = 0u;
        coop_obj_ready_peer = 0u;
        coop_obj_go_sent = 0;
        coop_obj_last_tx_ms = 0;
        if (ui_state) {
            *ui_state = UI_STATE_MAIN;
        }
        return;
    }
    coop_briefing_pending = 0;
    start_coop_campaign_session(session, session_active, coop_active, gameplay,
                                war, war_size, sc, 0, coop_seed,
                                coop_difficulty, 1);
    if (ui_state) {
        *ui_state = UI_STATE_MAIN;
    }
}

static void pump_lan_lobby(WarSession *session, int *session_active,
                           int *coop_active, WarGameplay *gameplay, WarNet *net,
                           int *net_ready, WarDialog *dlg, int *ready,
                           UiState *ui_state, const unsigned char *war,
                           size_t war_size)
{
    uint8_t buf[1024];
    char from_ip[64];
    unsigned int from_port = 0;
    size_t size = 0;
    Uint32 now = SDL_GetTicks();
    int changed = 0;

    if (lan_lobby_dirty) {
        lan_lobby_dirty = 0;
        changed = 1;
    }
    if (coop_disc_ready) {
        while (war_net_recv_from(&coop_disc_net, buf, sizeof(buf), &size,
                                 from_ip, sizeof(from_ip), &from_port)) {
            if (lan_hosting && size >= 2 && buf[0] == LAN_NET_PKT_PROBE &&
                lan_config.active[1] && !lan_config.is_ai[1]) {
                uint8_t offer[8] = {
                    LAN_NET_PKT_OFFER, 1, lan_config.map_group,
                    lan_config.map_index, 0, 0, lan_config.difficulty, 0
                };

                coop_wr16(offer + 4, (uint16_t)lan_port_from_env());
                war_net_send_to(&coop_disc_net, offer, sizeof(offer), from_ip,
                                from_port);
            } else if (lan_role == COOP_ROLE_JOIN && size >= 8 &&
                       buf[0] == LAN_NET_PKT_OFFER) {
                char mname[32];

                custom_map_entry_name(buf[2], buf[3], mname, sizeof(mname));
                if (lan_lobby_state.scan_count == 0 ||
                    strcmp(from_ip, "127.0.0.1") == 0) {
                    snprintf(lan_join_ip, sizeof(lan_join_ip), "%s", from_ip);
                }
                snprintf(lan_scan_text, sizeof(lan_scan_text),
                         war_loc_get("ui.lan.found_fmt", "FOUND: %s @ %s"),
                         mname, lan_join_ip);
                {
                    char lbl[96];
                    uint16_t hport = coop_rd16(buf + 4);

                    snprintf(lbl, sizeof(lbl), "%.20s @ %.18s", mname, from_ip);
                    war_mp_lobby_scan_add(&lan_lobby_state, from_ip,
                                          hport ? hport : (uint16_t)lan_port_from_env(),
                                          lbl, now);
                }
                changed = 1;
            }
        }
    }
    if (!net_ready || !*net_ready || !net || !net->ready) {
        if (changed) {
            build_lan_lobby_dialog(dlg, ready);
        }
        return;
    }
    if (lan_hosting) {
        while (war_net_recv_from(net, buf, sizeof(buf), &size, from_ip,
                                 sizeof(from_ip), &from_port)) {
            if (size >= 2 && buf[0] == LAN_NET_PKT_HELLO) {
                int was_connected = lan_peer_connected;

                if (!was_connected &&
                    (!lan_config.active[1] || lan_config.is_ai[1]) &&
                    net_mode_from_env() != WAR_NET_MODE_HOST) {
                    uint8_t bye[4] = {COOP_NET_PKT_BYE, 0, 0, 0};

                    war_net_send_to(net, bye, sizeof(bye), from_ip, from_port);
                    continue;
                }
                war_net_set_peer(net, from_ip, from_port);
                lan_peer_connected = 1;
                lan_config.active[0] = 1;
                lan_config.active[1] = 1;
                lan_config.is_ai[0] = 0;
                lan_config.is_ai[1] = 0;
                if (size >= 24) {
                    char pname[16];

                    memcpy(pname, buf + 8, 16);
                    pname[15] = '\0';
                    war_mp_lobby_set_name(&lan_lobby_state, 1, pname);
                }
                lan_send_config_pkt(net, *net_ready, LAN_NET_PKT_WELCOME,
                                    &lan_config, 0, lan_seed,
                                    (uint8_t)option_speed, lan_match_id);
                if (!was_connected) {
                    char msg[64];

                    lan_lobby_state.p2_ready = 0;
                    snprintf(lan_status_text, sizeof(lan_status_text),
                             "%s CONNECTED!", lan_lobby_state.slot_names[1]);
                    snprintf(msg, sizeof(msg), "%s CONNECTED TO LOBBY",
                             lan_lobby_state.slot_names[1]);
                    war_mp_lobby_chat_push(&lan_lobby_state, 0, msg);
                    changed = 1;
                }
                if (net_mode_from_env() == WAR_NET_MODE_HOST && ui_state &&
                    *ui_state == UI_STATE_LAN_GAME) {
                    const char *seed_env = getenv("WAR_NATIVE_SEED");
                    unsigned int sc;

                    lan_seed = seed_env && *seed_env
                                   ? (uint32_t)strtoul(seed_env, NULL, 0)
                                   : (SDL_GetTicks() ^ 0x517cc1b7u);
                    if (lan_seed == 0) {
                        lan_seed = 0x12345678u;
                    }
                    lan_config.seed = lan_seed;
                    sc = war_lan_resolve_scenario(&lan_config, lan_seed);
                    lan_match_id++;
                    for (int k = 0; k < 3; k++) {
                        lan_send_config_pkt(net, *net_ready, LAN_NET_PKT_START,
                                            &lan_config, (uint16_t)sc,
                                            lan_seed, (uint8_t)option_speed,
                                            lan_match_id);
                    }
                    start_lan_game_session(session, session_active, coop_active,
                                           gameplay, war, war_size, sc, 0,
                                           &lan_config, 1);
                    *ui_state = UI_STATE_MAIN;
                    return;
                }
            } else if (size >= 4 && buf[0] == LAN_NET_PKT_CLIENT_PREFS) {
                lan_host_ack_prefs_seq = buf[1];
                lan_config.race[1] = buf[2] & 1u;
                lan_config.team[1] = buf[3] & 3u;
                if (size >= 20) {
                    char pname[16];

                    memcpy(pname, buf + 4, 16);
                    pname[15] = '\0';
                    war_mp_lobby_set_name(&lan_lobby_state, 1, pname);
                }
                lan_send_config_pkt(net, *net_ready, LAN_NET_PKT_WELCOME,
                                    &lan_config, 0, lan_seed,
                                    (uint8_t)option_speed, lan_match_id);
                changed = 1;
            } else if (size >= 4 && buf[0] == LAN_NET_PKT_READY) {
                uint8_t nr = buf[2] ? 1u : 0u;

                if (lan_lobby_state.p2_ready != nr) {
                    char msg[64];

                    lan_lobby_state.p2_ready = nr;
                    snprintf(msg, sizeof(msg),
                             nr ? "%s IS READY" : "%s NOT READY",
                             lan_lobby_state.slot_names[1]);
                    war_mp_lobby_chat_push(&lan_lobby_state, 0, msg);
                    lan_send_config_pkt(net, *net_ready, LAN_NET_PKT_WELCOME,
                                        &lan_config, 0, lan_seed,
                                        (uint8_t)option_speed, lan_match_id);
                    changed = 1;
                }
            } else if (size >= 3 && buf[0] == LAN_NET_PKT_CHAT) {
                size_t clen = buf[2];
                char cmsg[WAR_MP_CHAT_TEXT_MAX + 1];

                if (clen > WAR_MP_CHAT_TEXT_MAX) {
                    clen = WAR_MP_CHAT_TEXT_MAX;
                }
                if (size >= 3u + clen && clen > 0) {
                    memcpy(cmsg, buf + 3, clen);
                    cmsg[clen] = '\0';
                    war_mp_lobby_chat_push(&lan_lobby_state, 2, cmsg);
                    changed = 1;
                }
            } else if (size >= 2 && (buf[0] == MP_NET_PKT_LOAD_BEGIN ||
                                     buf[0] == MP_NET_PKT_LOAD_CHUNK ||
                                     buf[0] == MP_NET_PKT_LOAD_ACK ||
                                     buf[0] == MP_NET_PKT_LOAD_CANCEL)) {
                if (mp_xfer_handle_pkt(buf, size, session, session_active,
                                       coop_active, gameplay, net, war,
                                       war_size, ui_state)) {
                    return;
                }
            } else if (size >= 2 && buf[0] == COOP_NET_PKT_BYE) {
                lan_peer_connected = 0;
                lan_host_ack_prefs_seq = 0;
                lan_lobby_state.p2_ready = 0;
                lan_cancel_countdown(net, *net_ready, 0);
                if (!net->relay_active) {
                    net->peer_len = 0;
                }
                snprintf(lan_status_text, sizeof(lan_status_text),
                         "WAITING FOR P2");
                war_mp_lobby_chat_push(&lan_lobby_state, 0, "P2 DISCONNECTED");
                changed = 1;
            }
        }
        {
            int all_rdy = (lan_peer_connected && lan_lobby_state.p1_ready &&
                           lan_lobby_state.p2_ready);

            if (all_rdy && !lan_countdown_active) {
                lan_countdown_active = 1;
                lan_countdown_sec = 10;
                lan_countdown_next_ms = now + 1000u;
                mp_send_sys_chat(net, *net_ready, &lan_lobby_state,
                                 LAN_NET_PKT_CHAT, "ALL READY! START IN 10s");
                changed = 1;
            } else if (!all_rdy && lan_countdown_active) {
                lan_cancel_countdown(net, *net_ready, 1);
                changed = 1;
            } else if (lan_countdown_active && now >= lan_countdown_next_ms) {
                lan_countdown_sec--;
                lan_countdown_next_ms = now + 1000u;
                if (lan_countdown_sec > 0) {
                    mp_send_sys_chat(net, *net_ready, &lan_lobby_state,
                                     LAN_NET_PKT_CHAT, "STARTING IN %ds...",
                                     lan_countdown_sec);
                    changed = 1;
                } else {
                    lan_launch_match(session, session_active, coop_active,
                                     gameplay, net, *net_ready, ui_state, war,
                                     war_size);
                    return;
                }
            }
        }
    } else if (lan_joining) {
        if (!lan_peer_connected && now - lan_last_beacon_ms >= 250u) {
            uint8_t hello[24];

            memset(hello, 0, sizeof(hello));
            hello[0] = LAN_NET_PKT_HELLO;
            hello[1] = 1;
            hello[2] = 1;
            snprintf((char *)(hello + 8), 16, "%s", option_player_name);
            lan_last_beacon_ms = now;
            war_net_send(net, hello, sizeof(hello));
        } else if (lan_peer_connected &&
                   lan_p2_prefs_seq != lan_host_ack_prefs_seq &&
                   now - lan_last_beacon_ms >= 200u) {
            lan_last_beacon_ms = now;
            lan_send_client_prefs(net, *net_ready);
        }
        if (!lan_peer_connected && !lan_join_timeout_shown &&
            now - lan_join_start_ms >= 3000u) {
            lan_join_timeout_shown = 1;
            snprintf(lan_status_text, sizeof(lan_status_text),
                     "NO REPLY FROM %s:%u (CHECK HOST)",
                     lan_join_ip, lan_port_from_env());
            changed = 1;
        }
        while (war_net_recv_from(net, buf, sizeof(buf), &size, from_ip,
                                 sizeof(from_ip), &from_port)) {
            if (size >= 40 && buf[0] == LAN_NET_PKT_WELCOME) {
                int was_connected = lan_peer_connected;
                uint8_t saved_r = lan_config.race[1];
                uint8_t saved_t = lan_config.team[1];
                uint8_t ack = buf[29];
                uint8_t spd = 0;

                lan_peer_connected = 1;
                lan_host_ack_prefs_seq = ack;
                lan_unpack_config_pkt(buf, size, &lan_config, &spd, NULL, NULL,
                                      NULL);
                if (spd >= SPEED_MIN && spd <= SPEED_MAX) {
                    mp_match_speed = (int)spd;
                }
                if (size >= 42) {
                    mp_match_pop_limit = (int)coop_rd16(buf + 40);
                }
                if (size >= 43) {
                    mp_match_gameplay_new = clamp_gameplay_mode((int)buf[42]);
                }
                mp_match_difficulty = (int)lan_config.difficulty;
                if (size >= 45) {
                    lan_lobby_state.p1_ready = buf[43] ? 1u : 0u;
                    lan_lobby_state.p2_ready = buf[44] ? 1u : 0u;
                }
                if (size >= 66) {
                    char pname[16];

                    memcpy(pname, buf + 50, 16);
                    pname[15] = '\0';
                    war_mp_lobby_set_name(&lan_lobby_state, 0, pname);
                }
                war_mp_lobby_set_name(&lan_lobby_state, 1, option_player_name);
                if (lan_p2_prefs_seq != 0 && ack != lan_p2_prefs_seq) {
                    lan_config.race[1] = saved_r;
                    lan_config.team[1] = saved_t;
                }
                if (!was_connected) {
                    war_mp_lobby_chat_push(&lan_lobby_state, 0,
                                           "CONNECTED TO HOST");
                }
                snprintf(lan_status_text, sizeof(lan_status_text),
                         "CONNECTED - WAITING FOR HOST");
                changed = 1;
            } else if (size >= 3 && buf[0] == LAN_NET_PKT_CHAT) {
                size_t clen = buf[2];
                char cmsg[WAR_MP_CHAT_TEXT_MAX + 1];

                if (clen > WAR_MP_CHAT_TEXT_MAX) {
                    clen = WAR_MP_CHAT_TEXT_MAX;
                }
                if (size >= 3u + clen && clen > 0) {
                    uint8_t s = buf[1] == 0 ? 0u : 1u;

                    memcpy(cmsg, buf + 3, clen);
                    cmsg[clen] = '\0';
                    war_mp_lobby_chat_push(&lan_lobby_state, s, cmsg);
                    changed = 1;
                }
            } else if (size >= 40 && buf[0] == LAN_NET_PKT_START) {
                uint32_t mid = 0;
                uint16_t sc = 0;
                uint32_t seed = 0;
                uint8_t spd = 0;

                lan_unpack_config_pkt(buf, size, &lan_config, &spd, &sc, &seed,
                                      &mid);
                if (mid > lan_client_match_id) {
                    lan_client_match_id = mid;
                    lan_peer_connected = 1;
                    lan_config.seed = seed;
                    if (spd >= SPEED_MIN && spd <= SPEED_MAX) {
                        mp_match_speed = (int)spd;
                    }
                    if (size >= 42) {
                        mp_match_pop_limit = (int)coop_rd16(buf + 40);
                    }
                    if (size >= 43) {
                        mp_match_gameplay_new = clamp_gameplay_mode((int)buf[42]);
                    }
                    mp_match_difficulty = (int)lan_config.difficulty;
                    if (size >= 82) {
                        char pname[16];

                        memcpy(pname, buf + 50, 16);
                        pname[15] = '\0';
                        war_mp_lobby_set_name(&lan_lobby_state, 0, pname);
                        memcpy(pname, buf + 66, 16);
                        pname[15] = '\0';
                        war_mp_lobby_set_name(&lan_lobby_state, 1, pname);
                    }
                    start_lan_game_session(session, session_active, coop_active,
                                           gameplay, war, war_size, sc, 1,
                                           &lan_config, 1);
                    if (ui_state) {
                        *ui_state = UI_STATE_MAIN;
                    }
                    return;
                }
            } else if (size >= 2 && (buf[0] == MP_NET_PKT_LOAD_BEGIN ||
                                     buf[0] == MP_NET_PKT_LOAD_CHUNK ||
                                     buf[0] == MP_NET_PKT_LOAD_ACK ||
                                     buf[0] == MP_NET_PKT_LOAD_CANCEL)) {
                if (mp_xfer_handle_pkt(buf, size, session, session_active,
                                       coop_active, gameplay, net, war,
                                       war_size, ui_state)) {
                    return;
                }
            } else if (size >= 2 && buf[0] == COOP_NET_PKT_BYE) {
                lan_peer_connected = 0;
                lan_joining = 0;
                lan_lobby_state.p1_ready = 0;
                lan_lobby_state.p2_ready = 0;
                snprintf(lan_status_text, sizeof(lan_status_text),
                         "HOST CLOSED LOBBY");
                war_mp_lobby_chat_push(&lan_lobby_state, 0,
                                       "HOST CLOSED LOBBY");
                changed = 1;
            }
        }
    }
    if (mp_xfer.active && net && net->ready) {
        mp_xfer_tick(net);
    }
    if (net && net->ready && net->relay_active &&
        now - online_last_keepalive_ms >= ONLINE_KEEPALIVE_MS) {
        char mname[32];

        online_last_keepalive_ms = now;
        custom_map_entry_name(lan_config.map_group, lan_config.map_index,
                              mname, sizeof(mname));
        war_net_relay_send_keepalive(net, online_state.host_public,
                                     WAR_RLY_MODE_SKIRMISH, mname);
    }
    if (changed) {
        build_lan_lobby_dialog(dlg, ready);
    }
}

static void draw_briefing_grp(SDL_Renderer *renderer, int slot, int frame)
{
    const int *xs = briefing_variant_b ? briefing_grp_x_human : briefing_grp_x_orc;
    const int *ys = briefing_variant_b ? briefing_grp_y_human : briefing_grp_y_orc;

    if (slot < 0 || slot >= briefing_grp_count || frame < 0) {
        return;
    }
    war_grp_draw(renderer, &briefing_grps[slot], frame,
                 xs[slot] * UI_SCALE, ys[slot] * UI_SCALE,
                 briefing_palette, 0, UI_SCALE);
}

static void draw_briefing_credits(SDL_Renderer *renderer, int tick)
{
    int advance = 0;
    int frame_b;
    int slot;

    if (tick < 0 || briefing_grp_count <= 0) {
        return;
    }
    if (briefing_credit_last_tick < 0) {
        briefing_step_b = 0;
        briefing_step_c = 1;
        briefing_step_d = 1;
        briefing_frame_c = briefing_variant_b ? briefing_steps3[0] : briefing_steps1[0];
        briefing_frame_d = briefing_variant_b ? briefing_steps4[0] : briefing_steps2[0];
        for (slot = 0; slot < briefing_grp_count; slot++) {
            briefing_credit_frames[slot] = 0;
        }
        briefing_credit_last_tick = tick;
    }
    if (tick != briefing_credit_last_tick) {
        briefing_credit_last_tick = tick;
        advance = 1;
    }
    if (advance) {
        frame_b = briefing_step_b;
        briefing_credit_frames[0] = frame_b;
        briefing_step_b++;
        if (briefing_step_b == (briefing_variant_b ? 0x15 : 0x1f)) {
            briefing_step_b = 0;
        }
        if (tick & 1) {
            if (briefing_variant_b && briefing_grp_count > 1) {
                briefing_credit_frames[1] = frame_b;
            }
        } else if (briefing_variant_b) {
            briefing_credit_frames[1] = frame_b;
            if (briefing_grp_count > 2) {
                briefing_credit_frames[2] = briefing_frames3[briefing_frame_c];
                briefing_frame_c++;
                if (briefing_frame_c % 10 == 0) {
                    briefing_step_c++;
                    if (briefing_step_c == 20) {
                        briefing_step_c = 0;
                    }
                    briefing_frame_c = briefing_steps3[briefing_step_c];
                }
            }
            if (briefing_grp_count > 3) {
                briefing_credit_frames[3] = briefing_frames4[briefing_frame_d];
                briefing_frame_d++;
                if (briefing_frame_d % 10 == 0) {
                    briefing_step_d++;
                    if (briefing_step_d == 20) {
                        briefing_step_d = 0;
                    }
                    briefing_frame_d = briefing_steps4[briefing_step_d];
                }
            }
        } else {
            if (briefing_grp_count > 1) {
                briefing_credit_frames[1] = briefing_frames1[briefing_frame_c];
                briefing_frame_c++;
                if (briefing_frame_c % 10 == 0) {
                    briefing_step_c++;
                    if (briefing_step_c == 20) {
                        briefing_step_c = 0;
                    }
                    briefing_frame_c = briefing_steps1[briefing_step_c];
                }
            }
            if (briefing_grp_count > 2) {
                briefing_credit_frames[2] = briefing_frames2[briefing_frame_d];
                briefing_frame_d++;
                if (briefing_frame_d % 10 == 0) {
                    briefing_step_d++;
                    if (briefing_step_d == 20) {
                        briefing_step_d = 0;
                    }
                    briefing_frame_d = briefing_steps2[briefing_step_d];
                }
            }
        }
    }
    for (slot = 0; slot < briefing_grp_count; slot++) {
        draw_briefing_grp(renderer, slot, briefing_credit_frames[slot]);
    }
}

static int briefing_text_height(void)
{
    if (briefing_line_count <= 0) {
        return 0;
    }
    return (2 * briefing_line_count - 1) * BRIEF_GLYPH_HEIGHT;
}

static int briefing_text_bottom(void)
{
    return briefing_scroll_y + briefing_text_height() - 1;
}

static void draw_briefing_text_band(SDL_Renderer *renderer)
{
    SDL_Rect clip;
    int i;

    if (briefing_line_count <= 0) {
        return;
    }
    clip.x = BRIEF_BAND_LEFT;
    clip.y = BRIEF_BAND_TOP;
    clip.w = BRIEF_WRAP_WIDTH * UI_SCALE;
    clip.h = BRIEF_BAND_BOTTOM - BRIEF_BAND_TOP;
    SDL_RenderSetClipRect(renderer, &clip);
    for (i = 0; i < briefing_line_count; i++) {
        war_draw_text(renderer, briefing_lines[i],
                      BRIEF_TEXT_X, briefing_scroll_y + i * BRIEF_LINE_PITCH,
                      UI_SCALE);
    }
    SDL_RenderSetClipRect(renderer, NULL);
}

static void advance_briefing_slide(int target_bottom)
{
    if (briefing_text_bottom() > target_bottom) {
        briefing_scroll_y--;
    }
}


static void draw_briefing_overlay(SDL_Renderer *renderer, Uint8 alpha)
{
    SDL_Rect rect;

    if (alpha == 0) {
        return;
    }
    rect.x = 0;
    rect.y = 0;
    rect.w = WAR_FLIC_WIDTH * UI_SCALE;
    rect.h = WAR_FLIC_HEIGHT * UI_SCALE;
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, alpha);
    SDL_RenderFillRect(renderer, &rect);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}

static int cursor_slot_for_shape(int shape)
{
    if (shape == WAR_CONTROL_CURSOR_NORMAL) {
        return 0;
    }
    if (shape == WAR_CONTROL_CURSOR_TARGET) {
        return 2;
    }
    if (shape == WAR_CONTROL_CURSOR_OWN_TARGET) {
        return 4;
    }
    if (shape == WAR_CONTROL_CURSOR_ENEMY_TARGET) {
        return 3;
    }
    if (shape == WAR_CONTROL_CURSOR_DRAG) {
        return 6;
    }
    if (shape >= WAR_CONTROL_CURSOR_SCROLL_BASE &&
        shape < WAR_CONTROL_CURSOR_COUNT) {
        return shape;
    }
    return -1;
}

static void draw_gameplay_cursor(SDL_Renderer *renderer,
                                 const WarGameplay *gameplay,
                                 const WarSession *session,
                                 const WarCursor cursors[WAR_CONTROL_CURSOR_COUNT],
                                 const int cursors_ready[WAR_CONTROL_CURSOR_COUNT],
                                 const uint8_t *fallback_palette,
                                 int logical_x, int logical_y)
{
    int shape = war_controls_cursor_shape(&gameplay->controls);
    int slot = cursor_slot_for_shape(shape);
    const uint8_t *palette = (session && session->palette)
                                 ? session->palette
                                 : fallback_palette;

    if (slot >= 0 && slot < WAR_CONTROL_CURSOR_COUNT && cursors_ready[slot]) {
        war_cursor_draw(renderer, &cursors[slot],
                        logical_x - cursors[slot].hot_x * UI_SCALE,
                        logical_y - cursors[slot].hot_y * UI_SCALE,
                        palette, UI_SCALE);
        return;
    }
    war_controls_draw_cursor(renderer, &gameplay->controls, logical_x,
                             logical_y, UI_SCALE);
}

static void draw_briefing_screen(SDL_Renderer *renderer, int cursor_ready,
                                 const WarCursor *cursor, int mouse_x,
                                 int mouse_y)
{
    if (briefing_phase == BRIEF_PHASE_TEXT) {
        war_bitmap_draw(renderer, &briefing_backdrop, 0, 0,
                        briefing_palette, UI_SCALE);
        draw_briefing_credits(renderer, briefing_credit_tick);
        draw_briefing_text_band(renderer);
    } else {
        war_flic_clip_draw(renderer, &briefing_clip, UI_SCALE);
        if (briefing_clip.count > BRIEF_FADE_FRAMES &&
            briefing_clip.current + 1 >=
                briefing_clip.count - BRIEF_FADE_FRAMES) {
            unsigned int left = briefing_clip.count - 1 - briefing_clip.current;
            Uint8 alpha = (Uint8)((BRIEF_FADE_FRAMES - left) * 255u /
                                  BRIEF_FADE_FRAMES);

            draw_briefing_overlay(renderer, alpha);
        }
    }
    if (cursor_ready) {
        war_cursor_draw(renderer, cursor,
                        mouse_x - cursor->hot_x * UI_SCALE,
                        mouse_y - cursor->hot_y * UI_SCALE,
                        NULL, UI_SCALE);
    }
}

static void log_activation(const WarDialog *dialog, int index)
{
    const WarDialogItem *item = &dialog->items[index];
    fprintf(stderr, "activate: code=%u key=%c text=%s\n",
            item->code, item->hotkey ? (char)item->hotkey : '?',
            war_dialog_item_text(dialog, index));
}

static void issue_test_command(WarSession *session)
{
    const char *command = getenv("WAR_NATIVE_TEST_COMMAND");
    int unit;
    int x;
    int y;

    if (!command || !session || sscanf(command, "%d,%d,%d", &unit, &x, &y) != 3) {
        return;
    }
    {
        uint16_t selection[1];
        selection[0] = (uint16_t)unit;
        war_packet_enqueue_selection(&session->packets, selection, 1);
        war_packet_enqueue_order(&session->packets, (int16_t)x, (int16_t)y,
                                 0, WAR_ORDER_MOVE);
    }
    fprintf(stderr, "test command: unit=%d move=%d,%d\n", unit, x, y);
}

static unsigned int campaign_auto_limit(void)
{
    const char *text = getenv("WAR_NATIVE_TEST_CAMPAIGN_AUTO");

    return text && *text ? (unsigned int)strtoul(text, NULL, 0) : 0;
}

static int start_campaign_session(WarSession *session, int *session_active,
                                  int *coop_active, const unsigned char *war,
                                  size_t war_size, unsigned int scenario)
{
    war_session_shutdown(session);
    reset_sim_clock();
    *session_active = war_session_init(session, war, war_size, scenario, 0, 0);
    *coop_active = 0;
    if (*session_active) {
        war_sim_set_difficulty(
            &session->sim,
            (uint8_t)clamp_difficulty_for_mode(option_difficulty,
                                               option_gameplay_new));
        war_sim_set_gameplay_new(&session->sim, option_gameplay_new);
        war_session_prepare_ai_economy(session);
        war_sim_set_pop_limit(&session->sim, (uint16_t)option_pop_limit);
        war_gameplay_enter(&gameplay, session, option_controls_new);
        war_gameplay_set_gameplay_mode(&gameplay, option_gameplay_new);
        war_gameplay_set_graphics_mode(&gameplay, option_graphics_new);
        war_gameplay_set_scroll_speed(&gameplay, option_scroll_speed);
        war_gameplay_set_key_scroll_speed(&gameplay, option_key_scroll_speed);
        war_gameplay_set_building_keys(&gameplay, option_building_keys);
    }
    campaign_state.active = *session_active;
    campaign_state.complete = 0;
    campaign_state.pending = 0;
    campaign_state.race = (scenario - HUMAN_CAMPAIGN_ID) & 1u;
    campaign_state.scenario = scenario;
    campaign_state.last_scenario = campaign_state.race ? CAMPAIGN_LAST_ORC :
                                              CAMPAIGN_LAST_HUMAN;
    campaign_state.next_scenario = scenario;
    campaign_state.pending_frame = 0;
    last_session_had_custom = 0;
    last_mission_result = WAR_MISSION_NONE;
    fprintf(stderr, "campaign start: race=%s scenario=%04x last=%04x\n",
            campaign_state.race ? "orc" : "human", scenario,
            campaign_state.last_scenario);
    return *session_active;
}

static void queue_campaign_transition(unsigned int next, uint8_t result,
                                      unsigned int frame)
{
    unsigned int limit = campaign_auto_limit();

    if (limit && campaign_auto_steps >= limit) {
        fprintf(stderr, "campaign auto: steps exhausted limit=%u\n", limit);
        return;
    }
    campaign_state.pending = 1;
    campaign_state.pending_result = result;
    campaign_state.next_scenario = next;
    campaign_state.pending_frame = frame + 6;
}

static int handle_campaign_result(WarSession *session, int *session_active,
                                  unsigned int frame)
{
    uint8_t result;
    unsigned int next;

    if (!session || !*session_active) {
        return 0;
    }
    result = session->mission.result;
    if (result == WAR_MISSION_NONE || result == last_mission_result) {
        return 0;
    }
    last_mission_result = result;
    if (!campaign_state.active) {
        if (coop_campaign_session && result == WAR_MISSION_VICTORY) {
            unlock_next_mission(coop_race, coop_mission);
        }
        fprintf(stderr, "mission end: scenario=%04x result=%u\n",
                session->id, result);
        return 1;
    }
    fprintf(stderr, "campaign result: scenario=%04x result=%u\n",
            campaign_state.scenario, result);
    if (result == WAR_MISSION_VICTORY) {
        unlock_next_mission(campaign_state.race,
                            (campaign_state.scenario - HUMAN_CAMPAIGN_ID) / 2 + 1);
        if (campaign_state.scenario >= campaign_state.last_scenario) {
            campaign_state.complete = 1;
            campaign_state.active = 0;
            fprintf(stderr, "campaign complete: race=%s scenario=%04x\n",
                    campaign_state.race ? "orc" : "human", campaign_state.scenario);
            queue_campaign_transition(0, result, frame);
            return 1;
        }
        next = campaign_state.scenario + 2;
    } else if (result == WAR_MISSION_DEFEAT) {
        next = campaign_state.scenario;
    } else {
        return 0;
    }
    fprintf(stderr, "campaign next: result=%u from=%04x to=%04x\n",
            result, campaign_state.scenario, next);
    queue_campaign_transition(next, result, frame);
    return 1;
}

static void apply_campaign_transition(WarSession *session, int *session_active,
                                       int *coop_active, const unsigned char *war,
                                       size_t war_size, const char *data_dir)

{
    unsigned int next = campaign_state.next_scenario;
    uint8_t result = campaign_state.pending_result;

    if (!campaign_state.pending) {
        return;
    }
    campaign_state.pending = 0;
    last_mission_result = WAR_MISSION_NONE;
    if (campaign_auto_limit()) {
        campaign_auto_steps++;
    }
    fprintf(stderr, "campaign continue: result=%u from=%04x to=%04x\n",
            result, campaign_state.scenario, next);
    war_gameplay_leave(&gameplay);
    war_session_shutdown(session);
    reset_sim_clock();
    *session_active = 0;
    *coop_active = 0;
    if (next == 0) {
        campaign_state.active = 0;
        campaign_state.complete = 0;
        fprintf(stderr, "campaign return: menu\n");
        return;
    }
    if (!start_campaign_briefing(data_dir, war, war_size, next)) {
        start_campaign_session(session, session_active, coop_active, war,
                               war_size, next);
    }
}

static void draw_campaign_overlay(SDL_Renderer *renderer)
{
    char text[128];

    if (!campaign_auto_limit() ||
        (!campaign_state.active && !campaign_state.complete)) {
        return;
    }
    if (campaign_state.complete) {
        snprintf(text, sizeof(text), "CAMPAIGN COMPLETE - ENTER: MENU");
    } else if (campaign_state.pending && campaign_state.pending_result == WAR_MISSION_VICTORY) {
        snprintf(text, sizeof(text), "VICTORY - ENTER: NEXT MISSION (%04X)",
                 campaign_state.next_scenario);
    } else if (campaign_state.pending) {
        snprintf(text, sizeof(text), "DEFEAT - ENTER: RETRY (%04X)",
                 campaign_state.next_scenario);
    } else if (last_mission_result == WAR_MISSION_VICTORY) {
        snprintf(text, sizeof(text), "VICTORY - MISSION %04X", campaign_state.scenario);
    } else if (last_mission_result == WAR_MISSION_DEFEAT) {
        snprintf(text, sizeof(text), "DEFEAT - MISSION %04X", campaign_state.scenario);
    } else {
        return;
    }
    war_draw_text(renderer, text, 16, 360, 1);
}

static int sequence_activation(const char *sequence, int step)
{
    int current = 0;

    while (sequence && *sequence) {
        const char *comma = strchr(sequence, ',');
        if (current == step) {
            return atoi(sequence);
        }
        if (!comma) {
            break;
        }
        sequence = comma + 1;
        current++;
    }
    return -1;
}

static WarNetMode net_mode_from_env(void)
{
    const char *mode = getenv("WAR_NET_MODE");

    if (mode && strcmp(mode, "host") == 0) {
        return WAR_NET_MODE_HOST;
    }
    if (mode && strcmp(mode, "client") == 0) {
        return WAR_NET_MODE_CLIENT;
    }
    return WAR_NET_MODE_NONE;
}

static void start_net(WarNet *net, int *ready)
{
    const char *port_text = getenv("WAR_NET_PORT");
    const char *local_text = getenv("WAR_NET_LOCAL_PORT");
    const char *host_text = getenv("WAR_NET_HOST");
    WarNetMode mode = net_mode_from_env();
    unsigned int port = port_text ? (unsigned int)strtoul(port_text, NULL, 0) : 17771u;
    unsigned int local_port;

    if (!ready || mode == WAR_NET_MODE_NONE) {
        return;
    }
    local_port = local_text ? (unsigned int)strtoul(local_text, NULL, 0)
                            : (mode == WAR_NET_MODE_CLIENT ? port + 1u : port);
    *ready = war_net_init(net, mode, host_text, port, local_port);
    fprintf(stderr, "net init: mode=%s port=%u local=%u %s\n",
            mode == WAR_NET_MODE_HOST ? "host" : "client",
            port, local_port, *ready ? "ok" : "failed");
}

static void build_game_confirm_dialog(WarDialog *dialog, int *ready,
                                      const char *title, const char *body,
                                      const char *yes_label,
                                      const char *no_label);
static void mp_send_restart_ctrl(WarNet *net, uint8_t pkt_type, uint8_t seat,
                                 uint32_t seq);
static void mp_send_restart_exec(WarNet *net, uint8_t seat, uint32_t seed,
                                 uint16_t scenario, uint32_t match_id);
static void mp_send_restart_sync(WarNet *net, uint8_t seat, uint8_t sec);
static void restart_mp_session_synced(WarSession *session, int *session_active,
                                      int *coop_active, WarGameplay *gameplay,
                                      const unsigned char *war, size_t war_size,
                                      uint32_t seed, unsigned int scenario,
                                      uint8_t local_seat, UiState *ui_state);

static const char *online_server_host(void)
{
    const char *env_srv = getenv("WAR_NET_ONLINE_SERVER");

    return (env_srv && *env_srv) ? env_srv : WAR_RELAY_DEFAULT_HOST;
}

static unsigned int online_server_port(void)
{
    const char *env_prt = getenv("WAR_NET_ONLINE_PORT");

    if (env_prt && *env_prt) {
        int p = atoi(env_prt);

        if (p > 0 && p <= 65535) {
            return (unsigned int)p;
        }
    }
    return WAR_RELAY_DEFAULT_PORT;
}

static void online_close_ctrl(void)
{
    if (online_ctrl_ready) {
        war_net_free(&online_ctrl_net);
        online_ctrl_ready = 0;
    }
    online_pending_op = 0;
}

static int online_open_ctrl(void)
{
    online_close_ctrl();
    online_ctrl_ready = war_net_init(
        &online_ctrl_net, WAR_NET_MODE_CLIENT, online_server_host(),
        online_server_port(), 0u);
    return online_ctrl_ready;
}

static void build_online_dialog(WarDialog *dialog, int *ready)
{
    unsigned char *data;
    size_t used = 0;
    char buf[96];
    int i;

    if (!dialog) {
        return;
    }
    data = (unsigned char *)malloc(2048);
    if (!data) {
        if (ready) {
            *ready = 0;
        }
        return;
    }
    option_reset_dialog(dialog, data, 2048);
    dialog->x = 0;
    dialog->y = 0;

    /* Left Panel: Create Room */
    snprintf(buf, sizeof(buf), "%s: %s",
             war_loc_get("ui.online.vis_lbl", "ROOM"),
             online_state.host_public
                 ? war_loc_get("ui.online.vis_public", "PUBLIC")
                 : war_loc_get("ui.online.vis_private", "PRIVATE"));
    mp_add_item(dialog, data, &used, 14, 48, 134, 16, ONLINE_CODE_VIS_TOGGLE,
                'V', buf, 0, 0, 105);
    mp_add_item(dialog, data, &used, 14, 68, 134, 18, ONLINE_CODE_HOST_CREATE,
                'H', war_loc_get("ui.online.host_btn", "@1H@2ost Online"), 0,
                0, 110);

    /* Left Panel: Join by Code */
    snprintf(buf, sizeof(buf), "%s%s", online_state.join_code,
             online_state.code_editing ? "_" : "");
    mp_add_item(dialog, data, &used, 48, 114, 100, 15, ONLINE_CODE_CODE_EDIT,
                0, buf, 0, 0, 110);
    mp_add_item(dialog, data, &used, 14, 134, 134, 17, ONLINE_CODE_JOIN_CODE,
                'J', war_loc_get("ui.online.join_btn", "@1J@2oin Code"), 0, 0,
                110);
    mp_add_item(dialog, data, &used, 14, 170, 134, 17, ONLINE_CODE_BACK, 'B',
                war_loc_get("ui.obj.back", "@1B@2ack"), 0, 0, 120);

    /* Right Panel: Refresh + Public Room Rows */
    mp_add_item(dialog, data, &used, 262, 31, 44, 14, ONLINE_CODE_REFRESH, 'R',
                war_loc_get("ui.online.refresh", "Refresh"), 0, 0, 95);
    for (i = 0; i < online_state.room_count && i < 6; i++) {
        const WarMpOnlineRoom *rm = &online_state.rooms[i];

        snprintf(buf, sizeof(buf), "[%s] %.8s | %.10s (%s)",
                 rm->mode == WAR_RLY_MODE_COOP ? "COOP" : "SKRM",
                 rm->host_name, rm->map_label, rm->code);
        mp_add_item(dialog, data, &used, 163, 52 + i * 19, 144, 17,
                    (uint16_t)(ONLINE_CODE_ROOM_BASE + i), 0, buf, 0, 0, 90);
    }

    dialog->size = used;
    if (ready) {
        *ready = 1;
    }
}

static void online_send_list_req(void)
{
    uint8_t pkt[12];

    if (!online_ctrl_ready && !online_open_ctrl()) {
        snprintf(online_state.status, sizeof(online_state.status),
                 "SERVER UNREACHABLE");
        return;
    }
    online_list_seq++;
    if (online_list_seq == 0) {
        online_list_seq = 1;
    }
    memset(pkt, 0, sizeof(pkt));
    war_rly_write_magic(pkt, WAR_RLY_LIST_REQ);
    pkt[5] = online_state.host_mode;
    war_rly_wr32(pkt + 8, online_list_seq);
    war_net_send(&online_ctrl_net, pkt, sizeof(pkt));
    online_last_list_ms = SDL_GetTicks();
}

static void online_send_create_req(void)
{
    uint8_t pkt[60];
    char map_lbl[32];

    if (!online_open_ctrl()) {
        snprintf(online_state.status, sizeof(online_state.status),
                 "SERVER UNREACHABLE");
        return;
    }
    online_pending_nonce = SDL_GetTicks() ^ 0x43524541u;
    if (online_pending_nonce == 0) {
        online_pending_nonce = 1u;
    }
    online_pending_op = 1;
    online_last_tx_ms = SDL_GetTicks();

    memset(pkt, 0, sizeof(pkt));
    war_rly_write_magic(pkt, WAR_RLY_CREATE_REQ);
    pkt[5] = online_state.host_mode;
    pkt[6] = online_state.host_public ? 1u : 0u;
    war_rly_wr32(pkt + 8, online_pending_nonce);
    snprintf((char *)(pkt + 12), WAR_RLY_NAME_CAP, "%s", option_player_name);
    if (online_state.host_mode == WAR_RLY_MODE_COOP) {
        snprintf(map_lbl, sizeof(map_lbl), "%02u %s", coop_mission,
                 campaign_mission_name(coop_race, coop_mission));
    } else {
        custom_map_entry_name(lan_config.map_group, lan_config.map_index,
                              map_lbl, sizeof(map_lbl));
    }
    snprintf((char *)(pkt + 28), WAR_RLY_MAP_CAP, "%s", map_lbl);
    war_net_send(&online_ctrl_net, pkt, sizeof(pkt));
    snprintf(online_state.status, sizeof(online_state.status),
             "CREATING ROOM...");
}

static void online_send_join_req(const char *code)
{
    uint8_t pkt[36];

    if (!code || !*code) {
        snprintf(online_state.status, sizeof(online_state.status),
                 "ENTER ROOM CODE");
        return;
    }
    if (!online_open_ctrl()) {
        snprintf(online_state.status, sizeof(online_state.status),
                 "SERVER UNREACHABLE");
        return;
    }
    online_pending_nonce = SDL_GetTicks() ^ 0x4a4f494eu;
    if (online_pending_nonce == 0) {
        online_pending_nonce = 2u;
    }
    online_pending_op = 2;
    online_last_tx_ms = SDL_GetTicks();

    memset(pkt, 0, sizeof(pkt));
    war_rly_write_magic(pkt, WAR_RLY_JOIN_REQ);
    war_rly_wr32(pkt + 8, online_pending_nonce);
    snprintf((char *)(pkt + 12), 8, "%s", code);
    snprintf((char *)(pkt + 20), WAR_RLY_NAME_CAP, "%s", option_player_name);
    war_net_send(&online_ctrl_net, pkt, sizeof(pkt));
    snprintf(online_state.status, sizeof(online_state.status),
             "JOINING %.6s...", code);
}

static void enter_online_browser(UiState *ui_state, int mode)
{
    static int online_state_inited;
    uint8_t prev_pub = online_state.host_public;

    war_mp_online_state_reset(&online_state);
    if (online_state_inited) {
        online_state.host_public = prev_pub;
    }
    online_state.host_mode =
        mode ? WAR_RLY_MODE_SKIRMISH : WAR_RLY_MODE_COOP;
    online_state_inited = 1;
    online_send_list_req();
    build_online_dialog(&online_dialog, &online_ready);
    if (online_ready && ui_state) {
        *ui_state = UI_STATE_ONLINE;
    }
}

static void pump_online_browser(WarNet *net, int *net_ready, WarDialog *lobby_dlg,
                                int *lobby_rdy, UiState *ui_state)
{
    uint8_t buf[1024];
    char from_ip[64];
    unsigned int from_port = 0;
    size_t size = 0;
    Uint32 now = SDL_GetTicks();
    int changed = 0;

    if (!online_ctrl_ready) {
        return;
    }
    if (online_pending_op == 0 && !online_state.code_editing &&
        now - online_last_list_ms >= 2500u) {
        online_send_list_req();
    }
    if (online_pending_op != 0 && now - online_last_tx_ms >= 3000u) {
        online_pending_op = 0;
        snprintf(online_state.status, sizeof(online_state.status),
                 "SERVER NO REPLY");
        changed = 1;
    }

    while (war_net_recv_from(&online_ctrl_net, buf, sizeof(buf), &size,
                             from_ip, sizeof(from_ip), &from_port)) {
        if (!war_rly_has_magic(buf, size)) {
            continue;
        }
        if (buf[4] == WAR_RLY_LIST_RESP && size >= 12u) {
            uint8_t cnt = buf[5];
            int i;

            if (cnt > WAR_MP_ONLINE_MAX_ROOMS) {
                cnt = WAR_MP_ONLINE_MAX_ROOMS;
            }
            online_state.room_count = 0;
            for (i = 0; i < (int)cnt; i++) {
                size_t off = 12u + (size_t)i * WAR_RLY_LIST_ENTRY_SIZE;
                WarMpOnlineRoom *rm;

                if (off + WAR_RLY_LIST_ENTRY_SIZE > size) {
                    break;
                }
                rm = &online_state.rooms[online_state.room_count++];
                memset(rm, 0, sizeof(*rm));
                rm->valid = 1;
                memcpy(rm->code, buf + off, 8);
                rm->code[7] = '\0';
                rm->mode = buf[off + 8];
                rm->players = buf[off + 9];
                rm->max_players = buf[off + 10];
                rm->age_sec = buf[off + 11];
                memcpy(rm->host_name, buf + off + 12, 16);
                rm->host_name[15] = '\0';
                memcpy(rm->map_label, buf + off + 28, 28);
                rm->map_label[27] = '\0';
            }
            if (online_pending_op == 0) {
                snprintf(online_state.status, sizeof(online_state.status),
                         online_state.room_count > 0 ? "FOUND %d ROOM(S)"
                                                     : "NO PUBLIC ROOMS",
                         online_state.room_count);
            }
            changed = 1;
        } else if (buf[4] == WAR_RLY_CREATE_OK && size >= 28u) {
            uint32_t nonce = war_rly_rd32(buf + 8);
            uint32_t room_id = war_rly_rd32(buf + 12);
            uint32_t token = war_rly_rd32(buf + 16);
            uint8_t mode = buf[5];
            char code[8];

            if (online_pending_op != 1 || nonce != online_pending_nonce) {
                continue;
            }
            memcpy(code, buf + 20, 8);
            code[7] = '\0';
            online_close_ctrl();
            if (net_ready && *net_ready) {
                war_net_free(net);
                *net_ready = 0;
            }
            *net_ready = war_net_init_relay(
                net, WAR_NET_MODE_HOST, online_server_host(),
                online_server_port(), room_id, token, 0u, code);
            if (!*net_ready) {
                snprintf(online_state.status, sizeof(online_state.status),
                         "RELAY INIT FAILED");
                build_online_dialog(&online_dialog, &online_ready);
                return;
            }
            online_session_active = 1;
            snprintf(online_room_code, sizeof(online_room_code), "%s", code);
            online_last_keepalive_ms = now;

            if (mode == WAR_RLY_MODE_COOP) {
                coop_role = COOP_ROLE_HOST;
                coop_hosting = 1;
                coop_joining = 0;
                coop_peer_connected = 0;
                coop_difficulty = (uint8_t)option_difficulty;
                war_mp_lobby_state_reset(&coop_lobby_state);
                war_mp_lobby_set_name(&coop_lobby_state, 0, option_player_name);
                war_mp_lobby_set_name(&coop_lobby_state, 1, "P2");
                snprintf(coop_status_text, sizeof(coop_status_text),
                         "ONLINE CODE %s - WAITING FOR P2", code);
                build_coop_lobby_dialog(lobby_dlg, lobby_rdy);
                if (lobby_rdy && *lobby_rdy && ui_state) {
                    *ui_state = UI_STATE_LOBBY;
                }
            } else {
                lan_role = COOP_ROLE_HOST;
                lan_hosting = 1;
                lan_joining = 0;
                lan_peer_connected = 0;
                lan_config.active[0] = 1;
                lan_config.active[1] = 1;
                lan_config.is_ai[0] = 0;
                lan_config.is_ai[1] = 0;
                lan_config.difficulty = (uint8_t)option_difficulty;
                war_mp_lobby_state_reset(&lan_lobby_state);
                war_mp_lobby_set_name(&lan_lobby_state, 0, option_player_name);
                war_mp_lobby_set_name(&lan_lobby_state, 1, "P2");
                snprintf(lan_status_text, sizeof(lan_status_text),
                         "ONLINE CODE %s - WAITING FOR P2", code);
                build_lan_lobby_dialog(&lan_lobby_dialog, &lan_lobby_ready);
                if (lan_lobby_ready && ui_state) {
                    *ui_state = UI_STATE_LAN_GAME;
                }
            }
            return;
        } else if (buf[4] == WAR_RLY_JOIN_OK && size >= 44u) {
            uint32_t nonce = war_rly_rd32(buf + 8);
            uint32_t room_id = war_rly_rd32(buf + 12);
            uint32_t token = war_rly_rd32(buf + 16);
            uint8_t mode = buf[5];
            char code[8];
            char host_name[16];

            if (online_pending_op != 2 || nonce != online_pending_nonce) {
                continue;
            }
            memcpy(code, buf + 20, 8);
            code[7] = '\0';
            memcpy(host_name, buf + 28, 16);
            host_name[15] = '\0';
            online_close_ctrl();
            if (net_ready && *net_ready) {
                war_net_free(net);
                *net_ready = 0;
            }
            *net_ready = war_net_init_relay(
                net, WAR_NET_MODE_CLIENT, online_server_host(),
                online_server_port(), room_id, token, 1u, code);
            if (!*net_ready) {
                snprintf(online_state.status, sizeof(online_state.status),
                         "RELAY INIT FAILED");
                build_online_dialog(&online_dialog, &online_ready);
                return;
            }
            online_session_active = 1;
            snprintf(online_room_code, sizeof(online_room_code), "%s", code);
            online_last_keepalive_ms = now;
            mp_clear_match_overrides();

            if (mode == WAR_RLY_MODE_COOP) {
                coop_role = COOP_ROLE_JOIN;
                coop_hosting = 0;
                coop_joining = 1;
                coop_peer_connected = 0;
                coop_last_beacon_ms = 0;
                coop_join_start_ms = now;
                coop_join_timeout_shown = 0;
                war_mp_lobby_state_reset(&coop_lobby_state);
                war_mp_lobby_set_name(&coop_lobby_state, 0, host_name);
                war_mp_lobby_set_name(&coop_lobby_state, 1, option_player_name);
                snprintf(coop_status_text, sizeof(coop_status_text),
                         "JOINED %s - CONNECTING...", code);
                build_coop_lobby_dialog(lobby_dlg, lobby_rdy);
                if (lobby_rdy && *lobby_rdy && ui_state) {
                    *ui_state = UI_STATE_LOBBY;
                }
            } else {
                lan_role = COOP_ROLE_JOIN;
                lan_hosting = 0;
                lan_joining = 1;
                lan_peer_connected = 0;
                lan_last_beacon_ms = 0;
                lan_join_start_ms = now;
                lan_join_timeout_shown = 0;
                war_mp_lobby_state_reset(&lan_lobby_state);
                war_mp_lobby_set_name(&lan_lobby_state, 0, host_name);
                war_mp_lobby_set_name(&lan_lobby_state, 1, option_player_name);
                snprintf(lan_status_text, sizeof(lan_status_text),
                         "JOINED %s - CONNECTING...", code);
                build_lan_lobby_dialog(&lan_lobby_dialog, &lan_lobby_ready);
                if (lan_lobby_ready && ui_state) {
                    *ui_state = UI_STATE_LAN_GAME;
                }
            }
            return;
        } else if (buf[4] == WAR_RLY_ERR && size >= 44u) {
            uint32_t nonce = war_rly_rd32(buf + 8);

            if (nonce == 0 || nonce == online_pending_nonce) {
                char msg[32];

                memcpy(msg, buf + 12, 32);
                msg[31] = '\0';
                online_pending_op = 0;
                snprintf(online_state.status, sizeof(online_state.status), "%s",
                         msg[0] ? msg : "SERVER ERROR");
                changed = 1;
            }
        }
    }
    if (changed) {
        build_online_dialog(&online_dialog, &online_ready);
    }
}

static void pump_coop_obj_net(WarSession *session, int *session_active,
                              int *coop_active, WarGameplay *gameplay,
                              WarNet *net, int net_ready, WarDialog *lobby,
                              int *lobby_ready, UiState *ui_state,
                              const unsigned char *war, size_t war_size)
{
    uint8_t buf[256];
    char from_ip[64];
    unsigned int from_port = 0;
    size_t size = 0;
    Uint32 now = SDL_GetTicks();

    if (!coop_briefing_pending || !net_ready || !net || !net->ready) {
        return;
    }
    if (net->relay_active && now - online_last_keepalive_ms >= ONLINE_KEEPALIVE_MS) {
        online_last_keepalive_ms = now;
        war_net_relay_send_keepalive(net, online_state.host_public,
                                     WAR_RLY_MODE_COOP, "IN BRIEFING");
    }
    if (coop_obj_ready_self && now - coop_obj_last_tx_ms >= 250u) {
        uint8_t pkt[8];

        memset(pkt, 0, sizeof(pkt));
        pkt[0] = COOP_NET_PKT_OBJ_READY;
        pkt[1] = coop_obj_seat;
        pkt[2] = coop_obj_ready_self;
        coop_obj_last_tx_ms = now;
        war_net_send(net, pkt, sizeof(pkt));
    }
    while (war_net_recv_from(net, buf, sizeof(buf), &size, from_ip,
                             sizeof(from_ip), &from_port)) {
        if (size >= 3 && buf[0] == COOP_NET_PKT_OBJ_READY) {
            uint8_t nr = buf[2] ? 1u : 0u;

            if (coop_obj_ready_peer != nr) {
                coop_obj_ready_peer = nr;
                if (ui_state && *ui_state == UI_STATE_MISSION_OBJECTIVES) {
                    build_mission_objectives_dialog(war, war_size,
                                                    coop_obj_scenario);
                }
            }
        } else if (size >= 2 && buf[0] == COOP_NET_PKT_OBJ_GO) {
            if (coop_obj_seat != 0) {
                coop_briefing_pending = 0;
                free_briefing();
                war_audio_stop_voices();
                start_coop_campaign_session(
                    session, session_active, coop_active, gameplay, war,
                    war_size, coop_obj_scenario, coop_obj_seat, coop_obj_seed,
                    coop_obj_diff, 1);
                if (ui_state) {
                    *ui_state = UI_STATE_MAIN;
                }
                return;
            }
        } else if (size >= 2 &&
                   (buf[0] == COOP_NET_PKT_OBJ_ABORT ||
                    buf[0] == COOP_NET_PKT_BYE)) {
            if (buf[0] == COOP_NET_PKT_BYE) {
                coop_peer_connected = 0;
                if (coop_hosting) {
                    if (!net->relay_active) {
                        net->peer_len = 0;
                    }
                } else {
                    coop_joining = 0;
                }
            }
            coop_briefing_pending = 0;
            coop_obj_ready_self = 0;
            coop_obj_ready_peer = 0;
            free_briefing();
            war_audio_stop_voices();
            war_audio_play_music(war, war_size, 0x1fu, 1);
            if (ui_state) {
                *ui_state = UI_STATE_LOBBY;
            }
            build_coop_lobby_dialog(lobby, lobby_ready);
            return;
        }
    }
    if (coop_obj_seat == 0 && coop_obj_ready_self && coop_obj_ready_peer &&
        !coop_obj_go_sent) {
        uint8_t go[8] = {COOP_NET_PKT_OBJ_GO, 0, 0, 0, 0, 0, 0, 0};
        int k;

        coop_obj_go_sent = 1;
        for (k = 0; k < 3; k++) {
            war_net_send(net, go, sizeof(go));
        }
        coop_briefing_pending = 0;
        free_briefing();
        war_audio_stop_voices();
        start_coop_campaign_session(session, session_active, coop_active,
                                    gameplay, war, war_size,
                                    coop_obj_scenario, 0u, coop_obj_seed,
                                    coop_obj_diff, 1);
        if (ui_state) {
            *ui_state = UI_STATE_MAIN;
        }
    }
}

static void pump_net(WarSession *session, int *session_active, int *coop_active,
                     WarGameplay *gameplay, WarNet *net,
                     const unsigned char *war, size_t war_size,
                     UiState *ui_state)
{
    uint8_t buffer[1024];
    WarPacket unacked[WAR_PACKET_HISTORY_SIZE];
    WarPacket sync_pkt;
    int unacked_count;
    int i;
    size_t size;

    if (!session || !net || !net->ready) {
        return;
    }
    if (net->relay_active) {
        Uint32 now = SDL_GetTicks();

        if (now - online_last_keepalive_ms >= ONLINE_KEEPALIVE_MS) {
            online_last_keepalive_ms = now;
            war_net_relay_send_keepalive(
                net, online_state.host_public,
                session->sim.lan_mode ? WAR_RLY_MODE_SKIRMISH
                                      : WAR_RLY_MODE_COOP,
                "IN MATCH");
        }
    }
    if (mp_xfer.active) {
        mp_xfer_tick(net);
    }
    if (mp_restart_freeze_sec > 0 &&
        (session->sim.coop_mode || session->sim.lan_mode)) {
        if (!session->sim.paused) {
            mp_restart_freeze_sec = 0;
            gameplay->restart_countdown_sec = 0;
        } else if (session->sim.local_seat == 0 &&
                   SDL_GetTicks() >= mp_restart_freeze_next_ms) {
            mp_restart_freeze_sec--;
            mp_restart_freeze_next_ms = SDL_GetTicks() + 1000u;
            gameplay->restart_countdown_sec = mp_restart_freeze_sec;
            mp_send_restart_sync(net, 0u, (uint8_t)mp_restart_freeze_sec);
            if (mp_restart_freeze_sec == 0) {
                war_packet_enqueue_order(&session->packets, 0, 0, 0,
                                         WAR_ORDER_PAUSE);
            }
        }
    }
    if (gameplay && gameplay->pending_ping_send) {
        gameplay->pending_ping_send = 0;
        if (net->peer_len > 0) {
            uint8_t ppkt[12];
            int k;

            mp_local_ping_seq++;
            if (mp_local_ping_seq == 0) {
                mp_local_ping_seq = 1u;
            }
            memset(ppkt, 0, sizeof(ppkt));
            ppkt[0] = MP_NET_PKT_PING;
            ppkt[1] = session->sim.local_seat & 3u;
            ppkt[2] = session->fog_owner < 5
                          ? session->sim.team[session->fog_owner]
                          : 0u;
            coop_wr16(ppkt + 4, (uint16_t)gameplay->pending_ping_tx);
            coop_wr16(ppkt + 6, (uint16_t)gameplay->pending_ping_ty);
            coop_wr32(ppkt + 8, mp_local_ping_seq);
            for (k = 0; k < 2; k++) {
                war_net_send(net, ppkt, sizeof(ppkt));
            }
        }
    }
    if (mp_restart_state == 1 &&
        SDL_GetTicks() - mp_restart_last_tx_ms >= 300u) {
        mp_restart_last_tx_ms = SDL_GetTicks();
        mp_send_restart_ctrl(net, MP_NET_PKT_RESTART_REQ,
                             session->sim.local_seat, mp_restart_req_seq);
    } else if (mp_restart_state == 4 &&
               SDL_GetTicks() - mp_restart_last_tx_ms >= 300u) {
        mp_restart_last_tx_ms = SDL_GetTicks();
        mp_send_restart_ctrl(net, MP_NET_PKT_RESTART_ACCEPT,
                             session->sim.local_seat, mp_restart_handled_seq);
    }
    if (session->packets.lockstep_enabled) {
        uint32_t sim_hash = war_sim_checksum(&session->sim);

        unacked_count = war_packet_unacked_collect(
            &session->packets, unacked, WAR_PACKET_HISTORY_SIZE);
        for (i = 0; i < unacked_count; i++) {
            war_net_send(net, unacked[i].data, unacked[i].size);
        }
        if (war_packet_build_tick_sync(&session->packets, session->sim.tick,
                                       sim_hash, &sync_pkt)) {
            war_net_send(net, sync_pkt.data, sync_pkt.size);
        }
        while (war_net_recv(net, buffer, sizeof(buffer), &size)) {
            if (size >= 2 && (buffer[0] == MP_NET_PKT_LOAD_BEGIN ||
                              buffer[0] == MP_NET_PKT_LOAD_CHUNK ||
                              buffer[0] == MP_NET_PKT_LOAD_ACK ||
                              buffer[0] == MP_NET_PKT_LOAD_CANCEL)) {
                if (mp_xfer_handle_pkt(buffer, size, session, session_active,
                                       coop_active, gameplay, net, war,
                                       war_size, ui_state)) {
                    return;
                }
                continue;
            }
            if (size >= 8 && buffer[0] == MP_NET_PKT_RESTART_REQ) {
                uint32_t rseq = coop_rd32(buffer + 4);

                if (rseq > mp_restart_handled_seq && mp_restart_state == 0) {
                    char body[128];
                    uint8_t pseat = (uint8_t)(session->sim.local_seat ^ 1u);
                    const char *pname =
                        (pseat < 4 && session->player_names[pseat][0])
                            ? session->player_names[pseat]
                            : "PARTNER";

                    mp_restart_handled_seq = rseq;
                    mp_restart_state = 2;
                    game_menu_race = (int)session->player_race;
                    game_menu_return_state = UI_STATE_MAIN;
                    snprintf(body, sizeof(body), "%s WANTS TO\nRESTART THE MATCH",
                             pname);
                    build_game_confirm_dialog(&game_restart_dialog,
                                              &game_restart_ready,
                                              "RESTART MATCH?", body,
                                              "ACCEPT", "DECLINE");
                    if (game_restart_ready && ui_state) {
                        *ui_state = UI_STATE_GAME_RESTART;
                    }
                    war_audio_play_sfx(war, war_size, 0x1e7u);
                }
                continue;
            }
            if (size >= 8 && buffer[0] == MP_NET_PKT_RESTART_ACCEPT) {
                uint32_t rseq = coop_rd32(buffer + 4);

                if (session->sim.local_seat == 0 && mp_restart_state == 1 &&
                    rseq == mp_restart_req_seq) {
                    uint32_t new_seed = SDL_GetTicks() ^ 0x6a09e667u;
                    unsigned int sc = session->id;

                    if (new_seed == 0) {
                        new_seed = 0x12345678u;
                    }
                    mp_restart_handled_seq = rseq;
                    mp_restart_match_id++;
                    mp_restart_exec_seed = new_seed;
                    mp_restart_exec_sc = sc;
                    mp_send_restart_exec(net, 0u, new_seed, (uint16_t)sc,
                                         mp_restart_match_id);
                    restart_mp_session_synced(session, session_active,
                                              coop_active, gameplay, war,
                                              war_size, new_seed, sc, 0u,
                                              ui_state);
                    return;
                } else if (session->sim.local_seat == 0 &&
                           mp_restart_state == 0 && mp_restart_match_id > 0 &&
                           (mp_restart_freeze_sec > 0 ||
                            session->sim.tick < 600u) &&
                           rseq == mp_restart_handled_seq) {
                    mp_send_restart_exec(net, 0u, mp_restart_exec_seed,
                                         (uint16_t)mp_restart_exec_sc,
                                         mp_restart_match_id);
                }
                continue;
            }
            if (size >= 8 && buffer[0] == MP_NET_PKT_RESTART_DECLINE) {
                uint32_t rseq = coop_rd32(buffer + 4);

                if ((mp_restart_state == 1 && rseq == mp_restart_req_seq) ||
                    (mp_restart_state == 4 && rseq == mp_restart_handled_seq)) {
                    mp_restart_state = 3;
                    game_menu_race = (int)session->player_race;
                    build_game_confirm_dialog(&game_restart_dialog,
                                              &game_restart_ready,
                                              "RESTART DECLINED",
                                              "PARTNER DECLINED\nTHE RESTART",
                                              NULL, "OK");
                    if (game_restart_ready && ui_state) {
                        *ui_state = UI_STATE_GAME_RESTART;
                    }
                } else if (mp_restart_state == 2) {
                    mp_restart_handled_seq = rseq;
                    mp_restart_state = 0;
                    if (ui_state && *ui_state == UI_STATE_GAME_RESTART) {
                        *ui_state = UI_STATE_MAIN;
                    }
                }
                continue;
            }
            if (size >= 14 && buffer[0] == MP_NET_PKT_RESTART_EXEC) {
                uint32_t seed = coop_rd32(buffer + 4);
                unsigned int sc = coop_rd16(buffer + 8);
                uint32_t mid = coop_rd32(buffer + 10);

                if (session->sim.local_seat != 0 && mid > 0 &&
                    mid != mp_restart_match_id) {
                    mp_restart_match_id = mid;
                    restart_mp_session_synced(session, session_active,
                                              coop_active, gameplay, war,
                                              war_size, seed, sc,
                                              session->sim.local_seat,
                                              ui_state);
                    return;
                }
                continue;
            }
            if (size >= 4 && buffer[0] == MP_NET_PKT_RESTART_SYNC) {
                if (session->sim.local_seat != 0 && session->sim.paused) {
                    mp_restart_freeze_sec = (int)buffer[2];
                    gameplay->restart_countdown_sec = mp_restart_freeze_sec;
                }
                continue;
            }
            if (size >= 12 && buffer[0] == MP_NET_PKT_PING) {
                uint8_t pseat = buffer[1] & 3u;
                int16_t ptx = (int16_t)coop_rd16(buffer + 4);
                int16_t pty = (int16_t)coop_rd16(buffer + 6);
                uint32_t pseq = coop_rd32(buffer + 8);

                if (pseat != (session->sim.local_seat & 3u) &&
                    pseq > mp_peer_ping_seq) {
                    int allowed = session->sim.coop_mode
                                      ? 1
                                      : (session->sim.lan_mode &&
                                         war_sim_are_allies(&session->sim,
                                                            session->fog_owner,
                                                            pseat));

                    mp_peer_ping_seq = pseq;
                    if (allowed && gameplay) {
                        war_gameplay_add_ping(gameplay, pseat, ptx, pty);
                    }
                }
                continue;
            }
            if (size >= 4 && buffer[0] == COOP_NET_PKT_BYE) {
                fprintf(stderr, "co-op peer disconnected\n");
                session->packets.lockstep_enabled = 0;
                break;
            }
            if (size < 3 || size > WAR_PACKET_MAX_SIZE) {
                continue;
            }
            war_packet_ingest_net(&session->packets, buffer, size);
        }
        if (mp_restart_freeze_sec > 0 && session->sim.tick == 0 &&
            session->packets.peer_tick > session->packets.current_tick) {
            session->packets.peer_seen_count = 0;
            session->packets.peer_tick = 0;
            session->packets.peer_hash_tick = 0;
            session->packets.peer_hash = 0;
        }
        if (session->packets.peer_seen_count > 0 &&
            session->packets.peer_hash_tick == session->sim.tick &&
            session->packets.peer_hash != 0 &&
            session->packets.peer_hash != sim_hash &&
            session->sim.tick != coop_last_sync_log_tick) {
            coop_last_sync_log_tick = session->sim.tick;
            fprintf(stderr,
                    "co-op sync check: tick=%u local=%08x peer=%08x\n",
                    session->sim.tick, sim_hash, session->packets.peer_hash);
        }
        return;
    }
    {
        WarPacket packet;
        int pending = session->packets.count;

        for (i = 0; i < pending; i++) {
            if (!war_packet_take(&session->packets, &packet)) {
                break;
            }
            war_net_send(net, packet.data, packet.size);
            if (net->mode == WAR_NET_MODE_HOST) {
                war_packet_enqueue_raw(&session->packets, packet.data,
                                       packet.size);
            }
        }
        while (war_net_recv(net, buffer, sizeof(buffer), &size)) {
            if (size < 3 || size > WAR_PACKET_MAX_SIZE) {
                continue;
            }
            war_packet_enqueue_raw(&session->packets, buffer, size);
            if (net->mode == WAR_NET_MODE_HOST) {
                war_net_send(net, buffer, size);
            }
        }
    }
}

static void pump_coop_lobby(WarSession *session, int *session_active,
                            int *coop_active, WarGameplay *gameplay,
                            WarNet *net, int *net_ready, WarDialog *lobby,
                            int *lobby_ready, UiState *ui_state,
                            const unsigned char *war, size_t war_size)
{
    uint8_t buf[1024];
    char from_ip[64];
    unsigned int from_port = 0;
    size_t size = 0;
    Uint32 now = SDL_GetTicks();
    int changed = 0;

    if (coop_lobby_dirty) {
        coop_lobby_dirty = 0;
        changed = 1;
    }
    if (coop_disc_ready) {
        while (war_net_recv_from(&coop_disc_net, buf, sizeof(buf), &size,
                                 from_ip, sizeof(from_ip), &from_port)) {
            if (coop_hosting && size >= 2 && buf[0] == COOP_NET_PKT_PROBE) {
                uint8_t offer[8] = {
                    COOP_NET_PKT_OFFER, 1,
                    (uint8_t)(coop_race & 1u), (uint8_t)coop_mission,
                    0, 0, coop_difficulty, 0
                };
                coop_wr16(offer + 4, (uint16_t)coop_port_from_env());
                war_net_send_to(&coop_disc_net, offer, sizeof(offer), from_ip,
                                from_port);
            } else if (coop_role == COOP_ROLE_JOIN && size >= 8 &&
                       buf[0] == COOP_NET_PKT_OFFER) {
                unsigned int r = buf[2] & 1u;
                unsigned int m = buf[3];

                if (coop_lobby_state.scan_count == 0 ||
                    strcmp(from_ip, "127.0.0.1") == 0) {
                    snprintf(coop_join_ip, sizeof(coop_join_ip), "%s", from_ip);
                }
                snprintf(coop_scan_text, sizeof(coop_scan_text),
                         war_loc_get("ui.coop.found_fmt",
                                     "FOUND: %s %02u @ %s"),
                         r ? war_loc_get("hud.faction.orc", "ORC")
                           : war_loc_get("hud.faction.human", "HUMAN"),
                         m, coop_join_ip);
                {
                    char lbl[96];
                    uint16_t hport = coop_rd16(buf + 4);

                    snprintf(lbl, sizeof(lbl), "%s %02u @ %.18s",
                             r ? "ORC" : "HUM", m, from_ip);
                    war_mp_lobby_scan_add(&coop_lobby_state, from_ip,
                                          hport ? hport : (uint16_t)coop_port_from_env(),
                                          lbl, now);
                }
                changed = 1;
            }
        }
    }
    if (!net_ready || !*net_ready || !net || !net->ready) {
        if (changed) {
            build_coop_lobby_dialog(lobby, lobby_ready);
        }
        return;
    }
    if (coop_hosting) {
        while (war_net_recv_from(net, buf, sizeof(buf), &size, from_ip,
                                 sizeof(from_ip), &from_port)) {
            if (size >= 2 && buf[0] == COOP_NET_PKT_HELLO) {
                int was_connected = coop_peer_connected;

                war_net_set_peer(net, from_ip, from_port);
                coop_peer_connected = 1;
                if (size >= 24) {
                    char pname[16];

                    memcpy(pname, buf + 8, 16);
                    pname[15] = '\0';
                    war_mp_lobby_set_name(&coop_lobby_state, 1, pname);
                }
                coop_send_control_pkt(
                    net, *net_ready, COOP_NET_PKT_WELCOME,
                    (uint8_t)(coop_race & 1u), (uint8_t)coop_mission,
                    (uint16_t)coop_scenario_id(coop_race, coop_mission),
                    coop_seed, coop_difficulty, (uint8_t)option_speed,
                    coop_match_id);
                if (!was_connected) {
                    char msg[64];

                    coop_lobby_state.p2_ready = 0;
                    snprintf(coop_status_text, sizeof(coop_status_text),
                             "%s CONNECTED (%s)!",
                             coop_lobby_state.slot_names[1], from_ip);
                    snprintf(msg, sizeof(msg), "%s CONNECTED TO CO-OP",
                             coop_lobby_state.slot_names[1]);
                    war_mp_lobby_chat_push(&coop_lobby_state, 0, msg);
                    changed = 1;
                }
                if (net_mode_from_env() == WAR_NET_MODE_HOST &&
                    ui_state && *ui_state == UI_STATE_LOBBY) {
                    const char *seed_env = getenv("WAR_NATIVE_SEED");
                    unsigned int sc = coop_scenario_id(coop_race, coop_mission);

                    coop_seed = seed_env && *seed_env
                                    ? (uint32_t)strtoul(seed_env, NULL, 0)
                                    : (SDL_GetTicks() ^ 0x6a09e667u);
                    if (coop_seed == 0) {
                        coop_seed = 0x12345678u;
                    }
                    coop_match_id++;
                    for (int k = 0; k < 3; k++) {
                        coop_send_control_pkt(
                            net, *net_ready, COOP_NET_PKT_START,
                            (uint8_t)(coop_race & 1u), (uint8_t)coop_mission,
                            (uint16_t)sc, coop_seed, coop_difficulty,
                            (uint8_t)option_speed, coop_match_id);
                    }
                    start_coop_campaign_session(
                        session, session_active, coop_active, gameplay, war,
                        war_size, sc, 0, coop_seed, coop_difficulty, 1);
                    *ui_state = UI_STATE_MAIN;
                    return;
                }
            } else if (size >= 4 && buf[0] == COOP_NET_PKT_READY) {
                uint8_t nr = buf[2] ? 1u : 0u;

                if (coop_lobby_state.p2_ready != nr) {
                    char msg[64];

                    coop_lobby_state.p2_ready = nr;
                    snprintf(msg, sizeof(msg),
                             nr ? "%s IS READY" : "%s NOT READY",
                             coop_lobby_state.slot_names[1]);
                    war_mp_lobby_chat_push(&coop_lobby_state, 0, msg);
                    coop_send_control_pkt(
                        net, *net_ready, COOP_NET_PKT_WELCOME,
                        (uint8_t)(coop_race & 1u), (uint8_t)coop_mission,
                        (uint16_t)coop_scenario_id(coop_race, coop_mission),
                        coop_seed, coop_difficulty, (uint8_t)option_speed,
                        coop_match_id);
                    changed = 1;
                }
            } else if (size >= 3 && buf[0] == COOP_NET_PKT_CHAT) {
                size_t clen = buf[2];
                char cmsg[WAR_MP_CHAT_TEXT_MAX + 1];

                if (clen > WAR_MP_CHAT_TEXT_MAX) {
                    clen = WAR_MP_CHAT_TEXT_MAX;
                }
                if (size >= 3u + clen && clen > 0) {
                    memcpy(cmsg, buf + 3, clen);
                    cmsg[clen] = '\0';
                    war_mp_lobby_chat_push(&coop_lobby_state, 2, cmsg);
                    changed = 1;
                }
            } else if (size >= 2 && (buf[0] == MP_NET_PKT_LOAD_BEGIN ||
                                     buf[0] == MP_NET_PKT_LOAD_CHUNK ||
                                     buf[0] == MP_NET_PKT_LOAD_ACK ||
                                     buf[0] == MP_NET_PKT_LOAD_CANCEL)) {
                if (mp_xfer_handle_pkt(buf, size, session, session_active,
                                       coop_active, gameplay, net, war,
                                       war_size, ui_state)) {
                    return;
                }
            } else if (size >= 2 && buf[0] == COOP_NET_PKT_BYE) {
                coop_peer_connected = 0;
                coop_lobby_state.p2_ready = 0;
                coop_cancel_countdown(net, *net_ready, 0);
                if (!net->relay_active) {
                    net->peer_len = 0;
                }
                snprintf(coop_status_text, sizeof(coop_status_text),
                         war_loc_get("ui.coop.p2_left_fmt",
                                     "P2 LEFT - WAITING ON %s:%u"),
                         coop_local_ip, coop_port_from_env());
                war_mp_lobby_chat_push(&coop_lobby_state, 0, "P2 DISCONNECTED");
                changed = 1;
            }
        }
        {
            int all_rdy = (coop_peer_connected && coop_lobby_state.p1_ready &&
                           coop_lobby_state.p2_ready);

            if (all_rdy && !coop_countdown_active) {
                coop_countdown_active = 1;
                coop_countdown_sec = 10;
                coop_countdown_next_ms = now + 1000u;
                mp_send_sys_chat(net, *net_ready, &coop_lobby_state,
                                 COOP_NET_PKT_CHAT, "ALL READY! START IN 10s");
                changed = 1;
            } else if (!all_rdy && coop_countdown_active) {
                coop_cancel_countdown(net, *net_ready, 1);
                changed = 1;
            } else if (coop_countdown_active && now >= coop_countdown_next_ms) {
                coop_countdown_sec--;
                coop_countdown_next_ms = now + 1000u;
                if (coop_countdown_sec > 0) {
                    mp_send_sys_chat(net, *net_ready, &coop_lobby_state,
                                     COOP_NET_PKT_CHAT, "STARTING IN %ds...",
                                     coop_countdown_sec);
                    changed = 1;
                } else {
                    coop_launch_match(session, session_active, coop_active,
                                      gameplay, net, *net_ready, ui_state, war,
                                      war_size);
                    return;
                }
            }
        }
    } else if (coop_joining) {
        if (!coop_peer_connected && now - coop_last_beacon_ms >= 250u) {
            uint8_t hello[24];

            memset(hello, 0, sizeof(hello));
            hello[0] = COOP_NET_PKT_HELLO;
            hello[1] = 1;
            hello[2] = 1;
            snprintf((char *)(hello + 8), 16, "%s", option_player_name);
            coop_last_beacon_ms = now;
            war_net_send(net, hello, sizeof(hello));
        }
        if (!coop_peer_connected && !coop_join_timeout_shown &&
            now - coop_join_start_ms >= 3000u) {
            coop_join_timeout_shown = 1;
            snprintf(coop_status_text, sizeof(coop_status_text),
                     "NO REPLY FROM %s:%u (CHECK HOST)",
                     coop_join_ip, coop_port_from_env());
            changed = 1;
        }
        while (war_net_recv_from(net, buf, sizeof(buf), &size, from_ip,
                                 sizeof(from_ip), &from_port)) {
            if (size >= 16 && buf[0] == COOP_NET_PKT_WELCOME) {
                int was_connected = coop_peer_connected;

                coop_peer_connected = 1;
                coop_race = buf[2] & 1u;
                coop_mission = buf[3] ? buf[3] : 1u;
                coop_difficulty = buf[10];
                mp_match_difficulty = (int)coop_difficulty;
                if (buf[11] >= SPEED_MIN && buf[11] <= SPEED_MAX) {
                    mp_match_speed = (int)buf[11];
                }
                if (size >= 18) {
                    mp_match_pop_limit = (int)coop_rd16(buf + 16);
                }
                if (size >= 20) {
                    mp_match_gameplay_new = clamp_gameplay_mode((int)buf[18]);
                }
                coop_difficulty = (uint8_t)clamp_difficulty_for_mode(
                    (int)coop_difficulty, effective_gameplay_new());
                mp_match_difficulty = (int)coop_difficulty;
                if (size >= 21) {
                    coop_lobby_state.p1_ready = buf[19] ? 1u : 0u;
                    coop_lobby_state.p2_ready = buf[20] ? 1u : 0u;
                }
                if (size >= 38) {
                    char pname[16];

                    memcpy(pname, buf + 22, 16);
                    pname[15] = '\0';
                    war_mp_lobby_set_name(&coop_lobby_state, 0, pname);
                }
                if (size >= 59) {
                    int ri;

                    for (ri = 0; ri < WAR_COOP_ROLE_COUNT; ri++) {
                        uint8_t v = buf[54 + ri];

                        coop_unit_roles[ri] =
                            v > WAR_COOP_PERM_P2 ? WAR_COOP_PERM_BOTH : v;
                    }
                    if (ui_state && *ui_state == UI_STATE_COOP_ROLES) {
                        rebuild_coop_roles_dialog();
                    }
                }
                war_mp_lobby_set_name(&coop_lobby_state, 1, option_player_name);
                if (!was_connected) {
                    war_mp_lobby_chat_push(&coop_lobby_state, 0,
                                           "CONNECTED TO HOST");
                }
                snprintf(coop_status_text, sizeof(coop_status_text),
                         war_loc_get("ui.coop.connected_wait_fmt",
                                     "CONNECTED: %s %02u - WAITING FOR HOST"),
                         coop_race ? war_loc_get("hud.faction.orc", "ORC")
                                   : war_loc_get("hud.faction.human", "HUMAN"),
                         coop_mission);
                changed = 1;
            } else if (size >= 3 && buf[0] == COOP_NET_PKT_CHAT) {
                size_t clen = buf[2];
                char cmsg[WAR_MP_CHAT_TEXT_MAX + 1];

                if (clen > WAR_MP_CHAT_TEXT_MAX) {
                    clen = WAR_MP_CHAT_TEXT_MAX;
                }
                if (size >= 3u + clen && clen > 0) {
                    uint8_t s = buf[1] == 0 ? 0u : 1u;

                    memcpy(cmsg, buf + 3, clen);
                    cmsg[clen] = '\0';
                    war_mp_lobby_chat_push(&coop_lobby_state, s, cmsg);
                    changed = 1;
                }
            } else if (size >= 16 && buf[0] == COOP_NET_PKT_START) {
                uint32_t mid = coop_rd32(buf + 12);

                if (mid > coop_client_match_id) {
                    unsigned int sc = coop_rd16(buf + 4);
                    uint32_t seed = coop_rd32(buf + 6);
                    uint8_t diff = buf[10];
                    int spd = buf[11];

                    coop_client_match_id = mid;
                    coop_peer_connected = 1;
                    coop_race = buf[2] & 1u;
                    coop_mission = buf[3] ? buf[3] : 1u;
                    coop_difficulty = diff;
                    mp_match_difficulty = (int)diff;
                    if (spd >= SPEED_MIN && spd <= SPEED_MAX) {
                        mp_match_speed = spd;
                    }
                    if (size >= 18) {
                        mp_match_pop_limit = (int)coop_rd16(buf + 16);
                    }
                    if (size >= 20) {
                        mp_match_gameplay_new = clamp_gameplay_mode((int)buf[18]);
                    }
                    coop_difficulty = (uint8_t)clamp_difficulty_for_mode(
                        (int)coop_difficulty, effective_gameplay_new());
                    mp_match_difficulty = (int)coop_difficulty;
                    if (size >= 54) {
                        char pname[16];

                        memcpy(pname, buf + 22, 16);
                        pname[15] = '\0';
                        war_mp_lobby_set_name(&coop_lobby_state, 0, pname);
                        memcpy(pname, buf + 38, 16);
                        pname[15] = '\0';
                        war_mp_lobby_set_name(&coop_lobby_state, 1, pname);
                    }
                    if (size >= 59) {
                        int ri;

                        for (ri = 0; ri < WAR_COOP_ROLE_COUNT; ri++) {
                            uint8_t v = buf[54 + ri];

                            coop_unit_roles[ri] =
                                v > WAR_COOP_PERM_P2 ? WAR_COOP_PERM_BOTH : v;
                        }
                    }
                    if (net_mode_from_env() == WAR_NET_MODE_NONE &&
                        host_data_dir &&
                        start_campaign_briefing(host_data_dir, war, war_size,
                                                sc)) {
                        coop_briefing_pending = 1;
                        coop_obj_scenario = sc;
                        coop_obj_seed = seed;
                        coop_obj_diff = diff;
                        coop_obj_seat = 1u;
                        coop_obj_ready_self = 0u;
                        coop_obj_ready_peer = 0u;
                        coop_obj_go_sent = 0;
                        coop_obj_last_tx_ms = 0;
                        if (ui_state) {
                            *ui_state = UI_STATE_MAIN;
                        }
                        return;
                    }
                    coop_briefing_pending = 0;
                    start_coop_campaign_session(
                        session, session_active, coop_active, gameplay, war,
                        war_size, sc, 1, seed, diff, 1);
                    if (ui_state) {
                        *ui_state = UI_STATE_MAIN;
                    }
                    return;
                }
            } else if (size >= 2 && (buf[0] == MP_NET_PKT_LOAD_BEGIN ||
                                     buf[0] == MP_NET_PKT_LOAD_CHUNK ||
                                     buf[0] == MP_NET_PKT_LOAD_ACK ||
                                     buf[0] == MP_NET_PKT_LOAD_CANCEL)) {
                if (mp_xfer_handle_pkt(buf, size, session, session_active,
                                       coop_active, gameplay, net, war,
                                       war_size, ui_state)) {
                    return;
                }
            } else if (size >= 2 && buf[0] == COOP_NET_PKT_BYE) {
                coop_peer_connected = 0;
                coop_joining = 0;
                coop_lobby_state.p1_ready = 0;
                coop_lobby_state.p2_ready = 0;
                snprintf(coop_status_text, sizeof(coop_status_text),
                         "HOST CLOSED LOBBY");
                war_mp_lobby_chat_push(&coop_lobby_state, 0,
                                       "HOST CLOSED LOBBY");
                changed = 1;
            }
        }
    }
    if (mp_xfer.active && net && net->ready) {
        mp_xfer_tick(net);
    }
    if (net && net->ready && net->relay_active &&
        now - online_last_keepalive_ms >= ONLINE_KEEPALIVE_MS) {
        char mname[32];

        online_last_keepalive_ms = now;
        snprintf(mname, sizeof(mname), "%02u %s", coop_mission,
                 campaign_mission_name(coop_race, coop_mission));
        war_net_relay_send_keepalive(net, online_state.host_public,
                                     WAR_RLY_MODE_COOP, mname);
    }
    if (changed) {
        build_coop_lobby_dialog(lobby, lobby_ready);
    }
}

static const char *save_dir(void)
{
    static char resolved[1024];
    const char *dir = getenv("WAR_NATIVE_SAVE_DIR");
    char *base;

    if (dir && *dir) {
        return dir;
    }
    if (resolved[0]) {
        return resolved;
    }
    base = SDL_GetBasePath();
    if (base) {
        if (is_standalone_layout(base)) {
            snprintf(resolved, sizeof(resolved), "%ssaves", base);
        } else {
            snprintf(resolved, sizeof(resolved),
                     "%s..\\..\\..\\..\\local\\test-install\\saves", base);
        }
        SDL_free(base);
        return resolved;
    }
    if (path_file_exists("DATA\\DATA.WAR")) {
        return "saves";
    }
    return "..\\..\\..\\local\\test-install\\saves";
}

static void format_save_slot_name(const WarSession *s, char *out, size_t cap)
{
    if (!out || cap == 0) {
        return;
    }
    if (!s) {
        snprintf(out, cap, "Saved Game");
        return;
    }
    if (s->sim.lan_mode) {
        char mname[32];
        const WarLanConfig *mcfg =
            lan_session_active ? &lan_config : &last_custom_lan_config;

        custom_map_entry_name(mcfg->map_group, mcfg->map_index, mname,
                              sizeof(mname));
        snprintf(out, cap, lan_session_active ? "LAN %.27s" : "CUSTOM %.24s",
                 mname);
    } else if (s->sim.coop_mode) {
        if (s->id >= HUMAN_CAMPAIGN_ID && s->id <= CAMPAIGN_LAST_ORC) {
            unsigned int m = (s->id - HUMAN_CAMPAIGN_ID) / 2u + 1u;
            unsigned int r = (s->id - HUMAN_CAMPAIGN_ID) & 1u;

            snprintf(out, cap, "COOP %s %02u", r ? "ORC" : "HUM", m);
        } else {
            snprintf(out, cap, "COOP %04X", s->id);
        }
    } else if (s->custom_game) {
        snprintf(out, cap, "CUSTOM %s", s->player_race ? "ORC" : "HUM");
    } else if (s->id >= HUMAN_CAMPAIGN_ID && s->id <= CAMPAIGN_LAST_ORC) {
        unsigned int m = (s->id - HUMAN_CAMPAIGN_ID) / 2u + 1u;
        unsigned int r = (s->id - HUMAN_CAMPAIGN_ID) & 1u;

        snprintf(out, cap, "%s %02u %s", r ? "ORC" : "HUM", m,
                 campaign_mission_name(r, m));
    } else {
        snprintf(out, cap, "GAME %04X", s->id);
    }
}

static void sync_campaign_state_from_session(const WarSession *s)
{
    if (!s || s->custom_game || s->sim.lan_mode || s->sim.coop_mode ||
        s->id < HUMAN_CAMPAIGN_ID || s->id > CAMPAIGN_LAST_ORC) {
        campaign_state.active = 0;
        campaign_state.complete = 0;
        campaign_state.pending = 0;
        campaign_state.pending_frame = 0;
        return;
    }
    campaign_state.active = 1;
    campaign_state.complete = 0;
    campaign_state.pending = 0;
    campaign_state.race = (s->id - HUMAN_CAMPAIGN_ID) & 1u;
    campaign_state.scenario = s->id;
    campaign_state.last_scenario = campaign_state.race ? CAMPAIGN_LAST_ORC
                                                       : CAMPAIGN_LAST_HUMAN;
    campaign_state.next_scenario =
        (s->id + 2u <= campaign_state.last_scenario) ? (s->id + 2u) : 0u;
    campaign_state.pending_frame = 0;
}

static uint32_t mp_xfer_fnv32(const uint8_t *p, size_t n)
{
    uint32_t h = 2166136261u;
    size_t i;

    for (i = 0; i < n; i++) {
        h ^= p[i];
        h *= 16777619u;
    }
    return h;
}

static void mp_xfer_send_begin(WarNet *net)
{
    uint8_t pkt[12];

    if (!net || !net->ready || net->peer_len == 0) {
        return;
    }
    pkt[0] = MP_NET_PKT_LOAD_BEGIN;
    pkt[1] = mp_xfer.transfer_id;
    coop_wr32(pkt + 2, mp_xfer.total_size);
    coop_wr32(pkt + 6, mp_xfer.checksum);
    coop_wr16(pkt + 10, mp_xfer.total_chunks);
    war_net_send(net, pkt, sizeof(pkt));
}

static void mp_xfer_send_chunk(WarNet *net, uint16_t idx)
{
    uint8_t pkt[6 + MP_LOAD_CHUNK_BYTES];
    size_t off = (size_t)idx * MP_LOAD_CHUNK_BYTES;
    size_t len;

    if (!net || !net->ready || net->peer_len == 0 ||
        idx >= mp_xfer.total_chunks || off >= mp_xfer.total_size) {
        return;
    }
    len = mp_xfer.total_size - off;
    if (len > MP_LOAD_CHUNK_BYTES) {
        len = MP_LOAD_CHUNK_BYTES;
    }
    pkt[0] = MP_NET_PKT_LOAD_CHUNK;
    pkt[1] = mp_xfer.transfer_id;
    coop_wr16(pkt + 2, idx);
    coop_wr16(pkt + 4, (uint16_t)len);
    memcpy(pkt + 6, mp_xfer.buf + off, len);
    war_net_send(net, pkt, 6 + len);
}

static void mp_xfer_send_ack(WarNet *net, uint8_t tid, uint16_t next_chunk,
                             uint8_t done)
{
    uint8_t pkt[5];

    if (!net || !net->ready || net->peer_len == 0) {
        return;
    }
    pkt[0] = MP_NET_PKT_LOAD_ACK;
    pkt[1] = tid;
    coop_wr16(pkt + 2, next_chunk);
    pkt[4] = done;
    war_net_send(net, pkt, sizeof(pkt));
}

static void mp_xfer_cancel(WarNet *net)
{
    if (mp_xfer.active && net && net->ready && net->peer_len > 0) {
        uint8_t pkt[2] = {MP_NET_PKT_LOAD_CANCEL, mp_xfer.transfer_id};

        war_net_send(net, pkt, sizeof(pkt));
    }
    memset(&mp_xfer, 0, sizeof(mp_xfer));
}

static int apply_mp_loaded_blob(const uint8_t *blob, size_t blob_size,
                                WarSession *session, int *session_active,
                                int *coop_active, WarGameplay *gameplay,
                                WarNet *net, const unsigned char *war,
                                size_t war_size, UiState *ui_state)
{
    uint8_t my_seat = (net && net->mode == WAR_NET_MODE_CLIENT) ? 1u : 0u;
    uint8_t saved_seat;
    int i;

    free_end_screen();
    war_audio_stop_voices();
    war_session_shutdown(session);
    reset_sim_clock();
    if (!war_save_deserialize(session, war, war_size, blob, blob_size)) {
        *session_active = 0;
        *coop_active = 0;
        return 0;
    }
    saved_seat = session->sim.local_seat;
    if (!session->sim.lan_mode && !session->sim.coop_mode) {
        if (lan_session_active ||
            (ui_state && (*ui_state == UI_STATE_LAN_GAME ||
                          game_load_return_state == UI_STATE_LAN_GAME))) {
            session->sim.lan_mode = 1;
            session->sim.team[0] = 0;
            session->sim.team[1] = 0;
            session->lan_races[0] = session->player_race;
            session->lan_races[1] = session->player_race;
            session->lan_active[0] = 1;
            session->lan_active[1] = 1;
        } else {
            session->sim.coop_mode = 1;
        }
    }
    session->sim.local_seat = my_seat;
    session->sim.selected_count = 0;
    for (i = 0; i < session->sim.count; i++) {
        session->sim.units[i].selected = 0;
        session->sim.units[i].coop_selected_mask = 0;
    }
    if (session->sim.lan_mode) {
        uint8_t my_race = session->lan_races[my_seat] & 1u;
        int mixed = 0;
        uint8_t other_race;
        int s;

        session->fog_owner = my_seat;
        session->mission.local_owner = my_seat;
        for (s = 0; s < 4; s++) {
            if (session->lan_active[s] &&
                (session->lan_races[s] & 1u) != my_race) {
                mixed = 1;
                break;
            }
        }
        other_race = mixed ? (uint8_t)(my_race ^ 1u) : my_race;
        war_session_apply_races(session, my_race, other_race);
        if (my_seat != saved_seat) {
            for (i = 0; i < session->sim.count; i++) {
                const WarSimUnit *u = &session->sim.units[i];

                if (u->active && u->owner == my_seat &&
                    (u->type == 0x28 || u->type == 0x29)) {
                    war_session_center_on_tile(session, u->tx, u->ty);
                    break;
                }
            }
            if (i == session->sim.count) {
                for (i = 0; i < session->sim.count; i++) {
                    const WarSimUnit *u = &session->sim.units[i];

                    if (u->active && u->owner == my_seat) {
                        war_session_center_on_tile(session, u->tx, u->ty);
                        break;
                    }
                }
            }
        }
    } else {
        session->fog_owner = 0;
        session->mission.local_owner = 0;
    }
    war_fog_rebuild(&session->fog, &session->sim, session->fog_owner,
                    session->sim.lan_mode ? 1 : 0);
    war_packet_enable_lockstep(&session->packets, my_seat);
    war_packet_set_epoch(&session->packets,
                         (uint8_t)((mp_xfer.transfer_id % 63u) + 1u));
    session->packets.current_tick = session->sim.tick;
    mp_restart_state = 0;
    mp_restart_req_seq = 0;
    mp_restart_handled_seq = 0;
    mp_restart_match_id = 0;
    mp_restart_freeze_sec = 0;
    *session_active = 1;
    *coop_active = 1;
    coop_campaign_session = session->sim.coop_mode ? 1 : 0;
    lan_session_active = session->sim.lan_mode ? 1 : 0;
    campaign_state.active = 0;
    campaign_state.complete = 0;
    campaign_state.pending = 0;
    last_mission_result = WAR_MISSION_NONE;
    save_status_notice[0] = '\0';
    war_audio_play_music(war, war_size, 0x11u + (session->id % 6u), 1);
    mp_match_gameplay_new = (int)session->sim.gameplay_new;
    war_gameplay_enter(gameplay, session, option_controls_new);
    war_gameplay_set_gameplay_mode(gameplay, (int)session->sim.gameplay_new);
    war_gameplay_set_graphics_mode(gameplay, option_graphics_new);
    war_gameplay_set_scroll_speed(gameplay, option_scroll_speed);
    war_gameplay_set_key_scroll_speed(gameplay, option_key_scroll_speed);
    war_gameplay_set_building_keys(gameplay, option_building_keys);
    if (ui_state) {
        *ui_state = UI_STATE_MAIN;
    }
    fprintf(stderr, "mp save loaded: seat=%u scenario=%04x tick=%u lan=%u coop=%u\n",
            (unsigned)my_seat, session->id, session->sim.tick,
            (unsigned)session->sim.lan_mode,
            (unsigned)session->sim.coop_mode);
    return 1;
}

static int mp_xfer_begin_slot(const char *path, const unsigned char *war,
                              size_t war_size, WarNet *net)
{
    size_t blob_size = 0;
    uint8_t next_id;
    Uint32 now;

    if (!net || !net->ready || net->peer_len == 0) {
        return 0;
    }
    mp_xfer_next_tid++;
    if (mp_xfer_next_tid == 0) {
        mp_xfer_next_tid = 1u;
    }
    next_id = mp_xfer_next_tid;
    memset(&mp_xfer, 0, sizeof(mp_xfer));
    if (!war_slot_export_blob(path, war, war_size, mp_xfer.buf,
                              sizeof(mp_xfer.buf), &blob_size) ||
        blob_size == 0 || blob_size > MP_LOAD_MAX_BLOB) {
        return 0;
    }
    now = SDL_GetTicks();
    mp_xfer.active = 1;
    mp_xfer.sending = 1;
    mp_xfer.transfer_id = next_id;
    mp_xfer.total_size = (uint32_t)blob_size;
    mp_xfer.checksum = mp_xfer_fnv32(mp_xfer.buf, blob_size);
    mp_xfer.total_chunks =
        (uint16_t)((blob_size + MP_LOAD_CHUNK_BYTES - 1u) / MP_LOAD_CHUNK_BYTES);
    mp_xfer.next_chunk = 0;
    mp_xfer.last_send_ms = now;
    mp_xfer.last_progress_ms = now;
    mp_xfer_send_begin(net);
    fprintf(stderr, "mp save transfer begin: id=%u size=%u chunks=%u\n",
            (unsigned)mp_xfer.transfer_id, mp_xfer.total_size,
            (unsigned)mp_xfer.total_chunks);
    return 1;
}

static int mp_xfer_handle_pkt(const uint8_t *pkt, size_t size, WarSession *session,
                              int *session_active, int *coop_active,
                              WarGameplay *gameplay, WarNet *net,
                              const unsigned char *war, size_t war_size,
                              UiState *ui_state)
{
    if (!pkt || size < 2 || !net || !net->ready) {
        return 0;
    }
    if (pkt[0] == MP_NET_PKT_LOAD_CANCEL) {
        if (mp_xfer.active && mp_xfer.transfer_id == pkt[1]) {
            uint8_t prev_done = mp_xfer.last_done_id;

            memset(&mp_xfer, 0, sizeof(mp_xfer));
            mp_xfer.last_done_id = prev_done;
        }
        return 0;
    }
    if (pkt[0] == MP_NET_PKT_LOAD_BEGIN && size >= 12) {
        uint8_t tid = pkt[1];
        uint32_t tsize = coop_rd32(pkt + 2);
        uint32_t csum = coop_rd32(pkt + 6);
        uint16_t tchunks = coop_rd16(pkt + 10);

        if (tid == 0 || tsize == 0 || tsize > MP_LOAD_MAX_BLOB || tchunks == 0) {
            return 0;
        }
        if (tid == mp_xfer.last_done_id) {
            mp_xfer_send_ack(net, tid, tchunks, 1);
            return 0;
        }
        if (!mp_xfer.active || mp_xfer.sending || mp_xfer.transfer_id != tid) {
            uint8_t prev_done = mp_xfer.last_done_id;

            memset(&mp_xfer, 0, sizeof(mp_xfer));
            mp_xfer.active = 1;
            mp_xfer.sending = 0;
            mp_xfer.transfer_id = tid;
            mp_xfer.last_done_id = prev_done;
            mp_xfer.total_size = tsize;
            mp_xfer.checksum = csum;
            mp_xfer.total_chunks = tchunks;
            mp_xfer.next_chunk = 0;
        }
        mp_xfer.last_progress_ms = SDL_GetTicks();
        mp_xfer_send_ack(net, tid, mp_xfer.next_chunk, 0);
        return 0;
    }
    if (pkt[0] == MP_NET_PKT_LOAD_CHUNK && size >= 6) {
        uint8_t tid = pkt[1];
        uint16_t idx = coop_rd16(pkt + 2);
        uint16_t clen = coop_rd16(pkt + 4);

        if (tid == mp_xfer.last_done_id) {
            mp_xfer_send_ack(net, tid, 0, 1);
            return 0;
        }
        if (!mp_xfer.active || mp_xfer.sending || mp_xfer.transfer_id != tid) {
            return 0;
        }
        if (idx == mp_xfer.next_chunk && clen > 0 && size >= (size_t)(6 + clen)) {
            size_t off = (size_t)idx * MP_LOAD_CHUNK_BYTES;

            if (off + clen <= mp_xfer.total_size) {
                memcpy(mp_xfer.buf + off, pkt + 6, clen);
                mp_xfer.next_chunk++;
                mp_xfer.last_progress_ms = SDL_GetTicks();
            }
        }
        if (mp_xfer.next_chunk >= mp_xfer.total_chunks) {
            uint32_t got = mp_xfer_fnv32(mp_xfer.buf, mp_xfer.total_size);

            if (got == mp_xfer.checksum) {
                int k;
                uint8_t done_tid = mp_xfer.transfer_id;

                for (k = 0; k < 3; k++) {
                    mp_xfer_send_ack(net, done_tid, mp_xfer.total_chunks, 1);
                }
                apply_mp_loaded_blob(mp_xfer.buf, mp_xfer.total_size, session,
                                     session_active, coop_active, gameplay, net,
                                     war, war_size, ui_state);
                memset(&mp_xfer, 0, sizeof(mp_xfer));
                mp_xfer.last_done_id = done_tid;
                return 1;
            }
            memset(&mp_xfer, 0, sizeof(mp_xfer));
            return 0;
        }
        mp_xfer_send_ack(net, tid, mp_xfer.next_chunk, 0);
        return 0;
    }
    if (pkt[0] == MP_NET_PKT_LOAD_ACK && size >= 5) {
        uint8_t tid = pkt[1];
        uint16_t req = coop_rd16(pkt + 2);
        uint8_t done = pkt[4];

        if (!mp_xfer.active || !mp_xfer.sending || mp_xfer.transfer_id != tid) {
            return 0;
        }
        if (done) {
            uint8_t done_tid = mp_xfer.transfer_id;

            apply_mp_loaded_blob(mp_xfer.buf, mp_xfer.total_size, session,
                                 session_active, coop_active, gameplay, net,
                                 war, war_size, ui_state);
            memset(&mp_xfer, 0, sizeof(mp_xfer));
            mp_xfer.last_done_id = done_tid;
            return 1;
        }
        if (req < mp_xfer.total_chunks) {
            mp_xfer.next_chunk = req;
            mp_xfer.last_send_ms = SDL_GetTicks();
            mp_xfer.last_progress_ms = mp_xfer.last_send_ms;
            mp_xfer_send_chunk(net, req);
        }
        return 0;
    }
    return 0;
}

static int mp_xfer_tick(WarNet *net)
{
    Uint32 now = SDL_GetTicks();

    if (!mp_xfer.active || !net || !net->ready) {
        return 0;
    }
    if (now - mp_xfer.last_progress_ms >= MP_LOAD_TIMEOUT_MS) {
        int was_sending = mp_xfer.sending;
        uint8_t prev_done = mp_xfer.last_done_id;

        if (was_sending && net->peer_len > 0) {
            uint8_t pkt[2] = {MP_NET_PKT_LOAD_CANCEL, mp_xfer.transfer_id};

            war_net_send(net, pkt, sizeof(pkt));
        }
        memset(&mp_xfer, 0, sizeof(mp_xfer));
        mp_xfer.last_done_id = prev_done;
        fprintf(stderr, "mp save transfer timed out (sending=%d)\n",
                was_sending);
        return was_sending ? 1 : 0;
    }
    if (!mp_xfer.sending) {
        return 0;
    }
    if (now - mp_xfer.last_send_ms >= 80u) {
        mp_xfer.last_send_ms = now;
        if (mp_xfer.next_chunk == 0) {
            mp_xfer_send_begin(net);
        } else {
            mp_xfer_send_chunk(net, mp_xfer.next_chunk);
        }
    }
    return 0;
}

static void pump_mp_transfer_non_gameplay(WarSession *session, int *session_active,
                                         int *coop_active, WarGameplay *gameplay,
                                         WarNet *net, const unsigned char *war,
                                         size_t war_size, UiState *ui_state)
{
    uint8_t buffer[1024];
    size_t size = 0;

    if (!net || !net->ready) {
        return;
    }
    if (net->relay_active) {
        Uint32 now = SDL_GetTicks();

        if (now - online_last_keepalive_ms >= ONLINE_KEEPALIVE_MS) {
            online_last_keepalive_ms = now;
            war_net_relay_send_keepalive(
                net, online_state.host_public,
                (lan_hosting || lan_joining || lan_session_active)
                    ? WAR_RLY_MODE_SKIRMISH
                    : WAR_RLY_MODE_COOP,
                end_screen.active ? "END SCREEN" : "IN LOBBY");
        }
    }
    if (mp_xfer_tick(net) && ui_state && *ui_state == UI_STATE_GAME_LOAD) {
        int in_game_dlg = session_active && *session_active &&
                          game_load_return_state == UI_STATE_GAME_MENU;

        snprintf(save_status_notice, sizeof(save_status_notice),
                 "SYNC TIMED OUT");
        build_slot_dialog(&game_load_dialog, &game_load_ready, 0, in_game_dlg,
                          save_status_notice);
    }
    while (war_net_recv(net, buffer, sizeof(buffer), &size)) {
        if (size >= 2 && (buffer[0] == MP_NET_PKT_LOAD_BEGIN ||
                          buffer[0] == MP_NET_PKT_LOAD_CHUNK ||
                          buffer[0] == MP_NET_PKT_LOAD_ACK ||
                          buffer[0] == MP_NET_PKT_LOAD_CANCEL)) {
            if (mp_xfer_handle_pkt(buffer, size, session, session_active,
                                   coop_active, gameplay, net, war, war_size,
                                   ui_state)) {
                return;
            }
        } else if (net->mode == WAR_NET_MODE_CLIENT && size >= 16 &&
                   buffer[0] == COOP_NET_PKT_WELCOME) {
            coop_peer_connected = 1;
            if (!end_screen.active) {
                coop_race = buffer[2] & 1u;
                coop_mission = buffer[3] ? buffer[3] : 1u;
                coop_difficulty = buffer[10];
            }
            if (size >= 21) {
                coop_lobby_state.p1_ready = buffer[19] ? 1u : 0u;
                coop_lobby_state.p2_ready = buffer[20] ? 1u : 0u;
            }
            snprintf(coop_status_text, sizeof(coop_status_text),
                     war_loc_get("ui.coop.connected_wait_fmt",
                                 "CONNECTED: %s %02u - WAITING FOR HOST"),
                     coop_race ? war_loc_get("hud.faction.orc", "ORC")
                               : war_loc_get("hud.faction.human", "HUMAN"),
                     coop_mission);
            coop_lobby_dirty = 1;
        } else if (net->mode == WAR_NET_MODE_HOST && size >= 4 &&
                   buffer[0] == COOP_NET_PKT_READY) {
            coop_peer_connected = 1;
            coop_lobby_state.p2_ready = buffer[2] ? 1u : 0u;
            coop_lobby_dirty = 1;
        } else if (net->mode == WAR_NET_MODE_CLIENT && size >= 16 &&
                   buffer[0] == COOP_NET_PKT_START) {
            uint32_t mid = coop_rd32(buffer + 12);

            if (mid > coop_client_match_id) {
                unsigned int sc = coop_rd16(buffer + 4);
                uint32_t seed = coop_rd32(buffer + 6);
                uint8_t diff = buffer[10];
                int spd = buffer[11];

                coop_client_match_id = mid;
                coop_peer_connected = 1;
                coop_race = buffer[2] & 1u;
                coop_mission = buffer[3] ? buffer[3] : 1u;
                coop_difficulty = diff;
                if (spd >= SPEED_MIN && spd <= SPEED_MAX) {
                    option_speed = spd;
                }
                if (size >= 18) {
                    option_pop_limit = (int)coop_rd16(buffer + 16);
                }
                if (size >= 20) {
                    mp_match_gameplay_new = clamp_gameplay_mode((int)buffer[18]);
                }
                free_end_screen();
                war_audio_stop_voices();
                war_session_shutdown(session);
                start_coop_campaign_session(session, session_active,
                                            coop_active, gameplay, war,
                                            war_size, sc, 1, seed, diff, 1);
                if (ui_state) {
                    *ui_state = UI_STATE_MAIN;
                }
                return;
            }
        } else if (net->mode == WAR_NET_MODE_CLIENT && size >= 40 &&
                   buffer[0] == LAN_NET_PKT_WELCOME) {
            uint8_t saved_r = lan_config.race[1];
            uint8_t saved_t = lan_config.team[1];
            uint8_t ack = buffer[29];
            uint8_t spd = 0;

            lan_peer_connected = 1;
            lan_host_ack_prefs_seq = ack;
            lan_unpack_config_pkt(buffer, size, &lan_config, &spd, NULL, NULL,
                                  NULL);
            if (spd >= SPEED_MIN && spd <= SPEED_MAX) {
                mp_match_speed = (int)spd;
            }
            if (size >= 42) {
                mp_match_pop_limit = (int)coop_rd16(buffer + 40);
            }
            if (size >= 43) {
                mp_match_gameplay_new = clamp_gameplay_mode((int)buffer[42]);
            }
            mp_match_difficulty = (int)lan_config.difficulty;
            if (lan_p2_prefs_seq != 0 && ack != lan_p2_prefs_seq) {
                lan_config.race[1] = saved_r;
                lan_config.team[1] = saved_t;
            }
            snprintf(lan_status_text, sizeof(lan_status_text),
                     "CONNECTED - WAITING FOR HOST");
            lan_lobby_dirty = 1;
        } else if (net->mode == WAR_NET_MODE_CLIENT && size >= 40 &&
                   buffer[0] == LAN_NET_PKT_START) {
            uint32_t mid = 0;
            uint16_t sc = 0;
            uint32_t seed = 0;
            uint8_t spd = 0;

            lan_unpack_config_pkt(buffer, size, &lan_config, &spd, &sc, &seed,
                                  &mid);
            if (mid > lan_client_match_id) {
                lan_client_match_id = mid;
                lan_peer_connected = 1;
                lan_config.seed = seed;
                if (spd >= SPEED_MIN && spd <= SPEED_MAX) {
                    mp_match_speed = (int)spd;
                }
                if (size >= 42) {
                    mp_match_pop_limit = (int)coop_rd16(buffer + 40);
                }
                if (size >= 43) {
                    mp_match_gameplay_new = clamp_gameplay_mode((int)buffer[42]);
                }
                mp_match_difficulty = (int)lan_config.difficulty;
                if (size >= 82) {
                    char pname[16];

                    memcpy(pname, buffer + 50, 16);
                    pname[15] = '\0';
                    war_mp_lobby_set_name(&lan_lobby_state, 0, pname);
                    memcpy(pname, buffer + 66, 16);
                    pname[15] = '\0';
                    war_mp_lobby_set_name(&lan_lobby_state, 1, pname);
                }
                free_end_screen();
                war_audio_stop_voices();
                war_session_shutdown(session);
                start_lan_game_session(session, session_active, coop_active,
                                       gameplay, war, war_size, sc, 1,
                                       &lan_config, 1);
                if (ui_state) {
                    *ui_state = UI_STATE_MAIN;
                }
                return;
            }
        } else if (size >= 2 && buffer[0] == COOP_NET_PKT_BYE) {
            memset(&mp_xfer, 0, sizeof(mp_xfer));
            if (session_active && *session_active) {
                session->packets.lockstep_enabled = 0;
            }
            if (coop_hosting || coop_joining) {
                coop_peer_connected = 0;
                if (coop_hosting) {
                    net->peer_len = 0;
                    snprintf(coop_status_text, sizeof(coop_status_text),
                             war_loc_get("ui.coop.p2_left_fmt",
                                         "P2 LEFT - WAITING ON %s:%u"),
                             coop_local_ip, coop_port_from_env());
                } else {
                    coop_joining = 0;
                    snprintf(coop_status_text, sizeof(coop_status_text),
                             "HOST CLOSED LOBBY");
                }
                coop_lobby_dirty = 1;
            }
            if (lan_hosting || lan_joining) {
                lan_peer_connected = 0;
                lan_host_ack_prefs_seq = 0;
                if (lan_hosting) {
                    net->peer_len = 0;
                    snprintf(lan_status_text, sizeof(lan_status_text),
                             "WAITING FOR P2");
                } else {
                    lan_joining = 0;
                    snprintf(lan_status_text, sizeof(lan_status_text),
                             "HOST CLOSED LOBBY");
                }
                lan_lobby_dirty = 1;
            }
            if (ui_state && *ui_state == UI_STATE_GAME_LOAD) {
                int in_game_dlg = session_active && *session_active &&
                                  game_load_return_state == UI_STATE_GAME_MENU;

                snprintf(save_status_notice, sizeof(save_status_notice),
                         "PEER DISCONNECTED");
                build_slot_dialog(&game_load_dialog, &game_load_ready, 0,
                                  in_game_dlg, save_status_notice);
            }
            break;
        }
    }
}

static void prepare_game_dialog(WarDialog *dialog);

static void build_slot_dialog(WarDialog *dialog, int *ready, int is_save,
                              int in_game, const char *notice)
{
    unsigned char *data;
    size_t used = 0;
    int i;

    if (!dialog) {
        return;
    }
    data = (unsigned char *)malloc(1536);
    if (!data) {
        if (ready) {
            *ready = 0;
        }
        return;
    }
    option_reset_dialog(dialog, data, 1536);
    if (in_game) {
        option_add_text(dialog, data, &used, 76, 6,
                        (notice && *notice)
                            ? war_loc_translate_en(notice)
                            : (is_save ? war_loc_get("ui.save.title_upper",
                                                     "SAVE GAME")
                                       : war_loc_get("ui.load.title_upper",
                                                     "LOAD GAME")));
        for (i = 0; i < WAR_SLOT_COUNT; i++) {
            char path[1024];
            char name[32];
            char label[48];
            int ok = war_slot_path(path, sizeof(path), save_dir(), i) &&
                     war_slot_probe(path, name, sizeof(name));

            if (ok) {
                snprintf(label, sizeof(label), "%d. %.16s", i + 1, name);
            } else {
                snprintf(label, sizeof(label), "%d. %s", i + 1,
                         war_loc_get("ui.save.empty", "[EMPTY]"));
            }
            option_add_game_item(dialog, data, &used, 20, 17 + i * 13,
                                 (uint16_t)(SAVE_SLOT_CODE_BASE + i),
                                 '1' + i, label, 112);
            if (dialog->count > 0) {
                dialog->items[dialog->count - 1].text_scale = 140;
            }
        }
        option_add_game_item(dialog, data, &used, 49, 113, OPTION_BACK_CODE,
                             'B', war_loc_get("ui.common.back", "BACK"), 54);
        dialog->size = used;
        prepare_game_dialog(dialog);
    } else {
        dialog->y = 0;
        memset(load_slot_meta, 0, sizeof(load_slot_meta));
        for (i = 0; i < WAR_SLOT_COUNT; i++) {
            char path[1024];
            char name[32];
            char label[48];
            uint32_t sc_id = 0;
            uint32_t tick = 0;
            int ok = war_slot_path(path, sizeof(path), save_dir(), i) &&
                     war_slot_probe_meta(path, name, sizeof(name), &sc_id,
                                         &tick);
            int by = 44 + i * 21;

            load_slot_meta[i].occupied = ok ? 1 : 0;
            load_slot_meta[i].scenario_id = sc_id;
            load_slot_meta[i].tick = tick;
            if (ok) {
                snprintf(load_slot_meta[i].name, sizeof(load_slot_meta[i].name),
                         "%s", name);
                snprintf(label, sizeof(label), "%d. %.17s", i + 1, name);
            } else {
                load_slot_meta[i].name[0] = '\0';
                snprintf(label, sizeof(label), "%d. %s", i + 1,
                         war_loc_get("ui.save.empty", "[EMPTY]"));
            }
            mp_add_item(dialog, data, &used, 12, by, 185, 18,
                        (uint16_t)(SAVE_SLOT_CODE_BASE + i), '1' + i, label, 0,
                        0, 110);
        }
        mp_add_item(dialog, data, &used, 205, 180, 107, 14, OPTION_BACK_CODE,
                    'B', war_loc_get("ui.common.back", "@1B@2ack"), 0, 0, 120);
        dialog->size = used;
    }
    if (ready) {
        *ready = 1;
    }
}

static int apply_singleplayer_loaded_slot(WarSession *session,
                                          int *session_active,
                                          int *coop_active,
                                          WarGameplay *gameplay,
                                          const unsigned char *war,
                                          size_t war_size, const char *path)
{
    free_end_screen();
    war_audio_stop_voices();
    war_session_shutdown(session);
    reset_sim_clock();
    *session_active = war_slot_load(session, war, war_size, path);
    *coop_active = 0;
    coop_campaign_session = 0;
    lan_session_active = 0;
    last_mission_result = WAR_MISSION_NONE;
    if (!*session_active) {
        campaign_state.active = 0;
        return 0;
    }
    session->packets.lockstep_enabled = 0;
    if (session->sim.coop_mode) {
        session->sim.coop_mode = 0;
        session->sim.local_seat = 0;
        session->fog_owner = 0;
        session->mission.local_owner = 0;
    } else if (session->sim.lan_mode) {
        uint8_t my_race = session->lan_races[0] & 1u;
        int mixed = 0;
        int s;

        session->sim.local_seat = 0;
        session->fog_owner = 0;
        session->mission.local_owner = 0;
        for (s = 0; s < 4; s++) {
            if (session->lan_active[s] &&
                (session->lan_races[s] & 1u) != my_race) {
                mixed = 1;
                break;
            }
        }
        war_session_apply_races(session, my_race,
                                mixed ? (uint8_t)(my_race ^ 1u) : my_race);
        war_fog_rebuild(&session->fog, &session->sim, 0, 1);
    }
    sync_campaign_state_from_session(session);
    war_gameplay_enter(gameplay, session, option_controls_new);
    war_gameplay_set_gameplay_mode(gameplay, (int)session->sim.gameplay_new);
    war_gameplay_set_graphics_mode(gameplay, option_graphics_new);
    war_gameplay_set_scroll_speed(gameplay, option_scroll_speed);
    war_gameplay_set_key_scroll_speed(gameplay, option_key_scroll_speed);
    war_gameplay_set_building_keys(gameplay, option_building_keys);
    fprintf(stderr, "slot load ok: path=%s scenario=%04x tick=%u\n",
            path, session->id, session->sim.tick);
    return 1;
}

static int save_slot_index(void)
{
    const char *text = getenv("WAR_NATIVE_SAVE_SLOT");
    int slot;

    if (!text || !*text) {
        return -1;
    }
    slot = atoi(text);
    return slot >= 0 && slot < WAR_SLOT_COUNT ? slot : -1;
}

static int write_save(WarSession *session, const char *path, int slot)
{
    char name[32];

    if (slot >= 0) {
        snprintf(name, sizeof(name), "Native slot %d", slot);
        return war_slot_write(session, path, name);
    }
    return war_save_write(session, path);
}

static int load_save(WarSession *session, const unsigned char *war,
                     size_t war_size, const char *path, int slot)
{
    if (slot >= 0) {
        return war_slot_load(session, war, war_size, path);
    }
    return war_save_load(session, war, war_size, path);
}

static void log_save_state(const WarSession *session)
{
    int orc = session->player_race ? 1 : 0;

    fprintf(stderr,
            "save state: id=%04x tick=%u sim_tick=%u units=%d result=%u rng=%u "
            "score=%u rank=%s\n",
            session->id, session->tick, session->sim.tick, session->sim.count,
            session->mission.result, session->sim.rng_state,
            session->score.player[0], war_score_rank(&session->score, orc));
}

static void apply_save_now(WarSession *session, int *session_active,
                           int *coop_active, const unsigned char *war,
                           size_t war_size, const char *action, const char *path,
                           int slot)
{
    char roundtrip_path[1200];
    int ok = 0;

    if (strcmp(action, "save") == 0) {
        ok = write_save(session, path, slot);
    } else if (strcmp(action, "load") == 0) {
        war_session_shutdown(session);
        *session_active = load_save(session, war, war_size, path, slot);
        *coop_active = 0;
        ok = *session_active;
        if (ok && gameplay.session) {
            war_gameplay_enter(&gameplay, session, option_controls_new);
        war_gameplay_set_gameplay_mode(&gameplay, (int)session->sim.gameplay_new);
        war_gameplay_set_graphics_mode(&gameplay, option_graphics_new);
        war_gameplay_set_scroll_speed(&gameplay, option_scroll_speed);
        war_gameplay_set_key_scroll_speed(&gameplay, option_key_scroll_speed);
        war_gameplay_set_building_keys(&gameplay, option_building_keys);
        }
    } else if (strcmp(action, "roundtrip") == 0) {
        ok = write_save(session, path, slot);
        if (ok) {
            war_session_shutdown(session);
            *session_active = load_save(session, war, war_size, path, slot);
            *coop_active = 0;
            ok = *session_active;
        }
        if (ok) {
            snprintf(roundtrip_path, sizeof(roundtrip_path), "%s.roundtrip", path);
            ok = write_save(session, roundtrip_path, -1);
        }
    }
    fprintf(stderr, "save action: %s path=%s slot=%d ok=%d\n",
            action, path, slot, ok);
    if (ok && *session_active) {
        war_sim_set_pop_limit(&session->sim, (uint16_t)option_pop_limit);
        log_save_state(session);
    }
}

static void apply_save_action(WarSession *session, int *session_active,
                              int *coop_active, const unsigned char *war,
                              size_t war_size, int net_ready)
{
    const char *action = getenv("WAR_NATIVE_SAVE_ACTION");
    const char *configured = getenv("WAR_NATIVE_SAVE_PATH");
    char path[1024];
    uint32_t checksum;
    int slot = save_slot_index();
    int is_load;

    if (!action || !*action || !session_active || !*session_active) {
        return;
    }
    is_load = strcmp(action, "load") == 0 || strcmp(action, "roundtrip") == 0;
    if (!is_load && strcmp(action, "save") != 0) {
        return;
    }
    if (slot >= 0) {
        if (!war_slot_path(path, sizeof(path), save_dir(), slot)) {
            return;
        }
    } else if (configured && *configured) {
        snprintf(path, sizeof(path), "%s", configured);
    } else {
        snprintf(path, sizeof(path),
                 "..\\..\\..\\local\\test-install\\saves\\native-session.sav");
    }

    if (!is_load) {
        apply_save_now(session, session_active, coop_active, war, war_size,
                       action, path, slot);
        return;
    }
    if (strcmp(action, "roundtrip") == 0) {
        apply_save_now(session, session_active, coop_active, war, war_size,
                       "save", path, slot);
        if (!*session_active) {
            return;
        }
    }
    checksum = war_save_file_checksum(path);
    if (net_ready && checksum) {
        memset(&pending_save, 0, sizeof(pending_save));
        snprintf(pending_save.action, sizeof(pending_save.action), "%s", action);
        snprintf(pending_save.path, sizeof(pending_save.path), "%s", path);
        pending_save.slot = slot;
        pending_save.roundtrip = strcmp(action, "roundtrip") == 0;
        pending_save.checksum = checksum;
        pending_save.active = 1;
        war_packet_enqueue_save_ready(&session->packets, checksum);
        fprintf(stderr, "save sync: waiting path=%s checksum=%08x\n",
                path, checksum);
        return;
    }
    apply_save_now(session, session_active, coop_active, war, war_size,
                   action, path, slot);
}

static void draw_slot_overlay(SDL_Renderer *renderer)
{
    char path[1024];
    char name[32];
    char text[128];
    int slot = save_slot_index();

    if (slot < 0 || !war_slot_path(path, sizeof(path), save_dir(), slot)) {
        return;
    }
    if (!war_slot_probe(path, name, sizeof(name))) {
        snprintf(name, sizeof(name), "empty");
    }
    snprintf(text, sizeof(text), "SAVE SLOT %d: %s", slot, name);
    war_draw_text(renderer, text, 128, 440, 1);
}

static int is_options_state(UiState state)
{
    return state >= UI_STATE_OPTIONS && state <= UI_STATE_COOP_ROLES;
}

static int is_game_menu_substate(UiState state)
{
    return state >= UI_STATE_GAME_SAVE && state <= UI_STATE_GAME_QUIT;
}

static int is_gameplay_ui_state(UiState state)
{
    return state != UI_STATE_GAME_MENU &&
           state != UI_STATE_GAME_DEBUG &&
           state != UI_STATE_MISSION_OBJECTIVES &&
           state != UI_STATE_MISSION_VICTORY_DIALOG &&
           state != UI_STATE_MISSION_DEFEAT_DIALOG &&
           state != UI_STATE_END_SCREEN &&
           !is_game_menu_substate(state) &&
           !is_options_state(state);
}

static int is_game_dialog_ui_state(UiState state)
{
    return state == UI_STATE_GAME_MENU ||
           state == UI_STATE_GAME_DEBUG ||
           state == UI_STATE_MISSION_VICTORY_DIALOG ||
           state == UI_STATE_MISSION_DEFEAT_DIALOG ||
           is_game_menu_substate(state) ||
           (is_options_state(state) && options_return_state == UI_STATE_GAME_MENU);
}

static int center_game_dialog_x(const WarDialog *dialog, int fallback_x)
{
    int dlg_w;
    int play_x;
    int play_w;

    if (!dialog || current_logical_w <= OPTION_WINDOW_W) {
        return fallback_x;
    }
    dlg_w = (dialog->art_count > 0 && dialog->arts[0].w > 0)
                ? (int)dialog->arts[0].w
                : 152;
    play_x = WAR_GAMEPLAY_VIEW_X / UI_SCALE;
    play_w = (current_logical_w - 160) / UI_SCALE;
    return play_x + (play_w - dlg_w) / 2;
}

static void prepare_game_dialog(WarDialog *dialog)
{
    unsigned int frame_id = 0xebu + (unsigned int)(game_menu_race > 0 ? 1 : 0);

    if (!dialog) {
        return;
    }
    if (dialog->art_count == 0) {
        dialog->arts[0].id = (uint16_t)frame_id;
        dialog->arts[0].offset = 0;
        dialog->arts[0].w = 152;
        dialog->arts[0].h = 136;
        dialog->art_count = 1;
    }
    dialog->x = center_game_dialog_x(dialog, GAME_DIALOG_X);
    dialog->y = GAME_DIALOG_Y;
}

static void prepare_game_options_dialog(WarDialog *dialog)
{
    unsigned int frame_id = 0xebu + (unsigned int)(game_menu_race > 0 ? 1 : 0);

    if (!dialog) {
        return;
    }
    if (dialog->art_count == 0) {
        dialog->arts[0].id = (uint16_t)frame_id;
        dialog->arts[0].offset = 0;
        dialog->arts[0].w = 152;
        dialog->arts[0].h = 136;
        dialog->art_count = 1;
    }
    dialog->x = center_game_dialog_x(dialog, GAME_OPTIONS_DIALOG_X);
    dialog->y = GAME_DIALOG_Y;
}

static int load_game_menu_dialog(const unsigned char *war, size_t war_size,
                                 unsigned int race)
{
    if (game_menu_ready && game_menu_race == (int)race) {
        return 1;
    }
    if (game_menu_ready) {
        war_dialog_free(&game_menu_dialog);
        game_menu_ready = 0;
    }
    game_menu_ready = load_menu_dialog(war, war_size,
                                       GAME_MENU_ID_BASE + race,
                                       "game menu", &game_menu_dialog);
    game_menu_race = game_menu_ready ? (int)race : -1;
    if (game_menu_ready) {
        prepare_game_dialog(&game_menu_dialog);
    }
    return game_menu_ready;
}

static int load_mission_victory_dialog(const unsigned char *war, size_t war_size,
                                       unsigned int race)
{
    unsigned int id = 0x1d4u + (race ? 1u : 0u);
    const char *next_lbl =
        war_loc_get("ui.victory.next_mission", "@1N@2ext Mission");
    const char *play_lbl =
        war_loc_get("ui.victory.continue", "@1C@2ontinue");
    size_t next_len = strlen(next_lbl) + 1u;
    size_t play_len = strlen(play_lbl) + 1u;

    war_dialog_free(&mission_victory_dialog);
    if (!war_dialog_load(war, war_size, id, &mission_victory_dialog)) {
        fprintf(stderr, "victory dialog: cannot decode %04x\n", id);
        mission_victory_ready = 0;
        return 0;
    }
    if (campaign_state.active && !campaign_state.complete &&
        mission_victory_dialog.count >= 2) {
        size_t extra = next_len + play_len;
        unsigned char *buf = (unsigned char *)realloc(
            mission_victory_dialog.data, mission_victory_dialog.size + extra);

        if (buf) {
            size_t off_next = mission_victory_dialog.size;
            size_t off_play = off_next + next_len;

            memcpy(buf + off_next, next_lbl, next_len);
            memcpy(buf + off_play, play_lbl, play_len);
            mission_victory_dialog.data = buf;
            mission_victory_dialog.size += extra;

            mission_victory_dialog.items[1].x = 162;
            mission_victory_dialog.items[1].y = 29;
            mission_victory_dialog.items[1].w = 112;
            mission_victory_dialog.items[1].h = 15;
            mission_victory_dialog.items[1].art = 0xf1;
            mission_victory_dialog.items[1].art_pressed = 0xf2;
            mission_victory_dialog.items[1].hotkey = 'N';
            mission_victory_dialog.items[1].text = (uint32_t)off_next;

            if (mission_victory_dialog.count < WAR_DIALOG_MAX_ITEMS) {
                WarDialogItem *stay =
                    &mission_victory_dialog.items[mission_victory_dialog.count];

                *stay = mission_victory_dialog.items[0];
                stay->x = 88;
                stay->y = 29;
                stay->w = 54;
                stay->h = 15;
                stay->code = 2;
                stay->id = 2;
                stay->hotkey = 'C';
                stay->art = 0xf3;
                stay->art_pressed = 0xf4;
                stay->text = (uint32_t)off_play;
                mission_victory_dialog.count++;
            }
        }
    }
    war_dialog_set_origin(&mission_victory_dialog,
                          center_game_dialog_x(&mission_victory_dialog,
                                               MISSION_END_DIALOG_X),
                          MISSION_END_DIALOG_Y);
    mission_victory_ready = 1;
    fprintf(stderr, "victory dialog: resource=%04x items=%d\n",
            id, mission_victory_dialog.count);
    return 1;
}

static int load_mission_defeat_dialog(const unsigned char *war, size_t war_size,
                                      unsigned int race)
{
    static const char msg[] = "You failed to achieve victory...";
    unsigned int id = 0x176u + (race ? 1u : 0u);
    unsigned char *buf;
    size_t msg_len = sizeof(msg);

    war_dialog_free(&mission_defeat_dialog);
    if (!war_dialog_load(war, war_size, id, &mission_defeat_dialog)) {
        fprintf(stderr, "defeat dialog: cannot decode %04x\n", id);
        mission_defeat_ready = 0;
        return 0;
    }
    buf = (unsigned char *)realloc(mission_defeat_dialog.data,
                                   mission_defeat_dialog.size + msg_len);
    if (buf) {
        size_t text_off = mission_defeat_dialog.size;

        memcpy(buf + text_off, msg, msg_len);
        mission_defeat_dialog.data = buf;
        mission_defeat_dialog.size += msg_len;
        if (mission_defeat_dialog.text_count > 0) {
            mission_defeat_dialog.texts[0].text = (uint32_t)text_off;
        }
    }
    war_dialog_set_origin(&mission_defeat_dialog,
                          center_game_dialog_x(&mission_defeat_dialog,
                                               MISSION_END_DIALOG_X),
                          MISSION_END_DIALOG_Y);
    mission_defeat_ready = 1;
    fprintf(stderr, "defeat dialog: resource=%04x items=%d\n",
            id, mission_defeat_dialog.count);
    return 1;
}

static void free_end_screen(void)
{
    if (end_screen.backdrop_tex) {
        SDL_DestroyTexture(end_screen.backdrop_tex);
        end_screen.backdrop_tex = NULL;
    }
    war_flic_free_clip(&end_screen.clip1);
    war_flic_free_clip(&end_screen.clip2);
    war_bitmap_free(&end_screen.backdrop);
    war_bitmap_free(&end_screen.banner);
    war_bitmap_free(&end_screen.fallback_panel);
    memset(&end_screen, 0, sizeof(end_screen));
}

static unsigned int end_screen_sound_id(WarSession *session, int victory,
                                        int race, int enemy_race)
{
    static const unsigned short win_tbl[6] = {4, 6, 4, 6, 4, 6};
    static const unsigned short win2_tbl[6] = {4, 5, 6, 4, 5, 6};
    static const unsigned short lose_tbl[6] = {7, 8, 9, 7, 8, 9};
    static const unsigned short lose2_tbl[6] = {7, 7, 7, 7, 7, 7};
    static const unsigned short sound_ids[10] = {
        487, 535, 577, 578, 579, 580, 581, 582, 583, 584
    };
    const unsigned short *table;
    int r;
    unsigned int idx;

    if (!victory) {
        return race ? 578u : 577u;
    }
    if (race == enemy_race) {
        table = (race == 1) ? win_tbl : lose2_tbl;
    } else {
        table = (race == 1) ? win2_tbl : lose_tbl;
    }
    r = session ? (int)war_sim_random(&session->sim, 0x0b) : 0;
    if (r < 0) {
        r = -r;
    }
    idx = table[(unsigned int)r % 6u];
    return idx < 10u ? sound_ids[idx] : 579u;
}

static void enter_end_screen(WarSession *session, const char *data_dir,
                             const unsigned char *war, size_t war_size,
                             UiState *ui_state)
{
    char flic_path1[1024];
    char flic_path2[1024];
    unsigned char *pal_data = NULL;
    size_t pal_size = 0;
    unsigned int pal_id;
    unsigned int backdrop_id;
    unsigned int banner_id;
    unsigned int track_id;
    unsigned int voice_id;
    const char *rank;

    free_end_screen();
    if (!session || !war) {
        return;
    }
    session->packets.lockstep_enabled = 0;
    end_screen.active = 1;
    end_screen.victory = (session->mission.result == WAR_MISSION_VICTORY);
    end_screen.race = (int)(session->player_race ? 1 : 0);
    end_screen.enemy_race = (int)(session->enemy_race ? 1 : 0);

    {
        uint8_t local_owner = session->mission.local_owner;

        war_score_apply_end_bonus_for(&session->score, end_screen.victory,
                                      local_owner);
        war_score_compute_end_targets_for(&session->sim, &session->score,
                                          local_owner, end_screen.targets);
        rank = war_score_rank_for(&session->score, end_screen.race, local_owner);
    }
    snprintf(end_screen.rank_name, sizeof(end_screen.rank_name), "%s",
             rank ? rank : "");

    pal_id = 0x19fu + (unsigned int)end_screen.race;
    pal_data = war_load_resource(war, war_size, pal_id, &pal_size);
    if (pal_data && pal_size >= WAR_PALETTE_SIZE) {
        memcpy(end_screen.palette, pal_data, WAR_PALETTE_SIZE);
    }
    free(pal_data);

    backdrop_id = 0x19du + (unsigned int)end_screen.race;
    if (!war_bitmap_load(&end_screen.backdrop, war, war_size, backdrop_id)) {
        fprintf(stderr, "end screen: cannot load backdrop %04x\n", backdrop_id);
    }
    banner_id = 0x1a5u + (end_screen.victory ? 0u : 1u);
    if (!war_bitmap_load(&end_screen.banner, war, war_size, banner_id)) {
        fprintf(stderr, "end screen: cannot load banner %04x\n", banner_id);
    }

    join_data_path(flic_path1, sizeof(flic_path1), data_dir,
                   end_screen.victory ? "DATA\\WIN1.WAR" : "DATA\\LOSE1.WAR");
    join_data_path(flic_path2, sizeof(flic_path2), data_dir,
                   end_screen.victory ? "DATA\\WIN2.WAR" : "DATA\\LOSE2.WAR");
    end_screen.has_clip1 = war_flic_load_clip_ex(
        &end_screen.clip1, flic_path1, end_screen.palette, 0xcfu);
    if (end_screen.has_clip1 && end_screen.clip1.count > 0) {
        const uint8_t *cont_pal =
            end_screen.clip1.frames[end_screen.clip1.count - 1].palette;

        end_screen.has_clip2 = war_flic_load_clip_ex(
            &end_screen.clip2, flic_path2, cont_pal, 0xcfu);
    } else {
        unsigned int fb_panel_id = end_screen.victory ? 0x1a1u : 0x1a3u;
        unsigned int fb_pal_id = end_screen.victory ? 0x1a2u : 0x1a4u;
        unsigned char *fb_pal = NULL;
        size_t fb_pal_size = 0;

        war_bitmap_load(&end_screen.fallback_panel, war, war_size, fb_panel_id);
        fb_pal = war_load_resource(war, war_size, fb_pal_id, &fb_pal_size);
        if (fb_pal && fb_pal_size >= 0x270) {
            memcpy(end_screen.palette + 3, fb_pal + 3, 0x26d);
        }
        free(fb_pal);
    }

    end_screen.last_tick_ms = SDL_GetTicks();
    end_screen.input_unlock_ms = end_screen.last_tick_ms + 350u;
    track_id = end_screen.victory ? (end_screen.race ? 0x1au : 0x19u)
                                  : (end_screen.race ? 0x18u : 0x17u);
    war_audio_play_music(war, war_size, track_id, 1);
    voice_id = end_screen_sound_id(session, end_screen.victory,
                                   end_screen.race, end_screen.enemy_race);
    war_audio_play_voice(war, war_size, voice_id);
    if (ui_state) {
        *ui_state = UI_STATE_END_SCREEN;
    }
    fprintf(stderr,
            "end screen: victory=%d race=%d score=%d rank=%s clip1=%u clip2=%u voice=%u\n",
            end_screen.victory, end_screen.race, (int)end_screen.targets[12],
            end_screen.rank_name,
            end_screen.has_clip1 ? end_screen.clip1.count : 0u,
            end_screen.has_clip2 ? end_screen.clip2.count : 0u, voice_id);
}

static const uint8_t *end_screen_active_palette(void)
{
    if (!end_screen.in_second_clip && end_screen.has_clip1 &&
        end_screen.clip1.current < end_screen.clip1.count) {
        return end_screen.clip1.frames[end_screen.clip1.current].palette;
    }
    if (end_screen.in_second_clip && end_screen.has_clip2 &&
        end_screen.clip2.current < end_screen.clip2.count) {
        return end_screen.clip2.frames[end_screen.clip2.current].palette;
    }
    return end_screen.palette;
}

static void update_end_screen(const unsigned char *war, size_t war_size)
{
    static const int32_t step_table[13] = {
        1, 1, 1, 1, 1, 1, 1, 1, 500, 500, 200, 200, 100
    };
    uint32_t now = SDL_GetTicks();
    uint32_t dt = now - end_screen.last_tick_ms;
    const char *mode = getenv("WAR_NATIVE_TEST_END_SCREEN");

    end_screen.last_tick_ms = now;
    if (dt > 100u) {
        dt = 100u;
    }
    if (mode && strcmp(mode, "complete") == 0 && !end_screen.numbers_done) {
        memcpy(end_screen.values, end_screen.targets, sizeof(end_screen.values));
        end_screen.numbers_done = 1;
    }
    if (!end_screen.numbers_done) {
        end_screen.count_ms += dt;
        while (end_screen.count_ms >= END_SCREEN_COUNT_MS &&
               !end_screen.numbers_done) {
            int moved = 0;
            int i;

            end_screen.count_ms -= END_SCREEN_COUNT_MS;
            for (i = 0; i < 13; i++) {
                if (end_screen.values[i] < end_screen.targets[i]) {
                    moved = 1;
                    end_screen.values[i] += step_table[i];
                    if (end_screen.values[i] > end_screen.targets[i]) {
                        end_screen.values[i] = end_screen.targets[i];
                    }
                }
            }
            if (moved) {
                war_audio_play_sfx(war, war_size, 0x1e7u);
            } else {
                end_screen.numbers_done = 1;
                war_audio_play_sfx(war, war_size, 0x217u);
            }
        }
    }
    if (end_screen.has_clip1) {
        WarFlicClip *clip =
            end_screen.in_second_clip ? &end_screen.clip2 : &end_screen.clip1;
        uint32_t frame_ms = clip->speed_ms ? clip->speed_ms : 71u;

        end_screen.movie_ms += dt;
        while (end_screen.movie_ms >= frame_ms) {
            end_screen.movie_ms -= frame_ms;
            if (!end_screen.in_second_clip) {
                if (end_screen.clip1.current + 1 < end_screen.clip1.count) {
                    end_screen.clip1.current++;
                } else if (end_screen.has_clip2 && end_screen.clip2.count > 0) {
                    end_screen.in_second_clip = 1;
                    end_screen.clip2.current = 0;
                    clip = &end_screen.clip2;
                    frame_ms = clip->speed_ms ? clip->speed_ms : 71u;
                }
            } else if (end_screen.clip2.count > 0) {
                end_screen.clip2.current =
                    (end_screen.clip2.current + 1u) % end_screen.clip2.count;
            }
        }
    }
}

static void draw_end_screen(SDL_Renderer *renderer)
{
    static const int16_t value_x[13] = {
        87, 87, 87, 87, 187, 187, 187, 187, 285, 285, 285, 285, 48
    };
    static const int16_t value_y[13] = {
        75, 85, 107, 117, 75, 85, 107, 117, 75, 85, 107, 117, 25
    };
    const uint8_t *pal = end_screen_active_palette();
    int i;

    if (!renderer || !end_screen.active) {
        return;
    }
    if (end_screen.backdrop.data && end_screen.backdrop.w > 0 &&
        end_screen.backdrop.h > 0) {
        if (!end_screen.backdrop_tex) {
            end_screen.backdrop_tex = SDL_CreateTexture(
                renderer, SDL_PIXELFORMAT_ARGB8888,
                SDL_TEXTUREACCESS_STREAMING,
                end_screen.backdrop.w, end_screen.backdrop.h);
        }
        if (end_screen.backdrop_tex) {
            void *pixels = NULL;
            int pitch = 0;

            if (SDL_LockTexture(end_screen.backdrop_tex, NULL, &pixels,
                                &pitch) == 0) {
                int y;
                int x;

                for (y = 0; y < end_screen.backdrop.h; y++) {
                    Uint32 *row = (Uint32 *)((unsigned char *)pixels +
                                             (size_t)y * pitch);

                    for (x = 0; x < end_screen.backdrop.w; x++) {
                        unsigned char idx =
                            end_screen.backdrop.data[4 + y * end_screen.backdrop.w + x];
                        uint8_t r = (uint8_t)((pal[(size_t)idx * 3 + 0] << 2) |
                                              (pal[(size_t)idx * 3 + 0] >> 4));
                        uint8_t g = (uint8_t)((pal[(size_t)idx * 3 + 1] << 2) |
                                              (pal[(size_t)idx * 3 + 1] >> 4));
                        uint8_t b = (uint8_t)((pal[(size_t)idx * 3 + 2] << 2) |
                                              (pal[(size_t)idx * 3 + 2] >> 4));

                        row[x] = 0xff000000u | ((Uint32)r << 16) |
                                 ((Uint32)g << 8) | (Uint32)b;
                    }
                }
                SDL_UnlockTexture(end_screen.backdrop_tex);
            }
            {
                SDL_Rect dst = {0, 0,
                                end_screen.backdrop.w * UI_SCALE,
                                end_screen.backdrop.h * UI_SCALE};

                SDL_RenderCopy(renderer, end_screen.backdrop_tex, NULL, &dst);
            }
        }
    }
    if (end_screen.has_clip1) {
        WarFlicClip *clip =
            end_screen.in_second_clip ? &end_screen.clip2 : &end_screen.clip1;

        war_flic_clip_draw_at(renderer, clip,
                              END_SCREEN_PANEL_X * UI_SCALE,
                              END_SCREEN_PANEL_Y * UI_SCALE, UI_SCALE);
    } else if (end_screen.fallback_panel.data) {
        war_bitmap_draw_ui(renderer, &end_screen.fallback_panel,
                           END_SCREEN_PANEL_X * UI_SCALE,
                           END_SCREEN_PANEL_Y * UI_SCALE, pal, UI_SCALE);
    }
    for (i = 0; i < 13; i++) {
        char buf[32];
        int w;
        int sx;
        int sy;

        war_score_format_number(end_screen.values[i], buf, sizeof(buf));
        w = war_font_text_width(buf, UI_SCALE);
        sy = (END_SCREEN_TEXT_Y + value_y[i]) * UI_SCALE;
        if (i == 12) {
            sx = (END_SCREEN_TEXT_X + value_x[i]) * UI_SCALE - w / 2;
        } else {
            sx = (END_SCREEN_TEXT_X + value_x[i]) * UI_SCALE - w;
        }
        war_draw_text_ui(renderer, buf, sx, sy, UI_SCALE, pal, 0);
    }
    if (end_screen.numbers_done) {
        int bx = end_screen.victory ? 16 : 21;
        int by = 28;

        if (end_screen.banner.data) {
            war_bitmap_draw_ui(renderer, &end_screen.banner,
                               bx * UI_SCALE, by * UI_SCALE, pal, UI_SCALE);
        }
        if (end_screen.rank_name[0]) {
            int rw = war_font_text_width(end_screen.rank_name, UI_SCALE);
            int rx = (END_SCREEN_TEXT_X + END_SCREEN_RANK_X) * UI_SCALE - rw / 2;
            int ry = (END_SCREEN_TEXT_Y + END_SCREEN_RANK_Y) * UI_SCALE;

            war_draw_text_ui(renderer, end_screen.rank_name, rx, ry, UI_SCALE,
                             pal, 0);
        }
    }
}

static void finish_end_screen(WarSession *session, int *session_active,
                              int *coop_active, WarNet *net, int *net_ready,
                              const unsigned char *war, size_t war_size,
                              const char *data_dir, UiState *ui_state)
{
    int was_coop_camp = coop_campaign_session;
    int was_lan = lan_session_active;
    uint8_t result = last_mission_result;

    free_end_screen();
    war_audio_stop_voices();
    if (was_lan) {
        uint8_t seat = session ? session->sim.local_seat : 0;

        war_gameplay_leave(&gameplay);
        war_session_shutdown(session);
        reset_sim_clock();
        *session_active = 0;
        *coop_active = 0;
        lan_session_active = 0;
        campaign_state.active = 0;
        campaign_state.complete = 0;
        campaign_state.pending = 0;
        last_mission_result = WAR_MISSION_NONE;
        if (*net_ready) {
            snprintf(lan_status_text, sizeof(lan_status_text),
                     seat == 0 ? (result == WAR_MISSION_VICTORY
                                      ? "VICTORY! READY FOR REMATCH"
                                      : "DEFEAT! READY FOR REMATCH")
                               : "CONNECTED - WAITING FOR HOST");
        } else {
            snprintf(lan_status_text, sizeof(lan_status_text),
                     result == WAR_MISSION_VICTORY ? "VICTORY!" : "DEFEAT!");
        }
        war_audio_play_music(war, war_size, 0x1fu, 1);
        lan_lobby_state.p1_ready = 0;
        lan_lobby_state.p2_ready = 0;
        lan_countdown_active = 0;
        lan_countdown_sec = 0;
        mp_restart_state = 0;
        mp_restart_req_seq = 0;
        mp_restart_handled_seq = 0;
        mp_restart_match_id = 0;
        mp_restart_freeze_sec = 0;
        if (*net_ready) {
            if (seat == 0 && lan_peer_connected) {
                lan_send_config_pkt(net, *net_ready, LAN_NET_PKT_WELCOME,
                                    &lan_config, 0, lan_seed,
                                    (uint8_t)option_speed, lan_match_id);
            } else if (seat != 0 && lan_peer_connected) {
                mp_send_ready_pkt(net, *net_ready, LAN_NET_PKT_READY, 1u, 0u);
            }
        }
        lan_lobby_dirty = 1;
        if (ui_state) {
            *ui_state = UI_STATE_LAN_GAME;
        }
        return;
    }
    if (was_coop_camp && *net_ready) {
        uint8_t seat = session ? session->sim.local_seat : 0;

        war_gameplay_leave(&gameplay);
        war_session_shutdown(session);
        reset_sim_clock();
        *session_active = 0;
        *coop_active = 0;
        coop_campaign_session = 0;
        campaign_state.active = 0;
        campaign_state.complete = 0;
        campaign_state.pending = 0;
        last_mission_result = WAR_MISSION_NONE;
        if (result == WAR_MISSION_VICTORY) {
            unlock_next_mission(coop_race, coop_mission);
            if (coop_mission < MAX_CAMPAIGN_MISSIONS) {
                coop_mission++;
            }
        }
        if (seat == 0) {
            snprintf(coop_status_text, sizeof(coop_status_text),
                     result == WAR_MISSION_VICTORY
                         ? war_loc_get("ui.coop.victory_next_fmt",
                                       "VICTORY! NEXT: %02u %s")
                         : war_loc_get("ui.coop.defeat_retry_fmt",
                                       "DEFEAT - RETRY %02u %s"),
                     coop_mission,
                     campaign_mission_name(coop_race, coop_mission));
        } else {
            snprintf(coop_status_text, sizeof(coop_status_text),
                     "CONNECTED - WAITING FOR HOST");
        }
        war_audio_play_music(war, war_size, 0x1fu, 1);
        coop_lobby_state.p1_ready = 0;
        coop_lobby_state.p2_ready = 0;
        coop_countdown_active = 0;
        coop_countdown_sec = 0;
        mp_restart_state = 0;
        mp_restart_req_seq = 0;
        mp_restart_handled_seq = 0;
        mp_restart_match_id = 0;
        mp_restart_freeze_sec = 0;
        if (seat == 0 && coop_peer_connected) {
            coop_send_control_pkt(
                net, *net_ready, COOP_NET_PKT_WELCOME,
                (uint8_t)(coop_race & 1u), (uint8_t)coop_mission,
                (uint16_t)coop_scenario_id(coop_race, coop_mission), coop_seed,
                coop_difficulty, (uint8_t)option_speed, coop_match_id);
        } else if (seat != 0 && coop_peer_connected) {
            mp_send_ready_pkt(net, *net_ready, COOP_NET_PKT_READY, 1u, 0u);
        }
        coop_lobby_dirty = 1;
        if (ui_state) {
            *ui_state = UI_STATE_LOBBY;
        }
        return;
    }
    if (campaign_state.pending && campaign_state.next_scenario != 0) {
        apply_campaign_transition(session, session_active, coop_active,
                                  war, war_size, data_dir);
        if (ui_state) {
            *ui_state = UI_STATE_MAIN;
        }
        return;
    }
    leave_game_session(session, session_active, coop_active,
                       &gameplay, net, net_ready);
    war_audio_play_music(war, war_size, 0x1fu, 1);
    if (ui_state) {
        *ui_state = UI_STATE_MAIN;
    }
}

static int load_game_quit_dialog(const unsigned char *war, size_t war_size,
                                 unsigned int race, WarDialog *dialog,
                                 int *ready)
{
    unsigned char *data = (unsigned char *)malloc(512);
    size_t used = 0;

    (void)war;
    (void)war_size;
    (void)race;
    war_dialog_free(dialog);
    if (!data) {
        fprintf(stderr, "game quit dialog: allocation failed\n");
        if (ready) {
            *ready = 0;
        }
        return 0;
    }
    option_reset_dialog(dialog, data, 512);
    option_add_text_type(dialog, data, &used, 76, 16,
                         war_loc_get("ui.quit.title", "QUIT GAME?"), 5);
    option_add_game_item(dialog, data, &used, 20, 36, GAME_QUIT_CODE_MENU, 'M',
                         war_loc_get("ui.quit.main_menu", "MAIN MENU"), 112);
    option_add_game_item(dialog, data, &used, 20, 58, GAME_QUIT_CODE_DOS, 'Q',
                         war_loc_get("ui.quit.quit_os", "QUIT TO OS"), 112);
    option_add_game_item(dialog, data, &used, 49, 94, GAME_QUIT_CODE_CANCEL,
                         'C', war_loc_get("ui.common.cancel", "CANCEL"), 54);
    dialog->size = used;
    prepare_game_dialog(dialog);
    if (ready) {
        *ready = 1;
    }
    fprintf(stderr, "game quit dialog: compact %dx%d origin=%d,%d items=%d\n",
            dialog->art_count ? dialog->arts[0].w : 152,
            dialog->art_count ? dialog->arts[0].h : 136,
            dialog->x, dialog->y, dialog->count);
    return 1;
}

static void build_game_confirm_dialog(WarDialog *dialog, int *ready,
                                      const char *title, const char *body,
                                      const char *yes_label,
                                      const char *no_label)
{
    unsigned char *data = (unsigned char *)malloc(512);
    size_t used = 0;

    if (!data) {
        fprintf(stderr, "game confirm dialog: allocation failed\n");
        *ready = 0;
        return;
    }
    option_reset_dialog(dialog, data, 512);
    option_add_text_type(dialog, data, &used, 76, 18, title, 5);
    {
        char line[96];
        const char *p = body ? body : "";
        int ly = 38;

        while (*p && ly <= 64) {
            const char *nl = strchr(p, '\n');
            size_t len = nl ? (size_t)(nl - p) : strlen(p);

            if (len >= sizeof(line)) {
                len = sizeof(line) - 1u;
            }
            memcpy(line, p, len);
            line[len] = '\0';
            if (line[0]) {
                option_add_text_type(dialog, data, &used, 76, ly, line, 5);
                ly += 12;
            }
            if (!nl) {
                break;
            }
            p = nl + 1;
        }
    }
    if (yes_label && *yes_label) {
        option_add_game_item(dialog, data, &used, 16, 86, GAME_CONFIRM_CODE_YES,
                             'Y', yes_label, 54);
        option_add_game_item(dialog, data, &used, 82, 86, GAME_CONFIRM_CODE_NO,
                             'N', no_label, 54);
    } else {
        option_add_game_item(dialog, data, &used, 49, 86, GAME_CONFIRM_CODE_NO,
                             'B', no_label ? no_label : "BACK", 54);
    }
    dialog->size = used;
    prepare_game_dialog(dialog);
    *ready = 1;
}

static void build_game_debug_dialog(const WarSession *session)
{
    unsigned char *data = (unsigned char *)malloc(1024);
    size_t used = 0;

    if (!data) {
        fprintf(stderr, "game debug dialog: allocation failed\n");
        game_debug_ready = 0;
        return;
    }
    game_menu_race = session ? (int)session->player_race : 0;
    option_reset_dialog(&game_debug_dialog, data, 1024);
    option_add_text(&game_debug_dialog, data, &used, 76, 7,
                    war_loc_get("ui.debug.title", "DEBUG MENU"));
    option_add_game_item(&game_debug_dialog, data, &used, 21, 28,
                         GAME_DEBUG_CODE_GOLD, '1',
                         war_loc_get("ui.debug.gold", "+1000 GOLD"), 112);
    option_add_game_item(&game_debug_dialog, data, &used, 21, 48,
                         GAME_DEBUG_CODE_LUMBER, '2',
                         war_loc_get("ui.debug.lumber", "+1000 LUMBER"), 112);
    option_add_game_item(&game_debug_dialog, data, &used, 21, 68,
                         GAME_DEBUG_CODE_WIN, '3',
                         war_loc_get("ui.debug.win", "WIN MISSION"), 112);
    option_add_game_item(&game_debug_dialog, data, &used, 49, 104,
                         GAME_DEBUG_CODE_CLOSE, 'B',
                         war_loc_get("ui.common.back", "BACK"), 54);
    game_debug_dialog.size = used;
    prepare_game_options_dialog(&game_debug_dialog);
    game_debug_ready = 1;
    fprintf(stderr, "debug menu: %d items\n", game_debug_dialog.count);
}

static void open_game_menu(WarSession *session, const unsigned char *war,
                           size_t war_size, int session_active,
                           UiState *state, UiState *return_state)
{
    if (!session_active || !state || *state == UI_STATE_GAME_MENU) {
        return;
    }
    if (!load_game_menu_dialog(war, war_size, session->player_race)) {
        fprintf(stderr, "game menu: cannot load dialog for race=%u\n",
                (unsigned)session->player_race);
        return;
    }
    *return_state = *state;
    reset_sim_clock();
    *state = UI_STATE_GAME_MENU;
    fprintf(stderr, "game menu: opened from state=%d race=%u\n",
            (int)*return_state, (unsigned)session->player_race);
}

static void resume_game(UiState *state, UiState *return_state)
{
    reset_sim_clock();
    *state = *return_state;
    fprintf(stderr, "game menu: resumed state=%d\n", (int)*state);
}

static void leave_game_session(WarSession *session, int *session_active,
                               int *coop_active, WarGameplay *gameplay,
                               WarNet *net, int *net_ready)
{
    uint8_t seat = session ? session->sim.local_seat : 0;

    war_gameplay_leave(gameplay);
    war_session_shutdown(session);
    war_audio_stop_voices();
    reset_sim_clock();
    *session_active = 0;
    *coop_active = 0;
    coop_campaign_session = 0;
    lan_session_active = 0;
    campaign_state.active = 0;
    campaign_state.complete = 0;
    campaign_state.pending = 0;
    last_mission_result = WAR_MISSION_NONE;
    mp_clear_match_overrides();
    mp_restart_state = 0;
    mp_restart_match_id = 0;
    mp_restart_req_seq = 0;
    mp_restart_handled_seq = 0;
    mp_restart_freeze_sec = 0;
    coop_briefing_pending = 0;
    memset(&pending_save, 0, sizeof(pending_save));
    memset(&mp_xfer, 0, sizeof(mp_xfer));
    if (*net_ready) {
        fprintf(stderr, "net stats: sent=%d received=%d sync_error=%d\n",
                net->sent, net->received, session->packets.sync_error);
        coop_close_net(net, net_ready, seat);
    }
}

static void restart_game_session(WarSession *session, int *session_active,
                                 int *coop_active, WarGameplay *gameplay,
                                 WarNet *net, int *net_ready,
                                 const unsigned char *war, size_t war_size)
{
    unsigned int scenario = session->id;
    int custom_game = session->custom_game;
    int was_campaign = campaign_state.active;
    int was_coop = *coop_active;

    leave_game_session(session, session_active, coop_active, gameplay,
                       net, net_ready);
    if (was_campaign) {
        start_campaign_session(session, session_active, coop_active, war,
                               war_size, scenario);
    } else if (custom_game && last_session_had_custom) {
        start_custom_game_session(session, session_active, coop_active,
                                  gameplay, war, war_size,
                                  &last_custom_lan_config);
    } else {
        *session_active = war_session_init(session, war, war_size, scenario,
                                           custom_game, 0);
        *coop_active = 0;
        if (*session_active) {
            war_sim_set_difficulty(
                &session->sim,
                (uint8_t)clamp_difficulty_for_mode(option_difficulty,
                                                   option_gameplay_new));
            war_sim_set_gameplay_new(&session->sim, option_gameplay_new);
            war_session_prepare_ai_economy(session);
            war_sim_set_pop_limit(&session->sim, (uint16_t)option_pop_limit);
            war_gameplay_enter(gameplay, session, option_controls_new);
        war_gameplay_set_gameplay_mode(gameplay, option_gameplay_new);
        war_gameplay_set_graphics_mode(gameplay, option_graphics_new);
        war_gameplay_set_scroll_speed(gameplay, option_scroll_speed);
    war_gameplay_set_key_scroll_speed(gameplay, option_key_scroll_speed);
        war_gameplay_set_key_scroll_speed(gameplay, option_key_scroll_speed);
        war_gameplay_set_building_keys(gameplay, option_building_keys);
        }
        campaign_state.active = 0;
        campaign_state.complete = 0;
        campaign_state.pending = 0;
        last_mission_result = WAR_MISSION_NONE;
    }
    if (*session_active) {
        issue_test_command(session);
    }
    fprintf(stderr, "game menu: restart scenario=%04x campaign=%d coop=%d net=%d ok=%d\n",
            scenario, was_campaign, was_coop, was_coop && !*net_ready,
            *session_active);
}

static void mp_send_restart_ctrl(WarNet *net, uint8_t pkt_type, uint8_t seat,
                                 uint32_t seq)
{
    uint8_t pkt[8];

    memset(pkt, 0, sizeof(pkt));
    pkt[0] = pkt_type;
    pkt[1] = seat;
    coop_wr32(pkt + 4, seq);
    if (net && net->ready && net->peer_len > 0) {
        war_net_send(net, pkt, sizeof(pkt));
    }
}

static void mp_send_restart_exec(WarNet *net, uint8_t seat, uint32_t seed,
                                 uint16_t scenario, uint32_t match_id)
{
    uint8_t pkt[14];
    int k;

    if (!net || !net->ready || net->peer_len == 0) {
        return;
    }
    memset(pkt, 0, sizeof(pkt));
    pkt[0] = MP_NET_PKT_RESTART_EXEC;
    pkt[1] = seat;
    coop_wr32(pkt + 4, seed);
    coop_wr16(pkt + 8, scenario);
    coop_wr32(pkt + 10, match_id);
    for (k = 0; k < 3; k++) {
        war_net_send(net, pkt, sizeof(pkt));
    }
}

static void mp_send_restart_sync(WarNet *net, uint8_t seat, uint8_t sec)
{
    uint8_t pkt[4] = {MP_NET_PKT_RESTART_SYNC, seat, sec, 0};

    if (net && net->ready && net->peer_len > 0) {
        war_net_send(net, pkt, sizeof(pkt));
    }
}

static void restart_mp_session_synced(WarSession *session, int *session_active,
                                      int *coop_active, WarGameplay *gameplay,
                                      const unsigned char *war, size_t war_size,
                                      uint32_t seed, unsigned int scenario,
                                      uint8_t local_seat, UiState *ui_state)
{
    int was_coop_camp = coop_campaign_session || (session && session->sim.coop_mode);
    int was_lan = lan_session_active || (session && session->sim.lan_mode);

    if (was_coop_camp && session && session->sim.coop_mode) {
        memcpy(coop_unit_roles, session->sim.coop_unit_roles,
               WAR_COOP_ROLE_COUNT);
    }
    war_audio_stop_voices();
    war_gameplay_leave(gameplay);
    war_session_shutdown(session);
    reset_sim_clock();
    *session_active = 0;
    *coop_active = 0;
    mp_restart_state = 0;
    if (was_lan) {
        lan_config.seed = seed;
        start_lan_game_session(session, session_active, coop_active, gameplay,
                               war, war_size, scenario, local_seat,
                               &lan_config, 1);
    } else if (was_coop_camp) {
        coop_seed = seed;
        start_coop_campaign_session(session, session_active, coop_active,
                                    gameplay, war, war_size, scenario,
                                    local_seat, seed, coop_difficulty, 1);
    }
    if (*session_active) {
        session->sim.paused = 1u;
        session->sim.pause_by = 0u;
        gameplay->paused = 1;
        mp_restart_freeze_sec = 5;
        gameplay->restart_countdown_sec = 5;
        mp_restart_freeze_next_ms = SDL_GetTicks() + 1000u;
    }
    if (ui_state) {
        *ui_state = UI_STATE_MAIN;
    }
    fprintf(stderr, "mp restart synced: seat=%u scenario=%04x seed=%08x ok=%d\n",
            (unsigned)local_seat, scenario, seed, *session_active);
}

static int hotkey_index(const WarDialog *dialog, int key)
{
    int i;

    for (i = 0; i < dialog->count; i++) {
        if (dialog->items[i].hotkey == (uint16_t)key) {
            return i;
        }
    }
    return -1;
}

int main(int argc, char **argv)
{
    char auto_data_dir[1024];
    const char *data_dir =
        (argc > 1) ? argv[1]
                   : resolve_default_data_dir(auto_data_dir,
                                              sizeof(auto_data_dir));
    char war_path[1024];
    size_t war_size = 0;
    unsigned char *war;
    WarDialog menu = {0};
    WarDialog game_type = {0};
    WarDialog campaign = {0};
    WarDialog missions = {0};
    WarDialog lobby = {0};
    WarUiRenderer ui;
    WarCursor cursors[WAR_CONTROL_CURSOR_COUNT];
    int cursors_ready[WAR_CONTROL_CURSOR_COUNT];
    int loaded_cursor_count = 0;
    WarSession session;
    WarCoopState coop;
    WarInput input;
    WarNet net = {0};
    SDL_Window *window = NULL;
    SDL_Renderer *renderer = NULL;
    const WarDialog *current;
    UiState ui_state = UI_STATE_MAIN;
    int game_type_ready = 0;
    int campaign_ready = 0;
    int missions_ready = 0;
    int lobby_ready = 0;
    int session_active = 0;
    int net_ready = 0;
    int coop_active = 0;
    int running = 1;
    int frame = 0;
    int test_step = 0;
    int game_menu_test_opened = 0;
    int game_menu_test_action_done = 0;
    int game_menu_test_confirm_done = 0;
    int game_options_test_opened = 0;
    int info_click_test_done = 0;
    int gameplay_click_test_done = 0;
    int debug_menu_test_step = 0;

    input.mouse_x = 0;
    input.mouse_y = 0;
    input.ctrl_latched = 0;
    host_data_dir = data_dir;
    memset(&session, 0, sizeof(session));
    load_host_settings();
    war_loc_init(data_dir, option_language == 1 ? "de" : "en");
    if (!getenv("WAR_NATIVE_SETTINGS_PATH") &&
        (getenv("WAR_NATIVE_TEST_EXIT_FRAME") ||
         getenv("WAR_NATIVE_TEST_SPEED") ||
         getenv("WAR_NATIVE_TEST_DIFFICULTY") ||
         getenv("WAR_NATIVE_TEST_NEW_CONTROLS"))) {
        settings_persist_enabled = 0;
    }
    {
        const char *new_controls = getenv("WAR_NATIVE_TEST_NEW_CONTROLS");
        const char *diff_env = getenv("WAR_NATIVE_TEST_DIFFICULTY");

        if (new_controls && *new_controls) {
            option_controls_new = strcmp(new_controls, "0") != 0 ? 1 : 0;
        }
        if (diff_env && *diff_env) {
            int d = atoi(diff_env);

            if (d >= WAR_AI_CLASSIC && d <= WAR_AI_HARD) {
                option_difficulty = d;
            }
        }
        fprintf(stderr, "controls option: %s difficulty=%s speed=%d\n",
                option_controls_new ? "NEW" : "CLASSIC",
                war_ai_difficulty_name((uint8_t)option_difficulty),
                option_speed);
    }
    war_gameplay_init(&gameplay, NULL);
    war_gameplay_set_controls(&gameplay, option_controls_new);

    join_data_path(war_path, sizeof(war_path), data_dir, "DATA\\DATA.WAR");
    war = war_read_file(war_path, &war_size);
    if (!war) {
        char msg[1200];

        fprintf(stderr, "cannot read %s\n", war_path);
        snprintf(msg, sizeof(msg),
                 "DATA\\DATA.WAR not found at:\n%s\n\nRun Warcraft-BYOA-Installer.exe or copy your Warcraft DATA and DRIVERS folders next to this executable.",
                 war_path);
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,
                                 WAR_FOREVER_TITLE, msg, NULL);
        return 1;
    }
    fprintf(stderr, "DATA.WAR: %u bytes\n", (unsigned)war_size);
    if (!war_font_load_resource(war, war_size)) {
        fprintf(stderr, "warning: could not load font resource 0xd7\n");
    } else {
        fprintf(stderr, "font resource: %d glyphs\n", war_font_glyph_count());
    }
    memset(cursors, 0, sizeof(cursors));
    memset(cursors_ready, 0, sizeof(cursors_ready));
    for (int i = 0; i < WAR_CONTROL_CURSOR_COUNT; i++) {
        cursors_ready[i] = war_cursor_load(&cursors[i], war, war_size,
                                           0x109u + (unsigned int)i);
        if (cursors_ready[i]) {
            loaded_cursor_count++;
        }
    }
    fprintf(stderr, "cursor resources: %d/%d loaded\n", loaded_cursor_count,
            WAR_CONTROL_CURSOR_COUNT);

    if (!load_menu_dialog(war, war_size, MAIN_MENU_ID, "main menu", &menu)) {
        free(war);
        return 1;
    }
    build_multiplayer_dialog(&game_type, &game_type_ready, NULL);
    build_campaign_dialog(&campaign, &campaign_ready);

    SDL_SetHint(SDL_HINT_WINDOWS_DPI_AWARENESS, "permonitorv2");
    SDL_SetHint(SDL_HINT_WINDOWS_DPI_SCALING, "0");
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS | SDL_INIT_AUDIO) != 0) {
        fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        if (game_type_ready) {
            war_dialog_free(&game_type);
        }
        if (campaign_ready) {
            war_dialog_free(&campaign);
        }
        war_dialog_free(&menu);
        free(war);
        return 1;
    }
    {
        char opl_path[1024];

        join_data_path(opl_path, sizeof(opl_path), data_dir,
                       "DRIVERS\\WARCRAFT.OPL");
        war_audio_init_ex(opl_path);
        war_audio_set_volumes(option_volumes[0], option_volumes[1],
                              option_volumes[2], option_volumes[3]);
        war_audio_play_music(war, war_size, 0x1fu, 1);
    }
    {
        const char *force_sw = getenv("WAR_NATIVE_RENDERER");
        const char *video_drv = getenv("SDL_VIDEODRIVER");
        int try_vulkan = (!force_sw || strcmp(force_sw, "software") != 0) &&
                         (!video_drv || strcmp(video_drv, "dummy") != 0);

        if (try_vulkan) {
            window = SDL_CreateWindow(WAR_FOREVER_TITLE,
                                      SDL_WINDOWPOS_CENTERED,
                                      SDL_WINDOWPOS_CENTERED,
                                      option_sizes[OPTION_SIZE_DEFAULT].w,
                                      option_sizes[OPTION_SIZE_DEFAULT].h,
                                      SDL_WINDOW_SHOWN | SDL_WINDOW_VULKAN);
            if (window) {
                vk_presenter = war_vulkan_create(window, OPTION_WINDOW_W,
                                                 OPTION_WINDOW_H);
                if (vk_presenter) {
                    vk_frame_surface = SDL_CreateRGBSurfaceWithFormat(
                        0, OPTION_WINDOW_W, OPTION_WINDOW_H, 32,
                        SDL_PIXELFORMAT_ABGR8888);
                    if (vk_frame_surface) {
                        renderer = SDL_CreateSoftwareRenderer(vk_frame_surface);
                    }
                    if (!renderer) {
                        war_vulkan_destroy(vk_presenter);
                        vk_presenter = NULL;
                        if (vk_frame_surface) {
                            SDL_FreeSurface(vk_frame_surface);
                            vk_frame_surface = NULL;
                        }
                    }
                }
                if (!vk_presenter) {
                    SDL_DestroyWindow(window);
                    window = NULL;
                }
            }
        }
        if (!window) {
            window = SDL_CreateWindow(WAR_FOREVER_TITLE,
                                      SDL_WINDOWPOS_CENTERED,
                                      SDL_WINDOWPOS_CENTERED,
                                      option_sizes[OPTION_SIZE_DEFAULT].w,
                                      option_sizes[OPTION_SIZE_DEFAULT].h,
                                      SDL_WINDOW_SHOWN);
        }
    }
    if (!window) {
        fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
        SDL_Quit();
        if (game_type_ready) {
            war_dialog_free(&game_type);
        }
        if (campaign_ready) {
            war_dialog_free(&campaign);
        }
        war_dialog_free(&menu);
        free(war);
        return 1;
    }
    apply_window_icon(window);
    if (!renderer) {
        renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);
    }
    SDL_ShowCursor(SDL_DISABLE);
    if (renderer) {
        SDL_RenderSetLogicalSize(renderer, OPTION_WINDOW_W, OPTION_WINDOW_H);
        SDL_RenderSetIntegerScale(renderer, SDL_FALSE);
        option_update_screen_dest(window);
        if (vk_presenter) {
            war_vulkan_set_scale_mode(vk_presenter, option_graphics_scale);
            fprintf(stderr, "graphics backend: Vulkan (%s, scale=%s)\n",
                    war_vulkan_device_name(vk_presenter),
                    graphics_scale_name(war_vulkan_scale_mode(vk_presenter)));
        } else {
            option_screen_texture =
                SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ABGR8888,
                                  SDL_TEXTUREACCESS_TARGET,
                                  OPTION_WINDOW_W, OPTION_WINDOW_H);
            if (!option_screen_texture) {
                fprintf(stderr, "screen texture: %s\n", SDL_GetError());
            } else {
                apply_sdl_scale_mode(renderer, option_screen_texture,
                                     option_graphics_scale);
            }
            fprintf(stderr, "graphics backend: SDL software (scale=%s)\n",
                    graphics_scale_name(option_graphics_scale));
        }
        apply_graphics_mode(window, renderer);
    }
    if (!renderer) {
        fprintf(stderr, "SDL_CreateRenderer failed: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        if (game_type_ready) {
            war_dialog_free(&game_type);
        }
        if (campaign_ready) {
            war_dialog_free(&campaign);
        }
        war_dialog_free(&menu);
        free(war);
        return 1;
    }
    if (!war_ui_init(&ui, war, war_size)) {
        fprintf(stderr, "warning: could not initialize menu graphics\n");
    } else {
        fprintf(stderr, "menu graphics: palette and %d bitmaps loaded\n",
                WAR_UI_BITMAP_COUNT);
    }
    war_mp_assets_init(&mp_assets, war, war_size);

    int focus = 0;
    int logical_x = 0;
    int logical_y = 0;
    int gear_hover = 0;
    int game_gear_hover = 0;
    int stable_hover = -1;
    int last_mouse_x = -1;
    int last_mouse_y = -1;
    int last_hover = -1;
    const char *screenshot_frame_env = getenv("WAR_NATIVE_SCREENSHOT_FRAME");
    int screenshot_frame = screenshot_frame_env ? atoi(screenshot_frame_env) : 0;
    const char *briefing_shot_env = getenv("WAR_NATIVE_SCREENSHOT_BRIEFING_FRAME");
    int briefing_shot_frame = briefing_shot_env ? atoi(briefing_shot_env) : -1;
    const char *exit_frame_env = getenv("WAR_NATIVE_TEST_EXIT_FRAME");
    int exit_frame = exit_frame_env ? atoi(exit_frame_env) : -1;
    {
        const char *speed_env = getenv("WAR_NATIVE_TEST_SPEED");

        if (speed_env && *speed_env) {
            set_game_speed(atoi(speed_env));
            fprintf(stderr, "speed test: %d\n", option_speed);
        }
    }
    {
        const char *startup_intro_env = getenv("WAR_NATIVE_TEST_STARTUP_INTRO");
        int has_test_hook =
            getenv("WAR_NATIVE_TEST_EXIT_FRAME") ||
            getenv("WAR_NATIVE_TEST_ACTIVATE") ||
            getenv("WAR_NATIVE_TEST_SEQUENCE") ||
            getenv("WAR_NATIVE_TEST_OPTIONS") ||
            getenv("WAR_NATIVE_TEST_CAMPAIGN_AUTO") ||
            getenv("WAR_NATIVE_TEST_SCREENSHOT") ||
            getenv("WAR_NET_MODE");

        if ((startup_intro_env && atoi(startup_intro_env) > 0) ||
            (!startup_intro_env && !has_test_hook)) {
            start_intro_sequence(data_dir, war, war_size);
        }
    }

    while (running) {
        Uint32 frame_start_ms = SDL_GetTicks();
        if (exit_frame >= 0 && frame >= exit_frame) {
            break;
        }
        int raw_hover;
        int hover;
        int highlight;
        int activate = -1;
        uint16_t code = 0;
        const char *test_activate = getenv("WAR_NATIVE_TEST_ACTIVATE");
        const char *test_sequence = getenv("WAR_NATIVE_TEST_SEQUENCE");
        const char *screenshot_path = getenv("WAR_NATIVE_SCREENSHOT");

        if (is_options_state(ui_state) && options_dialog_for_state(ui_state)) {
            current = options_dialog_for_state(ui_state);
        } else if (ui_state == UI_STATE_LOBBY && lobby_ready) {
            current = &lobby;
        } else if (ui_state == UI_STATE_LAN_GAME && lan_lobby_ready) {
            current = &lan_lobby_dialog;
        } else if (ui_state == UI_STATE_LAN_ARMY && custom_army_ready) {
            current = &custom_army_dialog;
        } else if (ui_state == UI_STATE_LAN_MAP && custom_map_ready) {
            current = &custom_map_dialog;
        } else if (ui_state == UI_STATE_MISSIONS && missions_ready) {
            current = &missions;
        } else if (ui_state == UI_STATE_MISSION_OBJECTIVES &&
                   mission_objectives_ready) {
            current = &mission_objectives_dialog;
        } else if (ui_state == UI_STATE_CUSTOM_GAME && custom_game_ready) {
            current = &custom_game_dialog;
        } else if (ui_state == UI_STATE_CUSTOM_RACE && custom_race_ready) {
            current = &custom_race_dialog;
        } else if (ui_state == UI_STATE_CUSTOM_ARMY && custom_army_ready) {
            current = &custom_army_dialog;
        } else if (ui_state == UI_STATE_CUSTOM_MAP && custom_map_ready) {
            current = &custom_map_dialog;
        } else if (ui_state == UI_STATE_NEW_EXP_WARNING &&
                   new_exp_warn_ready) {
            current = &new_exp_warn_dialog;
        } else if (ui_state == UI_STATE_CAMPAIGN && campaign_ready) {
            current = &campaign;
        } else if (ui_state == UI_STATE_GAME_TYPE && game_type_ready) {
            current = &game_type;
        } else if (ui_state == UI_STATE_MP_MODE && mp_mode_ready) {
            current = &mp_mode_dialog;
        } else if (ui_state == UI_STATE_ONLINE && online_ready) {
            current = &online_dialog;
        } else if (ui_state == UI_STATE_OPTIONS && options_ready) {
            current = &options_dialog;
        } else if (ui_state == UI_STATE_OPTIONS_GRAPHICS && graphics_ready) {
            current = &graphics_dialog;
        } else if (ui_state == UI_STATE_OPTIONS_RESOLUTION && resolution_ready) {
            current = &resolution_dialog;
        } else if (ui_state == UI_STATE_OPTIONS_AUDIO && audio_ready) {
            current = &audio_dialog;
        } else if (ui_state == UI_STATE_OPTIONS_LANGUAGE && language_ready) {
            current = &language_dialog;
        } else if (ui_state == UI_STATE_OPTIONS_MISC && misc_ready) {
            current = &misc_dialog;
        } else if (ui_state == UI_STATE_OPTIONS_KEYS && keys_ready) {
            current = &keys_dialog;
        } else if (ui_state == UI_STATE_COOP_ROLES && coop_roles_ready) {
            current = &coop_roles_dialog;
        } else if (ui_state == UI_STATE_GAME_MENU && game_menu_ready) {
            current = &game_menu_dialog;
        } else if (ui_state == UI_STATE_GAME_SAVE && game_save_ready) {
            current = &game_save_dialog;
        } else if (ui_state == UI_STATE_GAME_LOAD && game_load_ready) {
            current = &game_load_dialog;
        } else if (ui_state == UI_STATE_GAME_RESTART && game_restart_ready) {
            current = &game_restart_dialog;
        } else if (ui_state == UI_STATE_GAME_QUIT && game_quit_ready) {
            current = &game_quit_dialog;
        } else if (ui_state == UI_STATE_GAME_DEBUG && game_debug_ready) {
            current = &game_debug_dialog;
        } else if (ui_state == UI_STATE_MISSION_VICTORY_DIALOG &&
                   mission_victory_ready) {
            current = &mission_victory_dialog;
        } else if (ui_state == UI_STATE_MISSION_DEFEAT_DIALOG &&
                   mission_defeat_ready) {
            current = &mission_defeat_dialog;
        } else if (ui_state == UI_STATE_END_SCREEN) {
            current = &menu;
        } else {
            current = &menu;
            ui_state = UI_STATE_MAIN;
        }
        war_input_begin(&input);
        war_input_pump(&input);
        if (input.quit) {
            break;
        }
        if (input.focus_lost) {
            SDL_SetWindowGrab(window, SDL_FALSE);
        } else if (input.focus_gained) {
            update_window_grab(window);
        }
        if (input.resized) {
            option_update_screen_dest(window);
            if (vk_presenter) {
                war_vulkan_resize_surface(vk_presenter);
            }
        }
        sync_logical_frame_size(window, &renderer,
                                desired_logical_width(ui_state, session_active),
                                &session, session_active);
        if (session_active && is_game_dialog_ui_state(ui_state) && current) {
            int base_x = (ui_state == UI_STATE_MISSION_VICTORY_DIALOG ||
                          ui_state == UI_STATE_MISSION_DEFEAT_DIALOG)
                             ? MISSION_END_DIALOG_X
                             : GAME_DIALOG_X;

            ((WarDialog *)current)->x = center_game_dialog_x(current, base_x);
        }
        option_begin_render(renderer);
        if (getenv("WAR_NATIVE_TEST_INFO_LINE_CLICK") && session_active &&
            is_gameplay_ui_state(ui_state) && !info_click_test_done) {
            input.mouse_x = option_screen_dest.x +
                            (GAME_MENU_INFO_X1 + 1) * UI_SCALE *
                                option_screen_dest.w / current_logical_w;
            input.mouse_y = option_screen_dest.y +
                            (GAME_MENU_INFO_Y1 + 1) * UI_SCALE *
                                option_screen_dest.h / current_logical_h;
            input.click = 1;
            info_click_test_done = 1;
            fprintf(stderr, "game menu: synthetic info line click\n");
        }
        {
            const char *gameplay_click =
                getenv("WAR_NATIVE_TEST_GAMEPLAY_CLICK");

            if (gameplay_click && session_active &&
                is_gameplay_ui_state(ui_state) &&
                !gameplay_click_test_done) {
                int click_x = 0;
                int click_y = 0;
                int click_button = 0;

                if (sscanf(gameplay_click, "%d,%d,%d", &click_x, &click_y,
                           &click_button) == 3) {
                    input.mouse_x = option_screen_dest.x +
                                    click_x * option_screen_dest.w /
                                        current_logical_w;
                    input.mouse_y = option_screen_dest.y +
                                    click_y * option_screen_dest.h /
                                        current_logical_h;
                    if (click_button) {
                        input.right_click = 1;
                    } else {
                        input.click = 1;
                    }
                    gameplay_click_test_done = 1;
                    fprintf(stderr,
                            "gameplay: synthetic click logical=%d,%d button=%d\n",
                            click_x, click_y, click_button);
                }
            }
        }
        if (option_screen_dest.w > 0 && option_screen_dest.h > 0) {
            logical_x = (input.mouse_x - option_screen_dest.x) *
                        current_logical_w / option_screen_dest.w;
            logical_y = (input.mouse_y - option_screen_dest.y) *
                        current_logical_h / option_screen_dest.h;
        } else {
            logical_x = 0;
            logical_y = 0;
        }
        if (option_mode != 0 && input.mouse_seen) {
            if (logical_x < 0) {
                logical_x = 0;
            } else if (logical_x >= current_logical_w) {
                logical_x = current_logical_w - 1;
            }
            if (logical_y < 0) {
                logical_y = 0;
            } else if (logical_y >= current_logical_h) {
                logical_y = current_logical_h - 1;
            }
        }
        gear_hover = ui_state == UI_STATE_MAIN &&
                     gear_hit(logical_x / UI_SCALE, logical_y / UI_SCALE);
        game_gear_hover = session_active && is_gameplay_ui_state(ui_state) &&
                          game_menu_info_hit(logical_x / UI_SCALE,
                                             logical_y / UI_SCALE);
        gameplay.menu_info_hover = game_gear_hover;
        if (getenv("WAR_NATIVE_DEBUG_INPUT") && session_active &&
            is_gameplay_ui_state(ui_state) && input.click) {
            fprintf(stderr, "game menu click: logical=%d,%d hit=%d\n",
                    logical_x, logical_y, game_gear_hover);
        }
        {
            const char *debug_test = getenv("WAR_NATIVE_TEST_DEBUG_MENU");

            if (session_active && debug_test && *debug_test) {
                if (debug_menu_test_step == 0 &&
                    is_gameplay_ui_state(ui_state)) {
                    input.debug_key = 1;
                    debug_menu_test_step = 1;
                } else if (debug_menu_test_step == 1 &&
                           ui_state == UI_STATE_GAME_DEBUG) {
                    input.key = debug_test[0];
                    debug_menu_test_step = 2;
                } else if (debug_menu_test_step == 2 &&
                           ui_state == UI_STATE_GAME_DEBUG &&
                           debug_test[1] != '\0') {
                    input.key = debug_test[1];
                    debug_menu_test_step = 3;
                }
            }
        }
        if (ui_state == UI_STATE_MAIN && input.click && gear_hover) {
            options_return_state = UI_STATE_MAIN;
            build_options_dialog();
            ui_state = UI_STATE_OPTIONS;
            current = &options_dialog;
            focus = 0;
            stable_hover = -1;
            hover = -1;
            input.click = 0;
        } else if (session_active && is_gameplay_ui_state(ui_state) &&
                   input.debug_key) {
            game_debug_return_state = ui_state;
            build_game_debug_dialog(&session);
            if (game_debug_ready) {
                ui_state = UI_STATE_GAME_DEBUG;
                fprintf(stderr, "debug menu: opened\n");
            }
            input.debug_key = 0;
        } else if (ui_state == UI_STATE_GAME_DEBUG &&
                   (input.debug_key || input.key == 27)) {
            resume_game(&ui_state, &game_debug_return_state);
            input.debug_key = 0;
            input.key = 0;
            input.click = 0;
            input.right_click = 0;
        } else if (session_active && is_gameplay_ui_state(ui_state) &&
                   input.pause_key) {
            open_game_menu(&session, war, war_size, session_active, &ui_state,
                           &game_menu_return_state);
            input.pause_key = 0;
        } else if (session_active && is_gameplay_ui_state(ui_state) &&
                   input.click && game_gear_hover) {
            fprintf(stderr, "game menu: info line click\n");
            open_game_menu(&session, war, war_size, session_active, &ui_state,
                           &game_menu_return_state);
            input.click = 0;
        } else if (ui_state == UI_STATE_MISSION_DEFEAT_DIALOG &&
                   input.key == 27) {
            enter_end_screen(&session, data_dir, war, war_size, &ui_state);
            input.key = 0;
        } else if (ui_state == UI_STATE_OPTIONS_KEYS &&
                   keys_capturing_slot >= 0 && input.key != 0) {
            int slot = keys_capturing_slot;

            if (input.key == 27) {
                keys_capturing_slot = -1;
            } else if (input.key == '\b') {
                option_building_keys[slot] = 0;
                keys_capturing_slot = -1;
                if (session_active) {
                    war_gameplay_set_building_keys(&gameplay,
                                                   option_building_keys);
                }
                save_host_settings();
            } else if (input.key >= 32 && input.key < 127 &&
                       input.key != '\r' && input.key != '\n') {
                int j;

                for (j = 0; j < WAR_BUILDING_BIND_COUNT; j++) {
                    if (j != slot && option_building_keys[j] == input.key) {
                        option_building_keys[j] = 0;
                    }
                }
                option_building_keys[slot] = input.key;
                keys_capturing_slot = -1;
                if (session_active) {
                    war_gameplay_set_building_keys(&gameplay,
                                                   option_building_keys);
                }
                save_host_settings();
            }
            rebuild_keys_dialog();
            current = options_dialog_for_state(ui_state);
            input.key = 0;
        } else if (ui_state == UI_STATE_OPTIONS_GRAPHICS && res_dropdown_open &&
                   input.key == 27) {
            res_dropdown_open = 0;
            rebuild_graphics_dialog();
            input.key = 0;
            input.click = 0;
            input.right_click = 0;
        } else if ((input.key == 27 || input.pause_key) &&
                   (ui_state == UI_STATE_GAME_MENU ||
                    is_game_menu_substate(ui_state) ||
                    is_options_state(ui_state))) {
            res_dropdown_open = 0;
            keys_capturing_slot = -1;
            if (ui_state == UI_STATE_GAME_MENU) {
                if (session_active) {
                    resume_game(&ui_state, &game_menu_return_state);
                }
            } else if (ui_state == UI_STATE_GAME_SAVE) {
                ui_state = game_save_return_state;
            } else if (ui_state == UI_STATE_GAME_LOAD) {
                if (mp_xfer.active) {
                    mp_xfer_cancel(&net);
                }
                ui_state = game_load_return_state;
            } else if (ui_state == UI_STATE_GAME_RESTART) {
                if (mp_restart_state == 1 || mp_restart_state == 2 ||
                    mp_restart_state == 4) {
                    uint32_t seq = mp_restart_state == 1 ? mp_restart_req_seq
                                                         : mp_restart_handled_seq;

                    mp_send_restart_ctrl(&net, MP_NET_PKT_RESTART_DECLINE,
                                         session.sim.local_seat, seq);
                    ui_state = (mp_restart_state == 2 || mp_restart_state == 4)
                                   ? UI_STATE_MAIN
                                   : UI_STATE_GAME_MENU;
                    mp_restart_state = 0;
                } else {
                    mp_restart_state = 0;
                    ui_state = UI_STATE_GAME_MENU;
                }
            } else if (is_game_menu_substate(ui_state)) {
                ui_state = UI_STATE_GAME_MENU;
            } else if (ui_state == UI_STATE_OPTIONS) {
                ui_state = options_return_state;
            } else if (ui_state == UI_STATE_OPTIONS_RESOLUTION) {
                ui_state = UI_STATE_OPTIONS_GRAPHICS;
            } else if (ui_state == UI_STATE_OPTIONS_KEYS) {
                ui_state = UI_STATE_OPTIONS_MISC;
            } else if (ui_state == UI_STATE_COOP_ROLES) {
                ui_state = coop_roles_return_state;
                if (ui_state == UI_STATE_LOBBY) {
                    build_coop_lobby_dialog(&lobby, &lobby_ready);
                }
            } else if (ui_state == UI_STATE_OPTIONS_GAMEPLAY &&
                       (options_return_state == UI_STATE_LOBBY ||
                        options_return_state == UI_STATE_LAN_GAME ||
                        options_return_state == UI_STATE_CUSTOM_GAME ||
                        options_return_state == UI_STATE_MISSIONS)) {
                ui_state = options_return_state;
                sync_new_exp_difficulty_limits(option_gameplay_new);
                if (ui_state == UI_STATE_CUSTOM_GAME) {
                    build_custom_game_dialog();
                } else if (ui_state == UI_STATE_MISSIONS) {
                    build_mission_dialog(&missions, mission_menu_race);
                } else if (ui_state == UI_STATE_LOBBY) {
                    coop_difficulty = (uint8_t)option_difficulty;
                    if (option_speed != coop_opts_snap_speed ||
                        option_pop_limit != coop_opts_snap_pop ||
                        option_gameplay_new != coop_opts_snap_gnew ||
                        coop_difficulty != coop_opts_snap_diff) {
                        coop_lobby_state.p1_ready = 0;
                        coop_lobby_state.p2_ready = 0;
                        coop_cancel_countdown(&net, net_ready, 1);
                        mp_send_sys_chat(
                            &net, net_ready, &coop_lobby_state,
                            COOP_NET_PKT_CHAT,
                            "HOST SET SPD:%d POP:%d AI:%s", option_speed,
                            option_pop_limit,
                            war_ai_difficulty_name(coop_difficulty));
                    }
                    if (coop_hosting && coop_peer_connected) {
                        coop_send_control_pkt(
                            &net, net_ready, COOP_NET_PKT_WELCOME,
                            (uint8_t)(coop_race & 1u), (uint8_t)coop_mission,
                            (uint16_t)coop_scenario_id(coop_race, coop_mission),
                            coop_seed, coop_difficulty, (uint8_t)option_speed,
                            coop_match_id);
                    }
                    build_coop_lobby_dialog(&lobby, &lobby_ready);
                } else {
                    lan_config.difficulty = (uint8_t)option_difficulty;
                    if (option_speed != lan_opts_snap_speed ||
                        option_pop_limit != lan_opts_snap_pop ||
                        option_gameplay_new != lan_opts_snap_gnew ||
                        option_difficulty != lan_opts_snap_diff) {
                        lan_lobby_state.p1_ready = 0;
                        lan_lobby_state.p2_ready = 0;
                        lan_cancel_countdown(&net, net_ready, 1);
                        mp_send_sys_chat(&net, net_ready, &lan_lobby_state,
                                         LAN_NET_PKT_CHAT,
                                         "HOST SET SPD:%d POP:%d %s",
                                         option_speed, option_pop_limit,
                                         gameplay_mode_label(
                                             option_gameplay_new));
                    }
                    if (lan_hosting && lan_peer_connected) {
                        lan_send_config_pkt(&net, net_ready, LAN_NET_PKT_WELCOME,
                                            &lan_config, 0, lan_seed,
                                            (uint8_t)option_speed, lan_match_id);
                    }
                    build_lan_lobby_dialog(&lan_lobby_dialog, &lan_lobby_ready);
                }
            } else {
                ui_state = UI_STATE_OPTIONS;
            }
            input.key = 0;
            input.pause_key = 0;
            input.click = 0;
            input.right_click = 0;
        }
        {
            const char *test_options = getenv("WAR_NATIVE_TEST_OPTIONS");

            if (frame == 0 && test_options && *test_options) {
                if (strcmp(test_options, "gear") == 0) {
                    options_return_state = UI_STATE_MAIN;
                    rebuild_options_dialog();
                    ui_state = UI_STATE_OPTIONS;
                } else {
                    if (!options_ready) {
                        rebuild_options_dialog();
                    }
                    if (strcmp(test_options, "graphics") == 0) {
                        rebuild_graphics_dialog();
                        ui_state = UI_STATE_OPTIONS_GRAPHICS;
                    } else if (strcmp(test_options, "resolution") == 0) {
                        rebuild_resolution_dialog();
                        ui_state = UI_STATE_OPTIONS_RESOLUTION;
                    } else if (strcmp(test_options, "audio") == 0) {
                        rebuild_audio_dialog();
                        ui_state = UI_STATE_OPTIONS_AUDIO;
                    } else if (strcmp(test_options, "gameplay") == 0) {
                        rebuild_gameplay_options_dialog();
                        ui_state = UI_STATE_OPTIONS_GAMEPLAY;
                    } else if (strcmp(test_options, "language") == 0) {
                        rebuild_language_dialog();
                        ui_state = UI_STATE_OPTIONS_LANGUAGE;
                    } else if (strcmp(test_options, "misc") == 0) {
                        rebuild_misc_dialog();
                        ui_state = UI_STATE_OPTIONS_MISC;
                    } else if (strcmp(test_options, "keys") == 0) {
                        rebuild_keys_dialog();
                        ui_state = UI_STATE_OPTIONS_KEYS;
                    }
                }
                fprintf(stderr, "options test: state=%s\n", test_options);
            }
        }
        if (is_options_state(ui_state) && options_dialog_for_state(ui_state)) {
            current = options_dialog_for_state(ui_state);
        } else if (ui_state == UI_STATE_GAME_MENU && game_menu_ready) {
            current = &game_menu_dialog;
        } else if (ui_state == UI_STATE_MAIN) {
            current = &menu;
        } else if (ui_state == UI_STATE_GAME_SAVE && game_save_ready) {
            current = &game_save_dialog;
        } else if (ui_state == UI_STATE_GAME_LOAD && game_load_ready) {
            current = &game_load_dialog;
        } else if (ui_state == UI_STATE_GAME_RESTART && game_restart_ready) {
            current = &game_restart_dialog;
        } else if (ui_state == UI_STATE_GAME_QUIT && game_quit_ready) {
            current = &game_quit_dialog;
        }
        if (ui_state == UI_STATE_GAME_MENU && !game_menu_test_action_done) {
            const char *game_menu_action =
                getenv("WAR_NATIVE_TEST_GAME_MENU_ACTION");

            if (game_menu_action && *game_menu_action) {
                activate = atoi(game_menu_action);
                game_menu_test_action_done = 1;
            }
        }
        if (is_game_menu_substate(ui_state) &&
            !game_menu_test_confirm_done) {
            const char *game_menu_confirm =
                getenv("WAR_NATIVE_TEST_GAME_MENU_CONFIRM");

            if (game_menu_confirm && *game_menu_confirm) {
                activate = atoi(game_menu_confirm);
                game_menu_test_confirm_done = 1;
            }
        }
        if (ui_state == UI_STATE_MISSIONS && !session_active) {
            if (input.key == 'U') {
                mission_unlock_debug = mission_unlock_debug == 1 ? 0 : 1;
                build_mission_dialog(&missions, mission_menu_race);
                missions_ready = 1;
                continue;
            }
            if (input.key == 27) {
                ui_state = UI_STATE_CAMPAIGN;
                continue;
            }
        }
        if (ui_state == UI_STATE_MISSION_OBJECTIVES && !session_active &&
            input.key == 27) {
            war_audio_stop_voices();
            war_audio_play_music(war, war_size, 0x1fu, 1);
            ui_state = missions_ready ? UI_STATE_MISSIONS : UI_STATE_CAMPAIGN;
            input.key = 0;
            continue;
        }
        if (ui_state == UI_STATE_CUSTOM_GAME && !session_active &&
            input.key == 27) {
            ui_state = UI_STATE_CAMPAIGN;
            input.key = 0;
            continue;
        }
        if ((ui_state == UI_STATE_CUSTOM_RACE ||
             ui_state == UI_STATE_CUSTOM_ARMY ||
             ui_state == UI_STATE_CUSTOM_MAP) && !session_active &&
            input.key == 27) {
            build_custom_game_dialog();
            ui_state = UI_STATE_CUSTOM_GAME;
            input.key = 0;
            continue;
        }
        if (ui_state == UI_STATE_GAME_TYPE && !session_active &&
            input.key == 27) {
            ui_state = UI_STATE_MAIN;
            input.key = 0;
            continue;
        }
        if (ui_state == UI_STATE_CAMPAIGN && !session_active &&
            input.key == 27) {
            ui_state = UI_STATE_MAIN;
            input.key = 0;
            continue;
        }
        if (ui_state == UI_STATE_MP_MODE && !session_active &&
            input.key == 27) {
            ui_state = UI_STATE_GAME_TYPE;
            input.key = 0;
            continue;
        }
        if (ui_state == UI_STATE_GAME_LOAD && !session_active && input.key == 27) {
            if (mp_xfer.active) {
                mp_xfer_cancel(&net);
            }
            ui_state = game_load_return_state;
            input.key = 0;
            continue;
        }
        if (net_ready && !session_active &&
            ui_state == UI_STATE_GAME_LOAD &&
            (game_load_return_state == UI_STATE_LOBBY ||
             game_load_return_state == UI_STATE_LAN_GAME)) {
            pump_mp_transfer_non_gameplay(&session, &session_active,
                                          &coop_active, &gameplay, &net, war,
                                          war_size, &ui_state);
            if (session_active && is_gameplay_ui_state(ui_state)) {
                render_gameplay_synced(window, &renderer, &gameplay, ui_state, &session, session_active);
                option_present(renderer);
                pace_frame(frame_start_ms);
                frame++;
                continue;
            }
        }
        if (ui_state == UI_STATE_GAME_TYPE && !session_active) {
            if (mp_hub_name_editing) {
                if (input.key == 27) {
                    mp_hub_name_editing = 0;
                    if (!option_player_name[0]) {
                        snprintf(option_player_name, sizeof(option_player_name),
                                 "PLAYER");
                    }
                    save_host_settings();
                    input.key = 0;
                    continue;
                }
                {
                    size_t nlen = strlen(option_player_name);
                    int nchanged = 0;

                    if (input.text_input[0] != '\0') {
                        const char *s = input.text_input;

                        while (*s && nlen < WAR_PLAYER_NAME_MAX) {
                            unsigned char ch = (unsigned char)*s++;

                            if (ch >= 32 && ch < 127) {
                                option_player_name[nlen++] = (char)ch;
                                option_player_name[nlen] = '\0';
                                nchanged = 1;
                            }
                        }
                    }
                    if (input.key == '\b') {
                        if (nlen > 0u) {
                            option_player_name[nlen - 1u] = '\0';
                            nchanged = 1;
                        }
                    } else if (input.key == '\r' || input.key == '\n') {
                        mp_hub_name_editing = 0;
                        if (!option_player_name[0]) {
                            snprintf(option_player_name,
                                     sizeof(option_player_name), "PLAYER");
                        }
                        nchanged = 1;
                    }
                    input.key = 0;
                    if (nchanged) {
                        save_host_settings();
                    }
                }
            }
        }
        if (ui_state == UI_STATE_ONLINE && !session_active) {
            if (input.key == 27) {
                if (online_state.code_editing) {
                    online_state.code_editing = 0;
                    build_online_dialog(&online_dialog, &online_ready);
                } else {
                    online_close_ctrl();
                    build_mp_mode_dialog(&mp_mode_dialog, &mp_mode_ready, 1,
                                         NULL);
                    ui_state = UI_STATE_MP_MODE;
                }
                input.key = 0;
                continue;
            }
            if (online_state.code_editing) {
                size_t clen = strlen(online_state.join_code);
                int cchanged = 0;

                if (input.text_input[0] != '\0') {
                    const char *s = input.text_input;

                    while (*s && clen < WAR_RLY_CODE_LEN) {
                        unsigned char ch = (unsigned char)*s++;

                        if (isalnum(ch)) {
                            online_state.join_code[clen++] =
                                (char)toupper(ch);
                            online_state.join_code[clen] = '\0';
                            cchanged = 1;
                        }
                    }
                }
                if (input.key == '\b') {
                    if (clen > 0u) {
                        online_state.join_code[clen - 1u] = '\0';
                        cchanged = 1;
                    }
                } else if (input.key == '\r' || input.key == '\n') {
                    online_state.code_editing = 0;
                    if (online_state.join_code[0]) {
                        online_send_join_req(online_state.join_code);
                    }
                    cchanged = 1;
                }
                input.key = 0;
                if (cchanged) {
                    build_online_dialog(&online_dialog, &online_ready);
                }
            }
            pump_online_browser(&net, &net_ready, &lobby, &lobby_ready,
                                &ui_state);
            if (ui_state == UI_STATE_ONLINE && online_ready) {
                current = &online_dialog;
            } else if (ui_state == UI_STATE_LOBBY && lobby_ready) {
                current = &lobby;
            } else if (ui_state == UI_STATE_LAN_GAME && lan_lobby_ready) {
                current = &lan_lobby_dialog;
            }
        }
        if (ui_state == UI_STATE_OPTIONS_GAMEPLAY && !session_active) {
            if (options_return_state == UI_STATE_LOBBY) {
                pump_coop_lobby(&session, &session_active, &coop_active,
                                &gameplay, &net, &net_ready, &lobby,
                                &lobby_ready, &ui_state, war, war_size);
            } else if (options_return_state == UI_STATE_LAN_GAME) {
                pump_lan_lobby(&session, &session_active, &coop_active,
                               &gameplay, &net, &net_ready, &lan_lobby_dialog,
                               &lan_lobby_ready, &ui_state, war, war_size);
            }
        }
        if (ui_state == UI_STATE_LOBBY && !session_active) {
            if (input.key == 27) {
                if (coop_ip_editing) {
                    coop_ip_editing = 0;
                    build_coop_lobby_dialog(&lobby, &lobby_ready);
                } else if (coop_lobby_state.chat_editing) {
                    coop_lobby_state.chat_editing = 0;
                    build_coop_lobby_dialog(&lobby, &lobby_ready);
                } else {
                    int was_online = online_session_active;

                    coop_close_net(&net, &net_ready, (uint8_t)coop_role);
                    if (was_online) {
                        enter_online_browser(&ui_state, WAR_RLY_MODE_COOP);
                    } else {
                        mp_mode_is_online = 0;
                        build_mp_mode_dialog(&mp_mode_dialog, &mp_mode_ready, 0,
                                             NULL);
                        ui_state = UI_STATE_MP_MODE;
                    }
                }
                input.key = 0;
                continue;
            }
            if (coop_ip_editing) {
                size_t len = strlen(coop_join_ip);
                int ip_changed = 0;

                if (input.text_input[0] != '\0') {
                    const char *s = input.text_input;

                    while (*s && len < 15u) {
                        if ((*s >= '0' && *s <= '9') || *s == '.') {
                            coop_join_ip[len++] = *s;
                            coop_join_ip[len] = '\0';
                            ip_changed = 1;
                        }
                        s++;
                    }
                } else if ((input.key >= '0' && input.key <= '9') ||
                           input.key == '.') {
                    if (len < 15u) {
                        coop_join_ip[len] = (char)input.key;
                        coop_join_ip[len + 1u] = '\0';
                        ip_changed = 1;
                    }
                }
                if (input.key == '\b') {
                    if (len > 0u) {
                        coop_join_ip[len - 1u] = '\0';
                        ip_changed = 1;
                    }
                } else if (input.key == '\r' || input.key == '\n') {
                    coop_ip_editing = 0;
                    ip_changed = 1;
                }
                if (ip_changed) {
                    build_coop_lobby_dialog(&lobby, &lobby_ready);
                }
                input.key = 0;
            } else if (coop_lobby_state.chat_editing) {
                size_t clen = strlen(coop_lobby_state.chat_input);
                int cchanged = 0;

                if (input.text_input[0] != '\0') {
                    const char *s = input.text_input;

                    while (*s && clen < WAR_MP_CHAT_TEXT_MAX) {
                        coop_lobby_state.chat_input[clen++] = *s++;
                        coop_lobby_state.chat_input[clen] = '\0';
                        cchanged = 1;
                    }
                }
                if (input.key == '\b') {
                    if (clen > 0u) {
                        coop_lobby_state.chat_input[clen - 1u] = '\0';
                        cchanged = 1;
                    }
                } else if (input.key == '\r' || input.key == '\n') {
                    if (clen > 0u) {
                        uint8_t sender =
                            (uint8_t)(coop_role == COOP_ROLE_HOST ? 1u : 2u);

                        war_mp_lobby_chat_push(&coop_lobby_state, sender,
                                               coop_lobby_state.chat_input);
                        mp_send_chat_pkt(&net, net_ready, COOP_NET_PKT_CHAT,
                                         sender, coop_lobby_state.chat_input);
                        coop_lobby_state.chat_input[0] = '\0';
                    }
                    coop_lobby_state.chat_editing = 0;
                    cchanged = 1;
                }
                input.key = 0;
                if (cchanged) {
                    build_coop_lobby_dialog(&lobby, &lobby_ready);
                }
            } else if (input.key == 'T') {
                coop_lobby_state.chat_editing = 1;
                input.key = 0;
                build_coop_lobby_dialog(&lobby, &lobby_ready);
            }
            if (!coop_env_auto_done && net_mode_from_env() != WAR_NET_MODE_NONE) {
                WarNetMode emode = net_mode_from_env();
                const char *h = getenv("WAR_NET_HOST");

                coop_env_auto_done = 1;
                if (emode == WAR_NET_MODE_HOST) {
                    coop_begin_host(&net, &net_ready, &lobby, &lobby_ready);
                } else if (emode == WAR_NET_MODE_CLIENT) {
                    if (h && *h) {
                        snprintf(coop_join_ip, sizeof(coop_join_ip), "%s", h);
                    }
                    coop_begin_join(&net, &net_ready, &lobby, &lobby_ready);
                }
            }
            pump_coop_lobby(&session, &session_active, &coop_active, &gameplay,
                            &net, &net_ready, &lobby, &lobby_ready, &ui_state,
                            war, war_size);
            if (session_active) {
                issue_test_command(&session);
                render_gameplay_synced(window, &renderer, &gameplay, ui_state, &session, session_active);
                option_present(renderer);
                pace_frame(frame_start_ms);
                frame++;
                continue;
            }
            if (lobby_ready) {
                current = &lobby;
            }
        }
        if (is_options_state(ui_state) &&
            options_return_state == UI_STATE_LOBBY && !session_active) {
            pump_coop_lobby(&session, &session_active, &coop_active, &gameplay,
                            &net, &net_ready, &lobby, &lobby_ready, &ui_state,
                            war, war_size);
            if (session_active) {
                issue_test_command(&session);
                render_gameplay_synced(window, &renderer, &gameplay, ui_state, &session, session_active);
                option_present(renderer);
                pace_frame(frame_start_ms);
                frame++;
                continue;
            }
        }
        if (ui_state == UI_STATE_LAN_GAME && !session_active) {
            if (input.key == 27) {
                if (lan_ip_editing) {
                    lan_ip_editing = 0;
                    build_lan_lobby_dialog(&lan_lobby_dialog, &lan_lobby_ready);
                } else if (lan_lobby_state.chat_editing) {
                    lan_lobby_state.chat_editing = 0;
                    build_lan_lobby_dialog(&lan_lobby_dialog, &lan_lobby_ready);
                } else {
                    int was_online = online_session_active;

                    lan_close_net(&net, &net_ready, (uint8_t)lan_role);
                    if (was_online) {
                        enter_online_browser(&ui_state, WAR_RLY_MODE_SKIRMISH);
                    } else {
                        mp_mode_is_online = 0;
                        build_mp_mode_dialog(&mp_mode_dialog, &mp_mode_ready, 0,
                                             NULL);
                        ui_state = UI_STATE_MP_MODE;
                    }
                }
                input.key = 0;
                continue;
            }
            if (lan_ip_editing) {
                size_t len = strlen(lan_join_ip);
                int ip_changed = 0;

                if (input.text_input[0] != '\0') {
                    const char *s = input.text_input;

                    while (*s && len < 15u) {
                        if ((*s >= '0' && *s <= '9') || *s == '.') {
                            lan_join_ip[len++] = *s;
                            lan_join_ip[len] = '\0';
                            ip_changed = 1;
                        }
                        s++;
                    }
                } else if ((input.key >= '0' && input.key <= '9') ||
                           input.key == '.') {
                    if (len < 15u) {
                        lan_join_ip[len] = (char)input.key;
                        lan_join_ip[len + 1u] = '\0';
                        ip_changed = 1;
                    }
                }
                if (input.key == '\b') {
                    if (len > 0u) {
                        lan_join_ip[len - 1u] = '\0';
                        ip_changed = 1;
                    }
                } else if (input.key == '\r' || input.key == '\n') {
                    lan_ip_editing = 0;
                    ip_changed = 1;
                }
                if (ip_changed) {
                    build_lan_lobby_dialog(&lan_lobby_dialog, &lan_lobby_ready);
                }
                input.key = 0;
            } else if (lan_lobby_state.chat_editing) {
                size_t clen = strlen(lan_lobby_state.chat_input);
                int cchanged = 0;

                if (input.text_input[0] != '\0') {
                    const char *s = input.text_input;

                    while (*s && clen < WAR_MP_CHAT_TEXT_MAX) {
                        lan_lobby_state.chat_input[clen++] = *s++;
                        lan_lobby_state.chat_input[clen] = '\0';
                        cchanged = 1;
                    }
                }
                if (input.key == '\b') {
                    if (clen > 0u) {
                        lan_lobby_state.chat_input[clen - 1u] = '\0';
                        cchanged = 1;
                    }
                } else if (input.key == '\r' || input.key == '\n') {
                    if (clen > 0u) {
                        uint8_t sender =
                            (uint8_t)(lan_role == COOP_ROLE_HOST ? 1u : 2u);

                        war_mp_lobby_chat_push(&lan_lobby_state, sender,
                                               lan_lobby_state.chat_input);
                        mp_send_chat_pkt(&net, net_ready, LAN_NET_PKT_CHAT,
                                         sender, lan_lobby_state.chat_input);
                        lan_lobby_state.chat_input[0] = '\0';
                    }
                    lan_lobby_state.chat_editing = 0;
                    cchanged = 1;
                }
                input.key = 0;
                if (cchanged) {
                    build_lan_lobby_dialog(&lan_lobby_dialog, &lan_lobby_ready);
                }
            } else if (input.key == 'T') {
                lan_lobby_state.chat_editing = 1;
                input.key = 0;
                build_lan_lobby_dialog(&lan_lobby_dialog, &lan_lobby_ready);
            }
            if (!lan_env_auto_done && net_mode_from_env() != WAR_NET_MODE_NONE) {
                WarNetMode emode = net_mode_from_env();
                const char *h = getenv("WAR_NET_HOST");

                lan_env_auto_done = 1;
                if (emode == WAR_NET_MODE_HOST) {
                    lan_begin_host(&net, &net_ready, &lan_lobby_dialog,
                                   &lan_lobby_ready);
                } else if (emode == WAR_NET_MODE_CLIENT) {
                    if (h && *h) {
                        snprintf(lan_join_ip, sizeof(lan_join_ip), "%s", h);
                    }
                    lan_begin_join(&net, &net_ready, &lan_lobby_dialog,
                                   &lan_lobby_ready);
                }
            }
            pump_lan_lobby(&session, &session_active, &coop_active, &gameplay,
                           &net, &net_ready, &lan_lobby_dialog,
                           &lan_lobby_ready, &ui_state, war, war_size);
            if (session_active) {
                issue_test_command(&session);
                render_gameplay_synced(window, &renderer, &gameplay, ui_state, &session, session_active);
                option_present(renderer);
                pace_frame(frame_start_ms);
                frame++;
                continue;
            }
            if (lan_lobby_ready) {
                current = &lan_lobby_dialog;
            }
        }
        if ((ui_state == UI_STATE_LAN_ARMY || ui_state == UI_STATE_LAN_MAP) &&
            !session_active && input.key == 27) {
            custom_sub_for_lan = 0;
            build_lan_lobby_dialog(&lan_lobby_dialog, &lan_lobby_ready);
            ui_state = UI_STATE_LAN_GAME;
            input.key = 0;
            continue;
        }
        if (intro_active) {
            const char *intro_test_frames = getenv("WAR_NATIVE_TEST_INTRO_FRAMES");
            int skip = 0;
            uint32_t now = SDL_GetTicks();
            uint32_t dt = now - intro_last_tick;

            intro_last_tick = now;
            if (dt > 100u) {
                dt = 100u;
            }
            if (intro_test_frames && *intro_test_frames &&
                atoi(intro_test_frames) > 0 &&
                (int)intro_frame_count >= atoi(intro_test_frames)) {
                skip = 1;
            }
            if (input.key == 27) {
                skip = 1;
                input.key = 0;
            } else if (now >= intro_input_lock_until) {
                if (input.key == '\r' || input.key == '\n' ||
                    input.key == ' ' || input.click || input.right_click) {
                    skip = 1;
                }
            }
            if (skip) {
                finish_intro_sequence(war, war_size, 1);
                ui_state = UI_STATE_MAIN;
                focus = 0;
                stable_hover = -1;
                hover = -1;
                continue;
            }
            draw_intro_screen(renderer);
            option_present(renderer);
            if (screenshot_path && frame == screenshot_frame) {
                if (war_render_dump_bmp(renderer, screenshot_path)) {
                    fprintf(stderr, "screenshot: %s\n", screenshot_path);
                } else {
                    fprintf(stderr, "screenshot: failed %s\n", screenshot_path);
                }
            }
            if (!advance_intro_sequence(data_dir, war, war_size, dt)) {
                finish_intro_sequence(war, war_size, 0);
                ui_state = UI_STATE_MAIN;
                focus = 0;
                stable_hover = -1;
                hover = -1;
            } else {
                intro_frame_count++;
            }
            pace_frame(frame_start_ms);
            frame++;
            continue;
        }
        if (ui_state == UI_STATE_MISSION_OBJECTIVES && !session_active &&
            coop_briefing_pending) {
            pump_coop_obj_net(&session, &session_active, &coop_active,
                              &gameplay, &net, net_ready, &lobby,
                              &lobby_ready, &ui_state, war, war_size);
            if (session_active) {
                render_gameplay_synced(window, &renderer, &gameplay, ui_state,
                                       &session, session_active);
                option_present(renderer);
                pace_frame(frame_start_ms);
                frame++;
                continue;
            }
            if (ui_state == UI_STATE_LOBBY && lobby_ready) {
                current = &lobby;
            }
            if (input.key == 27) {
                uint8_t ab[8] = {COOP_NET_PKT_OBJ_ABORT, coop_obj_seat, 0, 0,
                                 0, 0, 0, 0};

                war_net_send(&net, ab, sizeof(ab));
                coop_briefing_pending = 0;
                coop_obj_ready_self = 0;
                coop_obj_ready_peer = 0;
                war_audio_stop_voices();
                war_audio_play_music(war, war_size, 0x1fu, 1);
                ui_state = UI_STATE_LOBBY;
                build_coop_lobby_dialog(&lobby, &lobby_ready);
                input.key = 0;
                continue;
            }
        }
        if (briefing_active) {
            const char *briefing_mode = getenv("WAR_NATIVE_TEST_BRIEFING");
            const char *briefing_frames = getenv("WAR_NATIVE_TEST_BRIEFING_FRAMES");
            int skip = briefing_mode && strcmp(briefing_mode, "skip") == 0;
            uint32_t now = SDL_GetTicks();
            uint32_t dt = now - briefing_last_tick;

            if (coop_briefing_pending) {
                pump_coop_obj_net(&session, &session_active, &coop_active,
                                  &gameplay, &net, net_ready, &lobby,
                                  &lobby_ready, &ui_state, war, war_size);
                if (!briefing_active) {
                    frame++;
                    continue;
                }
            }
            briefing_last_tick = now;
            if (dt > 100u) {
                dt = 100u;
            }
            if (briefing_frames && *briefing_frames && atoi(briefing_frames) > 0 &&
                (int)briefing_frame_count >= atoi(briefing_frames)) {
                skip = 1;
            }
            if (input.key == 27) {
                skip = 1;
                input.key = 0;
            } else if (now >= briefing_input_lock_until) {
                if (input.key == '\r' || input.key == '\n' || input.key == ' ' ||
                    input.click || input.right_click) {
                    skip = 1;
                }
            }
            draw_briefing_screen(renderer, cursors_ready[0], &cursors[0],
                                 logical_x, logical_y);
            option_present(renderer);
            if (screenshot_path && frame == screenshot_frame) {
                if (war_render_dump_bmp(renderer, screenshot_path)) {
                    fprintf(stderr, "screenshot: %s\n", screenshot_path);
                } else {
                    fprintf(stderr, "screenshot: failed %s\n", screenshot_path);
                }
            }
            if (screenshot_path && briefing_shot_frame >= 0 &&
                (int)briefing_frame_count == briefing_shot_frame) {
                if (war_render_dump_bmp(renderer, screenshot_path)) {
                    fprintf(stderr, "briefing screenshot: frame=%d phase=%d movie=%u path=%s\n",
                            briefing_shot_frame, (int)briefing_phase,
                            briefing_clip.current, screenshot_path);
                } else {
                    fprintf(stderr, "briefing screenshot: failed %s\n", screenshot_path);
                }
            }
            if (getenv("WAR_NATIVE_DEBUG_BRIEFING") &&
                (briefing_phase == BRIEF_PHASE_TEXT ||
                 briefing_phase == BRIEF_PHASE_SLIDE) &&
                briefing_scroll_y != briefing_last_logged_scroll) {
                briefing_last_logged_scroll = briefing_scroll_y;
                fprintf(stderr,
                        "briefing slide: phase=%d y=%d bottom=%d target=%d lines=%d step=%d frame=%d\n",
                        (int)briefing_phase, briefing_scroll_y,
                        briefing_text_bottom(),
                        briefing_phase == BRIEF_PHASE_TEXT
                            ? BRIEF_TEXT_TARGET_BOTTOM : BRIEF_SLIDE_TARGET_BOTTOM,
                        briefing_line_count, briefing_step_b,
                        (int)briefing_frame_count);
            }
            if (getenv("WAR_NATIVE_DEBUG_BRIEFING") && briefing_phase == BRIEF_PHASE_MOVIE &&
                briefing_clip.current != briefing_last_logged_frame) {
                briefing_last_logged_frame = briefing_clip.current;
                fprintf(stderr, "briefing movie frame: %u/%u ms=%u\n",
                        briefing_clip.current, briefing_clip.count,
                        briefing_movie_ms);
            }
            if (!skip) {
                briefing_credit_ms += dt;
                while (briefing_credit_ms >= BRIEF_CREDIT_MS) {
                    briefing_credit_ms -= BRIEF_CREDIT_MS;
                    briefing_credit_tick++;
                }
                if (briefing_phase == BRIEF_PHASE_TEXT ||
                    briefing_phase == BRIEF_PHASE_SLIDE) {
                    int target = briefing_phase == BRIEF_PHASE_TEXT
                                     ? BRIEF_TEXT_TARGET_BOTTOM
                                     : BRIEF_SLIDE_TARGET_BOTTOM;

                    briefing_phase_ms += dt;
                    while (briefing_phase_ms >= BRIEF_FRAME_MS) {
                        briefing_phase_ms -= BRIEF_FRAME_MS;
                        advance_briefing_slide(target);
                    }
                    if (briefing_text_bottom() <= target) {
                        briefing_phase_ms = 0;
                        if (briefing_phase == BRIEF_PHASE_TEXT) {
                            briefing_phase = BRIEF_PHASE_SLIDE;
                            briefing_clip.current = 0;
                            fprintf(stderr,
                                    "briefing phase: slide bottom=%d frames=%u speed=%ums\n",
                                    briefing_text_bottom(), briefing_clip.count,
                                    (unsigned)briefing_clip.speed_ms);
                        } else {
                            briefing_phase = BRIEF_PHASE_MOVIE;
                            briefing_movie_ms = 0;
                            briefing_clip.current = 0;
                            fprintf(stderr,
                                    "briefing phase: movie frames=%u speed=%ums\n",
                                    briefing_clip.count,
                                    (unsigned)briefing_clip.speed_ms);
                        }
                    }
                } else {
                    uint32_t frame_ms = briefing_clip.speed_ms ? briefing_clip.speed_ms : 71u;

                    briefing_movie_ms += dt;
                    while (briefing_movie_ms >= frame_ms &&
                           briefing_clip.current + 1 < briefing_clip.count) {
                        briefing_movie_ms -= frame_ms;
                        briefing_clip.current++;
                    }
                    if (briefing_clip.current + 1 >= briefing_clip.count &&
                        briefing_movie_ms >= frame_ms &&
                        !war_audio_voice_active()) {
                        skip = 1;
                    }
                }
            }
            if (skip) {
                unsigned int scen = briefing_scenario;
                const char *obj_test = getenv("WAR_NATIVE_TEST_OBJECTIVES");
                int show_obj = coop_briefing_pending ||
                               !(briefing_mode &&
                                 strcmp(briefing_mode, "skip") == 0) ||
                               (obj_test && *obj_test);

                if (show_obj &&
                    build_mission_objectives_dialog(war, war_size, scen)) {
                    finish_campaign_briefing(&session, &session_active,
                                             &coop_active, war, war_size, 0);
                    ui_state = UI_STATE_MISSION_OBJECTIVES;
                    focus = 0;
                    stable_hover = -1;
                    hover = -1;
                } else if (coop_briefing_pending) {
                    coop_briefing_pending = 0;
                    finish_campaign_briefing(&session, &session_active,
                                             &coop_active, war, war_size, 0);
                    start_coop_campaign_session(
                        &session, &session_active, &coop_active, &gameplay, war,
                        war_size, coop_obj_scenario, coop_obj_seat,
                        coop_obj_seed, coop_obj_diff, 1);
                    ui_state = UI_STATE_MAIN;
                } else {
                    finish_campaign_briefing(&session, &session_active,
                                             &coop_active, war, war_size, 1);
                }
            } else {
                briefing_frame_count++;
            }
            pace_frame(frame_start_ms);
            frame++;
            continue;
        }
        if (ui_state == UI_STATE_END_SCREEN && end_screen.active) {
            const char *end_test = getenv("WAR_NATIVE_TEST_END_SCREEN");
            int exit_end = 0;

            if (net_ready && net.ready) {
                pump_mp_transfer_non_gameplay(&session, &session_active,
                                              &coop_active, &gameplay, &net,
                                              war, war_size, &ui_state);
                if (ui_state != UI_STATE_END_SCREEN || !end_screen.active) {
                    pace_frame(frame_start_ms);
                    frame++;
                    continue;
                }
            }
            update_end_screen(war, war_size);
            draw_end_screen(renderer);
            option_present(renderer);
            if (screenshot_path && frame == screenshot_frame) {
                if (war_render_dump_bmp(renderer, screenshot_path)) {
                    fprintf(stderr, "screenshot: %s\n", screenshot_path);
                } else {
                    fprintf(stderr, "screenshot: failed %s\n", screenshot_path);
                }
            }
            if (end_test && strcmp(end_test, "skip") == 0) {
                exit_end = 1;
            } else if (!(end_test && strcmp(end_test, "stay") == 0) &&
                       SDL_GetTicks() >= end_screen.input_unlock_ms &&
                       (input.click || input.right_click || input.key != 0)) {
                exit_end = 1;
            }
            if (exit_end) {
                finish_end_screen(&session, &session_active, &coop_active,
                                  &net, &net_ready, war, war_size, data_dir,
                                  &ui_state);
            }
            pace_frame(frame_start_ms);
            frame++;
            continue;
        }
        if (session_active && !game_menu_test_opened &&
            getenv("WAR_NATIVE_TEST_GAME_MENU")) {
            open_game_menu(&session, war, war_size, session_active, &ui_state,
                           &game_menu_return_state);
            game_menu_test_opened = 1;
        }
        if (ui_state == UI_STATE_GAME_MENU && !game_options_test_opened) {
            const char *game_options_page =
                getenv("WAR_NATIVE_TEST_GAME_OPTIONS");

            if (game_options_page && *game_options_page) {
                options_return_state = UI_STATE_GAME_MENU;
                if (strcmp(game_options_page, "graphics") == 0) {
                    build_game_graphics_dialog();
                    ui_state = UI_STATE_OPTIONS_GRAPHICS;
                } else if (strcmp(game_options_page, "resolution") == 0) {
                    build_game_resolution_dialog();
                    ui_state = UI_STATE_OPTIONS_RESOLUTION;
                } else if (strcmp(game_options_page, "audio") == 0) {
                    build_game_audio_dialog();
                    ui_state = UI_STATE_OPTIONS_AUDIO;
                } else if (strcmp(game_options_page, "gameplay") == 0) {
                    build_game_gameplay_options_dialog();
                    ui_state = UI_STATE_OPTIONS_GAMEPLAY;
                } else if (strcmp(game_options_page, "language") == 0) {
                    build_game_language_dialog();
                    ui_state = UI_STATE_OPTIONS_LANGUAGE;
                } else if (strcmp(game_options_page, "misc") == 0) {
                    build_game_misc_dialog();
                    ui_state = UI_STATE_OPTIONS_MISC;
                } else if (strcmp(game_options_page, "keys") == 0) {
                    build_game_keys_dialog();
                    ui_state = UI_STATE_OPTIONS_KEYS;
                } else {
                    build_game_options_dialog();
                    ui_state = UI_STATE_OPTIONS;
                }
                {
                    WarDialog *test_dialog = options_dialog_for_state(ui_state);

                    fprintf(stderr,
                            "game options test: page=%s origin=%d,%d items=%d art=%04x\n",
                            game_options_page, test_dialog->x, test_dialog->y,
                            test_dialog->count,
                            test_dialog->count ? test_dialog->items[0].art : 0);
                }
                game_options_test_opened = 1;
            }
        }
        if (session_active && is_gameplay_ui_state(ui_state)) {
            int control_key_handled;
            const char *score_page_env = getenv("WAR_NATIVE_TEST_SCORE_PAGE");

            if (score_page_env && *score_page_env && session.tick < 2) {
                int p = atoi(score_page_env);

                if (p >= 0 && p <= 3) {
                    session.score.page = (uint8_t)p;
                }
            }
            if (input.score_page_key >= 1 && input.score_page_key <= 4) {
                uint8_t target_page = (uint8_t)(input.score_page_key - 1);

                if (target_page > 0 && session.score.page == target_page) {
                    session.score.page = 0;
                } else {
                    session.score.page = target_page;
                }
                war_audio_play_sfx(war, war_size, 0x1e7u);
                fprintf(stderr, "score page: %u\n", (unsigned)session.score.page);
                input.score_page_key = 0;
            }
            if (input.speed_delta != 0) {
                if (!session.sim.coop_mode && !lan_session_active &&
                    !net_ready && !coop_active) {
                    char sbuf[48];
                    char lbl[32];

                    set_game_speed(option_speed + input.speed_delta * 5);
                    format_speed_label(option_speed, lbl, sizeof(lbl));
                    snprintf(sbuf, sizeof(sbuf),
                             war_loc_get("hud.status.speed_fmt", "SPEED: %s"),
                             lbl);
                    war_gameplay_set_status_notice(&gameplay, sbuf, -1);
                }
                input.speed_delta = 0;
            }
            if (input.key == 'P' || input.key == 'p') {
                if (session.sim.coop_mode && mp_restart_freeze_sec == 0) {
                    war_packet_enqueue_order(&session.packets, 0, 0, 0,
                                             WAR_ORDER_PAUSE);
                    input.key = 0;
                    fprintf(stderr, "co-op pause toggle requested\n");
                } else if (!coop_active && !net_ready && !lan_session_active &&
                           !session.sim.coop_mode && option_gameplay_new) {
                    gameplay.paused = !gameplay.paused;
                    reset_sim_clock();
                    input.key = 0;
                    fprintf(stderr, "gameplay pause: %d\n", gameplay.paused);
                }
            }
            if (session.sim.coop_mode || lan_session_active) {
                gameplay.paused = session.sim.paused ? 1 : 0;
            }
            control_key_handled = gameplay.paused
                                      ? 0
                                      : war_controls_handle_key_ex(
                                            &gameplay.controls, &gameplay,
                                            input.key, input.ctrl_held,
                                            input.shift_held);

            if (input.key == 27 && !control_key_handled) {
                open_game_menu(&session, war, war_size, session_active,
                               &ui_state, &game_menu_return_state);
                input.key = 0;
                if (ui_state == UI_STATE_GAME_MENU && game_menu_ready) {
                    WarUiRenderer game_ui = ui;

                    current = &game_menu_dialog;
                    focus = 0;
                    stable_hover = -1;
                    hover = -1;
                    if (session.palette) {
                        memcpy(game_ui.palette, session.palette, WAR_PALETTE_SIZE);
                    }
                    render_gameplay_synced(window, &renderer, &gameplay, ui_state, &session, session_active);
                    war_render_dialog_overlay(renderer, current, -1, 0,
                                              &game_ui, UI_SCALE);
                    if (cursors_ready[0]) {
                        war_cursor_draw(renderer, &cursors[0],
                                        logical_x - cursors[0].hot_x * UI_SCALE,
                                        logical_y - cursors[0].hot_y * UI_SCALE,
                                        game_ui.palette, UI_SCALE);
                    }
                    option_present(renderer);
                    pace_frame(frame_start_ms);
                    frame++;
                    continue;
                }
            } else {
                if (!gameplay.paused) {
                    if (input.click) {
                        war_controls_handle_click(&gameplay.controls, &gameplay,
                                                  logical_x, logical_y, 0,
                                                  input.ctrl_held,
                                                  input.shift_held);
                    }
                    if (input.right_click) {
                        war_controls_handle_click(&gameplay.controls, &gameplay,
                                                  logical_x, logical_y, 1,
                                                  input.ctrl_held,
                                                  input.shift_held);
                    }
                }
                war_gameplay_update(&gameplay, &input, logical_x, logical_y,
                                    current_logical_w, current_logical_h);
                war_controls_update(&gameplay.controls, &gameplay, &input,
                                    logical_x, logical_y);
                if (!gameplay.paused || session.sim.coop_mode ||
                    lan_session_active) {
                    if (net_ready && !session.packets.lockstep_enabled) {
                        war_packet_enqueue_idle(&session.packets,
                                                war_sim_sync_id(&session.sim));
                    }
                    pump_net(&session, &session_active, &coop_active, &gameplay,
                             &net, war, war_size, &ui_state);
                    if (!mp_xfer.active && session_active &&
                        is_gameplay_ui_state(ui_state)) {
                        advance_session_frame(&session);
                    }
                }
                if (getenv("WAR_NATIVE_DEBUG_GAMEPLAY") && frame % 60 == 0) {
                    const WarSimUnit *unit = NULL;
                    const WarSimUnit *target = NULL;

                    if (session.sim.selected_count > 0) {
                        unit = &session.sim.units[session.sim.selected[0]];
                    }
                    if (unit && unit->target_ref > 0 &&
                        unit->target_ref <= WAR_SIM_MAX_UNITS) {
                        target = &session.sim.units[unit->target_ref - 1];
                    }
                    fprintf(stderr,
                            "game speed: setting=%d tick=%u host_frame=%d "
                            "px=%d py=%d order=%u target=%u hp=%u "
                            "target_hp=%u target_active=%u\n",
                            option_speed, session.tick, frame,
                            unit ? unit->px : -1, unit ? unit->py : -1,
                            unit ? unit->order : 0,
                            unit ? unit->target_ref : 0,
                            unit ? unit->hp : 0,
                            target ? target->hp : 0,
                            target ? target->active : 0);
                }
                if (handle_campaign_result(&session, &session_active, frame) &&
                    !campaign_auto_limit()) {
                    if (session.net_play_flag || lan_session_active ||
                        (session.sim.coop_mode &&
                         net_mode_from_env() != WAR_NET_MODE_NONE)) {
                        enter_end_screen(&session, data_dir, war, war_size,
                                         &ui_state);
                    } else if (session.mission.result == WAR_MISSION_VICTORY) {
                        if (load_mission_victory_dialog(war, war_size,
                                                        session.player_race)) {
                            ui_state = UI_STATE_MISSION_VICTORY_DIALOG;
                        } else {
                            enter_end_screen(&session, data_dir, war, war_size,
                                             &ui_state);
                        }
                    } else if (session.mission.result == WAR_MISSION_DEFEAT) {
                        if (load_mission_defeat_dialog(war, war_size,
                                                       session.player_race)) {
                            ui_state = UI_STATE_MISSION_DEFEAT_DIALOG;
                        } else {
                            enter_end_screen(&session, data_dir, war, war_size,
                                             &ui_state);
                        }
                    }
                    if (!is_gameplay_ui_state(ui_state)) {
                        render_gameplay_synced(window, &renderer, &gameplay, ui_state, &session, session_active);
                        option_present(renderer);
                        pace_frame(frame_start_ms);
                        frame++;
                        continue;
                    }
                }
                if (campaign_state.pending &&
                    (input.key == '\r' || input.key == '\n' ||
                     (campaign_auto_limit() &&
                      (unsigned int)frame >= campaign_state.pending_frame))) {
                    apply_campaign_transition(&session, &session_active,
                                              &coop_active, war, war_size,
                                              data_dir);
                }
                if (net_ready && session_active) {
                    if (pending_save.active && frame % 30 == 0) {
                        war_packet_enqueue_save_ready(&session.packets,
                                                      pending_save.checksum);
                    }
                    if (session.packets.save_ready_count > 0) {
                        uint32_t ready = session.packets.save_ready_checksum;

                        session.packets.save_ready_count = 0;
                        if (war_packet_enqueue_save_ack(&session.packets, ready)) {
                            fprintf(stderr, "save sync: ready=%08x acked\n", ready);
                        }
                    }
                    if (pending_save.active && session.packets.save_ack_count > 0) {
                        uint32_t ack = session.packets.save_ack_checksum;

                        session.packets.save_ack_count = 0;
                        if (ack != pending_save.checksum) {
                            fprintf(stderr,
                                    "save sync: checksum mismatch local=%08x peer=%08x\n",
                                    pending_save.checksum, ack);
                            memset(&pending_save, 0, sizeof(pending_save));
                        } else {
                            char action[16];

                            snprintf(action, sizeof(action), "%s",
                                     pending_save.action);
                            apply_save_now(&session, &session_active, &coop_active,
                                           war, war_size, action, pending_save.path,
                                           pending_save.slot);
                            memset(&pending_save, 0, sizeof(pending_save));
                        }
                    }
                }
                if (session_active) {
                    render_gameplay_synced(window, &renderer, &gameplay, ui_state, &session, session_active);
                    draw_campaign_overlay(renderer);
                    draw_gameplay_cursor(renderer, &gameplay, &session,
                                         cursors, cursors_ready, ui.palette,
                                         logical_x, logical_y);
                    option_present(renderer);
                    if (screenshot_path && frame == screenshot_frame) {
                        if (war_render_dump_bmp(renderer, screenshot_path)) {
                            fprintf(stderr, "screenshot: %s\n", screenshot_path);
                        } else {
                            fprintf(stderr, "screenshot: failed %s\n",
                                    screenshot_path);
                        }
                    }
                    if (net_ready && frame % 120 == 0) {
                        fprintf(stderr, "net tick: sent=%d received=%d sync_error=%d\n",
                                net.sent, net.received, session.packets.sync_error);
                    }
                    pace_frame(frame_start_ms);
                    frame++;
                    continue;
                }
            }
        } else if (session_active &&
                   (session.sim.coop_mode || lan_session_active ||
                    session.net_play_flag) &&
                   is_game_dialog_ui_state(ui_state)) {
            if (session.sim.coop_mode || lan_session_active) {
                gameplay.paused = session.sim.paused ? 1 : 0;
            }
            if (net_ready && !session.packets.lockstep_enabled) {
                war_packet_enqueue_idle(&session.packets,
                                        war_sim_sync_id(&session.sim));
            }
            pump_net(&session, &session_active, &coop_active, &gameplay, &net,
                     war, war_size, &ui_state);
            if (!mp_xfer.active && session_active) {
                advance_session_frame(&session);
                if (session.sim.coop_mode && ui_state == UI_STATE_COOP_ROLES &&
                    session.sim.local_seat != 0 &&
                    memcmp(coop_unit_roles, session.sim.coop_unit_roles,
                           WAR_COOP_ROLE_COUNT) != 0) {
                    memcpy(coop_unit_roles, session.sim.coop_unit_roles,
                           WAR_COOP_ROLE_COUNT);
                    rebuild_coop_roles_dialog();
                }
                if (handle_campaign_result(&session, &session_active, frame) &&
                    !campaign_auto_limit()) {
                    if (session.net_play_flag || lan_session_active ||
                        (session.sim.coop_mode &&
                         net_mode_from_env() != WAR_NET_MODE_NONE)) {
                        enter_end_screen(&session, data_dir, war, war_size,
                                         &ui_state);
                    } else if (session.mission.result == WAR_MISSION_VICTORY &&
                               load_mission_victory_dialog(
                                   war, war_size, session.player_race)) {
                        ui_state = UI_STATE_MISSION_VICTORY_DIALOG;
                    } else if (session.mission.result == WAR_MISSION_DEFEAT &&
                               load_mission_defeat_dialog(
                                   war, war_size, session.player_race)) {
                        ui_state = UI_STATE_MISSION_DEFEAT_DIALOG;
                    } else {
                        enter_end_screen(&session, data_dir, war, war_size,
                                         &ui_state);
                    }
                }
            }
            if (session_active && is_gameplay_ui_state(ui_state)) {
                render_gameplay_synced(window, &renderer, &gameplay, ui_state,
                                       &session, session_active);
                option_present(renderer);
                pace_frame(frame_start_ms);
                frame++;
                continue;
            }
        }
        if (current->count && focus >= current->count) {
            focus = 0;
        }
        if (!(ui_state == UI_STATE_OPTIONS_GRAPHICS && res_dropdown_open)) {
            if (current->count && input.scroll_dy < 0) {
                focus = (focus + current->count - 1) % current->count;
            } else if (current->count && input.scroll_dy > 0) {
                focus = (focus + 1) % current->count;
            }
        }
        if (stable_hover >= current->count) {
            stable_hover = -1;
        }
        if (ui_state == UI_STATE_OPTIONS_GRAPHICS && res_dropdown_open) {
            raw_hover = -1;
            stable_hover = -1;
            hover = -1;
        } else {
            raw_hover = war_dialog_hit(current, logical_x / UI_SCALE,
                                       logical_y / UI_SCALE,
                                       current->x, current->y);
            if (raw_hover >= 0) {
                stable_hover = raw_hover;
            }
            hover = raw_hover >= 0 ? raw_hover : stable_hover;
        }
        if (getenv("WAR_NATIVE_DEBUG_INPUT") &&
            (logical_x != last_mouse_x || logical_y != last_mouse_y ||
             hover != last_hover)) {
            fprintf(stderr, "input: mouse=%d,%d hover=%d focus=%d\n",
                    logical_x, logical_y, hover, focus);
            last_mouse_x = logical_x;
            last_mouse_y = logical_y;
            last_hover = hover;
        }
        if (ui_state == UI_STATE_OPTIONS_AUDIO &&
            input.click && raw_hover >= 0 && raw_hover < 4) {
            audio_drag_index = raw_hover;
        }
        if (!input.mouse_held) {
            audio_drag_index = -1;
        }
        if (ui_state == UI_STATE_OPTIONS_AUDIO &&
            (input.click || input.right_click || input.mouse_held)) {
            int target = audio_drag_index >= 0
                             ? audio_drag_index
                             : (raw_hover >= 0 ? raw_hover : hover);

            if (target >= 0 && target < 4) {
                if (input.right_click) {
                    option_volumes[target] -= 10;
                } else {
                    int slider_x = logical_x / UI_SCALE -
                                   (current->x + current->items[target].x);
                    int value = slider_x * 100 / current->items[target].w;

                    option_volumes[target] = value;
                }
                if (option_volumes[target] < 0) {
                    option_volumes[target] = 0;
                }
                if (option_volumes[target] > 100) {
                    option_volumes[target] = 100;
                }
                war_audio_set_volumes(option_volumes[0], option_volumes[1],
                                      option_volumes[2], option_volumes[3]);
                save_host_settings();
                rebuild_audio_dialog();
                current = options_dialog_for_state(ui_state);
                fprintf(stderr, "audio option: %s=%d\n",
                        option_volume_names[target], option_volumes[target]);
                input.click = 0;
                input.right_click = 0;
            }
        }
        if (ui_state == UI_STATE_OPTIONS_AUDIO &&
            (input.scroll_dx != 0 ||
             (input.scroll_dy != 0 && raw_hover >= 0 && raw_hover < 4))) {
            int target = raw_hover >= 0 && raw_hover < 4
                             ? raw_hover
                             : (hover >= 0 ? hover : focus);

            if (target >= 0 && target < 4) {
                int delta =
                    input.scroll_dx != 0 ? input.scroll_dx : -input.scroll_dy;

                option_volumes[target] += delta * 10;
                if (option_volumes[target] < 0) {
                    option_volumes[target] = 0;
                }
                if (option_volumes[target] > 100) {
                    option_volumes[target] = 100;
                }
                war_audio_set_volumes(option_volumes[0], option_volumes[1],
                                      option_volumes[2], option_volumes[3]);
                save_host_settings();
                rebuild_audio_dialog();
                current = options_dialog_for_state(ui_state);
                fprintf(stderr, "audio option: %s=%d\n",
                        option_volume_names[target], option_volumes[target]);
            }
            input.scroll_dx = 0;
        }
        if (ui_state == UI_STATE_OPTIONS_GAMEPLAY && input.click &&
            !mp_gameplay_options_locked() &&
            item_is_speed(current, raw_hover)) {
            speed_drag_index = raw_hover;
        }
        if (ui_state == UI_STATE_OPTIONS_MISC && input.click &&
            item_is_scroll_speed(current, raw_hover)) {
            scroll_drag_index = raw_hover;
        }
        if (!input.mouse_held) {
            speed_drag_index = -1;
            scroll_drag_index = -1;
        }
        if (ui_state == UI_STATE_OPTIONS_GRAPHICS && res_dropdown_open) {
            int mx = logical_x / UI_SCALE;
            int my = logical_y / UI_SCALE;
            int rx = 0;
            int ry = 0;
            int rw = 0;
            int rh = 0;
            int vis = 0;

            res_dropdown_layout(current, &rx, &ry, &rw, &rh, &vis);
            if (input.scroll_dy != 0) {
                res_dropdown_scroll += (input.scroll_dy > 0 ? 1 : -1);
                res_dropdown_clamp_scroll(vis);
                input.scroll_dy = 0;
            }
            if (input.click) {
                if (mx >= rx + rw - 11 && mx < rx + rw &&
                    my >= ry && my < ry + rh) {
                    res_dropdown_scroll += (my < ry + rh / 2) ? -1 : 1;
                    res_dropdown_clamp_scroll(vis);
                    war_audio_play_sfx(war, war_size, 0x1e7u);
                } else if (mx >= rx && mx < rx + rw - 11 &&
                           my >= ry + 2 && my < ry + 2 + vis * 15) {
                    int row = (my - (ry + 2)) / 15;

                    if (row >= 0 && res_dropdown_scroll + row < OPTION_SIZE_COUNT) {
                        option_size = option_size_order[res_dropdown_scroll + row];
                        res_dropdown_open = 0;
                        apply_graphics_mode(window, renderer);
                        sync_logical_frame_size(
                            window, &renderer,
                            desired_logical_width(ui_state, session_active),
                            &session, session_active);
                        save_host_settings();
                        rebuild_graphics_dialog();
                        current = options_dialog_for_state(ui_state);
                        war_audio_play_sfx(war, war_size, 0x1e7u);
                    }
                } else {
                    res_dropdown_open = 0;
                    rebuild_graphics_dialog();
                    current = options_dialog_for_state(ui_state);
                    war_audio_play_sfx(war, war_size, 0x1e7u);
                }
                input.click = 0;
                input.right_click = 0;
            }
            hover = -1;
            stable_hover = -1;
        }
        if (ui_state == UI_STATE_OPTIONS_GAMEPLAY &&
            !mp_gameplay_options_locked() &&
            (input.click || input.mouse_held) &&
            (speed_drag_index >= 0 || item_is_speed(current, raw_hover))) {
            int index = speed_drag_index >= 0
                            ? speed_drag_index
                            : (raw_hover >= 0 ? raw_hover : focus);
            int slider_x = 0;
            int value = option_speed;

            if (index >= 0 && index < current->count &&
                current->items[index].w > 0) {
                slider_x = logical_x / UI_SCALE -
                           (current->x + current->items[index].x);
                value = SPEED_MIN +
                        (slider_x * (SPEED_MAX - SPEED_MIN) +
                         current->items[index].w / 2) /
                            current->items[index].w;
            }
            set_game_speed(value);
            rebuild_gameplay_options_dialog();
            current = options_dialog_for_state(ui_state);
            input.click = 0;
            input.right_click = 0;
        }
        if (ui_state == UI_STATE_OPTIONS_GAMEPLAY &&
            !mp_gameplay_options_locked() && input.right_click &&
            item_is_speed(current, hover >= 0 ? hover : focus)) {
            set_game_speed(option_speed - 5);
            rebuild_gameplay_options_dialog();
            current = options_dialog_for_state(ui_state);
            input.right_click = 0;
        }
        if (ui_state == UI_STATE_OPTIONS_GAMEPLAY &&
            !mp_gameplay_options_locked() &&
            (input.scroll_dx != 0 ||
             (input.scroll_dy != 0 && item_is_speed(current, raw_hover))) &&
            item_is_speed(current, raw_hover >= 0 ? raw_hover : focus)) {
            int delta = input.scroll_dx != 0 ? input.scroll_dx : -input.scroll_dy;

            set_game_speed(option_speed + delta * 5);
            rebuild_gameplay_options_dialog();
            current = options_dialog_for_state(ui_state);
            input.scroll_dx = 0;
        }
        if (ui_state == UI_STATE_OPTIONS_MISC &&
            (input.click || input.mouse_held) &&
            (scroll_drag_index >= 0 || item_is_scroll_speed(current, raw_hover))) {
            int index = scroll_drag_index >= 0
                            ? scroll_drag_index
                            : (raw_hover >= 0 ? raw_hover : focus);
            int is_key = (index >= 0 && index < current->count &&
                          current->items[index].code ==
                              OPTION_KEY_SCROLL_SPEED_CODE);
            int slider_x = 0;
            int value = is_key ? option_key_scroll_speed : option_scroll_speed;

            if (index >= 0 && index < current->count &&
                current->items[index].w > 0) {
                slider_x = logical_x / UI_SCALE -
                           (current->x + current->items[index].x);
                value = 5 + (slider_x * 95 + current->items[index].w / 2) /
                                current->items[index].w;
            }
            if (is_key) {
                set_key_scroll_speed(value);
            } else {
                set_scroll_speed(value);
            }
            rebuild_misc_dialog();
            current = options_dialog_for_state(ui_state);
            input.click = 0;
            input.right_click = 0;
        }
        if (ui_state == UI_STATE_OPTIONS_MISC && input.right_click &&
            item_is_scroll_speed(current, hover >= 0 ? hover : focus)) {
            int idx = hover >= 0 ? hover : focus;

            if (current->items[idx].code == OPTION_KEY_SCROLL_SPEED_CODE) {
                set_key_scroll_speed(option_key_scroll_speed - 5);
            } else {
                set_scroll_speed(option_scroll_speed - 5);
            }
            rebuild_misc_dialog();
            current = options_dialog_for_state(ui_state);
            input.right_click = 0;
        }
        if (ui_state == UI_STATE_OPTIONS_MISC &&
            (input.scroll_dx != 0 ||
             (input.scroll_dy != 0 &&
              item_is_scroll_speed(current, raw_hover))) &&
            item_is_scroll_speed(current, raw_hover >= 0 ? raw_hover : focus)) {
            int idx = raw_hover >= 0 ? raw_hover : focus;
            int delta = input.scroll_dx != 0 ? input.scroll_dx : -input.scroll_dy;

            if (current->items[idx].code == OPTION_KEY_SCROLL_SPEED_CODE) {
                set_key_scroll_speed(option_key_scroll_speed + delta * 5);
            } else {
                set_scroll_speed(option_scroll_speed + delta * 5);
            }
            rebuild_misc_dialog();
            current = options_dialog_for_state(ui_state);
            input.scroll_dx = 0;
        }
        if (ui_state == UI_STATE_OPTIONS_KEYS && input.right_click &&
            raw_hover >= 0 && raw_hover < current->count &&
            current->items[raw_hover].code >= OPTION_KEYS_ROW_CODE &&
            current->items[raw_hover].code <
                OPTION_KEYS_ROW_CODE + WAR_BUILDING_BIND_COUNT) {
            int slot = (int)(current->items[raw_hover].code -
                             OPTION_KEYS_ROW_CODE);

            option_building_keys[slot] = 0;
            keys_capturing_slot = -1;
            if (session_active) {
                war_gameplay_set_building_keys(&gameplay, option_building_keys);
            }
            save_host_settings();
            rebuild_keys_dialog();
            current = options_dialog_for_state(ui_state);
            input.right_click = 0;
        }
        if (ui_state == UI_STATE_CUSTOM_MAP || ui_state == UI_STATE_LAN_MAP) {
            int mx = logical_x / UI_SCALE;
            int my = logical_y / UI_SCALE;
            int in_list = mx >= CUSTOM_MAP_LIST_X &&
                          mx < CUSTOM_MAP_LIST_X + CUSTOM_MAP_LIST_W &&
                          my >= DIALOG_ORIGIN_Y + CUSTOM_MAP_LIST_Y &&
                          my < DIALOG_ORIGIN_Y + CUSTOM_MAP_LIST_Y +
                                   CUSTOM_MAP_LIST_H;
            int list_count = custom_map_group_count(custom_temp_map_group);

            if (input.click && in_list) {
                int row = (my - (DIALOG_ORIGIN_Y + CUSTOM_MAP_LIST_Y + 4)) / 10;

                if (row >= 0 && row < list_count) {
                    custom_temp_map_index = (uint8_t)row;
                    war_audio_play_sfx(war, war_size, 0x1e7u);
                }
                input.click = 0;
            }
            if (input.scroll_dy != 0 && in_list) {
                int next = (int)custom_temp_map_index +
                           (input.scroll_dy > 0 ? 1 : -1);

                if (next < 0) {
                    next = 0;
                }
                if (next >= list_count) {
                    next = list_count - 1;
                }
                custom_temp_map_index = (uint8_t)next;
                input.scroll_dy = 0;
            }
        }
        if (input.click && raw_hover >= 0) {
            activate = raw_hover;
        } else if (input.key == '\r' || input.key == '\n') {
            activate = focus;
        } else if (input.key) {
            activate = hotkey_index(current, input.key);
        } else if (test_sequence) {
            int sequence_index = sequence_activation(test_sequence, test_step);
            if (sequence_index >= 0) {
                activate = sequence_index;
                test_step++;
            }
        } else if (test_activate && frame < 2) {
            activate = atoi(test_activate);
        }
        if (activate >= 0) {
            code = current->items[activate].code;
            log_activation(current, activate);
            war_audio_play_sfx(war, war_size, 0x1e7u);
            if (ui_state == UI_STATE_MAIN && code == 0) {
                build_campaign_dialog(&campaign, &campaign_ready);
                if (campaign_ready) {
                    ui_state = UI_STATE_CAMPAIGN;
                }
            } else if (ui_state == UI_STATE_MAIN && code == 1) {
                game_load_return_state = UI_STATE_MAIN;
                save_status_notice[0] = '\0';
                build_slot_dialog(&game_load_dialog, &game_load_ready, 0, 0,
                                  NULL);
                if (game_load_ready) {
                    ui_state = UI_STATE_GAME_LOAD;
                    focus = 0;
                    stable_hover = -1;
                }
            } else if (ui_state == UI_STATE_MAIN && code == 2) {
                if (start_intro_sequence(data_dir, war, war_size)) {
                    focus = 0;
                    stable_hover = -1;
                    hover = -1;
                    continue;
                }
            } else if (ui_state == UI_STATE_MAIN && code == 4) {
                war_net_local_ipv4(coop_local_ip, sizeof(coop_local_ip));
                build_multiplayer_dialog(&game_type, &game_type_ready, NULL);
                if (game_type_ready) {
                    ui_state = UI_STATE_GAME_TYPE;
                }
            } else if (ui_state == UI_STATE_MAIN && code == 3) {
                fprintf(stderr, "quit to DOS: exiting\n");
                running = 0;
            } else if (ui_state == UI_STATE_OPTIONS &&
                       code == OPTION_GRAPHICS_CODE) {
                rebuild_graphics_dialog();
                ui_state = UI_STATE_OPTIONS_GRAPHICS;
            } else if (ui_state == UI_STATE_OPTIONS &&
                       code == OPTION_AUDIO_CODE) {
                rebuild_audio_dialog();
                ui_state = UI_STATE_OPTIONS_AUDIO;
            } else if (ui_state == UI_STATE_OPTIONS &&
                       code == OPTION_GAMEPLAY_CODE) {
                rebuild_gameplay_options_dialog();
                ui_state = UI_STATE_OPTIONS_GAMEPLAY;
            } else if (ui_state == UI_STATE_OPTIONS &&
                       code == OPTION_LANGUAGE_CODE) {
                rebuild_language_dialog();
                ui_state = UI_STATE_OPTIONS_LANGUAGE;
            } else if (ui_state == UI_STATE_OPTIONS &&
                       code == OPTION_MISC_CODE) {
                rebuild_misc_dialog();
                ui_state = UI_STATE_OPTIONS_MISC;
            } else if (ui_state == UI_STATE_OPTIONS &&
                       code == OPTION_COOP_ROLES_CODE) {
                if (session_active && session.sim.coop_mode &&
                    session.sim.local_seat != 0) {
                    memcpy(coop_unit_roles, session.sim.coop_unit_roles,
                           WAR_COOP_ROLE_COUNT);
                }
                coop_roles_return_state = UI_STATE_OPTIONS;
                rebuild_coop_roles_dialog();
                ui_state = UI_STATE_COOP_ROLES;
            } else if (ui_state == UI_STATE_OPTIONS &&
                       code == OPTION_BACK_CODE) {
                ui_state = options_return_state;
            } else if (ui_state == UI_STATE_OPTIONS_GRAPHICS &&
                       code == OPTION_BACK_CODE) {
                res_dropdown_open = 0;
                ui_state = UI_STATE_OPTIONS;
            } else if (ui_state == UI_STATE_OPTIONS_GRAPHICS &&
                       code >= OPTION_MODE_BASE && code <= OPTION_MODE_BASE + 2) {
                res_dropdown_open = 0;
                option_mode = (int)(code - OPTION_MODE_BASE);
                apply_graphics_mode(window, renderer);
                sync_logical_frame_size(
                    window, &renderer,
                    desired_logical_width(ui_state, session_active),
                    &session, session_active);
                save_host_settings();
                rebuild_graphics_dialog();
            } else if (ui_state == UI_STATE_OPTIONS_GRAPHICS &&
                       code == OPTION_RESOLUTION_CODE) {
                int vis = 0;

                res_dropdown_layout(current, NULL, NULL, NULL, NULL, &vis);
                res_dropdown_open = !res_dropdown_open;
                if (res_dropdown_open) {
                    res_dropdown_center_current(vis);
                }
                rebuild_graphics_dialog();
            } else if (ui_state == UI_STATE_OPTIONS_GRAPHICS &&
                       code == OPTION_GRAPHICS_STYLE_CODE) {
                res_dropdown_open = 0;
                option_graphics_new = option_graphics_new ? 0 : 1;
                if (session_active) {
                    war_gameplay_set_graphics_mode(&gameplay,
                                                   option_graphics_new);
                }
                sync_logical_frame_size(
                    window, &renderer,
                    desired_logical_width(ui_state, session_active),
                    &session, session_active);
                save_host_settings();
                rebuild_graphics_dialog();
                fprintf(stderr, "graphics mode style: %s\n",
                        option_graphics_new ? "NEW" : "CLASSIC");
            } else if (ui_state == UI_STATE_OPTIONS_GRAPHICS &&
                       code == OPTION_GRAPHICS_SCALE_CODE) {
                res_dropdown_open = 0;
                option_graphics_scale = (option_graphics_scale + 1) % 3;
                if (vk_presenter) {
                    war_vulkan_set_scale_mode(vk_presenter,
                                              option_graphics_scale);
                } else {
                    apply_sdl_scale_mode(renderer, option_screen_texture,
                                         option_graphics_scale);
                }
                option_update_screen_dest(window);
                sync_logical_frame_size(
                    window, &renderer,
                    desired_logical_width(ui_state, session_active),
                    &session, session_active);
                save_host_settings();
                rebuild_graphics_dialog();
                fprintf(stderr, "graphics scaling: %s (dest=%d,%d %dx%d)\n",
                        graphics_scale_name(option_graphics_scale),
                        option_screen_dest.x, option_screen_dest.y,
                        option_screen_dest.w, option_screen_dest.h);
            } else if (ui_state == UI_STATE_OPTIONS_RESOLUTION &&
                       code == OPTION_BACK_CODE) {
                ui_state = UI_STATE_OPTIONS_GRAPHICS;
            } else if (ui_state == UI_STATE_OPTIONS_RESOLUTION &&
                       code >= OPTION_SIZE_BASE &&
                       code < OPTION_SIZE_BASE +
                              sizeof(option_sizes) / sizeof(option_sizes[0])) {
                option_size = (int)(code - OPTION_SIZE_BASE);
                apply_graphics_mode(window, renderer);
                save_host_settings();
                rebuild_graphics_dialog();
                rebuild_resolution_dialog();
                ui_state = UI_STATE_OPTIONS_GRAPHICS;
            } else if (ui_state == UI_STATE_OPTIONS_AUDIO &&
                       code == OPTION_BACK_CODE) {
                ui_state = UI_STATE_OPTIONS;
            } else if (ui_state == UI_STATE_OPTIONS_AUDIO &&
                       code >= OPTION_VOLUME_BASE &&
                       code < OPTION_VOLUME_BASE + 4) {
                int index = (int)(code - OPTION_VOLUME_BASE);

                option_volumes[index] += 10;
                if (option_volumes[index] > 100) {
                    option_volumes[index] = 100;
                }
                war_audio_set_volumes(option_volumes[0], option_volumes[1],
                                      option_volumes[2], option_volumes[3]);
                save_host_settings();
                rebuild_audio_dialog();
                fprintf(stderr, "audio option: %s=%d\n",
                        option_volume_names[index], option_volumes[index]);
            } else if (ui_state == UI_STATE_OPTIONS_LANGUAGE &&
                       code == OPTION_BACK_CODE) {
                ui_state = UI_STATE_OPTIONS;
            } else if (ui_state == UI_STATE_OPTIONS_LANGUAGE &&
                       code >= OPTION_LANG_BASE &&
                       code < OPTION_LANG_BASE + OPTION_LANG_COUNT) {
                option_language = (int)(code - OPTION_LANG_BASE);
                war_loc_set_language(data_dir,
                                     option_language == 1 ? "de" : "en");
                save_host_settings();
                rebuild_language_dialog();
                rebuild_options_dialog();
                fprintf(stderr, "language option: %s\n",
                        option_language_names[option_language]);
            } else if (ui_state == UI_STATE_OPTIONS_MISC &&
                       code == OPTION_BACK_CODE) {
                ui_state = UI_STATE_OPTIONS;
            } else if (ui_state == UI_STATE_OPTIONS_MISC &&
                       code == OPTION_CONTROLS_CODE) {
                option_controls_new = option_controls_new ? 0 : 1;
                if (session_active) {
                    war_gameplay_set_controls(&gameplay, option_controls_new);
                }
                save_host_settings();
                rebuild_misc_dialog();
                fprintf(stderr, "controls option: %s\n",
                        option_controls_new ? "NEW" : "CLASSIC");
            } else if (ui_state == UI_STATE_OPTIONS_MISC &&
                       code == OPTION_KEYBINDINGS_CODE) {
                keys_capturing_slot = -1;
                rebuild_keys_dialog();
                ui_state = UI_STATE_OPTIONS_KEYS;
            } else if (ui_state == UI_STATE_OPTIONS_MISC &&
                       code == OPTION_SCROLL_SPEED_CODE) {
                set_scroll_speed(option_scroll_speed + 5);
                rebuild_misc_dialog();
            } else if (ui_state == UI_STATE_OPTIONS_MISC &&
                       code == OPTION_KEY_SCROLL_SPEED_CODE) {
                set_key_scroll_speed(option_key_scroll_speed + 5);
                rebuild_misc_dialog();
            } else if (ui_state == UI_STATE_OPTIONS_GAMEPLAY &&
                       code == OPTION_BACK_CODE) {
                if (options_return_state == UI_STATE_LOBBY ||
                    options_return_state == UI_STATE_LAN_GAME ||
                    options_return_state == UI_STATE_CUSTOM_GAME ||
                    options_return_state == UI_STATE_MISSIONS) {
                    ui_state = options_return_state;
                    sync_new_exp_difficulty_limits(option_gameplay_new);
                    if (ui_state == UI_STATE_CUSTOM_GAME) {
                        build_custom_game_dialog();
                    } else if (ui_state == UI_STATE_MISSIONS) {
                        build_mission_dialog(&missions, mission_menu_race);
                    } else if (ui_state == UI_STATE_LOBBY) {
                        coop_difficulty = (uint8_t)option_difficulty;
                        if (option_speed != coop_opts_snap_speed ||
                            option_pop_limit != coop_opts_snap_pop ||
                            option_gameplay_new != coop_opts_snap_gnew ||
                            coop_difficulty != coop_opts_snap_diff) {
                            coop_lobby_state.p2_ready = 0;
                            coop_cancel_countdown(&net, net_ready, 0);
                            mp_send_sys_chat(
                                &net, net_ready, &coop_lobby_state,
                                COOP_NET_PKT_CHAT,
                                "HOST SET SPD:%d POP:%d AI:%s", option_speed,
                                option_pop_limit,
                                war_ai_difficulty_name(coop_difficulty));
                        }
                        if (coop_hosting && coop_peer_connected) {
                            coop_send_control_pkt(
                                &net, net_ready, COOP_NET_PKT_WELCOME,
                                (uint8_t)(coop_race & 1u),
                                (uint8_t)coop_mission,
                                (uint16_t)coop_scenario_id(coop_race,
                                                           coop_mission),
                                coop_seed, coop_difficulty,
                                (uint8_t)option_speed, coop_match_id);
                        }
                        build_coop_lobby_dialog(&lobby, &lobby_ready);
                    } else {
                        lan_config.difficulty = (uint8_t)option_difficulty;
                        if (option_speed != lan_opts_snap_speed ||
                            option_pop_limit != lan_opts_snap_pop ||
                            option_gameplay_new != lan_opts_snap_gnew ||
                            option_difficulty != lan_opts_snap_diff) {
                            lan_lobby_state.p2_ready = 0;
                            lan_cancel_countdown(&net, net_ready, 0);
                            mp_send_sys_chat(
                                &net, net_ready, &lan_lobby_state,
                                LAN_NET_PKT_CHAT,
                                "HOST SET SPD:%d POP:%d %s", option_speed,
                                option_pop_limit,
                                gameplay_mode_label(option_gameplay_new));
                        }
                        if (lan_hosting && lan_peer_connected) {
                            lan_send_config_pkt(
                                &net, net_ready, LAN_NET_PKT_WELCOME,
                                &lan_config, 0, lan_seed,
                                (uint8_t)option_speed, lan_match_id);
                        }
                        build_lan_lobby_dialog(&lan_lobby_dialog,
                                               &lan_lobby_ready);
                    }
                } else {
                    ui_state = UI_STATE_OPTIONS;
                }
            } else if (ui_state == UI_STATE_OPTIONS_GAMEPLAY &&
                       code == OPTION_GAMEPLAY_MODE_CODE) {
                if (!mp_gameplay_options_locked() && !gameplay_mode_locked()) {
                    option_gameplay_new =
                        cycle_gameplay_mode(option_gameplay_new);
                    sync_new_exp_difficulty_limits(option_gameplay_new);
                    save_host_settings();
                    rebuild_gameplay_options_dialog();
                    fprintf(stderr, "gameplay mode option: %s\n",
                            gameplay_mode_label(option_gameplay_new));
                    if (option_gameplay_new == WAR_GAMEPLAY_NEW_EXPERIENCE) {
                        open_new_exp_warning(&ui_state);
                    }
                }
            } else if (ui_state == UI_STATE_OPTIONS_GAMEPLAY &&
                       code == OPTION_DIFFICULTY_CODE) {
                if (!mp_gameplay_options_locked() && !difficulty_option_locked()) {
                    int mode = gameplay_mode_locked() && gameplay.session != NULL
                                   ? (int)gameplay.session->sim.gameplay_new
                                   : option_gameplay_new;

                    option_difficulty =
                        cycle_difficulty_for_mode(option_difficulty, 1, mode);
                    if (session_active) {
                        war_sim_set_difficulty(&session.sim,
                                               (uint8_t)option_difficulty);
                    }
                    save_host_settings();
                    rebuild_gameplay_options_dialog();
                    fprintf(stderr, "difficulty option: %s\n",
                            war_ai_difficulty_name((uint8_t)option_difficulty));
                }
            } else if (ui_state == UI_STATE_OPTIONS_GAMEPLAY &&
                       code == OPTION_POP_LIMIT_CODE) {
                if (!mp_gameplay_options_locked()) {
                    option_pop_limit = next_pop_limit(option_pop_limit);
                    if (session_active && !session.sim.coop_mode &&
                        !lan_session_active && !net_ready) {
                        war_sim_set_pop_limit(&session.sim,
                                              (uint16_t)option_pop_limit);
                    }
                    save_host_settings();
                    rebuild_gameplay_options_dialog();
                    fprintf(stderr, "pop limit option: %d\n", option_pop_limit);
                }
            } else if (ui_state == UI_STATE_OPTIONS_GAMEPLAY &&
                       code == OPTION_SPEED_CODE) {
                if (!mp_gameplay_options_locked()) {
                    set_game_speed(option_speed + 5);
                    rebuild_gameplay_options_dialog();
                }
            } else if (ui_state == UI_STATE_OPTIONS_KEYS &&
                       code == OPTION_BACK_CODE) {
                keys_capturing_slot = -1;
                ui_state = UI_STATE_OPTIONS_MISC;
            } else if (ui_state == UI_STATE_OPTIONS_KEYS &&
                       code >= OPTION_KEYS_ROW_CODE &&
                       code < OPTION_KEYS_ROW_CODE + WAR_BUILDING_BIND_COUNT) {
                int slot = (int)(code - OPTION_KEYS_ROW_CODE);

                keys_capturing_slot = (keys_capturing_slot == slot) ? -1 : slot;
                rebuild_keys_dialog();
                fprintf(stderr, "keybindings: capture slot=%d (%s)\n", slot,
                        option_key_rows[slot]);
            } else if (ui_state == UI_STATE_COOP_ROLES &&
                       code == OPTION_BACK_CODE) {
                ui_state = coop_roles_return_state;
                if (ui_state == UI_STATE_LOBBY) {
                    build_coop_lobby_dialog(&lobby, &lobby_ready);
                }
            } else if (ui_state == UI_STATE_COOP_ROLES &&
                       ((code >= OPTION_COOP_ROLE_BASE &&
                         code < OPTION_COOP_ROLE_BASE + WAR_COOP_ROLE_COUNT) ||
                        code == OPTION_COOP_ROLE_RESET)) {
                int can_edit = session_active
                                   ? (session.sim.coop_mode &&
                                      session.sim.local_seat == 0)
                                   : (coop_role == COOP_ROLE_HOST);

                if (can_edit) {
                    if (code == OPTION_COOP_ROLE_RESET) {
                        memset(coop_unit_roles, 0, sizeof(coop_unit_roles));
                    } else {
                        int role_idx = (int)(code - OPTION_COOP_ROLE_BASE);

                        coop_unit_roles[role_idx] =
                            (uint8_t)((coop_unit_roles[role_idx] + 1u) % 3u);
                    }
                    if (session_active && session.sim.coop_mode) {
                        if (session.packets.lockstep_enabled) {
                            int16_t rx = (int16_t)(
                                (coop_unit_roles[0] & 3u) |
                                ((coop_unit_roles[1] & 3u) << 2) |
                                ((coop_unit_roles[2] & 3u) << 4) |
                                ((coop_unit_roles[3] & 3u) << 6));
                            int16_t ry = (int16_t)(coop_unit_roles[4] & 3u);

                            war_packet_enqueue_order(&session.packets, rx, ry, 0,
                                                     WAR_ORDER_COOP_ROLES);
                        } else {
                            war_sim_set_coop_roles(&session.sim,
                                                   coop_unit_roles);
                        }
                    } else if (coop_hosting && coop_peer_connected) {
                        coop_lobby_state.p1_ready = 0;
                        coop_lobby_state.p2_ready = 0;
                        coop_cancel_countdown(&net, net_ready, 1);
                        mp_send_sys_chat(&net, net_ready, &coop_lobby_state,
                                         COOP_NET_PKT_CHAT,
                                         "HOST UPDATED UNIT ROLES");
                        coop_send_control_pkt(
                            &net, net_ready, COOP_NET_PKT_WELCOME,
                            (uint8_t)(coop_race & 1u), (uint8_t)coop_mission,
                            (uint16_t)coop_scenario_id(coop_race, coop_mission),
                            coop_seed, coop_difficulty, (uint8_t)option_speed,
                            coop_match_id);
                    }
                    rebuild_coop_roles_dialog();
                    fprintf(stderr, "coop roles: %u,%u,%u,%u,%u\n",
                            coop_unit_roles[0], coop_unit_roles[1],
                            coop_unit_roles[2], coop_unit_roles[3],
                            coop_unit_roles[4]);
                }
            } else if (ui_state == UI_STATE_GAME_MENU &&
                       code == GAME_MENU_CODE_SAVE) {
                game_save_return_state = UI_STATE_GAME_MENU;
                save_status_notice[0] = '\0';
                build_slot_dialog(&game_save_dialog, &game_save_ready, 1, 1,
                                  NULL);
                ui_state = UI_STATE_GAME_SAVE;
                focus = 0;
                stable_hover = -1;
            } else if (ui_state == UI_STATE_GAME_MENU &&
                       code == GAME_MENU_CODE_LOAD) {
                game_load_return_state = UI_STATE_GAME_MENU;
                save_status_notice[0] = '\0';
                build_slot_dialog(&game_load_dialog, &game_load_ready, 0, 1,
                                  NULL);
                ui_state = UI_STATE_GAME_LOAD;
                focus = 0;
                stable_hover = -1;
            } else if (ui_state == UI_STATE_GAME_MENU &&
                       code == GAME_MENU_CODE_OPTIONS) {
                options_return_state = UI_STATE_GAME_MENU;
                rebuild_options_dialog();
                ui_state = UI_STATE_OPTIONS;
            } else if (ui_state == UI_STATE_GAME_MENU &&
                       code == GAME_MENU_CODE_RESTART) {
                mp_restart_state = 0;
                build_game_confirm_dialog(
                    &game_restart_dialog, &game_restart_ready,
                    war_loc_get("ui.confirm.restart_title",
                                "RESTART SCENARIO?"),
                    (net_ready && (session.sim.coop_mode || session.sim.lan_mode))
                        ? "ASK PARTNER TO\nRESTART THE MATCH?"
                        : war_loc_get("ui.confirm.progress_lost",
                                      "CURRENT PROGRESS\nWILL BE LOST"),
                    war_loc_get("ui.confirm.restart_btn", "RESTART"),
                    war_loc_get("ui.common.back", "BACK"));
                ui_state = UI_STATE_GAME_RESTART;
            } else if (ui_state == UI_STATE_GAME_MENU &&
                       code == GAME_MENU_CODE_QUIT) {
                if (load_game_quit_dialog(war, war_size,
                                          session.player_race,
                                          &game_quit_dialog,
                                          &game_quit_ready)) {
                    ui_state = UI_STATE_GAME_QUIT;
                }
            } else if (ui_state == UI_STATE_GAME_MENU &&
                       code == GAME_MENU_CODE_CONTINUE) {
                resume_game(&ui_state, &game_menu_return_state);
                if (session_active && is_gameplay_ui_state(ui_state)) {
                    render_gameplay_synced(window, &renderer, &gameplay, ui_state, &session, session_active);
                    draw_gameplay_cursor(renderer, &gameplay, &session,
                                         cursors, cursors_ready, ui.palette,
                                         logical_x, logical_y);
                    option_present(renderer);
                    pace_frame(frame_start_ms);
                    frame++;
                    continue;
                }
            } else if (ui_state == UI_STATE_GAME_DEBUG &&
                       code == GAME_DEBUG_CODE_GOLD) {
                if (session_active) {
                    if (session.packets.lockstep_enabled) {
                        war_packet_enqueue_order(&session.packets, 1000, 0,
                                                 session.fog_owner,
                                                 WAR_ORDER_DEBUG_RES);
                    } else {
                        war_sim_add_player_gold(&session.sim, session.fog_owner,
                                                1000u);
                        session.hud.gold = (int)war_sim_player_gold(
                            &session.sim, session.fog_owner);
                    }
                    fprintf(stderr, "debug menu: +1000 gold -> %u\n",
                            war_sim_player_gold(&session.sim,
                                                session.fog_owner));
                }
            } else if (ui_state == UI_STATE_GAME_DEBUG &&
                       code == GAME_DEBUG_CODE_LUMBER) {
                if (session_active && session.fog_owner < 5) {
                    if (session.packets.lockstep_enabled) {
                        war_packet_enqueue_order(&session.packets, 0, 1000,
                                                 session.fog_owner,
                                                 WAR_ORDER_DEBUG_RES);
                    } else {
                        session.sim.lumber[session.fog_owner] += 1000u;
                        session.hud.lumber = (int)war_sim_player_lumber(
                            &session.sim, session.fog_owner);
                    }
                    fprintf(stderr, "debug menu: +1000 lumber -> %d\n",
                            session.hud.lumber);
                }
            } else if (ui_state == UI_STATE_GAME_DEBUG &&
                       code == GAME_DEBUG_CODE_WIN) {
                if (session_active) {
                    if (session.packets.lockstep_enabled) {
                        war_packet_enqueue_order(&session.packets, 0, 0, 0,
                                                 WAR_ORDER_DEBUG_WIN);
                    } else {
                        session.mission.result = WAR_MISSION_VICTORY;
                    }
                    war_audio_play(war, war_size,
                                   session.player_race ? 0x226 : 0x224);
                    fprintf(stderr, "debug menu: win mission\n");
                }
                resume_game(&ui_state, &game_debug_return_state);
                if (session_active && is_gameplay_ui_state(ui_state)) {
                    render_gameplay_synced(window, &renderer, &gameplay, ui_state, &session, session_active);
                    draw_gameplay_cursor(renderer, &gameplay, &session,
                                         cursors, cursors_ready, ui.palette,
                                         logical_x, logical_y);
                    option_present(renderer);
                    pace_frame(frame_start_ms);
                    frame++;
                    continue;
                }
            } else if (ui_state == UI_STATE_GAME_DEBUG &&
                       code == GAME_DEBUG_CODE_CLOSE) {
                resume_game(&ui_state, &game_debug_return_state);
                if (session_active && is_gameplay_ui_state(ui_state)) {
                    render_gameplay_synced(window, &renderer, &gameplay, ui_state, &session, session_active);
                    draw_gameplay_cursor(renderer, &gameplay, &session,
                                         cursors, cursors_ready, ui.palette,
                                         logical_x, logical_y);
                    option_present(renderer);
                    pace_frame(frame_start_ms);
                    frame++;
                    continue;
                }
            } else if (ui_state == UI_STATE_MISSION_VICTORY_DIALOG &&
                       code == 0) {
                game_save_return_state = UI_STATE_MISSION_VICTORY_DIALOG;
                save_status_notice[0] = '\0';
                build_slot_dialog(&game_save_dialog, &game_save_ready, 1, 1,
                                  NULL);
                ui_state = UI_STATE_GAME_SAVE;
                focus = 0;
                stable_hover = -1;
            } else if (ui_state == UI_STATE_MISSION_VICTORY_DIALOG &&
                       code == 1) {
                enter_end_screen(&session, data_dir, war, war_size, &ui_state);
            } else if (ui_state == UI_STATE_MISSION_VICTORY_DIALOG &&
                       code == 2) {
                campaign_state.pending = 0;
                ui_state = UI_STATE_MAIN;
                if (session_active && is_gameplay_ui_state(ui_state)) {
                    render_gameplay_synced(window, &renderer, &gameplay, ui_state, &session, session_active);
                    draw_gameplay_cursor(renderer, &gameplay, &session,
                                         cursors, cursors_ready, ui.palette,
                                         logical_x, logical_y);
                    option_present(renderer);
                    pace_frame(frame_start_ms);
                    frame++;
                    continue;
                }
            } else if (ui_state == UI_STATE_MISSION_DEFEAT_DIALOG &&
                       code == 0) {
                enter_end_screen(&session, data_dir, war, war_size, &ui_state);
            } else if (ui_state == UI_STATE_GAME_SAVE &&
                       code == OPTION_BACK_CODE) {
                ui_state = game_save_return_state;
            } else if (ui_state == UI_STATE_GAME_SAVE &&
                       code >= SAVE_SLOT_CODE_BASE &&
                       code < SAVE_SLOT_CODE_BASE + WAR_SLOT_COUNT) {
                int slot = (int)(code - SAVE_SLOT_CODE_BASE);
                char path[1024];
                char sname[32];
                int ok = 0;

                format_save_slot_name(&session, sname, sizeof(sname));
                if (war_slot_path(path, sizeof(path), save_dir(), slot)) {
                    ok = war_slot_write(&session, path, sname);
                }
                fprintf(stderr, "save slot %d: path=%s name=%s ok=%d\n",
                        slot, path, sname, ok);
                if (ok) {
                    save_status_notice[0] = '\0';
                    ui_state = game_save_return_state;
                } else {
                    snprintf(save_status_notice, sizeof(save_status_notice),
                             "SAVE FAILED");
                    build_slot_dialog(&game_save_dialog, &game_save_ready, 1,
                                      1, save_status_notice);
                }
            } else if (ui_state == UI_STATE_GAME_LOAD &&
                       code == OPTION_BACK_CODE) {
                if (mp_xfer.active) {
                    mp_xfer_cancel(&net);
                }
                ui_state = game_load_return_state;
            } else if (ui_state == UI_STATE_GAME_LOAD &&
                       code >= SAVE_SLOT_CODE_BASE &&
                       code < SAVE_SLOT_CODE_BASE + WAR_SLOT_COUNT) {
                int slot = (int)(code - SAVE_SLOT_CODE_BASE);
                char path[1024];
                char sname[32];
                int in_game_dlg = session_active &&
                                  game_load_return_state == UI_STATE_GAME_MENU;

                if (mp_xfer.active) {
                    /* Transfer already in progress */
                } else if (!war_slot_path(path, sizeof(path), save_dir(), slot) ||
                           !war_slot_probe(path, sname, sizeof(sname))) {
                    snprintf(save_status_notice, sizeof(save_status_notice),
                             "EMPTY SLOT");
                    build_slot_dialog(&game_load_dialog, &game_load_ready, 0,
                                      in_game_dlg, save_status_notice);
                } else if (net_ready) {
                    if (net.peer_len == 0) {
                        snprintf(save_status_notice, sizeof(save_status_notice),
                                 "NO PEER CONNECTED");
                        build_slot_dialog(&game_load_dialog, &game_load_ready,
                                          0, in_game_dlg, save_status_notice);
                    } else if (mp_xfer_begin_slot(path, war, war_size, &net)) {
                        snprintf(save_status_notice, sizeof(save_status_notice),
                                 "SYNCING PEER...");
                        build_slot_dialog(&game_load_dialog, &game_load_ready,
                                          0, in_game_dlg, save_status_notice);
                    } else {
                        snprintf(save_status_notice, sizeof(save_status_notice),
                                 "LOAD FAILED");
                        build_slot_dialog(&game_load_dialog, &game_load_ready,
                                          0, in_game_dlg, save_status_notice);
                    }
                } else if (apply_singleplayer_loaded_slot(
                               &session, &session_active, &coop_active,
                               &gameplay, war, war_size, path)) {
                    save_status_notice[0] = '\0';
                    ui_state = UI_STATE_MAIN;
                    issue_test_command(&session);
                    render_gameplay_synced(window, &renderer, &gameplay, ui_state, &session, session_active);
                    option_present(renderer);
                    pace_frame(frame_start_ms);
                    frame++;
                    continue;
                } else {
                    snprintf(save_status_notice, sizeof(save_status_notice),
                             "LOAD FAILED");
                    build_slot_dialog(&game_load_dialog, &game_load_ready, 0,
                                      in_game_dlg, save_status_notice);
                }
            } else if (is_game_menu_substate(ui_state) &&
                       code == OPTION_BACK_CODE) {
                ui_state = UI_STATE_GAME_MENU;
            } else if (ui_state == UI_STATE_GAME_RESTART &&
                       code == GAME_CONFIRM_CODE_YES) {
                if (!session_active || !net_ready ||
                    (!session.sim.coop_mode && !session.sim.lan_mode)) {
                    restart_game_session(&session, &session_active, &coop_active,
                                         &gameplay, &net, &net_ready, war,
                                         war_size);
                    ui_state = game_menu_return_state;
                } else if (mp_restart_state == 0) {
                    char body[96];
                    uint8_t pseat = (uint8_t)(session.sim.local_seat ^ 1u);
                    const char *pname =
                        (pseat < 4 && session.player_names[pseat][0])
                            ? session.player_names[pseat]
                            : "PARTNER";

                    mp_restart_req_seq++;
                    if (mp_restart_req_seq == 0) {
                        mp_restart_req_seq = 1;
                    }
                    mp_restart_state = 1;
                    mp_restart_last_tx_ms = SDL_GetTicks();
                    mp_send_restart_ctrl(&net, MP_NET_PKT_RESTART_REQ,
                                         session.sim.local_seat,
                                         mp_restart_req_seq);
                    snprintf(body, sizeof(body), "WAITING FOR %s\nTO ACCEPT...",
                             pname);
                    build_game_confirm_dialog(&game_restart_dialog,
                                              &game_restart_ready,
                                              "RESTART REQUESTED", body, NULL,
                                              "CANCEL");
                } else if (mp_restart_state == 2) {
                    if (session.sim.local_seat == 0) {
                        uint32_t new_seed = SDL_GetTicks() ^ 0x6a09e667u;
                        unsigned int sc = session.id;

                        if (new_seed == 0) {
                            new_seed = 0x12345678u;
                        }
                        mp_restart_match_id++;
                        mp_restart_exec_seed = new_seed;
                        mp_restart_exec_sc = sc;
                        mp_send_restart_exec(&net, 0u, new_seed, (uint16_t)sc,
                                             mp_restart_match_id);
                        restart_mp_session_synced(&session, &session_active,
                                                  &coop_active, &gameplay, war,
                                                  war_size, new_seed, sc, 0u,
                                                  &ui_state);
                        if (session_active && is_gameplay_ui_state(ui_state)) {
                            render_gameplay_synced(window, &renderer, &gameplay,
                                                   ui_state, &session,
                                                   session_active);
                            option_present(renderer);
                            pace_frame(frame_start_ms);
                            frame++;
                            continue;
                        }
                    } else {
                        mp_restart_last_tx_ms = SDL_GetTicks();
                        mp_send_restart_ctrl(&net, MP_NET_PKT_RESTART_ACCEPT,
                                             session.sim.local_seat,
                                             mp_restart_handled_seq);
                        mp_send_restart_ctrl(&net, MP_NET_PKT_RESTART_ACCEPT,
                                             session.sim.local_seat,
                                             mp_restart_handled_seq);
                        mp_restart_state = 4;
                        build_game_confirm_dialog(&game_restart_dialog,
                                                  &game_restart_ready,
                                                  "RESTARTING...",
                                                  "SYNCHRONIZING\nWITH HOST...",
                                                  NULL, "CANCEL");
                    }
                }
            } else if (ui_state == UI_STATE_GAME_QUIT &&
                       code == GAME_QUIT_CODE_DOS) {
                fprintf(stderr, "quit dialog: DOS\n");
                running = 0;
            } else if (ui_state == UI_STATE_GAME_QUIT &&
                       code == GAME_QUIT_CODE_MENU) {
                fprintf(stderr, "quit dialog: main menu\n");
                leave_game_session(&session, &session_active, &coop_active,
                                   &gameplay, &net, &net_ready);
                war_audio_play_music(war, war_size, 0x1fu, 1);
                ui_state = UI_STATE_MAIN;
            } else if (ui_state == UI_STATE_GAME_QUIT &&
                       code == GAME_QUIT_CODE_CANCEL) {
                fprintf(stderr, "quit dialog: cancel\n");
                ui_state = UI_STATE_GAME_MENU;
            } else if (ui_state == UI_STATE_GAME_RESTART &&
                       code == GAME_CONFIRM_CODE_NO) {
                if (mp_restart_state == 1 || mp_restart_state == 2 ||
                    mp_restart_state == 4) {
                    uint32_t seq = mp_restart_state == 1 ? mp_restart_req_seq
                                                         : mp_restart_handled_seq;

                    mp_send_restart_ctrl(&net, MP_NET_PKT_RESTART_DECLINE,
                                         session.sim.local_seat, seq);
                    ui_state = (mp_restart_state == 2 || mp_restart_state == 4)
                                   ? UI_STATE_MAIN
                                   : UI_STATE_GAME_MENU;
                    mp_restart_state = 0;
                } else {
                    mp_restart_state = 0;
                    ui_state = UI_STATE_GAME_MENU;
                }
            } else if (ui_state == UI_STATE_GAME_TYPE && code == 1) {
                mp_hub_name_editing = 0;
                mp_mode_is_online = 0;
                build_mp_mode_dialog(&mp_mode_dialog, &mp_mode_ready, 0, NULL);
                if (mp_mode_ready) {
                    ui_state = UI_STATE_MP_MODE;
                }
            } else if (ui_state == UI_STATE_GAME_TYPE && code == 2) {
                mp_hub_name_editing = 0;
                mp_mode_is_online = 1;
                build_mp_mode_dialog(&mp_mode_dialog, &mp_mode_ready, 1, NULL);
                if (mp_mode_ready) {
                    ui_state = UI_STATE_MP_MODE;
                }
            } else if (ui_state == UI_STATE_MP_MODE && code == 1) {
                if (!mp_mode_is_online) {
                    war_net_local_ipv4(coop_local_ip, sizeof(coop_local_ip));
                    coop_difficulty = (uint8_t)option_difficulty;
                    if (coop_role == COOP_ROLE_HOST) {
                        war_mp_lobby_set_name(&coop_lobby_state, 0,
                                              option_player_name);
                        if (net_mode_from_env() != WAR_NET_MODE_CLIENT &&
                            !coop_hosting && !coop_joining) {
                            coop_begin_host(&net, &net_ready, &lobby,
                                            &lobby_ready);
                        }
                    } else {
                        war_mp_lobby_set_name(&coop_lobby_state, 1,
                                              option_player_name);
                    }
                    if (!coop_hosting && !coop_joining) {
                        snprintf(coop_status_text, sizeof(coop_status_text),
                                 coop_role == COOP_ROLE_HOST
                                     ? "READY TO HOST"
                                     : "READY TO JOIN");
                    }
                    build_coop_lobby_dialog(&lobby, &lobby_ready);
                    if (lobby_ready) {
                        ui_state = UI_STATE_LOBBY;
                    }
                } else {
                    enter_online_browser(&ui_state, WAR_RLY_MODE_COOP);
                }
            } else if (ui_state == UI_STATE_MP_MODE && code == 2) {
                if (!mp_mode_is_online) {
                    war_net_local_ipv4(coop_local_ip, sizeof(coop_local_ip));
                    lan_config.difficulty = (uint8_t)option_difficulty;
                    if (lan_role == COOP_ROLE_HOST) {
                        war_mp_lobby_set_name(&lan_lobby_state, 0,
                                              option_player_name);
                        if (net_mode_from_env() != WAR_NET_MODE_CLIENT &&
                            !lan_hosting && !lan_joining) {
                            lan_begin_host(&net, &net_ready, &lan_lobby_dialog,
                                           &lan_lobby_ready);
                        }
                    } else {
                        war_mp_lobby_set_name(&lan_lobby_state, 1,
                                              option_player_name);
                    }
                    if (!lan_hosting && !lan_joining) {
                        snprintf(lan_status_text, sizeof(lan_status_text),
                                 lan_role == COOP_ROLE_HOST ? "READY TO HOST"
                                                            : "READY TO JOIN");
                    }
                    build_lan_lobby_dialog(&lan_lobby_dialog, &lan_lobby_ready);
                    if (lan_lobby_ready) {
                        ui_state = UI_STATE_LAN_GAME;
                    }
                } else {
                    enter_online_browser(&ui_state, WAR_RLY_MODE_SKIRMISH);
                }
            } else if (ui_state == UI_STATE_MP_MODE && code == 3) {
                build_mp_mode_dialog(
                    &mp_mode_dialog, &mp_mode_ready, mp_mode_is_online,
                    war_loc_get("ui.mp.ranked_notice",
                                "RANKED MULTIPLAYER COMING SOON"));
                fprintf(stderr, "ranked game: coming soon\n");
            } else if (ui_state == UI_STATE_MP_MODE && code == 4) {
                ui_state = UI_STATE_GAME_TYPE;
            } else if (ui_state == UI_STATE_ONLINE &&
                       code == ONLINE_CODE_VIS_TOGGLE) {
                online_state.host_public = online_state.host_public ? 0u : 1u;
                build_online_dialog(&online_dialog, &online_ready);
            } else if (ui_state == UI_STATE_ONLINE &&
                       code == ONLINE_CODE_HOST_CREATE) {
                online_state.code_editing = 0;
                online_send_create_req();
                build_online_dialog(&online_dialog, &online_ready);
            } else if (ui_state == UI_STATE_ONLINE &&
                       code == ONLINE_CODE_CODE_EDIT) {
                online_state.code_editing = online_state.code_editing ? 0 : 1;
                build_online_dialog(&online_dialog, &online_ready);
            } else if (ui_state == UI_STATE_ONLINE &&
                       code == ONLINE_CODE_JOIN_CODE) {
                online_state.code_editing = 0;
                online_send_join_req(online_state.join_code);
                build_online_dialog(&online_dialog, &online_ready);
            } else if (ui_state == UI_STATE_ONLINE &&
                       code == ONLINE_CODE_REFRESH) {
                online_send_list_req();
                build_online_dialog(&online_dialog, &online_ready);
            } else if (ui_state == UI_STATE_ONLINE &&
                       code >= ONLINE_CODE_ROOM_BASE &&
                       code < ONLINE_CODE_ROOM_BASE + WAR_MP_ONLINE_MAX_ROOMS) {
                int ridx = (int)(code - ONLINE_CODE_ROOM_BASE);

                if (ridx >= 0 && ridx < online_state.room_count &&
                    online_state.rooms[ridx].valid) {
                    online_state.code_editing = 0;
                    snprintf(online_state.join_code,
                             sizeof(online_state.join_code), "%s",
                             online_state.rooms[ridx].code);
                    online_send_join_req(online_state.rooms[ridx].code);
                    build_online_dialog(&online_dialog, &online_ready);
                }
            } else if (ui_state == UI_STATE_ONLINE && code == ONLINE_CODE_BACK) {
                online_state.code_editing = 0;
                online_close_ctrl();
                mp_mode_is_online = 1;
                build_mp_mode_dialog(&mp_mode_dialog, &mp_mode_ready, 1, NULL);
                ui_state = UI_STATE_MP_MODE;
            } else if (ui_state == UI_STATE_GAME_TYPE &&
                       code == MP_CODE_NAME_EDIT) {
                mp_hub_name_editing = mp_hub_name_editing ? 0 : 1;
                if (!mp_hub_name_editing && !option_player_name[0]) {
                    snprintf(option_player_name, sizeof(option_player_name),
                             "PLAYER");
                    save_host_settings();
                }
            } else if (ui_state == UI_STATE_GAME_TYPE && code == 4) {
                mp_hub_name_editing = 0;
                if (!option_player_name[0]) {
                    snprintf(option_player_name, sizeof(option_player_name),
                             "PLAYER");
                }
                save_host_settings();
                ui_state = UI_STATE_MAIN;
            } else if (ui_state == UI_STATE_GAME_TYPE && code == 0) {
                if (campaign_ready) {
                    ui_state = UI_STATE_CAMPAIGN;
                }
            } else if (ui_state == UI_STATE_GAME_TYPE) {
                fprintf(stderr, "connection type not implemented: code=%u\n",
                        (unsigned)code);
            } else if (ui_state == UI_STATE_CAMPAIGN && (code == 0 || code == 1)) {
                mission_menu_race = code == 0 ? 1u : 0u;
                build_mission_dialog(&missions, mission_menu_race);
                missions_ready = 1;
                ui_state = UI_STATE_MISSIONS;
            } else if (ui_state == UI_STATE_MISSIONS && code == MISSION_BACK_CODE) {
                ui_state = UI_STATE_CAMPAIGN;
            } else if (ui_state == UI_STATE_MISSIONS &&
                       code == MISSION_RACE_TOGGLE_CODE) {
                mission_menu_race ^= 1u;
                build_mission_dialog(&missions, mission_menu_race);
                missions_ready = 1;
            } else if (ui_state == UI_STATE_MISSIONS &&
                       code == MISSION_OPTIONS_CODE) {
                options_return_state = UI_STATE_MISSIONS;
                rebuild_gameplay_options_dialog();
                ui_state = UI_STATE_OPTIONS_GAMEPLAY;
            } else if (ui_state == UI_STATE_MISSIONS &&
                       code == MISSION_DIFF_CODE) {
                option_difficulty = cycle_difficulty_for_mode(
                    option_difficulty, 1, option_gameplay_new);
                save_host_settings();
                build_mission_dialog(&missions, mission_menu_race);
            } else if (ui_state == UI_STATE_MISSIONS &&
                       code == MISSION_MODE_CODE) {
                option_gameplay_new = cycle_gameplay_mode(option_gameplay_new);
                sync_new_exp_difficulty_limits(option_gameplay_new);
                save_host_settings();
                build_mission_dialog(&missions, mission_menu_race);
                if (option_gameplay_new == WAR_GAMEPLAY_NEW_EXPERIENCE) {
                    open_new_exp_warning(&ui_state);
                }
            } else if (ui_state == UI_STATE_MISSIONS &&
                       code == MISSION_PLAY_LATEST_CODE) {
                unsigned int m_cnt = mission_count(mission_menu_race);
                unsigned int m_num = m_cnt > 0 ? m_cnt : 1u;
                unsigned int scenario = HUMAN_CAMPAIGN_ID +
                                        (m_num - 1u) * 2u +
                                        mission_menu_race;

                campaign_auto_steps = 0;
                if (!start_campaign_briefing(data_dir, war, war_size, scenario)) {
                    if (!start_campaign_session(&session, &session_active,
                                                &coop_active, war, war_size,
                                                scenario)) {
                        fprintf(stderr, "campaign session: %04x failed\n",
                                scenario);
                    }
                    issue_test_command(&session);
                }
            } else if (ui_state == UI_STATE_MISSION_OBJECTIVES &&
                       code == MISSION_OBJ_START_CODE) {
                if (coop_briefing_pending) {
                    uint8_t pkt[8];

                    coop_obj_ready_self = coop_obj_ready_self ? 0u : 1u;
                    coop_obj_last_tx_ms = SDL_GetTicks();
                    memset(pkt, 0, sizeof(pkt));
                    pkt[0] = COOP_NET_PKT_OBJ_READY;
                    pkt[1] = coop_obj_seat;
                    pkt[2] = coop_obj_ready_self;
                    war_net_send(&net, pkt, sizeof(pkt));
                    build_mission_objectives_dialog(war, war_size,
                                                    coop_obj_scenario);
                    pump_coop_obj_net(&session, &session_active, &coop_active,
                                      &gameplay, &net, net_ready, &lobby,
                                      &lobby_ready, &ui_state, war, war_size);
                } else {
                    war_audio_stop_voices();
                    if (!start_campaign_session(&session, &session_active,
                                                &coop_active, war, war_size,
                                                mission_objectives_scenario)) {
                        fprintf(stderr, "campaign session: %04x failed\n",
                                mission_objectives_scenario);
                    }
                    issue_test_command(&session);
                    ui_state = UI_STATE_MAIN;
                    if (session_active) {
                        render_gameplay_synced(window, &renderer, &gameplay, ui_state, &session, session_active);
                        option_present(renderer);
                        pace_frame(frame_start_ms);
                        frame++;
                        continue;
                    }
                }
            } else if (ui_state == UI_STATE_MISSION_OBJECTIVES &&
                       code == MISSION_OBJ_BACK_CODE) {
                war_audio_stop_voices();
                war_audio_play_music(war, war_size, 0x1fu, 1);
                if (coop_briefing_pending) {
                    uint8_t ab[8] = {COOP_NET_PKT_OBJ_ABORT, coop_obj_seat, 0,
                                     0, 0, 0, 0, 0};

                    war_net_send(&net, ab, sizeof(ab));
                    coop_briefing_pending = 0;
                    coop_obj_ready_self = 0;
                    coop_obj_ready_peer = 0;
                    ui_state = UI_STATE_LOBBY;
                    build_coop_lobby_dialog(&lobby, &lobby_ready);
                } else {
                    ui_state = missions_ready ? UI_STATE_MISSIONS
                                              : UI_STATE_CAMPAIGN;
                }
            } else if (ui_state == UI_STATE_MISSIONS && code >= 1 &&
                       code <= MAX_CAMPAIGN_MISSIONS) {
                unsigned int scenario = HUMAN_CAMPAIGN_ID +
                                        ((unsigned int)code - 1u) * 2u +
                                        mission_menu_race;

                campaign_auto_steps = 0;
                if (!start_campaign_briefing(data_dir, war, war_size, scenario)) {
                    if (!start_campaign_session(&session, &session_active,
                                                &coop_active, war, war_size,
                                                scenario)) {
                        fprintf(stderr, "campaign session: %04x failed\n", scenario);
                    }
                    issue_test_command(&session);
                }
            } else if (ui_state == UI_STATE_CAMPAIGN && code == 2) {
                custom_army_zero_warn = 0;
                custom_enemy_warn = 0;
                build_custom_game_dialog();
                if (custom_game_ready) {
                    ui_state = UI_STATE_CUSTOM_GAME;
                }
            } else if (ui_state == UI_STATE_CUSTOM_GAME &&
                       code == CUSTOM_GAME_OPTIONS_CODE) {
                options_return_state = UI_STATE_CUSTOM_GAME;
                rebuild_gameplay_options_dialog();
                ui_state = UI_STATE_OPTIONS_GAMEPLAY;
            } else if (ui_state == UI_STATE_CUSTOM_GAME &&
                       code >= CUSTOM_SLOT_MODE_BASE + 1 &&
                       code < CUSTOM_SLOT_MODE_BASE + 4) {
                int slot = (int)(code - CUSTOM_SLOT_MODE_BASE);

                if (!(slot == 3 && custom_is_dungeon_map(&custom_lan_config))) {
                    custom_lan_config.active[slot] =
                        custom_lan_config.active[slot] ? 0u : 1u;
                    custom_lan_config.is_ai[slot] = 1u;
                    custom_enemy_warn = 0;
                    build_custom_game_dialog();
                }
            } else if (ui_state == UI_STATE_CUSTOM_GAME &&
                       code >= CUSTOM_SLOT_RACE_BASE &&
                       code < CUSTOM_SLOT_RACE_BASE + 4) {
                int slot = (int)(code - CUSTOM_SLOT_RACE_BASE);

                custom_lan_config.race[slot] ^= 1u;
                build_custom_game_dialog();
            } else if (ui_state == UI_STATE_CUSTOM_GAME &&
                       code >= CUSTOM_SLOT_TEAM_BASE &&
                       code < CUSTOM_SLOT_TEAM_BASE + 4) {
                int slot = (int)(code - CUSTOM_SLOT_TEAM_BASE);

                custom_lan_config.team[slot] =
                    (uint8_t)((custom_lan_config.team[slot] + 1u) & 3u);
                custom_enemy_warn = 0;
                build_custom_game_dialog();
            } else if (ui_state == UI_STATE_CUSTOM_GAME &&
                       code >= CUSTOM_SLOT_DIFF_BASE + 1 &&
                       code < CUSTOM_SLOT_DIFF_BASE + 4) {
                int slot = (int)(code - CUSTOM_SLOT_DIFF_BASE);

                custom_lan_config.slot_diff[slot] =
                    (uint8_t)cycle_difficulty_for_mode(
                        (int)custom_lan_config.slot_diff[slot], 1,
                        option_gameplay_new);
                if (slot == 1) {
                    option_difficulty = (int)custom_lan_config.slot_diff[1];
                    custom_lan_config.difficulty =
                        custom_lan_config.slot_diff[1];
                    save_host_settings();
                }
                build_custom_game_dialog();
            } else if (ui_state == UI_STATE_CUSTOM_GAME &&
                       (code == CUSTOM_RACE_PLAYER_PREV ||
                        code == CUSTOM_RACE_PLAYER_NEXT)) {
                custom_lan_config.race[0] ^= 1u;
                build_custom_game_dialog();
            } else if (ui_state == UI_STATE_CUSTOM_GAME &&
                       (code == CUSTOM_RACE_ENEMY_PREV ||
                        code == CUSTOM_RACE_ENEMY_NEXT)) {
                custom_lan_config.race[1] ^= 1u;
                build_custom_game_dialog();
            } else if (ui_state == UI_STATE_CUSTOM_GAME &&
                       (code == CUSTOM_RACE_DIFF_PREV ||
                        code == CUSTOM_RACE_DIFF_NEXT)) {
                option_difficulty = cycle_difficulty_for_mode(
                    option_difficulty, code == CUSTOM_RACE_DIFF_PREV ? -1 : 1,
                    option_gameplay_new);
                custom_lan_config.difficulty = (uint8_t)option_difficulty;
                custom_lan_config.slot_diff[1] = (uint8_t)option_difficulty;
                save_host_settings();
                build_custom_game_dialog();
            } else if (ui_state == UI_STATE_CUSTOM_GAME &&
                       code == CUSTOM_ARMY_RESET_CODE) {
                static const uint8_t def_army[7] = {3, 2, 1, 1, 1, 1, 1};
                static const uint8_t min_army[7] = {2, 0, 0, 0, 0, 0, 0};

                if (memcmp(custom_lan_config.army, def_army, sizeof(def_army)) ==
                    0) {
                    memcpy(custom_lan_config.army, min_army, sizeof(min_army));
                } else {
                    memcpy(custom_lan_config.army, def_army, sizeof(def_army));
                }
                custom_army_zero_warn = 0;
                build_custom_game_dialog();
            } else if (ui_state == UI_STATE_CUSTOM_GAME &&
                       code >= CUSTOM_ARMY_DEC_BASE &&
                       code < CUSTOM_ARMY_DEC_BASE + 7) {
                int row = (int)(code - CUSTOM_ARMY_DEC_BASE);

                custom_lan_config.army[row] =
                    custom_lan_config.army[row] == 0
                        ? 7u
                        : (uint8_t)(custom_lan_config.army[row] - 1u);
                custom_army_zero_warn = 0;
                build_custom_game_dialog();
            } else if (ui_state == UI_STATE_CUSTOM_GAME &&
                       code >= CUSTOM_ARMY_INC_BASE &&
                       code < CUSTOM_ARMY_INC_BASE + 7) {
                int row = (int)(code - CUSTOM_ARMY_INC_BASE);

                custom_lan_config.army[row] =
                    (uint8_t)((custom_lan_config.army[row] + 1u) % 8u);
                custom_army_zero_warn = 0;
                build_custom_game_dialog();
            } else if (ui_state == UI_STATE_CUSTOM_GAME &&
                       (code == CUSTOM_MAP_PREV_CODE ||
                        code == CUSTOM_MAP_NEXT_CODE)) {
                int dir = (code == CUSTOM_MAP_NEXT_CODE) ? 1 : -1;
                int g = (int)(custom_lan_config.map_group & 3u);
                int idx = (int)custom_lan_config.map_index;
                int cnt = custom_map_group_count((uint8_t)g);

                idx += dir;
                if (idx >= cnt) {
                    g = (g + 1) & 3;
                    idx = 0;
                } else if (idx < 0) {
                    g = (g + 3) & 3;
                    idx = custom_map_group_count((uint8_t)g) - 1;
                }
                custom_lan_config.map_group = (uint8_t)g;
                custom_lan_config.map_index = (uint8_t)idx;
                custom_enemy_warn = 0;
                build_custom_game_dialog();
            } else if (ui_state == UI_STATE_CUSTOM_GAME &&
                       code == CUSTOM_GAME_RACE_CODE) {
                custom_temp_player_race = custom_lan_config.race[0];
                custom_temp_enemy_race = custom_lan_config.race[1];
                custom_temp_difficulty = custom_lan_config.slot_diff[1];
                build_custom_race_dialog();
                if (custom_race_ready) {
                    ui_state = UI_STATE_CUSTOM_RACE;
                }
            } else if (ui_state == UI_STATE_CUSTOM_GAME &&
                       code == CUSTOM_GAME_ARMY_CODE) {
                custom_sub_for_lan = 0;
                memcpy(custom_temp_army, custom_lan_config.army,
                       sizeof(custom_temp_army));
                custom_army_zero_warn = 0;
                build_custom_army_dialog();
                if (custom_army_ready) {
                    ui_state = UI_STATE_CUSTOM_ARMY;
                }
            } else if (ui_state == UI_STATE_CUSTOM_GAME &&
                       code == CUSTOM_GAME_MAP_CODE) {
                custom_sub_for_lan = 0;
                custom_temp_map_group = custom_lan_config.map_group;
                custom_temp_map_index = custom_lan_config.map_index;
                build_custom_map_dialog();
                if (custom_map_ready) {
                    ui_state = UI_STATE_CUSTOM_MAP;
                }
            } else if (ui_state == UI_STATE_CUSTOM_GAME &&
                       code == CUSTOM_GAME_MODE_CODE) {
                option_gameplay_new = cycle_gameplay_mode(option_gameplay_new);
                sync_new_exp_difficulty_limits(option_gameplay_new);
                save_host_settings();
                build_custom_game_dialog();
                fprintf(stderr, "custom gameplay mode: %s\n",
                        gameplay_mode_label(option_gameplay_new));
                if (option_gameplay_new == WAR_GAMEPLAY_NEW_EXPERIENCE) {
                    open_new_exp_warning(&ui_state);
                }
            } else if (ui_state == UI_STATE_NEW_EXP_WARNING &&
                       code == NEW_EXP_WARN_OK_CODE) {
                ui_state = new_exp_warn_return_state;
            } else if (ui_state == UI_STATE_CUSTOM_GAME &&
                       code == CUSTOM_OK_CODE) {
                if (custom_army_total(custom_lan_config.army) <= 0) {
                    custom_army_zero_warn = 1;
                } else if (!custom_has_enemy_ai(&custom_lan_config)) {
                    custom_enemy_warn = 1;
                } else {
                    custom_army_zero_warn = 0;
                    custom_enemy_warn = 0;
                    custom_lan_config.difficulty = (uint8_t)option_difficulty;
                    start_custom_game_session(&session, &session_active,
                                              &coop_active, &gameplay, war,
                                              war_size, &custom_lan_config);
                    issue_test_command(&session);
                    ui_state = UI_STATE_MAIN;
                    if (session_active) {
                        render_gameplay_synced(window, &renderer, &gameplay, ui_state, &session, session_active);
                        option_present(renderer);
                        pace_frame(frame_start_ms);
                        frame++;
                        continue;
                    }
                }
            } else if (ui_state == UI_STATE_CUSTOM_GAME &&
                       code == CUSTOM_CANCEL_CODE) {
                ui_state = UI_STATE_CAMPAIGN;
            } else if (ui_state == UI_STATE_CUSTOM_RACE &&
                       (code == CUSTOM_RACE_PLAYER_PREV ||
                        code == CUSTOM_RACE_PLAYER_NEXT)) {
                custom_temp_player_race ^= 1u;
                build_custom_race_dialog();
            } else if (ui_state == UI_STATE_CUSTOM_RACE &&
                       (code == CUSTOM_RACE_ENEMY_PREV ||
                        code == CUSTOM_RACE_ENEMY_NEXT)) {
                custom_temp_enemy_race ^= 1u;
                build_custom_race_dialog();
            } else if (ui_state == UI_STATE_CUSTOM_RACE &&
                       code == CUSTOM_RACE_DIFF_PREV) {
                custom_temp_difficulty = (uint8_t)cycle_difficulty_for_mode(
                    (int)custom_temp_difficulty, -1, option_gameplay_new);
                build_custom_race_dialog();
            } else if (ui_state == UI_STATE_CUSTOM_RACE &&
                       code == CUSTOM_RACE_DIFF_NEXT) {
                custom_temp_difficulty = (uint8_t)cycle_difficulty_for_mode(
                    (int)custom_temp_difficulty, 1, option_gameplay_new);
                build_custom_race_dialog();
            } else if (ui_state == UI_STATE_CUSTOM_RACE &&
                       code == CUSTOM_OK_CODE) {
                custom_lan_config.race[0] = custom_temp_player_race;
                custom_lan_config.race[1] = custom_temp_enemy_race;
                custom_lan_config.slot_diff[1] = custom_temp_difficulty;
                custom_lan_config.difficulty = custom_temp_difficulty;
                option_difficulty = (int)custom_temp_difficulty;
                save_host_settings();
                build_custom_game_dialog();
                ui_state = UI_STATE_CUSTOM_GAME;
            } else if (ui_state == UI_STATE_CUSTOM_RACE &&
                       code == CUSTOM_CANCEL_CODE) {
                build_custom_game_dialog();
                ui_state = UI_STATE_CUSTOM_GAME;
            } else if ((ui_state == UI_STATE_CUSTOM_ARMY ||
                        ui_state == UI_STATE_LAN_ARMY) &&
                       code >= CUSTOM_ARMY_DEC_BASE &&
                       code < CUSTOM_ARMY_DEC_BASE + 7) {
                int row = (int)(code - CUSTOM_ARMY_DEC_BASE);

                custom_temp_army[row] =
                    custom_temp_army[row] == 0 ? 7u : (uint8_t)(custom_temp_army[row] - 1u);
                custom_army_zero_warn = 0;
                build_custom_army_dialog();
            } else if ((ui_state == UI_STATE_CUSTOM_ARMY ||
                        ui_state == UI_STATE_LAN_ARMY) &&
                       code >= CUSTOM_ARMY_INC_BASE &&
                       code < CUSTOM_ARMY_INC_BASE + 7) {
                int row = (int)(code - CUSTOM_ARMY_INC_BASE);

                custom_temp_army[row] = (uint8_t)((custom_temp_army[row] + 1u) % 8u);
                custom_army_zero_warn = 0;
                build_custom_army_dialog();
            } else if ((ui_state == UI_STATE_CUSTOM_ARMY ||
                        ui_state == UI_STATE_LAN_ARMY) &&
                       code == CUSTOM_OK_CODE) {
                if (custom_army_total(custom_temp_army) == 0) {
                    custom_army_zero_warn = 1;
                    build_custom_army_dialog();
                } else {
                    custom_army_zero_warn = 0;
                    if (ui_state == UI_STATE_LAN_ARMY) {
                        memcpy(lan_config.army, custom_temp_army,
                               sizeof(lan_config.army));
                        custom_sub_for_lan = 0;
                        lan_lobby_state.p1_ready = 0;
                        lan_lobby_state.p2_ready = 0;
                        lan_cancel_countdown(&net, net_ready, 1);
                        mp_send_sys_chat(&net, net_ready, &lan_lobby_state,
                                         LAN_NET_PKT_CHAT,
                                         "HOST SET ARMY: %d UNITS",
                                         custom_army_total(lan_config.army));
                        if (lan_hosting && lan_peer_connected) {
                            lan_send_config_pkt(
                                &net, net_ready, LAN_NET_PKT_WELCOME,
                                &lan_config, 0, lan_seed, (uint8_t)option_speed,
                                lan_match_id);
                        }
                        build_lan_lobby_dialog(&lan_lobby_dialog,
                                               &lan_lobby_ready);
                        ui_state = UI_STATE_LAN_GAME;
                    } else {
                        memcpy(custom_lan_config.army, custom_temp_army,
                               sizeof(custom_lan_config.army));
                        build_custom_game_dialog();
                        ui_state = UI_STATE_CUSTOM_GAME;
                    }
                }
            } else if ((ui_state == UI_STATE_CUSTOM_ARMY ||
                        ui_state == UI_STATE_LAN_ARMY) &&
                       code == CUSTOM_CANCEL_CODE) {
                custom_army_zero_warn = 0;
                if (ui_state == UI_STATE_LAN_ARMY) {
                    custom_sub_for_lan = 0;
                    build_lan_lobby_dialog(&lan_lobby_dialog, &lan_lobby_ready);
                    ui_state = UI_STATE_LAN_GAME;
                } else {
                    build_custom_game_dialog();
                    ui_state = UI_STATE_CUSTOM_GAME;
                }
            } else if ((ui_state == UI_STATE_CUSTOM_MAP ||
                        ui_state == UI_STATE_LAN_MAP) &&
                       code >= CUSTOM_MAP_CAT_BASE &&
                       code < CUSTOM_MAP_CAT_BASE + 4) {
                int count;

                custom_temp_map_group = (uint8_t)(code - CUSTOM_MAP_CAT_BASE);
                count = custom_map_group_count(custom_temp_map_group);
                if ((int)custom_temp_map_index >= count) {
                    custom_temp_map_index = 0;
                }
                build_custom_map_dialog();
            } else if ((ui_state == UI_STATE_CUSTOM_MAP ||
                        ui_state == UI_STATE_LAN_MAP) &&
                       code == CUSTOM_OK_CODE) {
                if (ui_state == UI_STATE_LAN_MAP) {
                    char mname[32];

                    lan_config.map_group = custom_temp_map_group;
                    lan_config.map_index = custom_temp_map_index;
                    custom_sub_for_lan = 0;
                    lan_lobby_state.p1_ready = 0;
                    lan_lobby_state.p2_ready = 0;
                    lan_cancel_countdown(&net, net_ready, 1);
                    custom_map_entry_name(lan_config.map_group,
                                          lan_config.map_index, mname,
                                          sizeof(mname));
                    mp_send_sys_chat(&net, net_ready, &lan_lobby_state,
                                     LAN_NET_PKT_CHAT, "HOST SET MAP: %s",
                                     mname);
                    if (lan_hosting && lan_peer_connected) {
                        lan_send_config_pkt(
                            &net, net_ready, LAN_NET_PKT_WELCOME, &lan_config,
                            0, lan_seed, (uint8_t)option_speed, lan_match_id);
                    }
                    build_lan_lobby_dialog(&lan_lobby_dialog, &lan_lobby_ready);
                    ui_state = UI_STATE_LAN_GAME;
                } else {
                    custom_lan_config.map_group = custom_temp_map_group;
                    custom_lan_config.map_index = custom_temp_map_index;
                    custom_enemy_warn = 0;
                    build_custom_game_dialog();
                    ui_state = UI_STATE_CUSTOM_GAME;
                }
            } else if ((ui_state == UI_STATE_CUSTOM_MAP ||
                        ui_state == UI_STATE_LAN_MAP) &&
                       code == CUSTOM_CANCEL_CODE) {
                if (ui_state == UI_STATE_LAN_MAP) {
                    custom_sub_for_lan = 0;
                    build_lan_lobby_dialog(&lan_lobby_dialog, &lan_lobby_ready);
                    ui_state = UI_STATE_LAN_GAME;
                } else {
                    build_custom_game_dialog();
                    ui_state = UI_STATE_CUSTOM_GAME;
                }
            } else if (ui_state == UI_STATE_CAMPAIGN && code == 3) {
                ui_state = UI_STATE_MAIN;
            } else if (ui_state == UI_STATE_LOBBY && code == COOP_CODE_BACK) {
                int was_online = online_session_active;

                coop_close_net(&net, &net_ready, (uint8_t)coop_role);
                if (was_online) {
                    enter_online_browser(&ui_state, WAR_RLY_MODE_COOP);
                } else {
                    mp_mode_is_online = 0;
                    build_mp_mode_dialog(&mp_mode_dialog, &mp_mode_ready, 0,
                                         NULL);
                    ui_state = UI_STATE_MP_MODE;
                }
            } else if (ui_state == UI_STATE_LOBBY &&
                       code == COOP_CODE_ROLE_HOST) {
                if (coop_role != COOP_ROLE_HOST) {
                    coop_close_net(&net, &net_ready, 1);
                    coop_role = COOP_ROLE_HOST;
                    war_mp_lobby_set_name(&coop_lobby_state, 0,
                                          option_player_name);
                    war_mp_lobby_set_name(&coop_lobby_state, 1, "P2");
                    coop_begin_host(&net, &net_ready, &lobby, &lobby_ready);
                }
            } else if (ui_state == UI_STATE_LOBBY &&
                       code == COOP_CODE_ROLE_JOIN) {
                if (coop_role != COOP_ROLE_JOIN) {
                    coop_close_net(&net, &net_ready, 0);
                    coop_role = COOP_ROLE_JOIN;
                    war_mp_lobby_set_name(&coop_lobby_state, 0, "P1");
                    war_mp_lobby_set_name(&coop_lobby_state, 1,
                                          option_player_name);
                    snprintf(coop_status_text, sizeof(coop_status_text),
                             "READY TO JOIN");
                    build_coop_lobby_dialog(&lobby, &lobby_ready);
                }
            } else if (ui_state == UI_STATE_LOBBY &&
                       code == COOP_CODE_OPTIONS) {
                if (coop_role == COOP_ROLE_HOST) {
                    coop_opts_snap_speed = option_speed;
                    coop_opts_snap_pop = option_pop_limit;
                    coop_opts_snap_gnew = option_gameplay_new;
                    coop_opts_snap_diff = coop_difficulty;
                    options_return_state = UI_STATE_LOBBY;
                    rebuild_gameplay_options_dialog();
                    ui_state = UI_STATE_OPTIONS_GAMEPLAY;
                }
            } else if (ui_state == UI_STATE_LOBBY &&
                       code == COOP_CODE_ROLES) {
                options_return_state = UI_STATE_LOBBY;
                coop_roles_return_state = UI_STATE_LOBBY;
                build_coop_roles_dialog();
                ui_state = UI_STATE_COOP_ROLES;
            } else if (ui_state == UI_STATE_LOBBY &&
                       (code == COOP_CODE_RACE_PREV ||
                        code == COOP_CODE_RACE_NEXT)) {
                coop_race ^= 1u;
                coop_lobby_state.p1_ready = 0;
                coop_lobby_state.p2_ready = 0;
                coop_cancel_countdown(&net, net_ready, 1);
                mp_send_sys_chat(&net, net_ready, &coop_lobby_state,
                                 COOP_NET_PKT_CHAT, "HOST SET CAMP: %s",
                                 coop_race ? "ORC" : "HUMAN");
                if (coop_hosting && coop_peer_connected) {
                    coop_send_control_pkt(
                        &net, net_ready, COOP_NET_PKT_WELCOME,
                        (uint8_t)(coop_race & 1u), (uint8_t)coop_mission,
                        (uint16_t)coop_scenario_id(coop_race, coop_mission),
                        coop_seed, coop_difficulty, (uint8_t)option_speed,
                        coop_match_id);
                }
                build_coop_lobby_dialog(&lobby, &lobby_ready);
            } else if (ui_state == UI_STATE_LOBBY &&
                       code == COOP_CODE_DIFF_PREV) {
                coop_difficulty = (uint8_t)cycle_difficulty_for_mode(
                    (int)coop_difficulty, -1, option_gameplay_new);
                option_difficulty = (int)coop_difficulty;
                save_host_settings();
                coop_lobby_state.p1_ready = 0;
                coop_lobby_state.p2_ready = 0;
                coop_cancel_countdown(&net, net_ready, 1);
                mp_send_sys_chat(&net, net_ready, &coop_lobby_state,
                                 COOP_NET_PKT_CHAT, "HOST SET AI: %s",
                                 war_ai_difficulty_name(coop_difficulty));
                if (coop_hosting && coop_peer_connected) {
                    coop_send_control_pkt(
                        &net, net_ready, COOP_NET_PKT_WELCOME,
                        (uint8_t)(coop_race & 1u), (uint8_t)coop_mission,
                        (uint16_t)coop_scenario_id(coop_race, coop_mission),
                        coop_seed, coop_difficulty, (uint8_t)option_speed,
                        coop_match_id);
                }
                build_coop_lobby_dialog(&lobby, &lobby_ready);
            } else if (ui_state == UI_STATE_LOBBY &&
                       code == COOP_CODE_DIFF_NEXT) {
                coop_difficulty = (uint8_t)cycle_difficulty_for_mode(
                    (int)coop_difficulty, 1, option_gameplay_new);
                option_difficulty = (int)coop_difficulty;
                save_host_settings();
                coop_lobby_state.p1_ready = 0;
                coop_lobby_state.p2_ready = 0;
                coop_cancel_countdown(&net, net_ready, 1);
                mp_send_sys_chat(&net, net_ready, &coop_lobby_state,
                                 COOP_NET_PKT_CHAT, "HOST SET AI: %s",
                                 war_ai_difficulty_name(coop_difficulty));
                if (coop_hosting && coop_peer_connected) {
                    coop_send_control_pkt(
                        &net, net_ready, COOP_NET_PKT_WELCOME,
                        (uint8_t)(coop_race & 1u), (uint8_t)coop_mission,
                        (uint16_t)coop_scenario_id(coop_race, coop_mission),
                        coop_seed, coop_difficulty, (uint8_t)option_speed,
                        coop_match_id);
                }
                build_coop_lobby_dialog(&lobby, &lobby_ready);
            } else if (ui_state == UI_STATE_LOBBY &&
                       code == COOP_CODE_MISSION_PREV) {
                coop_mission =
                    coop_mission <= 1u ? MAX_CAMPAIGN_MISSIONS : coop_mission - 1u;
                coop_lobby_state.p1_ready = 0;
                coop_lobby_state.p2_ready = 0;
                coop_cancel_countdown(&net, net_ready, 1);
                mp_send_sys_chat(&net, net_ready, &coop_lobby_state,
                                 COOP_NET_PKT_CHAT, "HOST SET MISS: %02u %s",
                                 coop_mission,
                                 campaign_mission_name(coop_race, coop_mission));
                if (coop_hosting && coop_peer_connected) {
                    coop_send_control_pkt(
                        &net, net_ready, COOP_NET_PKT_WELCOME,
                        (uint8_t)(coop_race & 1u), (uint8_t)coop_mission,
                        (uint16_t)coop_scenario_id(coop_race, coop_mission),
                        coop_seed, coop_difficulty, (uint8_t)option_speed,
                        coop_match_id);
                }
                build_coop_lobby_dialog(&lobby, &lobby_ready);
            } else if (ui_state == UI_STATE_LOBBY &&
                       code == COOP_CODE_MISSION_NEXT) {
                coop_mission =
                    coop_mission >= MAX_CAMPAIGN_MISSIONS ? 1u : coop_mission + 1u;
                coop_lobby_state.p1_ready = 0;
                coop_lobby_state.p2_ready = 0;
                coop_cancel_countdown(&net, net_ready, 1);
                mp_send_sys_chat(&net, net_ready, &coop_lobby_state,
                                 COOP_NET_PKT_CHAT, "HOST SET MISS: %02u %s",
                                 coop_mission,
                                 campaign_mission_name(coop_race, coop_mission));
                if (coop_hosting && coop_peer_connected) {
                    coop_send_control_pkt(
                        &net, net_ready, COOP_NET_PKT_WELCOME,
                        (uint8_t)(coop_race & 1u), (uint8_t)coop_mission,
                        (uint16_t)coop_scenario_id(coop_race, coop_mission),
                        coop_seed, coop_difficulty, (uint8_t)option_speed,
                        coop_match_id);
                }
                build_coop_lobby_dialog(&lobby, &lobby_ready);
            } else if (ui_state == UI_STATE_LOBBY &&
                       code == COOP_CODE_IP_EDIT) {
                coop_lobby_state.chat_editing = 0;
                coop_ip_editing = coop_ip_editing ? 0 : 1;
                build_coop_lobby_dialog(&lobby, &lobby_ready);
            } else if (ui_state == UI_STATE_LOBBY &&
                       code == COOP_CODE_CHAT_EDIT) {
                coop_ip_editing = 0;
                coop_lobby_state.chat_editing =
                    coop_lobby_state.chat_editing ? 0 : 1;
                build_coop_lobby_dialog(&lobby, &lobby_ready);
            } else if (ui_state == UI_STATE_LOBBY &&
                       code >= COOP_CODE_SCAN_PICK_BASE &&
                       code < COOP_CODE_SCAN_PICK_BASE + WAR_MP_SCAN_MAX_HOSTS) {
                int idx = (int)(code - COOP_CODE_SCAN_PICK_BASE);

                if (idx >= 0 && idx < coop_lobby_state.scan_count) {
                    snprintf(coop_join_ip, sizeof(coop_join_ip), "%s",
                             coop_lobby_state.scan_hosts[idx].ip);
                    coop_ip_editing = 0;
                    build_coop_lobby_dialog(&lobby, &lobby_ready);
                }
            } else if (ui_state == UI_STATE_LOBBY && code == COOP_CODE_READY) {
                if (coop_role == COOP_ROLE_HOST) {
                    coop_lobby_state.p1_ready =
                        coop_lobby_state.p1_ready ? 0u : 1u;
                    if (coop_hosting && coop_peer_connected) {
                        coop_send_control_pkt(
                            &net, net_ready, COOP_NET_PKT_WELCOME,
                            (uint8_t)(coop_race & 1u), (uint8_t)coop_mission,
                            (uint16_t)coop_scenario_id(coop_race, coop_mission),
                            coop_seed, coop_difficulty, (uint8_t)option_speed,
                            coop_match_id);
                    }
                } else if (coop_peer_connected) {
                    coop_lobby_state.p2_ready =
                        coop_lobby_state.p2_ready ? 0u : 1u;
                    mp_send_ready_pkt(&net, net_ready, COOP_NET_PKT_READY, 1u,
                                      coop_lobby_state.p2_ready);
                }
                build_coop_lobby_dialog(&lobby, &lobby_ready);
            } else if (ui_state == UI_STATE_LOBBY &&
                       code == COOP_CODE_SCAN_LAN) {
                coop_ip_editing = 0;
                coop_trigger_scan(&lobby, &lobby_ready);
            } else if (ui_state == UI_STATE_LOBBY && code == COOP_CODE_LOAD) {
                if (coop_hosting && coop_peer_connected) {
                    game_load_return_state = UI_STATE_LOBBY;
                    save_status_notice[0] = '\0';
                    build_slot_dialog(&game_load_dialog, &game_load_ready, 0,
                                      0, NULL);
                    if (game_load_ready) {
                        ui_state = UI_STATE_GAME_LOAD;
                        focus = 0;
                        stable_hover = -1;
                    }
                }
            } else if (ui_state == UI_STATE_LOBBY &&
                       code == COOP_CODE_PRIMARY) {
                coop_ip_editing = 0;
                if (coop_role == COOP_ROLE_HOST) {
                    if (!coop_hosting) {
                        coop_begin_host(&net, &net_ready, &lobby, &lobby_ready);
                    } else if (coop_peer_connected) {
                        if (!coop_lobby_state.p1_ready ||
                            !coop_lobby_state.p2_ready) {
                            mp_send_sys_chat(
                                &net, net_ready, &coop_lobby_state,
                                COOP_NET_PKT_CHAT,
                                "BOTH PLAYERS MUST BE READY!");
                            build_coop_lobby_dialog(&lobby, &lobby_ready);
                        } else {
                            coop_launch_match(&session, &session_active,
                                              &coop_active, &gameplay, &net,
                                              net_ready, &ui_state, war,
                                              war_size);
                            if (session_active) {
                                issue_test_command(&session);
                                render_gameplay_synced(window, &renderer,
                                                       &gameplay, ui_state,
                                                       &session,
                                                       session_active);
                                option_present(renderer);
                                pace_frame(frame_start_ms);
                                frame++;
                                continue;
                            }
                        }
                    }
                } else {
                    if (!coop_joining) {
                        coop_begin_join(&net, &net_ready, &lobby, &lobby_ready);
                    } else {
                        int was_online = online_session_active;

                        coop_close_net(&net, &net_ready, 1);
                        if (was_online) {
                            enter_online_browser(&ui_state, WAR_RLY_MODE_COOP);
                        } else {
                            snprintf(coop_status_text, sizeof(coop_status_text),
                                     "DISCONNECTED");
                            build_coop_lobby_dialog(&lobby, &lobby_ready);
                        }
                    }
                }
            } else if (ui_state == UI_STATE_LOBBY && (code == 16 || code == 1)) {
                reset_sim_clock();
                session_active = war_session_init(&session, war, war_size, 0xAA,
                                                  1, code == 16 ? 2 : 3);
                coop_active = session_active;
                if (session_active) {
                    war_gameplay_enter(&gameplay, &session, option_controls_new);
                    war_gameplay_set_gameplay_mode(&gameplay, option_gameplay_new);
                    war_gameplay_set_graphics_mode(&gameplay, option_graphics_new);
                    war_gameplay_set_scroll_speed(&gameplay, option_scroll_speed);
                    war_gameplay_set_key_scroll_speed(&gameplay,
                                                      option_key_scroll_speed);
                    war_gameplay_set_building_keys(&gameplay, option_building_keys);
                }
                campaign_state.active = 0;
                campaign_state.complete = 0;
                campaign_state.pending = 0;
                if (coop_active) {
                    uint32_t epoch = 0;
                    int owner;
                    int seeded = 0;
                    int i;

                    war_coop_init(&coop, code == 16, 1);
                    for (i = 0; i < session.units.count; i++) {
                        if (war_coop_claim(&coop, (uint16_t)i,
                                           session.units.units[i].owner)) {
                            seeded++;
                        }
                    }
                    owner = war_coop_owner(&coop, 0, &epoch);
                    fprintf(stderr, "co-op ownership: seeded=%d unit=0 owner=%d epoch=%u\n",
                            seeded, owner, epoch);
                }
                fprintf(stderr, "co-op session: %s\n", session_active ? "loaded" : "failed");
                issue_test_command(&session);
            } else if (ui_state == UI_STATE_LAN_GAME && code == LAN_CODE_BACK) {
                int was_online = online_session_active;

                lan_close_net(&net, &net_ready, (uint8_t)lan_role);
                if (was_online) {
                    enter_online_browser(&ui_state, WAR_RLY_MODE_SKIRMISH);
                } else {
                    mp_mode_is_online = 0;
                    build_mp_mode_dialog(&mp_mode_dialog, &mp_mode_ready, 0,
                                         NULL);
                    ui_state = UI_STATE_MP_MODE;
                }
            } else if (ui_state == UI_STATE_LAN_GAME &&
                       code == LAN_CODE_ROLE_HOST) {
                if (lan_role != COOP_ROLE_HOST) {
                    lan_close_net(&net, &net_ready, 1);
                    lan_role = COOP_ROLE_HOST;
                    war_mp_lobby_set_name(&lan_lobby_state, 0,
                                          option_player_name);
                    war_mp_lobby_set_name(&lan_lobby_state, 1, "P2");
                    lan_begin_host(&net, &net_ready, &lan_lobby_dialog,
                                   &lan_lobby_ready);
                }
            } else if (ui_state == UI_STATE_LAN_GAME &&
                       code == LAN_CODE_ROLE_JOIN) {
                if (lan_role != COOP_ROLE_JOIN) {
                    lan_close_net(&net, &net_ready, 0);
                    lan_role = COOP_ROLE_JOIN;
                    war_mp_lobby_set_name(&lan_lobby_state, 0, "P1");
                    war_mp_lobby_set_name(&lan_lobby_state, 1,
                                          option_player_name);
                    snprintf(lan_status_text, sizeof(lan_status_text),
                             "READY TO JOIN");
                    build_lan_lobby_dialog(&lan_lobby_dialog, &lan_lobby_ready);
                }
            } else if (ui_state == UI_STATE_LAN_GAME &&
                       code == LAN_CODE_OPTIONS) {
                if (lan_role == COOP_ROLE_HOST) {
                    lan_opts_snap_speed = option_speed;
                    lan_opts_snap_pop = option_pop_limit;
                    lan_opts_snap_gnew = option_gameplay_new;
                    lan_opts_snap_diff = option_difficulty;
                    options_return_state = UI_STATE_LAN_GAME;
                    rebuild_gameplay_options_dialog();
                    ui_state = UI_STATE_OPTIONS_GAMEPLAY;
                }
            } else if (ui_state == UI_STATE_LAN_GAME &&
                       code == LAN_CODE_GAME_MODE) {
                if (lan_role == COOP_ROLE_HOST) {
                    option_gameplay_new =
                        cycle_gameplay_mode(option_gameplay_new);
                    sync_new_exp_difficulty_limits(option_gameplay_new);
                    lan_config.difficulty = (uint8_t)option_difficulty;
                    save_host_settings();
                    lan_lobby_state.p1_ready = 0;
                    lan_lobby_state.p2_ready = 0;
                    lan_cancel_countdown(&net, net_ready, 1);
                    mp_send_sys_chat(
                        &net, net_ready, &lan_lobby_state, LAN_NET_PKT_CHAT,
                        "HOST SET MODE: %s",
                        gameplay_mode_label(option_gameplay_new));
                    if (lan_hosting && lan_peer_connected) {
                        lan_send_config_pkt(&net, net_ready, LAN_NET_PKT_WELCOME,
                                            &lan_config, 0, lan_seed,
                                            (uint8_t)option_speed, lan_match_id);
                    }
                    build_lan_lobby_dialog(&lan_lobby_dialog, &lan_lobby_ready);
                    if (option_gameplay_new == WAR_GAMEPLAY_NEW_EXPERIENCE) {
                        open_new_exp_warning(&ui_state);
                    }
                }
            } else if (ui_state == UI_STATE_LAN_GAME &&
                       code == LAN_CODE_P1_RACE) {
                lan_config.race[0] ^= 1u;
                lan_lobby_state.p1_ready = 0;
                lan_lobby_state.p2_ready = 0;
                lan_cancel_countdown(&net, net_ready, 1);
                mp_send_sys_chat(&net, net_ready, &lan_lobby_state,
                                 LAN_NET_PKT_CHAT, "HOST SET P1: %s",
                                 lan_config.race[0] ? "ORC" : "HUMAN");
                if (lan_hosting && lan_peer_connected) {
                    lan_send_config_pkt(&net, net_ready, LAN_NET_PKT_WELCOME,
                                        &lan_config, 0, lan_seed,
                                        (uint8_t)option_speed, lan_match_id);
                }
                build_lan_lobby_dialog(&lan_lobby_dialog, &lan_lobby_ready);
            } else if (ui_state == UI_STATE_LAN_GAME &&
                       code == LAN_CODE_P1_TEAM) {
                lan_config.team[0] = (uint8_t)((lan_config.team[0] + 1u) & 3u);
                lan_lobby_state.p1_ready = 0;
                lan_lobby_state.p2_ready = 0;
                lan_cancel_countdown(&net, net_ready, 1);
                mp_send_sys_chat(&net, net_ready, &lan_lobby_state,
                                 LAN_NET_PKT_CHAT, "HOST SET P1 TEAM: T%u",
                                 (unsigned)lan_config.team[0] + 1u);
                if (lan_hosting && lan_peer_connected) {
                    lan_send_config_pkt(&net, net_ready, LAN_NET_PKT_WELCOME,
                                        &lan_config, 0, lan_seed,
                                        (uint8_t)option_speed, lan_match_id);
                }
                build_lan_lobby_dialog(&lan_lobby_dialog, &lan_lobby_ready);
            } else if (ui_state == UI_STATE_LAN_GAME &&
                       code == LAN_CODE_P2_MODE) {
                if (lan_role == COOP_ROLE_HOST && !lan_peer_connected) {
                    const char *mlbl;

                    lan_cycle_slot_mode(&lan_config, 1);
                    lan_lobby_state.p1_ready = 0;
                    mlbl = !lan_config.active[1]
                               ? "CLOSED"
                               : (lan_config.is_ai[1] ? "AI" : "OPEN");
                    mp_send_sys_chat(&net, net_ready, &lan_lobby_state,
                                     LAN_NET_PKT_CHAT, "HOST SET SLOT2: %s",
                                     mlbl);
                    build_lan_lobby_dialog(&lan_lobby_dialog, &lan_lobby_ready);
                }
            } else if (ui_state == UI_STATE_LAN_GAME &&
                       code == LAN_CODE_P2_RACE) {
                if (lan_role == COOP_ROLE_JOIN && lan_peer_connected) {
                    lan_config.race[1] ^= 1u;
                    lan_p2_prefs_seq++;
                    if (lan_p2_prefs_seq == 0) {
                        lan_p2_prefs_seq = 1;
                    }
                    lan_send_client_prefs(&net, net_ready);
                    build_lan_lobby_dialog(&lan_lobby_dialog, &lan_lobby_ready);
                } else if (lan_role == COOP_ROLE_HOST && !lan_peer_connected &&
                           lan_config.active[1] && lan_config.is_ai[1]) {
                    lan_config.race[1] ^= 1u;
                    lan_lobby_state.p1_ready = 0;
                    mp_send_sys_chat(&net, net_ready, &lan_lobby_state,
                                     LAN_NET_PKT_CHAT, "HOST SET S2: %s",
                                     lan_config.race[1] ? "ORC" : "HUMAN");
                    build_lan_lobby_dialog(&lan_lobby_dialog, &lan_lobby_ready);
                }
            } else if (ui_state == UI_STATE_LAN_GAME &&
                       code == LAN_CODE_P2_TEAM) {
                if (lan_role == COOP_ROLE_JOIN && lan_peer_connected) {
                    lan_config.team[1] =
                        (uint8_t)((lan_config.team[1] + 1u) & 3u);
                    lan_p2_prefs_seq++;
                    if (lan_p2_prefs_seq == 0) {
                        lan_p2_prefs_seq = 1;
                    }
                    lan_send_client_prefs(&net, net_ready);
                    build_lan_lobby_dialog(&lan_lobby_dialog, &lan_lobby_ready);
                } else if (lan_role == COOP_ROLE_HOST && !lan_peer_connected &&
                           lan_config.active[1] && lan_config.is_ai[1]) {
                    lan_config.team[1] =
                        (uint8_t)((lan_config.team[1] + 1u) & 3u);
                    lan_lobby_state.p1_ready = 0;
                    mp_send_sys_chat(&net, net_ready, &lan_lobby_state,
                                     LAN_NET_PKT_CHAT, "HOST SET S2 TEAM: T%u",
                                     (unsigned)lan_config.team[1] + 1u);
                    build_lan_lobby_dialog(&lan_lobby_dialog, &lan_lobby_ready);
                }
            } else if (ui_state == UI_STATE_LAN_GAME &&
                       code == LAN_CODE_P2_DIFF) {
                if (lan_role == COOP_ROLE_HOST && !lan_peer_connected &&
                    lan_config.active[1] && lan_config.is_ai[1]) {
                    lan_config.slot_diff[1] = (uint8_t)cycle_difficulty_for_mode(
                        (int)lan_config.slot_diff[1], 1, option_gameplay_new);
                    lan_lobby_state.p1_ready = 0;
                    mp_send_sys_chat(
                        &net, net_ready, &lan_lobby_state, LAN_NET_PKT_CHAT,
                        "HOST SET S2 AI: %s",
                        war_ai_difficulty_name(lan_config.slot_diff[1]));
                    build_lan_lobby_dialog(&lan_lobby_dialog, &lan_lobby_ready);
                }
            } else if (ui_state == UI_STATE_LAN_GAME &&
                       code == LAN_CODE_AI1_MODE) {
                lan_cycle_slot_mode(&lan_config, 2);
                lan_lobby_state.p1_ready = 0;
                lan_lobby_state.p2_ready = 0;
                lan_cancel_countdown(&net, net_ready, 1);
                mp_send_sys_chat(&net, net_ready, &lan_lobby_state,
                                 LAN_NET_PKT_CHAT, "HOST SET AI1: %s",
                                 lan_config.active[2] ? "AI" : "CLOSED");
                if (lan_hosting && lan_peer_connected) {
                    lan_send_config_pkt(&net, net_ready, LAN_NET_PKT_WELCOME,
                                        &lan_config, 0, lan_seed,
                                        (uint8_t)option_speed, lan_match_id);
                }
                build_lan_lobby_dialog(&lan_lobby_dialog, &lan_lobby_ready);
            } else if (ui_state == UI_STATE_LAN_GAME &&
                       code == LAN_CODE_AI2_MODE) {
                lan_cycle_slot_mode(&lan_config, 3);
                lan_lobby_state.p1_ready = 0;
                lan_lobby_state.p2_ready = 0;
                lan_cancel_countdown(&net, net_ready, 1);
                mp_send_sys_chat(&net, net_ready, &lan_lobby_state,
                                 LAN_NET_PKT_CHAT, "HOST SET AI2: %s",
                                 lan_config.active[3] ? "AI" : "CLOSED");
                if (lan_hosting && lan_peer_connected) {
                    lan_send_config_pkt(&net, net_ready, LAN_NET_PKT_WELCOME,
                                        &lan_config, 0, lan_seed,
                                        (uint8_t)option_speed, lan_match_id);
                }
                build_lan_lobby_dialog(&lan_lobby_dialog, &lan_lobby_ready);
            } else if (ui_state == UI_STATE_LAN_GAME &&
                       code == LAN_CODE_AI1_CYCLE) {
                lan_config.race[2] ^= 1u;
                lan_lobby_state.p1_ready = 0;
                lan_lobby_state.p2_ready = 0;
                lan_cancel_countdown(&net, net_ready, 1);
                mp_send_sys_chat(&net, net_ready, &lan_lobby_state,
                                 LAN_NET_PKT_CHAT, "HOST SET AI1: %s",
                                 lan_config.race[2] ? "ORC" : "HUMAN");
                if (lan_hosting && lan_peer_connected) {
                    lan_send_config_pkt(&net, net_ready, LAN_NET_PKT_WELCOME,
                                        &lan_config, 0, lan_seed,
                                        (uint8_t)option_speed, lan_match_id);
                }
                build_lan_lobby_dialog(&lan_lobby_dialog, &lan_lobby_ready);
            } else if (ui_state == UI_STATE_LAN_GAME &&
                       code == LAN_CODE_AI2_CYCLE) {
                lan_config.race[3] ^= 1u;
                lan_lobby_state.p1_ready = 0;
                lan_lobby_state.p2_ready = 0;
                lan_cancel_countdown(&net, net_ready, 1);
                mp_send_sys_chat(&net, net_ready, &lan_lobby_state,
                                 LAN_NET_PKT_CHAT, "HOST SET AI2: %s",
                                 lan_config.race[3] ? "ORC" : "HUMAN");
                if (lan_hosting && lan_peer_connected) {
                    lan_send_config_pkt(&net, net_ready, LAN_NET_PKT_WELCOME,
                                        &lan_config, 0, lan_seed,
                                        (uint8_t)option_speed, lan_match_id);
                }
                build_lan_lobby_dialog(&lan_lobby_dialog, &lan_lobby_ready);
            } else if (ui_state == UI_STATE_LAN_GAME &&
                       code == LAN_CODE_AI1_TEAM) {
                lan_config.team[2] = (uint8_t)((lan_config.team[2] + 1u) & 3u);
                lan_lobby_state.p1_ready = 0;
                lan_lobby_state.p2_ready = 0;
                lan_cancel_countdown(&net, net_ready, 1);
                mp_send_sys_chat(&net, net_ready, &lan_lobby_state,
                                 LAN_NET_PKT_CHAT, "HOST SET AI1 TEAM: T%u",
                                 (unsigned)lan_config.team[2] + 1u);
                if (lan_hosting && lan_peer_connected) {
                    lan_send_config_pkt(&net, net_ready, LAN_NET_PKT_WELCOME,
                                        &lan_config, 0, lan_seed,
                                        (uint8_t)option_speed, lan_match_id);
                }
                build_lan_lobby_dialog(&lan_lobby_dialog, &lan_lobby_ready);
            } else if (ui_state == UI_STATE_LAN_GAME &&
                       code == LAN_CODE_AI2_TEAM) {
                lan_config.team[3] = (uint8_t)((lan_config.team[3] + 1u) & 3u);
                lan_lobby_state.p1_ready = 0;
                lan_lobby_state.p2_ready = 0;
                lan_cancel_countdown(&net, net_ready, 1);
                mp_send_sys_chat(&net, net_ready, &lan_lobby_state,
                                 LAN_NET_PKT_CHAT, "HOST SET AI2 TEAM: T%u",
                                 (unsigned)lan_config.team[3] + 1u);
                if (lan_hosting && lan_peer_connected) {
                    lan_send_config_pkt(&net, net_ready, LAN_NET_PKT_WELCOME,
                                        &lan_config, 0, lan_seed,
                                        (uint8_t)option_speed, lan_match_id);
                }
                build_lan_lobby_dialog(&lan_lobby_dialog, &lan_lobby_ready);
            } else if (ui_state == UI_STATE_LAN_GAME &&
                       code == LAN_CODE_AI1_DIFF) {
                lan_config.slot_diff[2] = (uint8_t)cycle_difficulty_for_mode(
                    (int)lan_config.slot_diff[2], 1, option_gameplay_new);
                lan_lobby_state.p1_ready = 0;
                lan_lobby_state.p2_ready = 0;
                lan_cancel_countdown(&net, net_ready, 1);
                mp_send_sys_chat(
                    &net, net_ready, &lan_lobby_state, LAN_NET_PKT_CHAT,
                    "HOST SET AI1 DIFF: %s",
                    war_ai_difficulty_name(lan_config.slot_diff[2]));
                if (lan_hosting && lan_peer_connected) {
                    lan_send_config_pkt(&net, net_ready, LAN_NET_PKT_WELCOME,
                                        &lan_config, 0, lan_seed,
                                        (uint8_t)option_speed, lan_match_id);
                }
                build_lan_lobby_dialog(&lan_lobby_dialog, &lan_lobby_ready);
            } else if (ui_state == UI_STATE_LAN_GAME &&
                       code == LAN_CODE_AI2_DIFF) {
                lan_config.slot_diff[3] = (uint8_t)cycle_difficulty_for_mode(
                    (int)lan_config.slot_diff[3], 1, option_gameplay_new);
                lan_lobby_state.p1_ready = 0;
                lan_lobby_state.p2_ready = 0;
                lan_cancel_countdown(&net, net_ready, 1);
                mp_send_sys_chat(
                    &net, net_ready, &lan_lobby_state, LAN_NET_PKT_CHAT,
                    "HOST SET AI2 DIFF: %s",
                    war_ai_difficulty_name(lan_config.slot_diff[3]));
                if (lan_hosting && lan_peer_connected) {
                    lan_send_config_pkt(&net, net_ready, LAN_NET_PKT_WELCOME,
                                        &lan_config, 0, lan_seed,
                                        (uint8_t)option_speed, lan_match_id);
                }
                build_lan_lobby_dialog(&lan_lobby_dialog, &lan_lobby_ready);
            } else if (ui_state == UI_STATE_LAN_GAME &&
                       code == LAN_CODE_DIFF_CYCLE) {
                lan_config.difficulty = (uint8_t)((lan_config.difficulty + 1u) % 4u);
                option_difficulty = (int)lan_config.difficulty;
                save_host_settings();
                if (lan_hosting && lan_peer_connected) {
                    lan_send_config_pkt(&net, net_ready, LAN_NET_PKT_WELCOME,
                                        &lan_config, 0, lan_seed,
                                        (uint8_t)option_speed, lan_match_id);
                }
                build_lan_lobby_dialog(&lan_lobby_dialog, &lan_lobby_ready);
            } else if (ui_state == UI_STATE_LAN_GAME && code == LAN_CODE_ARMY) {
                custom_sub_for_lan = 1;
                memcpy(custom_temp_army, lan_config.army,
                       sizeof(custom_temp_army));
                custom_army_zero_warn = 0;
                build_custom_army_dialog();
                if (custom_army_ready) {
                    ui_state = UI_STATE_LAN_ARMY;
                }
            } else if (ui_state == UI_STATE_LAN_GAME && code == LAN_CODE_MAP) {
                custom_sub_for_lan = 1;
                custom_temp_map_group = lan_config.map_group;
                custom_temp_map_index = lan_config.map_index;
                build_custom_map_dialog();
                if (custom_map_ready) {
                    ui_state = UI_STATE_LAN_MAP;
                }
            } else if (ui_state == UI_STATE_LAN_GAME &&
                       code == LAN_CODE_IP_EDIT) {
                lan_lobby_state.chat_editing = 0;
                lan_ip_editing = lan_ip_editing ? 0 : 1;
                build_lan_lobby_dialog(&lan_lobby_dialog, &lan_lobby_ready);
            } else if (ui_state == UI_STATE_LAN_GAME &&
                       code == LAN_CODE_CHAT_EDIT) {
                lan_ip_editing = 0;
                lan_lobby_state.chat_editing =
                    lan_lobby_state.chat_editing ? 0 : 1;
                build_lan_lobby_dialog(&lan_lobby_dialog, &lan_lobby_ready);
            } else if (ui_state == UI_STATE_LAN_GAME &&
                       code >= LAN_CODE_SCAN_PICK_BASE &&
                       code < LAN_CODE_SCAN_PICK_BASE + WAR_MP_SCAN_MAX_HOSTS) {
                int idx = (int)(code - LAN_CODE_SCAN_PICK_BASE);

                if (idx >= 0 && idx < lan_lobby_state.scan_count) {
                    snprintf(lan_join_ip, sizeof(lan_join_ip), "%s",
                             lan_lobby_state.scan_hosts[idx].ip);
                    lan_ip_editing = 0;
                    build_lan_lobby_dialog(&lan_lobby_dialog, &lan_lobby_ready);
                }
            } else if (ui_state == UI_STATE_LAN_GAME && code == LAN_CODE_READY) {
                if (lan_role == COOP_ROLE_HOST) {
                    lan_lobby_state.p1_ready =
                        lan_lobby_state.p1_ready ? 0u : 1u;
                    if (lan_hosting && lan_peer_connected) {
                        lan_send_config_pkt(&net, net_ready,
                                            LAN_NET_PKT_WELCOME, &lan_config, 0,
                                            lan_seed, (uint8_t)option_speed,
                                            lan_match_id);
                    }
                } else if (lan_peer_connected) {
                    lan_lobby_state.p2_ready =
                        lan_lobby_state.p2_ready ? 0u : 1u;
                    mp_send_ready_pkt(&net, net_ready, LAN_NET_PKT_READY, 1u,
                                      lan_lobby_state.p2_ready);
                }
                build_lan_lobby_dialog(&lan_lobby_dialog, &lan_lobby_ready);
            } else if (ui_state == UI_STATE_LAN_GAME && code == LAN_CODE_SCAN) {
                lan_ip_editing = 0;
                lan_trigger_scan(&lan_lobby_dialog, &lan_lobby_ready);
            } else if (ui_state == UI_STATE_LAN_GAME && code == LAN_CODE_LOAD) {
                if (lan_hosting && lan_peer_connected) {
                    game_load_return_state = UI_STATE_LAN_GAME;
                    save_status_notice[0] = '\0';
                    build_slot_dialog(&game_load_dialog, &game_load_ready, 0,
                                      0, NULL);
                    if (game_load_ready) {
                        ui_state = UI_STATE_GAME_LOAD;
                        focus = 0;
                        stable_hover = -1;
                    }
                }
            } else if (ui_state == UI_STATE_LAN_GAME && code == LAN_CODE_SOLO) {
                WarLanConfig solo = lan_config;
                const char *seed_env = getenv("WAR_NATIVE_SEED");
                unsigned int sc;

                lan_close_net(&net, &net_ready, 0);
                solo.active[0] = 1;
                solo.is_ai[0] = 0;
                if (!solo.is_ai[1]) {
                    solo.active[1] = 0;
                }
                lan_seed = seed_env && *seed_env
                               ? (uint32_t)strtoul(seed_env, NULL, 0)
                               : (SDL_GetTicks() ^ 0x517cc1b7u);
                if (lan_seed == 0) {
                    lan_seed = 0x12345678u;
                }
                solo.seed = lan_seed;
                sc = war_lan_resolve_scenario(&solo, lan_seed);
                start_lan_game_session(&session, &session_active, &coop_active,
                                       &gameplay, war, war_size, sc, 0, &solo,
                                       0);
                ui_state = UI_STATE_MAIN;
                if (session_active) {
                    issue_test_command(&session);
                    render_gameplay_synced(window, &renderer, &gameplay, ui_state, &session, session_active);
                    option_present(renderer);
                    pace_frame(frame_start_ms);
                    frame++;
                    continue;
                }
            } else if (ui_state == UI_STATE_LAN_GAME &&
                       code == LAN_CODE_PRIMARY) {
                lan_ip_editing = 0;
                if (lan_role == COOP_ROLE_HOST) {
                    if (!lan_hosting) {
                        lan_begin_host(&net, &net_ready, &lan_lobby_dialog,
                                       &lan_lobby_ready);
                    } else if (lan_peer_connected) {
                        if (!lan_lobby_state.p1_ready ||
                            !lan_lobby_state.p2_ready) {
                            mp_send_sys_chat(
                                &net, net_ready, &lan_lobby_state,
                                LAN_NET_PKT_CHAT,
                                "BOTH PLAYERS MUST BE READY!");
                            build_lan_lobby_dialog(&lan_lobby_dialog,
                                                   &lan_lobby_ready);
                        } else {
                            lan_launch_match(&session, &session_active,
                                             &coop_active, &gameplay, &net,
                                             net_ready, &ui_state, war,
                                             war_size);
                            if (session_active) {
                                issue_test_command(&session);
                                render_gameplay_synced(window, &renderer,
                                                       &gameplay, ui_state,
                                                       &session,
                                                       session_active);
                                option_present(renderer);
                                pace_frame(frame_start_ms);
                                frame++;
                                continue;
                            }
                        }
                    }
                } else {
                    if (!lan_joining) {
                        lan_begin_join(&net, &net_ready, &lan_lobby_dialog,
                                       &lan_lobby_ready);
                    } else {
                        int was_online = online_session_active;

                        lan_close_net(&net, &net_ready, 1);
                        if (was_online) {
                            enter_online_browser(&ui_state,
                                                 WAR_RLY_MODE_SKIRMISH);
                        } else {
                            snprintf(lan_status_text, sizeof(lan_status_text),
                                     "DISCONNECTED");
                            build_lan_lobby_dialog(&lan_lobby_dialog,
                                                   &lan_lobby_ready);
                        }
                    }
                }
            }
            if (session_active && !net_ready) {
                start_net(&net, &net_ready);
            }
            if (session_active) {
                apply_save_action(&session, &session_active, &coop_active,
                                  war, war_size, net_ready);
            }
            if (is_options_state(ui_state) && options_dialog_for_state(ui_state)) {
                current = options_dialog_for_state(ui_state);
            } else if (ui_state == UI_STATE_LOBBY && lobby_ready) {
                current = &lobby;
            } else if (ui_state == UI_STATE_LAN_GAME && lan_lobby_ready) {
                current = &lan_lobby_dialog;
            } else if (ui_state == UI_STATE_LAN_ARMY && custom_army_ready) {
                current = &custom_army_dialog;
            } else if (ui_state == UI_STATE_LAN_MAP && custom_map_ready) {
                current = &custom_map_dialog;
            } else if (ui_state == UI_STATE_MISSIONS && missions_ready) {
                current = &missions;
            } else if (ui_state == UI_STATE_MISSION_OBJECTIVES &&
                       mission_objectives_ready) {
                current = &mission_objectives_dialog;
            } else if (ui_state == UI_STATE_CUSTOM_GAME && custom_game_ready) {
                current = &custom_game_dialog;
            } else if (ui_state == UI_STATE_CUSTOM_RACE && custom_race_ready) {
                current = &custom_race_dialog;
            } else if (ui_state == UI_STATE_CUSTOM_ARMY && custom_army_ready) {
                current = &custom_army_dialog;
            } else if (ui_state == UI_STATE_CUSTOM_MAP && custom_map_ready) {
                current = &custom_map_dialog;
            } else if (ui_state == UI_STATE_NEW_EXP_WARNING &&
                       new_exp_warn_ready) {
                current = &new_exp_warn_dialog;
            } else if (ui_state == UI_STATE_CAMPAIGN && campaign_ready) {
                current = &campaign;
            } else if (ui_state == UI_STATE_GAME_TYPE && game_type_ready) {
                current = &game_type;
            } else if (ui_state == UI_STATE_MP_MODE && mp_mode_ready) {
                current = &mp_mode_dialog;
            } else if (ui_state == UI_STATE_ONLINE && online_ready) {
                current = &online_dialog;
            } else if (ui_state == UI_STATE_OPTIONS && options_ready) {
                current = &options_dialog;
            } else if (ui_state == UI_STATE_OPTIONS_GRAPHICS && graphics_ready) {
                current = &graphics_dialog;
            } else if (ui_state == UI_STATE_OPTIONS_RESOLUTION && resolution_ready) {
                current = &resolution_dialog;
            } else if (ui_state == UI_STATE_OPTIONS_AUDIO && audio_ready) {
                current = &audio_dialog;
            } else if (ui_state == UI_STATE_OPTIONS_GAMEPLAY &&
                       gameplay_options_ready) {
                current = &gameplay_options_dialog;
            } else if (ui_state == UI_STATE_OPTIONS_LANGUAGE && language_ready) {
                current = &language_dialog;
            } else if (ui_state == UI_STATE_OPTIONS_MISC && misc_ready) {
                current = &misc_dialog;
            } else if (ui_state == UI_STATE_OPTIONS_KEYS && keys_ready) {
                current = &keys_dialog;
            } else if (ui_state == UI_STATE_GAME_MENU && game_menu_ready) {
                current = &game_menu_dialog;
            } else if (ui_state == UI_STATE_GAME_SAVE && game_save_ready) {
                current = &game_save_dialog;
            } else if (ui_state == UI_STATE_GAME_LOAD && game_load_ready) {
                current = &game_load_dialog;
            } else if (ui_state == UI_STATE_GAME_RESTART && game_restart_ready) {
                current = &game_restart_dialog;
            } else if (ui_state == UI_STATE_GAME_QUIT && game_quit_ready) {
                current = &game_quit_dialog;
            } else if (ui_state == UI_STATE_GAME_DEBUG && game_debug_ready) {
                current = &game_debug_dialog;
            } else if (ui_state == UI_STATE_MISSION_VICTORY_DIALOG &&
                       mission_victory_ready) {
                current = &mission_victory_dialog;
            } else if (ui_state == UI_STATE_MISSION_DEFEAT_DIALOG &&
                       mission_defeat_ready) {
                current = &mission_defeat_dialog;
            } else if (ui_state == UI_STATE_END_SCREEN) {
                current = &menu;
            } else {
                current = &menu;
                ui_state = UI_STATE_MAIN;
            }
            focus = (ui_state == UI_STATE_MISSION_VICTORY_DIALOG &&
                     current->count > 1)
                        ? 1
                        : ((ui_state == UI_STATE_CUSTOM_MAP ||
                            ui_state == UI_STATE_LAN_MAP)
                               ? (int)custom_temp_map_group
                               : (((ui_state == UI_STATE_LOBBY &&
                                    coop_role == COOP_ROLE_JOIN) ||
                                   (ui_state == UI_STATE_LAN_GAME &&
                                    lan_role == COOP_ROLE_JOIN)) &&
                                  current->count > 1
                                      ? 1
                                      : 0));
            stable_hover = -1;
            hover = -1;
            if (ui_state == UI_STATE_END_SCREEN && end_screen.active) {
                sync_logical_frame_size(
                    window, &renderer,
                    desired_logical_width(ui_state, session_active),
                    &session, session_active);
                draw_end_screen(renderer);
                option_present(renderer);
                pace_frame(frame_start_ms);
                frame++;
                continue;
            }
        }
        highlight = hover >= 0 ? -1 : (current->count ? focus : -1);
        if (session_active && is_gameplay_ui_state(ui_state)) {
            render_gameplay_synced(window, &renderer, &gameplay, ui_state, &session, session_active);
            draw_gameplay_cursor(renderer, &gameplay, &session, cursors,
                                 cursors_ready, ui.palette, logical_x,
                                 logical_y);
            option_present(renderer);
            pace_frame(frame_start_ms);
            frame++;
            continue;
        }
        if (session_active && is_game_dialog_ui_state(ui_state)) {
            WarUiRenderer game_ui = ui;

            if (session.palette) {
                memcpy(game_ui.palette, session.palette, WAR_PALETTE_SIZE);
            }
            render_gameplay_synced(window, &renderer, &gameplay, ui_state, &session, session_active);
            war_render_dialog_overlay(renderer, current, hover, highlight,
                                      &game_ui, UI_SCALE);
        } else if (ui_state == UI_STATE_GAME_TYPE) {
            sync_logical_frame_size(
                window, &renderer,
                desired_logical_width(ui_state, session_active),
                &session, session_active);
            war_mp_render_hub(renderer, &ui, &mp_assets, current, hover,
                              highlight, coop_local_ip, option_player_name,
                              mp_hub_name_editing, game_type_notice, UI_SCALE);
        } else if (ui_state == UI_STATE_MP_MODE) {
            sync_logical_frame_size(
                window, &renderer,
                desired_logical_width(ui_state, session_active),
                &session, session_active);
            war_mp_render_mode_select(
                renderer, &ui, &mp_assets, current, hover, highlight,
                mp_mode_is_online, coop_local_ip, option_player_name,
                mp_mode_notice, UI_SCALE);
        } else if (ui_state == UI_STATE_ONLINE) {
            sync_logical_frame_size(
                window, &renderer,
                desired_logical_width(ui_state, session_active),
                &session, session_active);
            war_mp_render_online_browser(renderer, &ui, &mp_assets, current,
                                         hover, highlight, &online_state,
                                         option_player_name, UI_SCALE);
        } else if (ui_state == UI_STATE_LOBBY) {
            int l_pop = coop_role == COOP_ROLE_HOST ? option_pop_limit
                                                    : effective_pop_limit();
            int l_spd = coop_role == COOP_ROLE_HOST ? option_speed
                                                    : effective_game_speed();
            int l_gmode = coop_role == COOP_ROLE_HOST ? option_gameplay_new
                                                      : effective_gameplay_new();

            sync_logical_frame_size(
                window, &renderer,
                desired_logical_width(ui_state, session_active),
                &session, session_active);
            ensure_coop_preview(war, war_size);
            war_mp_render_coop_lobby(
                renderer, &ui, &mp_assets, current, hover, highlight,
                &coop_lobby_state, &coop_map_preview,
                coop_role == COOP_ROLE_HOST, coop_hosting, coop_joining,
                coop_peer_connected, coop_race, coop_mission, coop_difficulty,
                l_pop, l_spd, l_gmode, coop_local_ip, coop_join_ip,
                coop_ip_editing, coop_port_from_env(),
                online_session_active ? online_room_code : NULL,
                coop_status_text, coop_scan_text,
                campaign_mission_name(coop_race, coop_mission), UI_SCALE);
        } else if (ui_state == UI_STATE_LAN_GAME) {
            char mname[32];
            size_t mk;
            int l_pop = lan_role == COOP_ROLE_HOST ? option_pop_limit
                                                   : effective_pop_limit();
            int l_spd = lan_role == COOP_ROLE_HOST ? option_speed
                                                   : effective_game_speed();
            int l_gmode = lan_role == COOP_ROLE_HOST ? option_gameplay_new
                                                     : effective_gameplay_new();

            sync_logical_frame_size(
                window, &renderer,
                desired_logical_width(ui_state, session_active),
                &session, session_active);
            ensure_lan_preview(war, war_size);
            custom_map_entry_name(lan_config.map_group, lan_config.map_index,
                                  mname, sizeof(mname));
            for (mk = 0; mname[mk]; mk++) {
                mname[mk] = (char)toupper((unsigned char)mname[mk]);
            }
            war_mp_render_lan_lobby(
                renderer, &ui, &mp_assets, current, hover, highlight,
                &lan_lobby_state, &lan_map_preview, lan_role == COOP_ROLE_HOST,
                lan_hosting, lan_joining, lan_peer_connected, &lan_config,
                coop_local_ip, lan_join_ip, lan_ip_editing, lan_port_from_env(),
                online_session_active ? online_room_code : NULL,
                lan_status_text, lan_scan_text, mname,
                custom_army_total(lan_config.army), l_pop, l_spd, l_gmode,
                UI_SCALE);
        } else if (ui_state == UI_STATE_CUSTOM_GAME && custom_game_ready) {
            char mname[32];
            size_t mk;

            sync_logical_frame_size(
                window, &renderer,
                desired_logical_width(ui_state, session_active),
                &session, session_active);
            ensure_custom_preview(war, war_size);
            custom_map_entry_name(custom_lan_config.map_group,
                                  custom_lan_config.map_index, mname,
                                  sizeof(mname));
            for (mk = 0; mname[mk]; mk++) {
                mname[mk] = (char)toupper((unsigned char)mname[mk]);
            }
            war_mp_render_custom_game(
                renderer, &ui, &mp_assets, current, hover, highlight,
                &custom_map_preview, &custom_lan_config, option_player_name,
                mname, custom_army_total(custom_lan_config.army),
                custom_army_zero_warn, custom_enemy_warn,
                custom_is_dungeon_map(&custom_lan_config), option_pop_limit,
                option_speed, option_gameplay_new, UI_SCALE);
        } else if (ui_state == UI_STATE_MISSIONS && missions_ready) {
            unsigned int unlocked_n = mission_count(mission_menu_race);
            unsigned int preview_m = unlocked_n > 0 ? unlocked_n : 1u;
            const char *mnames[MAX_CAMPAIGN_MISSIONS];
            int mi;

            if (hover >= 0 && hover < current->count &&
                current->items[hover].code >= 1u &&
                current->items[hover].code <= MAX_CAMPAIGN_MISSIONS) {
                preview_m = (unsigned int)current->items[hover].code;
            } else if (highlight >= 0 && highlight < current->count &&
                       current->items[highlight].code >= 1u &&
                       current->items[highlight].code <= MAX_CAMPAIGN_MISSIONS) {
                preview_m = (unsigned int)current->items[highlight].code;
            }
            for (mi = 0; mi < MAX_CAMPAIGN_MISSIONS; mi++) {
                mnames[mi] = campaign_mission_name(mission_menu_race,
                                                   (unsigned int)(mi + 1));
            }
            sync_logical_frame_size(
                window, &renderer,
                desired_logical_width(ui_state, session_active),
                &session, session_active);
            ensure_mission_preview(war, war_size, mission_menu_race, preview_m);
            war_mp_render_missions(
                renderer, &ui, current, hover, highlight, &mission_map_preview,
                mission_menu_race, unlocked_n, mission_unlock_all(), preview_m,
                campaign_mission_name(mission_menu_race, preview_m), mnames,
                option_pop_limit, option_speed, option_gameplay_new, UI_SCALE);
        } else if (ui_state == UI_STATE_CAMPAIGN && campaign_ready) {
            sync_logical_frame_size(
                window, &renderer,
                desired_logical_width(ui_state, session_active),
                &session, session_active);
            war_mp_render_campaign_select(
                renderer, &ui, &mp_assets, current, hover, highlight,
                option_player_name, mission_count(0), mission_count(1),
                mission_unlock_all(), UI_SCALE);
        } else if (ui_state == UI_STATE_GAME_LOAD && game_load_ready) {
            int preview_slot = 0;
            int si;

            for (si = 0; si < WAR_SLOT_COUNT; si++) {
                if (load_slot_meta[si].occupied) {
                    preview_slot = si;
                    break;
                }
            }
            if (hover >= 0 && hover < current->count &&
                current->items[hover].code >= SAVE_SLOT_CODE_BASE &&
                current->items[hover].code <
                    SAVE_SLOT_CODE_BASE + WAR_SLOT_COUNT) {
                preview_slot =
                    (int)(current->items[hover].code - SAVE_SLOT_CODE_BASE);
            } else if (highlight >= 0 && highlight < current->count &&
                       current->items[highlight].code >= SAVE_SLOT_CODE_BASE &&
                       current->items[highlight].code <
                           SAVE_SLOT_CODE_BASE + WAR_SLOT_COUNT) {
                preview_slot = (int)(current->items[highlight].code -
                                     SAVE_SLOT_CODE_BASE);
            }
            if (load_slot_meta[preview_slot].occupied &&
                load_slot_meta[preview_slot].scenario_id > 0u) {
                ensure_load_preview(war, war_size,
                                    load_slot_meta[preview_slot].scenario_id);
            }
            sync_logical_frame_size(
                window, &renderer,
                desired_logical_width(ui_state, session_active),
                &session, session_active);
            war_mp_render_load_game(
                renderer, &ui, current, hover, highlight, load_slot_meta,
                preview_slot,
                load_slot_meta[preview_slot].occupied ? &load_map_preview
                                                      : NULL,
                save_status_notice, option_player_name, UI_SCALE);
        } else if (is_options_state(ui_state) && !options_use_game_layout()) {
            WarMpOptionsSummary opt_sum;
            int k;

            memset(&opt_sum, 0, sizeof(opt_sum));
            switch (ui_state) {
            case UI_STATE_OPTIONS_GRAPHICS:
                opt_sum.kind = WAR_MP_OPT_GRAPHICS;
                break;
            case UI_STATE_OPTIONS_RESOLUTION:
                opt_sum.kind = WAR_MP_OPT_RESOLUTION;
                break;
            case UI_STATE_OPTIONS_AUDIO:
                opt_sum.kind = WAR_MP_OPT_AUDIO;
                break;
            case UI_STATE_OPTIONS_GAMEPLAY:
                opt_sum.kind = WAR_MP_OPT_GAMEPLAY;
                break;
            case UI_STATE_OPTIONS_LANGUAGE:
                opt_sum.kind = WAR_MP_OPT_LANGUAGE;
                break;
            case UI_STATE_OPTIONS_MISC:
                opt_sum.kind = WAR_MP_OPT_MISC;
                break;
            case UI_STATE_OPTIONS_KEYS:
                opt_sum.kind = WAR_MP_OPT_KEYS;
                break;
            case UI_STATE_COOP_ROLES:
                opt_sum.kind = WAR_MP_OPT_COOP_ROLES;
                break;
            default:
                opt_sum.kind = WAR_MP_OPT_HUB;
                break;
            }
            opt_sum.player_name = option_player_name;
            opt_sum.display_mode = option_mode;
            opt_sum.res_w = option_sizes[option_size].w;
            opt_sum.res_h = option_sizes[option_size].h;
            opt_sum.graphics_new = option_graphics_new;
            opt_sum.graphics_scale = option_graphics_scale;
            for (k = 0; k < 4; k++) {
                opt_sum.volumes[k] = option_volumes[k];
            }
            opt_sum.gameplay_mode = option_gameplay_new;
            opt_sum.difficulty = option_difficulty;
            opt_sum.pop_limit = option_pop_limit;
            opt_sum.speed = option_speed;
            opt_sum.language = option_language;
            opt_sum.controls_new = option_controls_new;
            opt_sum.scroll_speed = option_scroll_speed;
            opt_sum.key_scroll_speed = option_key_scroll_speed;
            opt_sum.keys_capturing_slot = keys_capturing_slot;
            opt_sum.show_coop_roles =
                (options_return_state == UI_STATE_LOBBY) ||
                (gameplay.session && gameplay.session->sim.coop_mode);
            opt_sum.coop_host_can_edit = (coop_role == COOP_ROLE_HOST);
            opt_sum.mp_locked = mp_gameplay_options_locked();
            opt_sum.mode_locked = gameplay_mode_locked();
            opt_sum.diff_locked = difficulty_option_locked();
            opt_sum.res_dropdown_open = res_dropdown_open;
            sync_logical_frame_size(
                window, &renderer,
                desired_logical_width(ui_state, session_active),
                &session, session_active);
            war_mp_render_options(renderer, &ui, &mp_assets, current, hover,
                                  highlight, &opt_sum, UI_SCALE);
        } else {
            sync_logical_frame_size(
                window, &renderer,
                desired_logical_width(ui_state, session_active),
                &session, session_active);
            war_render_dialog(renderer, current, hover, highlight, &ui, UI_SCALE);
        }
        if (ui_state == UI_STATE_OPTIONS_GRAPHICS && res_dropdown_open) {
            WarUiRenderer dd_ui = ui;

            if (session_active && is_game_dialog_ui_state(ui_state) &&
                session.palette) {
                memcpy(dd_ui.palette, session.palette, WAR_PALETTE_SIZE);
            }
            draw_res_dropdown(renderer, current, &dd_ui, logical_x / UI_SCALE,
                              logical_y / UI_SCALE);
        }
        if (ui_state == UI_STATE_OPTIONS_AUDIO) {
            draw_audio_sliders(renderer, current, hover);
        }
        if (ui_state == UI_STATE_OPTIONS_GAMEPLAY) {
            draw_speed_slider(renderer, current, hover);
        }
        if (ui_state == UI_STATE_OPTIONS_MISC) {
            draw_scroll_speed_slider(renderer, current, hover);
        }
        if (ui_state == UI_STATE_CUSTOM_MAP || ui_state == UI_STATE_LAN_MAP) {
            draw_custom_map_list(renderer, &ui, UI_SCALE);
        }
        draw_slot_overlay(renderer);
        if (ui_state == UI_STATE_MAIN) {
            draw_options_gear(renderer, &ui, gear_hover);
        }
        if (cursors_ready[0]) {
            const uint8_t *cursor_palette =
                (session_active && session.palette) ? session.palette
                                                    : ui.palette;

            war_cursor_draw(renderer, &cursors[0],
                            logical_x - cursors[0].hot_x * UI_SCALE,
                            logical_y - cursors[0].hot_y * UI_SCALE,
                            cursor_palette, UI_SCALE);
        }
        option_present(renderer);
        if (screenshot_path && frame == screenshot_frame) {
            if (war_render_dump_bmp(renderer, screenshot_path)) {
                fprintf(stderr, "screenshot: %s\n", screenshot_path);
            } else {
                fprintf(stderr, "screenshot: failed %s\n", screenshot_path);
            }
        }
        pace_frame(frame_start_ms);
        frame++;
    }

    free_intro();
    free_briefing();
    free_end_screen();
    if (option_screen_texture) {
        SDL_DestroyTexture(option_screen_texture);
        option_screen_texture = NULL;
    }
    war_graphics_invalidate_renderer(renderer);
    war_terrain_invalidate_renderer(renderer);
    war_fog_invalidate_renderer(renderer);
    war_hud_invalidate_renderer(renderer);
    war_gameplay_hud_invalidate_renderer(renderer);
    SDL_DestroyRenderer(renderer);
    if (vk_frame_surface) {
        SDL_FreeSurface(vk_frame_surface);
        vk_frame_surface = NULL;
    }
    if (vk_presenter) {
        war_vulkan_destroy(vk_presenter);
        vk_presenter = NULL;
    }
    SDL_DestroyWindow(window);
    war_mp_assets_free(&mp_assets);
    war_ui_free(&ui);
    war_loc_shutdown();
    war_audio_shutdown();
    SDL_Quit();
    for (int i = 0; i < WAR_CONTROL_CURSOR_COUNT; i++) {
        if (cursors_ready[i]) {
            war_cursor_free(&cursors[i]);
        }
    }
    if (mission_victory_ready) {
        war_dialog_free(&mission_victory_dialog);
    }
    if (mission_defeat_ready) {
        war_dialog_free(&mission_defeat_dialog);
    }
    if (session_active) {
        war_session_shutdown(&session);
    }
    if (net_ready) {
        fprintf(stderr, "net stats: sent=%d received=%d sync_error=%d\n",
                net.sent, net.received, session.packets.sync_error);
        coop_close_net(&net, &net_ready,
                       session_active ? session.sim.local_seat
                                      : (uint8_t)coop_role);
    } else if (coop_disc_ready) {
        war_net_free(&coop_disc_net);
        coop_disc_ready = 0;
    }
    online_close_ctrl();
    if (game_type_ready) {
        war_dialog_free(&game_type);
    }
    if (mp_mode_ready) {
        war_dialog_free(&mp_mode_dialog);
    }
    if (online_ready) {
        war_dialog_free(&online_dialog);
    }
    if (campaign_ready) {
        war_dialog_free(&campaign);
    }
    if (missions_ready) {
        war_dialog_free(&missions);
    }
    if (options_ready) {
        war_dialog_free(&options_dialog);
    }
    if (graphics_ready) {
        war_dialog_free(&graphics_dialog);
    }
    if (audio_ready) {
        war_dialog_free(&audio_dialog);
    }
    if (gameplay_options_ready) {
        war_dialog_free(&gameplay_options_dialog);
    }
    if (language_ready) {
        war_dialog_free(&language_dialog);
    }
    if (misc_ready) {
        war_dialog_free(&misc_dialog);
    }
    if (keys_ready) {
        war_dialog_free(&keys_dialog);
    }
    if (game_menu_ready) {
        war_dialog_free(&game_menu_dialog);
    }
    if (game_gameplay_options_ready) {
        war_dialog_free(&game_gameplay_options_dialog);
    }
    if (game_save_ready) {
        war_dialog_free(&game_save_dialog);
    }
    if (game_load_ready) {
        war_dialog_free(&game_load_dialog);
    }
    if (game_restart_ready) {
        war_dialog_free(&game_restart_dialog);
    }
    if (game_quit_ready) {
        war_dialog_free(&game_quit_dialog);
    }
    if (game_debug_ready) {
        war_dialog_free(&game_debug_dialog);
    }
    if (mission_objectives_ready) {
        war_dialog_free(&mission_objectives_dialog);
    }
    if (custom_game_ready) {
        war_dialog_free(&custom_game_dialog);
    }
    if (custom_race_ready) {
        war_dialog_free(&custom_race_dialog);
    }
    if (custom_army_ready) {
        war_dialog_free(&custom_army_dialog);
    }
    if (custom_map_ready) {
        war_dialog_free(&custom_map_dialog);
    }
    if (new_exp_warn_ready) {
        war_dialog_free(&new_exp_warn_dialog);
    }
    if (lobby_ready) {
        war_dialog_free(&lobby);
    }
    if (lan_lobby_ready) {
        war_dialog_free(&lan_lobby_dialog);
    }
    war_dialog_free(&menu);
    free(war);
    return 0;
}
