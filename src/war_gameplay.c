#include "war_gameplay.h"

#include "war_audio.h"
#include "war_commands.h"
#include "war_fog.h"
#include "war_font.h"
#include "war_gameplay_hud.h"
#include "war_gameplay_selection.h"
#include "war_gameplay_units.h"
#include "war_loc.h"
#include "war_map.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static SDL_Surface *zoom_surf;
static SDL_Renderer *zoom_sw_renderer;
static SDL_Texture *zoom_tex;
static SDL_Renderer *zoom_tex_owner;
static int zoom_buf_w;
static int zoom_buf_h;

static void free_zoom_buffers(void)
{
    if (zoom_tex) {
        SDL_DestroyTexture(zoom_tex);
        zoom_tex = NULL;
    }
    zoom_tex_owner = NULL;
    if (zoom_sw_renderer) {
        war_graphics_invalidate_renderer(zoom_sw_renderer);
        war_terrain_invalidate_renderer(zoom_sw_renderer);
        war_fog_invalidate_renderer(zoom_sw_renderer);
        war_hud_invalidate_renderer(zoom_sw_renderer);
        war_gameplay_hud_invalidate_renderer(zoom_sw_renderer);
        SDL_DestroyRenderer(zoom_sw_renderer);
        zoom_sw_renderer = NULL;
    }
    if (zoom_surf) {
        SDL_FreeSurface(zoom_surf);
        zoom_surf = NULL;
    }
    zoom_buf_w = 0;
    zoom_buf_h = 0;
}

void war_gameplay_init(WarGameplay *gameplay, WarSession *session)
{
    if (!gameplay) {
        return;
    }
    memset(gameplay, 0, sizeof(*gameplay));
    gameplay->session = session;
    gameplay->gameplay_new = 1;
    gameplay->graphics_new = 1;
    gameplay->camera_scroll_speed = 50;
    gameplay->key_scroll_speed = 50;
    gameplay->last_click_unit = -1;
    war_controls_init(&gameplay->controls, war_controls_classic_rules());
}

void war_gameplay_set_controls(WarGameplay *gameplay, int use_new_controls)
{
    int gp_new;
    int gfx_new;
    int scroll_spd;
    int key_scroll_spd;
    int bkeys[WAR_BUILDING_BIND_COUNT];

    if (!gameplay) {
        return;
    }
    gp_new = gameplay->gameplay_new;
    gfx_new = gameplay->graphics_new;
    scroll_spd = gameplay->camera_scroll_speed;
    key_scroll_spd = gameplay->key_scroll_speed;
    memcpy(bkeys, gameplay->controls.building_keys, sizeof(bkeys));
    memset(&gameplay->drag, 0, sizeof(gameplay->drag));
    war_controls_init(&gameplay->controls,
                      use_new_controls ? war_controls_new_rules()
                                       : war_controls_classic_rules());
    gameplay->controls.gameplay_new = (uint8_t)gp_new;
    gameplay->graphics_new = gfx_new ? 1 : 0;
    gameplay->camera_scroll_speed = scroll_spd > 0 ? scroll_spd : 50;
    gameplay->key_scroll_speed = key_scroll_spd > 0 ? key_scroll_spd : 50;
    war_controls_set_building_keys(&gameplay->controls, bkeys);
}

void war_gameplay_set_building_keys(WarGameplay *gameplay,
                                    const int keys[WAR_BUILDING_BIND_COUNT])
{
    if (!gameplay) {
        return;
    }
    war_controls_set_building_keys(&gameplay->controls, keys);
}

void war_gameplay_set_scroll_speed(WarGameplay *gameplay, int speed)
{
    if (!gameplay) {
        return;
    }
    if (speed < 5) {
        speed = 5;
    } else if (speed > 100) {
        speed = 100;
    }
    gameplay->camera_scroll_speed = speed;
}

void war_gameplay_set_key_scroll_speed(WarGameplay *gameplay, int speed)
{
    if (!gameplay) {
        return;
    }
    if (speed < 5) {
        speed = 5;
    } else if (speed > 100) {
        speed = 100;
    }
    gameplay->key_scroll_speed = speed;
}

