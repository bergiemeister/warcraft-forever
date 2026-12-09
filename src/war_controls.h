#ifndef WAR_CONTROLS_H
#define WAR_CONTROLS_H

#include <SDL.h>

#include <stdint.h>

#include "war_input.h"
#include "war_settings.h"

typedef struct WarGameplay WarGameplay;
typedef struct WarSession WarSession;

#define WAR_CONTROL_CURSOR_NORMAL 0
#define WAR_CONTROL_CURSOR_TARGET 2
#define WAR_CONTROL_CURSOR_OWN_TARGET 3
#define WAR_CONTROL_CURSOR_ENEMY_TARGET 4
#define WAR_CONTROL_CURSOR_NO_TARGET 5
#define WAR_CONTROL_CURSOR_DRAG 6
#define WAR_CONTROL_CURSOR_SCROLL_BASE 8
#define WAR_CONTROL_CURSOR_COUNT 16
#define WAR_CONTROL_ADD_CTRL 1
#define WAR_CONTROL_ADD_SHIFT 2
#define WAR_CONTROL_GROUP_COUNT 4
#define WAR_CONTROL_GROUP_CAP 32

typedef struct {
    uint8_t max_selection;
    uint8_t allow_worker_multiselection;
    uint8_t right_click_orders;
    uint8_t require_road_adjacency_for_buildings;
    uint8_t allow_control_groups;
    uint8_t drag_box_without_modifier;
    uint8_t additive_modifier;
} WarControlRules;

typedef struct {
    const WarControlRules *rules;
    uint8_t target_kind;
    uint8_t target_arg;
    uint8_t cursor_shape;
    uint8_t minimap_drag;
    uint8_t pending_target_ref;
    uint8_t shift_build_used;
    uint8_t line_drag_active;
    uint8_t gameplay_new;
    int16_t line_start_x;
    int16_t line_start_y;
    int16_t line_end_x;
    int16_t line_end_y;
    uint16_t groups[WAR_CONTROL_GROUP_COUNT][WAR_CONTROL_GROUP_CAP];
    uint8_t group_counts[WAR_CONTROL_GROUP_COUNT];
    int building_keys[WAR_BUILDING_BIND_COUNT];
} WarControls;

const WarControlRules *war_controls_classic_rules(void);
const WarControlRules *war_controls_new_rules(void);
void war_controls_init(WarControls *controls, const WarControlRules *rules);
void war_controls_set_building_keys(WarControls *controls,
                                    const int keys[WAR_BUILDING_BIND_COUNT]);
int war_controls_unit_group(const WarControls *controls, uint16_t unit_index);
int war_controls_target_active(const WarControls *controls);
int war_controls_target_command(uint8_t kind);
int war_controls_cursor_shape(const WarControls *controls);
int war_controls_build_placement_valid(const WarControls *controls,
                                       const WarSession *session, uint8_t type,
                                       int tile_x, int tile_y);
void war_controls_begin(WarControls *controls, WarGameplay *gameplay,
                        uint8_t kind, uint8_t arg);
void war_controls_cancel(WarControls *controls, WarGameplay *gameplay);
int war_controls_handle_click(WarControls *controls, WarGameplay *gameplay,
                              int x, int y, int right_button, int ctrl_held,
                              int shift_held);
int war_controls_handle_key(WarControls *controls, WarGameplay *gameplay,
                            int key, int ctrl_held);
int war_controls_handle_key_ex(WarControls *controls, WarGameplay *gameplay,
                               int key, int ctrl_held, int shift_held);
void war_controls_update(WarControls *controls, WarGameplay *gameplay,
                         const WarInput *input, int logical_x, int logical_y);
void war_controls_draw_cursor(SDL_Renderer *renderer,
                              const WarControls *controls, int logical_x,
                              int logical_y, int scale);

#endif
