#include "war_gameplay_units.h"

#include "war_commands.h"
#include "war_fog.h"
#include "war_font.h"

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

#define VIEW_ORIGIN_X 144
#define VIEW_ORIGIN_Y 24
#define VIEW_TILE_SCALE 2
#define VIEW_TILES_X 15
#define VIEW_TILES_Y 11

static const uint16_t unit_pixel_size[52][2] = {
    {15, 15}, {15, 15}, {15, 15}, {21, 21}, {21, 21}, {19, 19}, {19, 19}, {15, 15},
    {15, 15}, {15, 15}, {15, 15}, {15, 15}, {15, 15}, {15, 15}, {15, 15}, {15, 15},
    {15, 15}, {15, 15}, {19, 19}, {15, 15}, {19, 19}, {19, 19}, {21, 21}, {19, 19},
    {15, 15}, {15, 15}, {15, 15}, {22, 22}, {15, 15}, {15, 15}, {17, 17}, {31, 31},
    {31, 31}, {47, 47}, {47, 47}, {47, 47}, {47, 47}, {31, 31}, {31, 31}, {47, 47},
    {47, 47}, {47, 47}, {47, 47}, {47, 47}, {47, 31}, {31, 31}, {31, 31}, {31, 31},
    {75, 75}, {75, 75}, {47, 47}, {15, 15}
};

int war_gameplay_is_friendly(const WarSession *session, const WarSimUnit *unit)
{
    if (!unit || !unit->active) {
        return 0;
    }
    if (!session) {
        return unit->owner == 0;
    }
    if (session->sim.lan_mode) {
        return war_sim_are_allies(&session->sim, session->fog_owner,
                                  unit->owner);
    }
    if (session->sim.coop_mode) {
        return unit->owner == session->fog_owner;
    }
    if (session->net_play_flag) {
        return unit->owner <= 1;
    }
    return unit->owner == session->fog_owner;
}

int war_gameplay_is_controllable(const WarSession *session,
                                 const WarSimUnit *unit)
{
    if (!unit || !unit->active) {
        return 0;
    }
    if (!session) {
        return unit->owner == 0;
    }
    if (session->sim.lan_mode) {
        return unit->owner == session->fog_owner;
    }
    if (session->sim.coop_mode) {
        return war_sim_coop_seat_can_control(&session->sim,
                                             session->sim.local_seat, unit);
    }
    return war_gameplay_is_friendly(session, unit);
}

int war_gameplay_is_building(const WarSimUnit *unit)
{
    return war_sim_is_building(unit);
}

int war_gameplay_unit_frame(const WarSimUnit *unit)
{
    if (!unit) {
        return 0;
    }
    if (war_gameplay_is_building(unit)) {
        if (unit->under_construction) {
            uint16_t max_hp = war_sim_unit_max_hp(unit->type);
            int frame;

            if (max_hp == 0) {
                return 0;
            }
            frame = (int)((uint32_t)unit->hp * 3u / max_hp);
            if (frame < 0) {
                frame = 0;
            } else if (frame > 2) {
                frame = 2;
            }
            return frame;
        }
        return 0;
    }
    return war_unit_animation_frame((uint8_t)unit->frame, unit->facing);
}

static int unit_selection_rect_scaled(const WarGameplay *gameplay,
                                      const WarSimUnit *unit, int origin_x,
                                      int origin_y, int scale_num,
                                      int scale_den, SDL_Rect *rect)
{
    int fw;
    int fh;
    int x0;
    int y0;
    int pw;
    int ph;

    if (!gameplay || !gameplay->session || !unit || !rect ||
        unit->type >= 52 || scale_den <= 0) {
        return 0;
    }
    war_sim_unit_footprint(unit->type, &fw, &fh);
    pw = unit_pixel_size[unit->type][0];
    ph = unit_pixel_size[unit->type][1];
    x0 = unit->px + fw * 8 - war_session_view_px_x(gameplay->session) - 1 - pw / 2;
    y0 = unit->py + fh * 8 - war_session_view_px_y(gameplay->session) - 1 - ph / 2;
    rect->x = origin_x + x0 * scale_num / scale_den;
    rect->y = origin_y + y0 * scale_num / scale_den;
    rect->w = (pw + 1) * scale_num / scale_den;
    rect->h = (ph + 1) * scale_num / scale_den;
    return 1;
}

int war_gameplay_unit_selection_rect(const WarGameplay *gameplay,
                                     const WarSimUnit *unit, SDL_Rect *rect)
{
    int z = gameplay && gameplay->session
                ? war_session_zoom_percent(gameplay->session)
                : 100;

    return unit_selection_rect_scaled(gameplay, unit, VIEW_ORIGIN_X,
                                      VIEW_ORIGIN_Y, 200, z, rect);
}

const WarGrp *war_gameplay_unit_sprite(const WarGameplay *gameplay,
                                       const WarSimUnit *unit)
{
    const WarSession *session;
    unsigned int grp_index;
    unsigned int grp_id;
    int i;

    if (!gameplay || !gameplay->session || !unit) {
        return NULL;
    }
    session = gameplay->session;
    if (unit->type == WAR_SIM_WORKER_TYPE ||
        unit->type == WAR_SIM_WORKER_TYPE_ALT) {
        grp_index = war_unit_carrying_graphics_index(
            unit->type, unit->owner, unit->carry > 0 ? unit->carry_kind : 0);
        if (grp_index < WAR_SIDE_GRAPHICS_COUNT) {
            grp_id = session->side_graphics[grp_index];
            if (grp_id == 0 && session->sim.lan_mode &&
                (grp_index ^ 1u) < WAR_SIDE_GRAPHICS_COUNT) {
                grp_id = session->side_graphics[grp_index ^ 1u];
            }
            if (grp_id != 0) {
                for (i = 0; i < session->sprite_count; i++) {
                    if (session->sprite_ids[i] == grp_id) {
                        return &session->sprites[i];
                    }
                }
            }
        }
    }
    if (war_sim_is_building(unit) && unit->under_construction &&
        unit->type != WAR_SIM_GOLD_MINE_TYPE) {
        grp_index = war_unit_building_graphics_index(unit->type, unit->owner,
                                                     0);
        if (grp_index < WAR_SIDE_GRAPHICS_COUNT) {
            grp_id = session->side_graphics[grp_index];
            if (grp_id == 0 && session->sim.lan_mode &&
                (grp_index ^ 1u) < WAR_SIDE_GRAPHICS_COUNT) {
                grp_id = session->side_graphics[grp_index ^ 1u];
            }
            if (grp_id != 0) {
                for (i = 0; i < session->sprite_count; i++) {
                    if (session->sprite_ids[i] == grp_id) {
                        return &session->sprites[i];
                    }
                }
            }
        }
    }
    grp_index = war_unit_graphics_index(unit->type, unit->owner);
    if (grp_index >= WAR_SIDE_GRAPHICS_COUNT) {
        return NULL;
    }
    grp_id = session->side_graphics[grp_index];
    if (grp_id == 0 &&
        ((unit->type >= 0x13 && unit->type <= 0x1f) ||
         (session->sim.lan_mode && unit->type < 0x32)) &&
        (grp_index ^ 1u) < WAR_SIDE_GRAPHICS_COUNT) {
        grp_id = session->side_graphics[grp_index ^ 1u];
    }
    if (grp_id == 0) {
        return NULL;
    }
    for (i = 0; i < session->sprite_count; i++) {
        if (session->sprite_ids[i] == grp_id) {
            return &session->sprites[i];
        }
    }
    return NULL;
}