void war_gameplay_set_gameplay_mode(WarGameplay *gameplay, int gameplay_new)
{
    int mode;

    if (!gameplay) {
        return;
    }
    if (gameplay_new <= 0) {
        mode = WAR_GAMEPLAY_CLASSIC;
    } else if (gameplay_new >= WAR_GAMEPLAY_NEW_EXPERIENCE) {
        mode = WAR_GAMEPLAY_NEW_EXPERIENCE;
    } else {
        mode = WAR_GAMEPLAY_NEW;
    }
    gameplay->gameplay_new = mode;
    gameplay->controls.gameplay_new = (uint8_t)mode;
    if (gameplay->session) {
        war_sim_set_gameplay_new(&gameplay->session->sim, mode);
    }
    if (!gameplay->gameplay_new) {
        gameplay->paused = 0;
    }
}

void war_gameplay_set_graphics_mode(WarGameplay *gameplay, int graphics_new)
{
    if (!gameplay) {
        return;
    }
    gameplay->graphics_new = graphics_new ? 1 : 0;
    if (!gameplay->graphics_new && gameplay->session) {
        war_session_set_zoom(gameplay->session, 100);
        gameplay->scroll_x = gameplay->session->scroll_x;
        gameplay->scroll_y = gameplay->session->scroll_y;
    }
}

void war_gameplay_enter(WarGameplay *gameplay, WarSession *session,
                        int use_new_controls)
{
    if (!gameplay) {
        return;
    }
    memset(gameplay, 0, sizeof(*gameplay));
    gameplay->session = session;
    gameplay->gameplay_new = 1;
    gameplay->graphics_new = 1;
    gameplay->camera_scroll_speed = 50;
    gameplay->key_scroll_speed = 50;
    gameplay->last_click_unit = -1;
    war_gameplay_set_controls(gameplay, use_new_controls);
    if (session) {
        gameplay->scroll_x = session->scroll_x;
        gameplay->scroll_y = session->scroll_y;
        fprintf(stderr,
                "gameplay scene: scenario=%04x terrain=%s fog=active scroll=%d,%d view=%dx%d\n",
                session->id, session->terrain_ready ? "loaded" : "failed",
                session->scroll_x, session->scroll_y,
                war_session_view_w(session), war_session_view_h(session));
        {
            const char *selection = getenv("WAR_NATIVE_TEST_SELECT");

            if (selection && *selection) {
                war_gameplay_selection_test(gameplay, selection);
            }
        }
    }
}

void war_gameplay_leave(WarGameplay *gameplay)
{
    free_zoom_buffers();
    if (!gameplay) {
        return;
    }
    if (gameplay->session) {
        fprintf(stderr, "gameplay leave: scroll=%d,%d frame=%d\n",
                gameplay->scroll_x, gameplay->scroll_y, gameplay->frame);
    }
    memset(gameplay, 0, sizeof(*gameplay));
}

int war_gameplay_active(const WarGameplay *gameplay)
{
    return gameplay && gameplay->session != NULL;
}

void war_gameplay_set_status_notice(WarGameplay *gameplay, const char *text,
                                    int slot)
{
    if (!gameplay) {
        return;
    }
    if (!text || !text[0]) {
        gameplay->status_notice[0] = '\0';
        gameplay->status_notice_until_ms = 0;
        gameplay->status_notice_slot = -1;
        return;
    }
    snprintf(gameplay->status_notice, sizeof(gameplay->status_notice), "%s",
             text);
    gameplay->status_notice_until_ms = SDL_GetTicks() + 2500u;
    gameplay->status_notice_slot = slot;
}

void war_gameplay_add_ping(WarGameplay *gameplay, uint8_t seat, int16_t tx,
                           int16_t ty)
{
    uint32_t now = SDL_GetTicks();
    int slot = -1;
    uint32_t oldest = 0xffffffffu;
    int i;

    if (!gameplay || tx < 0 || ty < 0 || tx >= WAR_MAP_SIZE ||
        ty >= WAR_MAP_SIZE) {
        return;
    }
    for (i = 0; i < WAR_GAMEPLAY_MAX_PINGS; i++) {
        if (!gameplay->pings[i].active) {
            slot = i;
            break;
        }
        if (gameplay->pings[i].start_ms <= oldest) {
            oldest = gameplay->pings[i].start_ms;
            slot = i;
        }
    }
    if (slot < 0) {
        slot = 0;
    }
    gameplay->pings[slot].active = 1;
    gameplay->pings[slot].seat = seat & 3u;
    gameplay->pings[slot].tx = tx;
    gameplay->pings[slot].ty = ty;
    gameplay->pings[slot].start_ms = now;
    if (gameplay->session && gameplay->session->war) {
        war_audio_play_sfx(gameplay->session->war, gameplay->session->war_size,
                           0x216u);
    }
}

