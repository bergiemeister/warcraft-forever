#ifndef WAR_GAMEPLAY_H
#define WAR_GAMEPLAY_H

#include <SDL.h>

#include <stdint.h>

#include "war_controls.h"
#include "war_input.h"
#include "war_session.h"

#define WAR_GAMEPLAY_VIEW_X 144
#define WAR_GAMEPLAY_VIEW_Y 24
#define WAR_GAMEPLAY_VIEW_W 480
#define WAR_GAMEPLAY_VIEW_H 352
#define WAR_GAMEPLAY_EDGE_MARGIN 8
#define WAR_GAMEPLAY_SCROLL_SPEED 32
#define WAR_GAMEPLAY_MAX_SELECTION WAR_SIM_MAX_SELECTED

typedef struct {
    int active;
    int dragged;
    int visible;
    int additive;
    int box_enabled;
    int press_unit;
    int start_x;
    int start_y;
    int x;
    int y;
} WarGameplayDrag;

struct WarGameplay {
    WarSession *session;
    int frame;
    int arrow_hold_ticks;
    int scroll_acc_x;
    int scroll_acc_y;
    int scroll_x;
    int scroll_y;
    int mouse_edge_x;
    int mouse_edge_y;
    int mouse_x;
    int mouse_y;
    uint8_t pending_order;
    uint8_t command_menu;
    int menu_info_hover;
    int gameplay_new;
    int graphics_new;
    int camera_scroll_speed;
    int paused;
    int restart_countdown_sec;
    uint32_t last_click_ms;
    int last_click_unit;
    int last_click_x;
    int last_click_y;
    char status_notice[96];
    uint32_t status_notice_until_ms;
    int status_notice_slot;
    WarGameplayDrag drag;
    WarControls controls;
};

void war_gameplay_set_status_notice(WarGameplay *gameplay, const char *text,
                                    int slot);
void war_gameplay_init(WarGameplay *gameplay, WarSession *session);
void war_gameplay_set_controls(WarGameplay *gameplay, int use_new_controls);
void war_gameplay_set_gameplay_mode(WarGameplay *gameplay, int gameplay_new);
void war_gameplay_set_graphics_mode(WarGameplay *gameplay, int graphics_new);
void war_gameplay_set_scroll_speed(WarGameplay *gameplay, int speed);
void war_gameplay_set_building_keys(WarGameplay *gameplay,
                                    const int keys[WAR_BUILDING_BIND_COUNT]);
void war_gameplay_enter(WarGameplay *gameplay, WarSession *session,
                        int use_new_controls);
void war_gameplay_leave(WarGameplay *gameplay);
int war_gameplay_active(const WarGameplay *gameplay);
void war_gameplay_update(WarGameplay *gameplay, const WarInput *input,
                         int logical_x, int logical_y, int logical_w,
                         int logical_h);
void war_gameplay_click(WarGameplay *gameplay, int x, int y, int right_button);
void war_gameplay_issue_order(WarGameplay *gameplay, int x, int y);
void war_gameplay_issue_order_ex(WarGameplay *gameplay, int x, int y,
                                 int queued);
void war_gameplay_issue_order_forced(WarGameplay *gameplay, int x, int y,
                                     uint8_t order);
void war_gameplay_issue_order_forced_ex(WarGameplay *gameplay, int x, int y,
                                        uint8_t order, int queued);
int war_gameplay_command_click(WarGameplay *gameplay, int x, int y);
int war_gameplay_command_slot(WarGameplay *gameplay, int slot);
void war_gameplay_render(SDL_Renderer *renderer, const WarGameplay *gameplay);

#endif