static int unit_screen_bounds_scaled(const WarGameplay *gameplay,
                                     const WarSimUnit *unit, int origin_x,
                                     int origin_y, int scale_num, int scale_den,
                                     SDL_Rect *bounds)
{
    const WarGrp *grp;
    const WarGrpFrame *frame;
    int frame_index;
    int fw;
    int fh;
    int x;
    int y;

    if (!gameplay || !gameplay->session || !unit || !bounds || scale_den <= 0) {
        return 0;
    }
    war_sim_unit_footprint(unit->type, &fw, &fh);
    grp = war_gameplay_unit_sprite(gameplay, unit);
    if (!grp || !grp->frame_count) {
        x = unit->px - war_session_view_px_x(gameplay->session);
        y = unit->py - war_session_view_px_y(gameplay->session);
        bounds->x = origin_x + x * scale_num / scale_den;
        bounds->y = origin_y + y * scale_num / scale_den;
        bounds->w = fw * 16 * scale_num / scale_den;
        bounds->h = fh * 16 * scale_num / scale_den;
        return 1;
    }
    frame_index = war_gameplay_unit_frame(unit) % grp->frame_count;
    frame = &grp->frames[frame_index];
    x = unit->px + fw * 8 - war_session_view_px_x(gameplay->session);
    y = unit->py + fh * 8 - war_session_view_px_y(gameplay->session);
    if (unit->facing >= 5) {
        x += grp->max_w / 2 - (int)frame->xoff - (int)frame->w;
    } else {
        x += (int)frame->xoff - grp->max_w / 2;
    }
    y += (int)frame->yoff - grp->max_h / 2;
    bounds->x = origin_x + x * scale_num / scale_den;
    bounds->y = origin_y + y * scale_num / scale_den;
    bounds->w = frame->w * scale_num / scale_den;
    bounds->h = frame->h * scale_num / scale_den;
    return 1;
}

int war_gameplay_unit_screen_bounds(const WarGameplay *gameplay,
                                    const WarSimUnit *unit, SDL_Rect *bounds)
{
    int z = gameplay && gameplay->session
                ? war_session_zoom_percent(gameplay->session)
                : 100;

    return unit_screen_bounds_scaled(gameplay, unit, VIEW_ORIGIN_X,
                                     VIEW_ORIGIN_Y, 200, z, bounds);
}

int war_gameplay_unit_visible(const WarGameplay *gameplay,
                              const WarSimUnit *unit)
{
    const WarSession *session;
    int fw;
    int fh;
    int dx;
    int dy;

    if (!gameplay || !gameplay->session || !unit || !unit->active) {
        return 0;
    }
    session = gameplay->session;
    if (unit->inside_mine) {
        return 0;
    }
    if (unit->invis_ticks > 0 && !war_gameplay_is_friendly(session, unit)) {
        return 0;
    }
    war_sim_unit_footprint(unit->type, &fw, &fh);
    {
        int vpx = war_session_view_px_x(session);
        int vpy = war_session_view_px_y(session);
        int world_w = war_session_world_view_w(session);
        int world_h = war_session_world_view_h(session);
        int sx0 = vpx / 16;
        int sy0 = vpy / 16;
        int sx1 = (vpx + world_w - 1) / 16;
        int sy1 = (vpy + world_h - 1) / 16;

        if (unit->tx + fw <= sx0 ||
            unit->tx > sx1 ||
            unit->ty + fh <= sy0 ||
            unit->ty > sy1) {
            return 0;
        }
    }
    if (unit->type == WAR_SIM_GOLD_MINE_TYPE) {
        for (dy = 0; dy < fh; dy++) {
            for (dx = 0; dx < fw; dx++) {
                if (war_fog_visible(&session->fog, unit->tx + dx,
                                    unit->ty + dy, session->fog_owner)) {
                    return 1;
                }
            }
        }
        return 0;
    }
    for (dy = 0; dy < fh; dy++) {
        for (dx = 0; dx < fw; dx++) {
            if (war_fog_in_sight(&session->fog, unit->tx + dx,
                                 unit->ty + dy)) {
                return 1;
            }
        }
    }
    return 0;
}

static void shield_bar_color(int sh_kind, Uint8 *r, Uint8 *g, Uint8 *b)
{
    if (sh_kind == 2) {
        *r = 255;
        *g = 224;
        *b = 96;
    } else if (sh_kind == 1) {
        *r = 80;
        *g = 228;
        *b = 255;
    } else {
        *r = 120;
        *g = 200;
        *b = 255;
    }
}