void war_gameplay_trigger_ping(WarGameplay *gameplay, int16_t tx, int16_t ty)
{
    uint8_t seat = 0;

    if (!gameplay || !gameplay->session || tx < 0 || ty < 0 ||
        tx >= WAR_MAP_SIZE || ty >= WAR_MAP_SIZE) {
        return;
    }
    seat = gameplay->session->sim.local_seat & 3u;
    war_gameplay_add_ping(gameplay, seat, tx, ty);
    gameplay->pending_ping_send = 1;
    gameplay->pending_ping_tx = tx;
    gameplay->pending_ping_ty = ty;
    fprintf(stderr, "team ping: seat=%u tile=%d,%d\n", (unsigned)seat,
            (int)tx, (int)ty);
}

void war_gameplay_update(WarGameplay *gameplay, const WarInput *input,
                         int logical_x, int logical_y, int logical_w,
                         int logical_h)
{
    int wheel_dx;
    int wheel_dy;
    int held_dx = 0;
    int held_dy = 0;

    if (!gameplay || !gameplay->session) {
        return;
    }
    wheel_dx = input ? input->scroll_dx : 0;
    wheel_dy = input ? input->wheel_dy : 0;
    if (input) {
        held_dx = (input->arrow_right ? 1 : 0) - (input->arrow_left ? 1 : 0);
        held_dy = (input->arrow_down ? 1 : 0) - (input->arrow_up ? 1 : 0);
        if (held_dx != 0) {
            wheel_dx = 0;
        }
        if (held_dy != 0) {
            wheel_dy = 0;
        }
    }
    if (gameplay->graphics_new && input && input->wheel_dy != 0) {
        war_session_zoom_at(gameplay->session, input->wheel_dy, logical_x,
                            logical_y);
        gameplay->scroll_x = gameplay->session->scroll_x;
        gameplay->scroll_y = gameplay->session->scroll_y;
        wheel_dy = 0;
    }
    gameplay->mouse_x = logical_x;
    gameplay->mouse_y = logical_y;
    {
        const char *hover = getenv("WAR_NATIVE_TEST_HOVER_SLOT");

        if (hover && *hover) {
            SDL_Rect rect = war_command_slot_rect(atoi(hover));

            if (rect.w > 0) {
                gameplay->mouse_x = rect.x + rect.w / 2;
                gameplay->mouse_y = rect.y + rect.h / 2;
            }
        }
    }
    gameplay->mouse_edge_x = 0;
    gameplay->mouse_edge_y = 0;
    if (input && input->mouse_seen && logical_w > 0 && logical_h > 0 &&
        logical_x >= 0 && logical_y >= 0 && logical_x < logical_w &&
        logical_y < logical_h) {
        if (logical_x < WAR_GAMEPLAY_EDGE_MARGIN) {
            gameplay->mouse_edge_x = -1;
        } else if (logical_x >= logical_w - WAR_GAMEPLAY_EDGE_MARGIN) {
            gameplay->mouse_edge_x = 1;
        }
        if (logical_y < WAR_GAMEPLAY_EDGE_MARGIN) {
            gameplay->mouse_edge_y = -1;
        } else if (logical_y >= logical_h - WAR_GAMEPLAY_EDGE_MARGIN) {
            gameplay->mouse_edge_y = 1;
        }
    }
    {
        int spd = gameplay->camera_scroll_speed > 0
                      ? gameplay->camera_scroll_speed
                      : 50;
        int kspd = gameplay->key_scroll_speed > 0
                       ? gameplay->key_scroll_speed
                       : 50;
        int kmult = (input && input->shift_held) ? 2 : 1;
        int dpx = wheel_dx * 16;
        int dpy = wheel_dy * 16;

        if (gameplay->mouse_edge_x != 0) {
            gameplay->scroll_acc_x += gameplay->mouse_edge_x * spd * 4;
            dpx += gameplay->scroll_acc_x / 50;
            gameplay->scroll_acc_x %= 50;
        } else {
            gameplay->scroll_acc_x = 0;
        }
        if (gameplay->mouse_edge_y != 0) {
            gameplay->scroll_acc_y += gameplay->mouse_edge_y * spd * 4;
            dpy += gameplay->scroll_acc_y / 50;
            gameplay->scroll_acc_y %= 50;
        } else {
            gameplay->scroll_acc_y = 0;
        }
        if (held_dx != 0) {
            gameplay->key_scroll_acc_x += held_dx * kspd * 12 * kmult;
            dpx += gameplay->key_scroll_acc_x / 50;
            gameplay->key_scroll_acc_x %= 50;
        } else {
            gameplay->key_scroll_acc_x = 0;
        }
        if (held_dy != 0) {
            gameplay->key_scroll_acc_y += held_dy * kspd * 12 * kmult;
            dpy += gameplay->key_scroll_acc_y / 50;
            gameplay->key_scroll_acc_y %= 50;
        } else {
            gameplay->key_scroll_acc_y = 0;
        }
        if (dpx != 0 || dpy != 0) {
            war_session_scroll_px(gameplay->session, dpx, dpy);
            gameplay->scroll_x = gameplay->session->scroll_x;
            gameplay->scroll_y = gameplay->session->scroll_y;
        }
    }
    if (gameplay->drag.active && getenv("WAR_NATIVE_DEBUG_DRAG")) {
        fprintf(stderr,
                "drag state: active=1 dragged=%d visible=%d additive=%d "
                "start=%d,%d cur=%d,%d mouse=%d,%d input=%d,%d logical=%d,%d\n",
                gameplay->drag.dragged, gameplay->drag.visible,
                gameplay->drag.additive, gameplay->drag.start_x,
                gameplay->drag.start_y, gameplay->drag.x, gameplay->drag.y,
                gameplay->mouse_x, gameplay->mouse_y,
                input ? input->mouse_held : -1,
                input ? input->mouse_moved : -1, logical_x, logical_y);
    }
    if (gameplay->drag.active && input && input->mouse_held) {
        war_gameplay_selection_move(gameplay, logical_x, logical_y);
    }
    if (gameplay->drag.active && input && !input->mouse_held) {
        war_gameplay_selection_finish(gameplay);
    }
    {
        uint32_t now = SDL_GetTicks();
        int pi;

        for (pi = 0; pi < WAR_GAMEPLAY_MAX_PINGS; pi++) {
            if (gameplay->pings[pi].active &&
                now - gameplay->pings[pi].start_ms >=
                    WAR_GAMEPLAY_PING_DURATION_MS) {
                gameplay->pings[pi].active = 0;
            }
        }
    }
    gameplay->frame++;
}