static void draw_selection(SDL_Renderer *renderer,
                           const WarGameplay *gameplay,
                           const WarSimUnit *unit, int origin_x, int origin_y,
                           int scale)
{
    const WarSession *session;
    SDL_Rect outline;
    int friendly;
    int p1_sel;
    int p2_sel;

    if (!gameplay || !gameplay->session ||
        !unit_selection_rect_scaled(gameplay, unit, origin_x, origin_y, scale,
                                    1, &outline)) {
        return;
    }
    session = gameplay->session;
    if (session->sim.lan_mode) {
        if (!unit->selected) {
            return;
        }
        friendly = war_gameplay_is_friendly(session, unit);
        if (!friendly) {
            SDL_SetRenderDrawColor(renderer, 255, 80, 80, 255);
            SDL_RenderDrawRect(renderer, &outline);
            return;
        }
        if (unit->owner != session->fog_owner) {
            if (session->sim.local_seat == 1) {
                SDL_SetRenderDrawColor(renderer, WAR_GAMEPLAY_SELECT_R,
                                       WAR_GAMEPLAY_SELECT_G,
                                       WAR_GAMEPLAY_SELECT_B, 255);
            } else {
                SDL_SetRenderDrawColor(renderer, WAR_GAMEPLAY_P2_SELECT_R,
                                       WAR_GAMEPLAY_P2_SELECT_G,
                                       WAR_GAMEPLAY_P2_SELECT_B, 255);
            }
        } else if (session->sim.local_seat == 1) {
            SDL_SetRenderDrawColor(renderer, WAR_GAMEPLAY_P2_SELECT_R,
                                   WAR_GAMEPLAY_P2_SELECT_G,
                                   WAR_GAMEPLAY_P2_SELECT_B, 255);
        } else {
            SDL_SetRenderDrawColor(renderer, WAR_GAMEPLAY_SELECT_R,
                                   WAR_GAMEPLAY_SELECT_G,
                                   WAR_GAMEPLAY_SELECT_B, 255);
        }
        SDL_RenderDrawRect(renderer, &outline);
        goto draw_bars;
    }
    p1_sel = (unit->coop_selected_mask & 1u) != 0 ||
             (unit->selected && session->sim.local_seat == 0);
    p2_sel = (unit->coop_selected_mask & 2u) != 0 ||
             (unit->selected && session->sim.local_seat == 1);
    if (!p1_sel && !p2_sel) {
        return;
    }
    friendly = war_gameplay_is_friendly(session, unit);
    if (!friendly) {
        if (unit->type == WAR_SIM_GOLD_MINE_TYPE) {
            SDL_SetRenderDrawColor(renderer, 252, 232, 48, 255);
        } else {
            SDL_SetRenderDrawColor(renderer, 255, 80, 80, 255);
        }
        SDL_RenderDrawRect(renderer, &outline);
        return;
    }
    if (p1_sel && p2_sel) {
        SDL_Rect inner = {
            outline.x + 2, outline.y + 2,
            outline.w > 4 ? outline.w - 4 : outline.w,
            outline.h > 4 ? outline.h - 4 : outline.h
        };

        SDL_SetRenderDrawColor(renderer, WAR_GAMEPLAY_SELECT_R,
                               WAR_GAMEPLAY_SELECT_G, WAR_GAMEPLAY_SELECT_B,
                               255);
        SDL_RenderDrawRect(renderer, &outline);
        SDL_SetRenderDrawColor(renderer, WAR_GAMEPLAY_P2_SELECT_R,
                               WAR_GAMEPLAY_P2_SELECT_G,
                               WAR_GAMEPLAY_P2_SELECT_B, 255);
        SDL_RenderDrawRect(renderer, &inner);
    } else {
        if (p2_sel) {
            SDL_SetRenderDrawColor(renderer, WAR_GAMEPLAY_P2_SELECT_R,
                                   WAR_GAMEPLAY_P2_SELECT_G,
                                   WAR_GAMEPLAY_P2_SELECT_B, 255);
        } else {
            SDL_SetRenderDrawColor(renderer, WAR_GAMEPLAY_SELECT_R,
                                   WAR_GAMEPLAY_SELECT_G, WAR_GAMEPLAY_SELECT_B,
                                   255);
        }
        SDL_RenderDrawRect(renderer, &outline);
        if (session->sim.coop_mode && outline.w > 4 && outline.h > 4) {
            SDL_Rect inner = {
                outline.x + 1, outline.y + 1, outline.w - 2, outline.h - 2
            };

            SDL_RenderDrawRect(renderer, &inner);
        }
    }
draw_bars:
    if (unit->type != WAR_SIM_GOLD_MINE_TYPE) {
        uint16_t max_hp = war_sim_unit_max_hp_for(&session->sim, unit);

        if (max_hp > 0) {
            int new_exp =
                (gameplay->gameplay_new == WAR_GAMEPLAY_NEW_EXPERIENCE &&
                 war_exp_is_eligible_type(unit->type));
            int is_caster =
                new_exp ? 1 : (war_sim_is_caster(unit->type) ? 1 : 0);
            int is_rage = new_exp && war_exp_unit_uses_rage(unit->type);
            uint8_t max_res =
                new_exp ? war_sim_unit_max_resource_for(&session->sim, unit)
                        : 255u;
            uint16_t sh_cur = 0;
            uint16_t sh_max = 0;
            int sh_kind = 0;
            int has_shield = war_sim_unit_shield_info(&session->sim, unit,
                                                      &sh_cur, &sh_max,
                                                      &sh_kind);
            int bw = outline.w;
            int bh = 2 * scale;
            int total_h = bh + 2 + (is_caster ? (bh + 1) : 0) +
                          (has_shield ? (bh + 1) : 0);
            int bx;
            int by;
            int hp_y;
            int hp = (int)(unit->hp > max_hp ? max_hp : unit->hp);
            int pct = 100 * hp / (int)max_hp;
            int fw;
            SDL_Rect bg;
            SDL_Rect fg;

            if (bw < 12 * scale) {
                bw = 12 * scale;
            } else if (bw > 40 * scale) {
                bw = 40 * scale;
            }
            bx = outline.x + (outline.w - bw) / 2;
            by = outline.y - total_h - scale;
            if (by < origin_y + 1) {
                by = outline.y + scale;
            }
            hp_y = by;
            if (has_shield && sh_max > 0) {
                Uint8 sr = 80;
                Uint8 sg = 228;
                Uint8 sb = 255;
                int sw = (bw - 2) * (int)sh_cur / (int)sh_max;
                SDL_Rect sbg = {bx, by, bw, bh + 1};
                SDL_Rect sfg = {bx + 1, by + 1, sw, bh};

                if (sh_cur > 0 && sfg.w < 1) {
                    sfg.w = 1;
                }
                if (sfg.w > bw - 2) {
                    sfg.w = bw - 2;
                }
                SDL_SetRenderDrawColor(renderer, 10, 18, 28, 255);
                SDL_RenderFillRect(renderer, &sbg);
                shield_bar_color(sh_kind, &sr, &sg, &sb);
                SDL_SetRenderDrawColor(renderer, sr, sg, sb, 255);
                SDL_RenderFillRect(renderer, &sfg);
                hp_y = by + bh + 1;
            }
            bg.x = bx;
            bg.y = hp_y;
            bg.w = bw;
            bg.h = bh + 2;
            SDL_SetRenderDrawColor(renderer, 12, 12, 12, 255);
            SDL_RenderFillRect(renderer, &bg);
            fw = (bw - 2) * hp / (int)max_hp;
            if (hp > 0 && fw < 1) {
                fw = 1;
            }
            fg.x = bx + 1;
            fg.y = hp_y + 1;
            fg.w = fw;
            fg.h = bh;
            if (pct >= 75) {
                SDL_SetRenderDrawColor(renderer, 0, 210, 0, 255);
            } else if (pct >= 50) {
                SDL_SetRenderDrawColor(renderer, 255, 225, 0, 255);
            } else {
                SDL_SetRenderDrawColor(renderer, 240, 40, 40, 255);
            }
            SDL_RenderFillRect(renderer, &fg);
            if (is_caster && max_res > 0) {
                int mw = (bw - 2) * (int)unit->mana / (int)max_res;
                SDL_Rect mbg = {bx, hp_y + bh + 2, bw, bh + 1};
                SDL_Rect mfg = {bx + 1, hp_y + bh + 2, mw, bh};

                if (unit->mana > 0 && mfg.w < 1) {
                    mfg.w = 1;
                }
                SDL_SetRenderDrawColor(renderer, 12, 12, 20, 255);
                SDL_RenderFillRect(renderer, &mbg);
                if (mfg.w > 0) {
                    SDL_SetRenderDrawColor(renderer, is_rage ? 215 : 65,
                                           is_rage ? 48 : 145,
                                           is_rage ? 38 : 255, 255);
                    SDL_RenderFillRect(renderer, &mfg);
                }
            }
        }
    }
    if (unit->selected && gameplay->gameplay_new) {
        int grp = war_controls_unit_group(
            &gameplay->controls, (uint16_t)(unit - session->sim.units));

        if (grp >= 1 && grp <= 4) {
            char gbuf[4];
            int bsz = 7 * scale;
            SDL_Rect bg = {outline.x + scale, outline.y + scale, bsz, bsz};

            SDL_SetRenderDrawColor(renderer, 16, 12, 8, 255);
            SDL_RenderFillRect(renderer, &bg);
            SDL_SetRenderDrawColor(renderer, 224, 192, 88, 255);
            SDL_RenderDrawRect(renderer, &bg);
            snprintf(gbuf, sizeof(gbuf), "%d", grp);
            war_draw_score_text_ui(renderer, gbuf, bg.x + scale,
                                   bg.y + (scale > 1 ? 1 : 0), scale,
                                   session->palette, 1);
        }
    }
}