void war_gameplay_click(WarGameplay *gameplay, int x, int y, int right_button)
{
    if (!gameplay || !gameplay->session) {
        return;
    }
    if (right_button) {
        if (gameplay->pending_order) {
            war_gameplay_issue_order_forced(gameplay, x, y,
                                            gameplay->pending_order);
        } else {
            war_gameplay_issue_order(gameplay, x, y);
        }
        return;
    }
    if (gameplay->pending_order &&
        x >= WAR_GAMEPLAY_VIEW_X &&
        x < WAR_GAMEPLAY_VIEW_X + war_session_view_w(gameplay->session) &&
        y >= WAR_GAMEPLAY_VIEW_Y &&
        y < WAR_GAMEPLAY_VIEW_Y + war_session_view_h(gameplay->session)) {
        war_gameplay_issue_order_forced(gameplay, x, y,
                                        gameplay->pending_order);
        return;
    }
    if (war_gameplay_command_click(gameplay, x, y)) {
        return;
    }
    war_gameplay_selection_begin(gameplay, x, y);
}

void war_gameplay_render(SDL_Renderer *renderer, const WarGameplay *gameplay)
{
    int zoom;

    if (!renderer || !gameplay || !gameplay->session) {
        return;
    }
    zoom = war_session_zoom_percent(gameplay->session);
    if (zoom > 100 && gameplay->session->terrain_ready) {
        const WarSession *session = gameplay->session;
        int ww = war_session_world_view_w(session);
        int wh = war_session_world_view_h(session);
        int vw = war_session_view_w(session);
        int vh = war_session_view_h(session);
        int vpx = war_session_view_px_x(session);
        int vpy = war_session_view_px_y(session);
        SDL_Rect dst = {WAR_GAMEPLAY_VIEW_X, WAR_GAMEPLAY_VIEW_Y, vw, vh};

        if (!zoom_surf || !zoom_sw_renderer || zoom_buf_w != ww ||
            zoom_buf_h != wh) {
            free_zoom_buffers();
            zoom_surf = SDL_CreateRGBSurfaceWithFormat(
                0, ww, wh, 32, SDL_PIXELFORMAT_ABGR8888);
            if (zoom_surf) {
                zoom_sw_renderer = SDL_CreateSoftwareRenderer(zoom_surf);
            }
            if (zoom_surf && zoom_sw_renderer) {
                zoom_buf_w = ww;
                zoom_buf_h = wh;
            } else {
                free_zoom_buffers();
            }
        }
        if (zoom_surf && zoom_sw_renderer &&
            (!zoom_tex || zoom_tex_owner != renderer)) {
            if (zoom_tex) {
                SDL_DestroyTexture(zoom_tex);
            }
            zoom_tex = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ABGR8888,
                                         SDL_TEXTUREACCESS_STREAMING, ww, wh);
            zoom_tex_owner = zoom_tex ? renderer : NULL;
        }
        if (zoom_surf && zoom_sw_renderer && zoom_tex) {
            SDL_SetRenderDrawColor(renderer, 16, 24, 16, 255);
            SDL_RenderClear(renderer);
            SDL_SetRenderDrawColor(zoom_sw_renderer, 16, 24, 16, 255);
            SDL_RenderClear(zoom_sw_renderer);
            war_terrain_render_px_scaled(zoom_sw_renderer, &session->terrain,
                                         vpx, vpy, 0, 0, ww, wh, 1);
            war_fog_render_px_scaled(zoom_sw_renderer, &session->fog,
                                     &session->terrain, session->palette, vpx,
                                     vpy, 0, 0, ww, wh, 1);
            war_gameplay_units_render_scaled(zoom_sw_renderer, gameplay, 0, 0,
                                             1);
            war_gameplay_units_render_place_box_scaled(zoom_sw_renderer,
                                                       gameplay, 0, 0, 1);
            if (SDL_MUSTLOCK(zoom_surf)) {
                SDL_LockSurface(zoom_surf);
            }
            SDL_UpdateTexture(zoom_tex, NULL, zoom_surf->pixels,
                              zoom_surf->pitch);
            if (SDL_MUSTLOCK(zoom_surf)) {
                SDL_UnlockSurface(zoom_surf);
            }
            SDL_RenderCopy(renderer, zoom_tex, NULL, &dst);
        } else {
            war_session_render_world(renderer, gameplay->session);
            war_session_render_fog(renderer, gameplay->session);
            war_gameplay_units_render(renderer, gameplay);
            war_gameplay_units_render_place_box(renderer, gameplay);
        }
        war_gameplay_units_render_drag_box(renderer, gameplay);
        war_session_render_hud(renderer, gameplay->session);
        war_gameplay_hud_render(renderer, gameplay);
    } else {
        war_session_render_world(renderer, gameplay->session);
        war_session_render_fog(renderer, gameplay->session);
        war_gameplay_units_render(renderer, gameplay);
        war_gameplay_units_render_drag_box(renderer, gameplay);
        war_gameplay_units_render_place_box(renderer, gameplay);
        war_session_render_hud(renderer, gameplay->session);
        war_gameplay_hud_render(renderer, gameplay);
    }
    if (gameplay->paused) {
        char pbuf[64];
        const char *label = war_loc_get("hud.info.paused", "PAUSED");
        int tw;
        int cx = WAR_GAMEPLAY_VIEW_X + war_session_view_w(gameplay->session) / 2;
        int cy = WAR_GAMEPLAY_VIEW_Y + war_session_view_h(gameplay->session) / 2;
        SDL_Rect box;

        if (gameplay->restart_countdown_sec > 0) {
            snprintf(pbuf, sizeof(pbuf), "RESTARTING IN %d...",
                     gameplay->restart_countdown_sec);
            label = pbuf;
        } else if (gameplay->session && gameplay->session->sim.coop_mode &&
                   gameplay->session->sim.pause_by < 4 &&
                   gameplay->session->player_names[gameplay->session->sim.pause_by][0]) {
            snprintf(pbuf, sizeof(pbuf), "%s (%s) [P]", label,
                     gameplay->session
                         ->player_names[gameplay->session->sim.pause_by]);
            label = pbuf;
        }
        tw = war_font_text_width(label, 2);
        box.x = cx - tw / 2 - 16;
        box.y = cy - 16;
        box.w = tw + 32;
        box.h = 32;

        SDL_SetRenderDrawColor(renderer, 16, 12, 8, 255);
        SDL_RenderFillRect(renderer, &box);
        SDL_SetRenderDrawColor(renderer, 224, 192, 88, 255);
        SDL_RenderDrawRect(renderer, &box);
        war_draw_text_ui(renderer, label, cx - tw / 2, cy - 8, 2,
                         gameplay->session->palette, 1);
    }
}