int war_gameplay_drag_box_rect(const WarGameplay *gameplay, SDL_Rect *rect)
{
    int x0;
    int y0;
    int x1;
    int y1;

    if (!gameplay || !rect || !gameplay->drag.active ||
        !gameplay->drag.visible || !gameplay->drag.box_enabled) {
        return 0;
    }
    if (!gameplay->drag.dragged) {
        rect->x = gameplay->drag.x - 4;
        rect->y = gameplay->drag.y - 4;
        rect->w = 8;
        rect->h = 8;
        return 1;
    }
    x0 = gameplay->drag.start_x < gameplay->drag.x
             ? gameplay->drag.start_x : gameplay->drag.x;
    y0 = gameplay->drag.start_y < gameplay->drag.y
             ? gameplay->drag.start_y : gameplay->drag.y;
    x1 = gameplay->drag.start_x > gameplay->drag.x
             ? gameplay->drag.start_x : gameplay->drag.x;
    y1 = gameplay->drag.start_y > gameplay->drag.y
             ? gameplay->drag.start_y : gameplay->drag.y;
    rect->x = x0;
    rect->y = y0;
    rect->w = x1 - x0;
    rect->h = y1 - y0;
    return 1;
}

void war_gameplay_drag_box_color(uint8_t *r, uint8_t *g, uint8_t *b)
{
    if (r) {
        *r = WAR_GAMEPLAY_SELECT_R;
    }
    if (g) {
        *g = WAR_GAMEPLAY_SELECT_G;
    }
    if (b) {
        *b = WAR_GAMEPLAY_SELECT_B;
    }
}

void war_gameplay_units_render_drag_box(SDL_Renderer *renderer,
                                        const WarGameplay *gameplay)
{
    SDL_Rect rect;
    uint8_t r;
    uint8_t g;
    uint8_t b;

    if (!war_gameplay_drag_box_rect(gameplay, &rect)) {
        return;
    }
    if (getenv("WAR_NATIVE_DEBUG_DRAG")) {
        fprintf(stderr, "drag box draw: %d,%d %dx%d dragged=%d visible=%d\n",
                rect.x, rect.y, rect.w, rect.h, gameplay->drag.dragged,
                gameplay->drag.visible);
    }
    war_gameplay_drag_box_color(&r, &g, &b);
    if (gameplay->session && gameplay->session->sim.coop_mode &&
        gameplay->session->sim.local_seat == 1) {
        r = WAR_GAMEPLAY_P2_SELECT_R;
        g = WAR_GAMEPLAY_P2_SELECT_G;
        b = WAR_GAMEPLAY_P2_SELECT_B;
    }
    SDL_SetRenderDrawColor(renderer, r, g, b, 255);
    SDL_RenderDrawRect(renderer, &rect);
}

static int place_box_rect_scaled(const WarGameplay *gameplay, int origin_x,
                                 int origin_y, int scale_num, int scale_den,
                                 SDL_Rect *rect, int *valid)
{
    const WarSession *session;
    uint8_t kind;
    uint8_t arg;
    int tile_x;
    int tile_y;
    int w;
    int h;

    if (valid) {
        *valid = 0;
    }
    if (!gameplay || !gameplay->session || !rect || scale_den <= 0) {
        return 0;
    }
    kind = gameplay->controls.target_kind;
    if (kind != WAR_COMMAND_BUILD && kind != WAR_COMMAND_ROAD &&
        kind != WAR_COMMAND_WALL) {
        return 0;
    }
    if (gameplay->mouse_x < VIEW_ORIGIN_X ||
        gameplay->mouse_y < VIEW_ORIGIN_Y ||
        gameplay->mouse_x >= VIEW_ORIGIN_X + war_session_view_w(gameplay->session) ||
        gameplay->mouse_y >= VIEW_ORIGIN_Y + war_session_view_h(gameplay->session)) {
        return 0;
    }
    session = gameplay->session;
    {
        int vpx = war_session_view_px_x(session);
        int vpy = war_session_view_px_y(session);
        int wx;
        int wy;

        war_session_screen_to_world_px(session, gameplay->mouse_x,
                                       gameplay->mouse_y, &wx, &wy);
        tile_x = wx / 16;
        tile_y = wy / 16;
        arg = gameplay->controls.target_arg;
        if (arg == WAR_SIM_ROAD_TYPE || arg == WAR_SIM_WALL_TYPE) {
            w = 1;
            h = 1;
        } else {
            war_sim_unit_footprint(arg, &w, &h);
        }
        rect->x = origin_x + (tile_x * 16 - vpx) * scale_num / scale_den;
        rect->y = origin_y + (tile_y * 16 - vpy) * scale_num / scale_den;
    }
    rect->w = w * 16 * scale_num / scale_den;
    rect->h = h * 16 * scale_num / scale_den;
    if (valid) {
        *valid = war_controls_build_placement_valid(&gameplay->controls,
                                                    session, arg, tile_x,
                                                    tile_y);
    }
    return 1;
}

int war_gameplay_place_box_rect(const WarGameplay *gameplay, SDL_Rect *rect,
                                int *valid)
{
    int z = gameplay && gameplay->session
                ? war_session_zoom_percent(gameplay->session)
                : 100;

    return place_box_rect_scaled(gameplay, VIEW_ORIGIN_X, VIEW_ORIGIN_Y, 200, z,
                                 rect, valid);
}

void war_gameplay_units_render_place_box_scaled(SDL_Renderer *renderer,
                                                const WarGameplay *gameplay,
                                                int origin_x, int origin_y,
                                                int scale)
{
    SDL_Rect rect;
    SDL_Rect view;
    int valid = 0;

    if (!renderer || !gameplay || !gameplay->session || scale < 1) {
        return;
    }
    if (gameplay->controls.line_drag_active &&
        (gameplay->controls.target_kind == WAR_COMMAND_ROAD ||
         gameplay->controls.target_kind == WAR_COMMAND_WALL)) {
        const WarSession *session = gameplay->session;
        int is_wall = gameplay->controls.target_kind == WAR_COMMAND_WALL;
        uint8_t btype = is_wall ? WAR_SIM_WALL_TYPE : WAR_SIM_ROAD_TYPE;
        int16_t lx[128];
        int16_t ly[128];
        int ntiles = war_sim_road_line_tiles(
            gameplay->controls.line_start_x, gameplay->controls.line_start_y,
            gameplay->controls.line_end_x, gameplay->controls.line_end_y,
            lx, ly);
        int vpx = war_session_view_px_x(session);
        int vpy = war_session_view_px_y(session);
        uint8_t owner = session->sim.selected_count > 0
                            ? session->sim.units[session->sim.selected[0]].owner
                            : session->fog_owner;
        uint32_t budget = war_sim_player_gold(&session->sim, owner);
        uint32_t tile_cost = war_sim_gold_cost(btype);
        int k;

        view.x = origin_x;
        view.y = origin_y;
        view.w = war_session_world_view_w(session) * scale;
        view.h = war_session_world_view_h(session) * scale;
        SDL_RenderSetClipRect(renderer, &view);
        for (k = 0; k < ntiles; k++) {
            int already_built =
                session->terrain_ready &&
                (is_wall
                     ? ((session->terrain.flags[ly[k] * WAR_MAP_SIZE + lx[k]] &
                         0x000cu) == 0x000cu)
                     : ((session->terrain.flags[ly[k] * WAR_MAP_SIZE + lx[k]] &
                         0x0003u) != 0));
            int tile_ok =
                !already_built &&
                war_controls_build_placement_valid(
                    &gameplay->controls, session, btype, lx[k], ly[k]) &&
                budget >= tile_cost;
            SDL_Rect tr;

            if (tile_ok) {
                budget -= tile_cost;
            }
            tr.x = origin_x + (lx[k] * 16 - vpx) * scale;
            tr.y = origin_y + (ly[k] * 16 - vpy) * scale;
            tr.w = 16 * scale;
            tr.h = 16 * scale;
            SDL_SetRenderDrawColor(renderer, tile_ok ? 0 : 255,
                                   tile_ok ? 255 : 48, tile_ok ? 0 : 48, 255);
            SDL_RenderDrawRect(renderer, &tr);
            if (tr.w > 2 && tr.h > 2) {
                SDL_Rect inner = {tr.x + 1, tr.y + 1, tr.w - 2, tr.h - 2};

                SDL_RenderDrawRect(renderer, &inner);
            }
        }
        SDL_RenderSetClipRect(renderer, NULL);
        return;
    }
    if (!place_box_rect_scaled(gameplay, origin_x, origin_y, scale, 1, &rect,
                               &valid)) {
        return;
    }
    view.x = origin_x;
    view.y = origin_y;
    view.w = war_session_world_view_w(gameplay->session) * scale;
    view.h = war_session_world_view_h(gameplay->session) * scale;
    SDL_RenderSetClipRect(renderer, &view);
    SDL_SetRenderDrawColor(renderer, valid ? 0 : 255, valid ? 255 : 48,
                           valid ? 0 : 48, 255);
    SDL_RenderDrawRect(renderer, &rect);
    if (rect.w > 2 && rect.h > 2) {
        SDL_Rect inner = {rect.x + 1, rect.y + 1, rect.w - 2, rect.h - 2};

        SDL_RenderDrawRect(renderer, &inner);
    }
    SDL_RenderSetClipRect(renderer, NULL);
}

void war_gameplay_units_render_place_box(SDL_Renderer *renderer,
                                         const WarGameplay *gameplay)
{
    war_gameplay_units_render_place_box_scaled(renderer, gameplay,
                                               VIEW_ORIGIN_X, VIEW_ORIGIN_Y,
                                               VIEW_TILE_SCALE);
}

static void draw_unit_effect_icons(SDL_Renderer *renderer,
                                   const WarGameplay *gameplay,
                                   const WarSimUnit *unit, int origin_x,
                                   int origin_y, int scale)
{
    int active_effs[6];
    int n = 0;
    int e;
    SDL_Rect urect;
    int icon_sz;
    int gap;
    int total_w;
    int sx;
    int sy;

    if (!renderer || !gameplay || !gameplay->session || !unit || !unit->active ||
        gameplay->gameplay_new != WAR_GAMEPLAY_NEW_EXPERIENCE ||
        war_sim_is_building(unit) || unit->type == WAR_SIM_CORPSE_TYPE) {
        return;
    }
    for (e = 0; e < WAR_EXP_EFF_COUNT && n < 6; e++) {
        if (unit->exp_eff_ticks[e] > 0) {
            active_effs[n++] = e;
        }
    }
    if (n == 0) {
        return;
    }
    if (!unit_selection_rect_scaled(gameplay, unit, origin_x, origin_y, scale,
                                    1, &urect)) {
        return;
    }
    icon_sz = 6 * scale;
    gap = scale;
    total_w = n * icon_sz + (n - 1) * gap;
    sx = urect.x + (urect.w - total_w) / 2;
    sy = urect.y - icon_sz -
         ((unit->selected || unit->exp_eff_ticks[WAR_EXP_EFF_SHIELD] > 0)
              ? (9 * scale)
              : (2 * scale));
    if (sy < origin_y + 1) {
        sy = urect.y + scale;
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    for (e = 0; e < n; e++) {
        WarExpEffectId eid = (WarExpEffectId)active_effs[e];
        uint8_t cr = 200;
        uint8_t cg = 200;
        uint8_t cb = 200;
        int ix = sx + e * (icon_sz + gap);
        SDL_Rect bg = {ix, sy, icon_sz, icon_sz};
        SDL_Rect inner = {ix + scale, sy + scale, icon_sz - 2 * scale,
                          icon_sz - 2 * scale};

        war_exp_effect_color(eid, &cr, &cg, &cb);
        /* Half-transparent placeholder badge (alpha ~175) */
        SDL_SetRenderDrawColor(renderer, 16, 12, 16, 165);
        SDL_RenderFillRect(renderer, &bg);
        SDL_SetRenderDrawColor(renderer, cr, cg, cb, 185);
        SDL_RenderDrawRect(renderer, &bg);
        /* Distinct placeholder emblem per effect family */
        if (eid == WAR_EXP_EFF_BURN || eid == WAR_EXP_EFF_ENRAGE) {
            SDL_Rect top = {ix + 2 * scale, sy + scale, 2 * scale,
                            icon_sz - 2 * scale};
            SDL_RenderFillRect(renderer, &inner);
            SDL_RenderFillRect(renderer, &top);
        } else if (eid == WAR_EXP_EFF_BLEED || eid == WAR_EXP_EFF_POISON) {
            SDL_Rect drop = {ix + 2 * scale, sy + 2 * scale, 2 * scale,
                             3 * scale};
            SDL_RenderFillRect(renderer, &drop);
        } else if (eid == WAR_EXP_EFF_CHILL) {
            SDL_RenderDrawLine(renderer, ix + scale, sy + scale,
                               ix + icon_sz - 2 * scale,
                               sy + icon_sz - 2 * scale);
            SDL_RenderDrawLine(renderer, ix + icon_sz - 2 * scale, sy + scale,
                               ix + scale, sy + icon_sz - 2 * scale);
        } else if (eid == WAR_EXP_EFF_SHIELD || eid == WAR_EXP_EFF_DEVOTION) {
            SDL_RenderFillRect(renderer, &inner);
        } else {
            SDL_Rect dot = {ix + 2 * scale, sy + 2 * scale, 2 * scale,
                            2 * scale};
            SDL_RenderFillRect(renderer, &dot);
        }
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}

void war_gameplay_units_render_scaled(SDL_Renderer *renderer,
                                      const WarGameplay *gameplay,
                                      int origin_x, int origin_y, int scale)
{
    const WarSession *session;
    int order[WAR_SIM_MAX_UNITS];
    int count = 0;
    int i;

    if (!renderer || !gameplay || !gameplay->session || scale < 1) {
        return;
    }
    session = gameplay->session;
    if (!session->terrain_ready) {
        return;
    }
    {
        SDL_Rect view;

        view.x = origin_x;
        view.y = origin_y;
        view.w = war_session_world_view_w(session) * scale;
        view.h = war_session_world_view_h(session) * scale;
        SDL_RenderSetClipRect(renderer, &view);
    }
    if ((session->mission.objectives & WAR_OBJECTIVE_ESCAPE) != 0 &&
        session->terrain_ready) {
        int vpx = war_session_view_px_x(session);
        int vpy = war_session_view_px_y(session);
        int world_w = war_session_world_view_w(session);
        int world_h = war_session_world_view_h(session);
        int sx0 = vpx / 16;
        int sy0 = vpy / 16;
        int sx1 = (vpx + world_w - 1) / 16;
        int sy1 = (vpy + world_h - 1) / 16;
        int pulse = (int)((SDL_GetTicks() / 120u) % 8u);
        Uint8 alpha = (Uint8)(95 + (pulse <= 4 ? pulse : 8 - pulse) * 28);
        int ty;
        int tx;

        if (sx0 < 0) {
            sx0 = 0;
        }
        if (sy0 < 0) {
            sy0 = 0;
        }
        if (sx1 >= WAR_MAP_SIZE) {
            sx1 = WAR_MAP_SIZE - 1;
        }
        if (sy1 >= WAR_MAP_SIZE) {
            sy1 = WAR_MAP_SIZE - 1;
        }
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        for (ty = sy0; ty <= sy1; ty++) {
            for (tx = sx0; tx <= sx1; tx++) {
                SDL_Rect er;

                if ((session->terrain.flags[ty * WAR_MAP_SIZE + tx] &
                     0x0020u) == 0 ||
                    !war_fog_visible(&session->fog, tx, ty,
                                     session->fog_owner)) {
                    continue;
                }
                er.x = origin_x + (tx * 16 - vpx) * scale;
                er.y = origin_y + (ty * 16 - vpy) * scale;
                er.w = 16 * scale;
                er.h = 16 * scale;
                SDL_SetRenderDrawColor(renderer, 96, 232, 128, alpha);
                SDL_RenderDrawRect(renderer, &er);
            }
        }
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
    }
    if (getenv("WAR_NATIVE_DEBUG_GAMEPLAY") && gameplay->frame <= 1) {
        fprintf(stderr, "gameplay sprite ids:");
        for (i = 0; i < session->sprite_count; i++) {
            fprintf(stderr, " %u", session->sprite_ids[i]);
        }
        fprintf(stderr, "\n");
        for (i = 0; i < session->sim.count; i++) {
            const WarSimUnit *unit = &session->sim.units[i];
            unsigned int index = war_unit_graphics_index(unit->type, unit->owner);
            unsigned int id = index < WAR_SIDE_GRAPHICS_COUNT
                                  ? session->side_graphics[index] : 0;

            fprintf(stderr,
                    "gameplay unit sprite: %d type=%02x owner=%u index=%u id=%u found=%d\n",
                    i, unit->type, unit->owner, index, id,
                    war_gameplay_unit_sprite(gameplay, unit) != NULL);
            if (unit->type == WAR_SIM_GOLD_MINE_TYPE) {
                SDL_Rect mine;

                if (war_gameplay_unit_screen_bounds(gameplay, unit, &mine)) {
                    fprintf(stderr,
                            "gold mine screen: tile=%d,%d rect=%d,%d %dx%d fog=%d\n",
                            unit->tx, unit->ty, mine.x, mine.y, mine.w, mine.h,
                            war_fog_visible(&session->fog, unit->tx, unit->ty,
                                            session->fog_owner));
                }
            }
        }
    }
    for (i = 0; i < session->sim.count; i++) {
        if (war_gameplay_unit_visible(gameplay, &session->sim.units[i])) {
            order[count++] = i;
        }
    }
    for (i = 1; i < count; i++) {
        int value = order[i];
        int j = i - 1;

        while (j >= 0 && ((session->sim.units[order[j]].type != WAR_SIM_CORPSE_TYPE &&
                           session->sim.units[value].type == WAR_SIM_CORPSE_TYPE) ||
                          ((session->sim.units[order[j]].type == WAR_SIM_CORPSE_TYPE) ==
                               (session->sim.units[value].type == WAR_SIM_CORPSE_TYPE) &&
                           (session->sim.units[order[j]].py >
                                session->sim.units[value].py ||
                            (session->sim.units[order[j]].py ==
                                 session->sim.units[value].py &&
                             session->sim.units[order[j]].px >
                                 session->sim.units[value].px))))) {
            order[j + 1] = order[j];
            j--;
        }
        order[j + 1] = value;
    }
    for (i = 0; i < count; i++) {
        const WarSimUnit *unit = &session->sim.units[order[i]];
        const WarGrp *grp = war_gameplay_unit_sprite(gameplay, unit);
        SDL_Rect bounds;

        unit_screen_bounds_scaled(gameplay, unit, origin_x, origin_y, scale, 1,
                                  &bounds);
        if (grp) {
            int frame = war_gameplay_unit_frame(unit);

            if (frame >= grp->frame_count) {
                frame %= grp->frame_count;
            }
            war_grp_draw(renderer, grp, frame, bounds.x, bounds.y,
                         session->palette, unit->facing >= 5, scale);
        } else {
            SDL_SetRenderDrawColor(renderer, 255, 0, 255, 255);
            SDL_RenderFillRect(renderer, &bounds);
        }
        if (unit->invis_ticks > 0) {
            SDL_SetRenderDrawColor(renderer, 110, 220, 255, 255);
            SDL_RenderDrawRect(renderer, &bounds);
        } else if (unit->unholy_ticks > 0) {
            SDL_SetRenderDrawColor(renderer, 255, 50, 50, 255);
            SDL_RenderDrawRect(renderer, &bounds);
        }
        draw_selection(renderer, gameplay, unit, origin_x, origin_y, scale);
        {
            uint16_t sh_cur = 0;
            uint16_t sh_max = 0;
            int sh_kind = 0;
            int is_sel = unit->selected ||
                         (!session->sim.lan_mode &&
                          (unit->coop_selected_mask & 3u) != 0);

            if (!is_sel &&
                war_sim_unit_shield_info(&session->sim, unit, &sh_cur,
                                         &sh_max, &sh_kind) &&
                sh_max > 0) {
                SDL_Rect srect;

                if (unit_selection_rect_scaled(gameplay, unit, origin_x,
                                               origin_y, scale, 1, &srect)) {
                    int bw = srect.w;
                    int bh = 2 * scale;
                    int bx;
                    int by;
                    int sw;
                    Uint8 sr = 80;
                    Uint8 sg = 228;
                    Uint8 sb = 255;
                    SDL_Rect sbg;
                    SDL_Rect sfg;

                    if (bw < 12 * scale) {
                        bw = 12 * scale;
                    } else if (bw > 40 * scale) {
                        bw = 40 * scale;
                    }
                    bx = srect.x + (srect.w - bw) / 2;
                    by = srect.y - (bh + 2) - scale;
                    if (by < origin_y + 1) {
                        by = srect.y + scale;
                    }
                    sw = (bw - 2) * (int)sh_cur / (int)sh_max;
                    if (sh_cur > 0 && sw < 1) {
                        sw = 1;
                    }
                    if (sw > bw - 2) {
                        sw = bw - 2;
                    }
                    sbg.x = bx;
                    sbg.y = by;
                    sbg.w = bw;
                    sbg.h = bh + 2;
                    sfg.x = bx + 1;
                    sfg.y = by + 1;
                    sfg.w = sw;
                    sfg.h = bh;
                    SDL_SetRenderDrawColor(renderer, 10, 18, 28, 255);
                    SDL_RenderFillRect(renderer, &sbg);
                    shield_bar_color(sh_kind, &sr, &sg, &sb);
                    SDL_SetRenderDrawColor(renderer, sr, sg, sb, 255);
                    SDL_RenderFillRect(renderer, &sfg);
                }
            }
        }
        draw_unit_effect_icons(renderer, gameplay, unit, origin_x, origin_y,
                               scale);
        if (gameplay->gameplay_new && unit->type == WAR_SIM_GOLD_MINE_TYPE) {
            int assigned = 0;
            int optimal = 0;

            if (war_sim_mine_worker_stats(&session->sim, order[i],
                                          session->fog_owner, &assigned,
                                          &optimal)) {
                char mbuf[16];
                int tw;
                int bx;
                int by;
                SDL_Rect pill;
                int over = (optimal > 0 && assigned > optimal);

                if (optimal > 0) {
                    snprintf(mbuf, sizeof(mbuf), "%d/%d", assigned, optimal);
                } else {
                    snprintf(mbuf, sizeof(mbuf), "%d/-", assigned);
                }
                tw = war_font_score_text_width(mbuf, scale);
                bx = bounds.x + bounds.w / 2 - tw / 2;
                by = bounds.y - 8 * scale;
                if (by < origin_y + scale) {
                    by = bounds.y + scale;
                }
                pill.x = bx - 2 * scale;
                pill.y = by - scale;
                pill.w = tw + 4 * scale;
                pill.h = 8 * scale;
                SDL_SetRenderDrawColor(renderer, 16, 12, 8, 255);
                SDL_RenderFillRect(renderer, &pill);
                if (over) {
                    SDL_SetRenderDrawColor(renderer, 240, 72, 64, 255);
                } else {
                    SDL_SetRenderDrawColor(renderer, 224, 192, 88, 255);
                }
                SDL_RenderDrawRect(renderer, &pill);
                war_draw_score_text_ui(renderer, mbuf, bx, by, scale,
                                       session->palette, over ? 1 : 0);
            }
        }
    }
    for (i = 0; i < WAR_SIM_MAX_HAZARDS; i++) {
        const WarSimHazard *hz = &session->sim.hazards[i];
        int sx;
        int sy;
        int hz_vis = 0;
        int hdy;
        int hdx;

        if (!hz->active) {
            continue;
        }
        for (hdy = -1; hdy <= 1 && !hz_vis; hdy++) {
            for (hdx = -1; hdx <= 1; hdx++) {
                if (war_fog_in_sight(&session->fog, hz->tx + hdx,
                                     hz->ty + hdy)) {
                    hz_vis = 1;
                    break;
                }
            }
        }
        if (!hz_vis) {
            continue;
        }
        sx = origin_x +
             (hz->tx * 16 - war_session_view_px_x(session)) * scale;
        sy = origin_y +
             (hz->ty * 16 - war_session_view_px_y(session)) * scale;
        if (hz->kind == WAR_HAZARD_RAIN_FIRE) {
            SDL_Rect r = {sx - 8 * scale, sy - 8 * scale, 32 * scale,
                          32 * scale};

            SDL_SetRenderDrawColor(renderer, 255, 110, 30, 255);
            SDL_RenderDrawRect(renderer, &r);
        } else if (hz->kind == WAR_HAZARD_BLIZZARD) {
            SDL_Rect r = {sx - 16 * scale, sy - 16 * scale, 48 * scale,
                          48 * scale};

            SDL_SetRenderDrawColor(renderer, 96, 196, 255, 255);
            SDL_RenderDrawRect(renderer, &r);
        } else if (hz->kind == WAR_HAZARD_FLAMESTRIKE ||
                   hz->kind == WAR_HAZARD_RAIN_OF_FIRE_EXP) {
            SDL_Rect r = {sx - 16 * scale, sy - 16 * scale, 48 * scale,
                          48 * scale};

            SDL_SetRenderDrawColor(renderer, 255, 110, 30, 255);
            SDL_RenderDrawRect(renderer, &r);
        } else if (hz->kind == WAR_HAZARD_POISON_CLOUD) {
            SDL_Rect r = {sx - 6 * scale, sy - 6 * scale, 28 * scale,
                          28 * scale};
            SDL_Rect inner = {
                sx + scale + (int)((hz->ticks % 4u) * 3u) * scale / 2,
                sy + scale + (int)(((hz->ticks + 2u) % 4u) * 3u) * scale / 2,
                12 * scale, 12 * scale
            };

            SDL_SetRenderDrawColor(renderer, 80, 220, 70, 255);
            SDL_RenderDrawRect(renderer, &r);
            SDL_RenderDrawRect(renderer, &inner);
        }
    }
    for (i = 0; i < WAR_SIM_MAX_EFFECTS; i++) {
        const WarSimEffect *fx = &session->sim.effects[i];
        int wpx;
        int wpy;
        int ftx;
        int fty;
        int sx;
        int sy;
        int ex;
        int ey;
        int px;
        int py;

        if (!fx->active || fx->total_ticks == 0) {
            continue;
        }
        wpx = fx->x + (fx->tx - fx->x) * (int)fx->ticks / (int)fx->total_ticks;
        wpy = fx->y + (fx->ty - fx->y) * (int)fx->ticks / (int)fx->total_ticks;
        ftx = wpx >= 0 ? wpx / 16 : -1;
        fty = wpy >= 0 ? wpy / 16 : -1;
        if (!war_fog_in_sight(&session->fog, ftx, fty)) {
            continue;
        }
        sx = origin_x + (fx->x - war_session_view_px_x(session)) * scale;
        sy = origin_y + (fx->y - war_session_view_px_y(session)) * scale;
        ex = origin_x + (fx->tx - war_session_view_px_x(session)) * scale;
        ey = origin_y + (fx->ty - war_session_view_px_y(session)) * scale;
        px = sx + (ex - sx) * (int)fx->ticks / (int)fx->total_ticks;
        py = sy + (ey - sy) * (int)fx->ticks / (int)fx->total_ticks;
        if (fx->kind == WAR_FX_PROJECTILE_ARROW) {
            int dx = ex - sx;
            int dy = ey - sy;
            int adx = dx < 0 ? -dx : dx;
            int ady = dy < 0 ? -dy : dy;
            static const int dir_cols[8] = {0, 1, 2, 3, 4, 3, 2, 1};
            int dir = 2;

            if (adx * 2 < ady) {
                dir = dy < 0 ? 0 : 4;
            } else if (ady * 2 < adx) {
                dir = dx > 0 ? 2 : 6;
            } else if (dx > 0) {
                dir = dy < 0 ? 1 : 3;
            } else if (dx < 0) {
                dir = dy < 0 ? 7 : 5;
            }
            if (session->arrow_sprite.frame_count >= 5) {
                int fidx = dir_cols[dir];
                const WarGrpFrame *af = &session->arrow_sprite.frames[fidx];

                war_grp_draw(renderer, &session->arrow_sprite, fidx,
                             px - (int)af->w * scale / 2,
                             py - (int)af->h * scale / 2,
                             session->palette, dir >= 5, scale);
            } else {
                int dist = adx > ady ? adx : ady;
                int half_len = 3 * scale;
                int ox = dist > 0 ? dx * half_len / dist : 2 * scale;
                int oy = dist > 0 ? dy * half_len / dist : 2 * scale;

                SDL_SetRenderDrawColor(renderer, 240, 220, 120, 255);
                SDL_RenderDrawLine(renderer, px - ox, py - oy, px + ox, py + oy);
            }
        } else if (fx->kind == WAR_FX_PROJECTILE_SPEAR) {
            int dx = ex - sx;
            int dy = ey - sy;
            int adx = dx < 0 ? -dx : dx;
            int ady = dy < 0 ? -dy : dy;
            int dist = adx > ady ? adx : ady;
            int half_len = 6 * scale;
            int ox = dist > 0 ? dx * half_len / dist : 2 * scale;
            int oy = dist > 0 ? dy * half_len / dist : 2 * scale;

            SDL_SetRenderDrawColor(renderer, 165, 110, 50, 255);
            SDL_RenderDrawLine(renderer, px - ox, py - oy, px + ox, py + oy);
            SDL_SetRenderDrawColor(renderer, 230, 235, 245, 255);
            SDL_RenderDrawLine(renderer, px + ox / 2, py + oy / 2,
                               px + ox, py + oy);
        } else if (fx->kind == WAR_FX_PROJECTILE_BOULDER) {
            SDL_Rect r = {px - 2 * scale, py - 2 * scale, 4 * scale,
                          4 * scale};

            SDL_SetRenderDrawColor(renderer, 160, 150, 130, 255);
            SDL_RenderFillRect(renderer, &r);
        } else if (fx->kind == WAR_FX_PROJECTILE_MAGIC) {
            if (session->magic_sprite.frame_count >= 5) {
                int dx = ex - sx;
                int dy = ey - sy;
                int adx = dx < 0 ? -dx : dx;
                int ady = dy < 0 ? -dy : dy;
                static const int dir_cols[8] = {0, 1, 2, 3, 4, 3, 2, 1};
                int dir = 2;
                int rows = session->magic_sprite.frame_count / 5;
                int fidx;
                const WarGrpFrame *mf;

                if (adx * 2 < ady) {
                    dir = dy < 0 ? 0 : 4;
                } else if (ady * 2 < adx) {
                    dir = dx > 0 ? 2 : 6;
                } else if (dx > 0) {
                    dir = dy < 0 ? 1 : 3;
                } else if (dx < 0) {
                    dir = dy < 0 ? 7 : 5;
                }
                if (rows < 1) {
                    rows = 1;
                }
                fidx = (((int)fx->ticks / 2) % rows) * 5 + dir_cols[dir];
                mf = &session->magic_sprite.frames[fidx];
                war_grp_draw(renderer, &session->magic_sprite, fidx,
                             px - (int)mf->w * scale / 2,
                             py - (int)mf->h * scale / 2,
                             session->palette, dir >= 5, scale);
            } else {
                SDL_Rect r = {px - scale, py - scale, 3 * scale, 3 * scale};

                SDL_SetRenderDrawColor(renderer, 120, 210, 255, 255);
                SDL_RenderFillRect(renderer, &r);
            }
        } else {
            int rad = (2 + (int)fx->ticks) * scale;
            SDL_Rect r = {px - rad, py - rad, rad * 2, rad * 2};

            if (fx->kind == WAR_FX_HEAL) {
                SDL_SetRenderDrawColor(renderer, 90, 255, 110, 255);
            } else if (fx->kind == WAR_FX_VISION || fx->kind == WAR_FX_INVIS ||
                       fx->kind == WAR_FX_BLIZZARD || fx->kind == WAR_FX_FROST) {
                SDL_SetRenderDrawColor(renderer, 110, 220, 255, 255);
            } else if (fx->kind == WAR_FX_UNHOLY || fx->kind == WAR_FX_FIRE ||
                       fx->kind == WAR_FX_CHARGE) {
                SDL_SetRenderDrawColor(renderer, 255, 90, 30, 255);
            } else if (fx->kind == WAR_FX_POISON) {
                SDL_SetRenderDrawColor(renderer, 90, 220, 60, 255);
            } else if (fx->kind == WAR_FX_HOLY) {
                SDL_SetRenderDrawColor(renderer, 255, 230, 96, 255);
            } else {
                SDL_SetRenderDrawColor(renderer, 210, 120, 255, 255);
            }
            SDL_RenderDrawRect(renderer, &r);
        }
    }
    for (i = 0; i < session->sim.selected_count; i++) {
        uint16_t sidx = session->sim.selected[i];
        const WarSimUnit *b;

        if (sidx >= session->sim.count) {
            continue;
        }
        b = &session->sim.units[sidx];
        if (!b->active || !war_sim_is_building(b) || !b->rally_set ||
            !war_gameplay_is_controllable(session, b)) {
            continue;
        }
        {
            int fw = 1;
            int fh = 1;
            int bx;
            int by;
            int rx;
            int ry;
            SDL_Rect mark;

            war_sim_unit_footprint(b->type, &fw, &fh);
            bx = origin_x + (b->px + fw * 8 - war_session_view_px_x(session)) *
                                scale;
            by = origin_y + (b->py + fh * 8 - war_session_view_px_y(session)) *
                                scale;
            rx = origin_x +
                 (b->rally_x * 16 + 8 - war_session_view_px_x(session)) * scale;
            ry = origin_y +
                 (b->rally_y * 16 + 8 - war_session_view_px_y(session)) * scale;
            if (b->rally_kind == WAR_HARVEST_GOLD) {
                SDL_SetRenderDrawColor(renderer, 252, 220, 48, 255);
            } else if (b->rally_kind == WAR_HARVEST_LUMBER) {
                SDL_SetRenderDrawColor(renderer, 80, 235, 90, 255);
            } else {
                SDL_SetRenderDrawColor(renderer, 80, 220, 255, 255);
            }
            SDL_RenderDrawLine(renderer, bx, by, rx, ry);
            mark.x = rx - 3 * scale;
            mark.y = ry - 3 * scale;
            mark.w = 6 * scale;
            mark.h = 6 * scale;
            SDL_RenderDrawRect(renderer, &mark);
            SDL_RenderDrawLine(renderer, rx, ry - 6 * scale, rx, ry + 3 * scale);
        }
    }
    {
        uint32_t now = SDL_GetTicks();

        for (i = 0; i < WAR_GAMEPLAY_MAX_PINGS; i++) {
            const WarMapPing *pg = &gameplay->pings[i];
            uint32_t age;
            uint32_t phase;
            int px;
            int py;
            int rad;
            Uint8 pr;
            Uint8 pg_c;
            Uint8 pb;
            const char *pname;
            SDL_Rect box;

            if (!pg->active) {
                continue;
            }
            age = now - pg->start_ms;
            if (age >= WAR_GAMEPLAY_PING_DURATION_MS) {
                continue;
            }
            px = origin_x + (pg->tx * 16 + 8 - war_session_view_px_x(session)) *
                                scale;
            py = origin_y + (pg->ty * 16 + 8 - war_session_view_px_y(session)) *
                                scale;
            if (pg->seat == 1) {
                pr = WAR_GAMEPLAY_P2_SELECT_R;
                pg_c = WAR_GAMEPLAY_P2_SELECT_G;
                pb = WAR_GAMEPLAY_P2_SELECT_B;
            } else if (pg->seat == 0) {
                pr = WAR_GAMEPLAY_SELECT_R;
                pg_c = WAR_GAMEPLAY_SELECT_G;
                pb = WAR_GAMEPLAY_SELECT_B;
            } else {
                pr = 252;
                pg_c = 220;
                pb = 48;
            }
            phase = age % 800u;
            rad = (4 + (int)(phase * 18u / 800u)) * scale;
            SDL_SetRenderDrawColor(renderer, pr, pg_c, pb, 255);
            SDL_RenderDrawLine(renderer, px, py - rad, px + rad, py);
            SDL_RenderDrawLine(renderer, px + rad, py, px, py + rad);
            SDL_RenderDrawLine(renderer, px, py + rad, px - rad, py);
            SDL_RenderDrawLine(renderer, px - rad, py, px, py - rad);
            box.x = px - 3 * scale;
            box.y = py - 3 * scale;
            box.w = 6 * scale;
            box.h = 6 * scale;
            SDL_RenderDrawRect(renderer, &box);
            pname = (pg->seat < 4 && session->player_names[pg->seat][0])
                        ? session->player_names[pg->seat]
                        : (pg->seat == 1 ? "P2" : "P1");
            if (pname && pname[0] && scale >= 2) {
                int tw = war_font_score_text_width(pname, 1);

                war_draw_score_text_ui(renderer, pname, px - tw / 2,
                                       py - 12 * scale, 1, session->palette,
                                       1);
            }
        }
    }
    SDL_RenderSetClipRect(renderer, NULL);
}

void war_gameplay_units_render(SDL_Renderer *renderer,
                               const WarGameplay *gameplay)
{
    war_gameplay_units_render_scaled(renderer, gameplay, VIEW_ORIGIN_X,
                                     VIEW_ORIGIN_Y, VIEW_TILE_SCALE);
}
