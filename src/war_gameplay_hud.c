#include "war_gameplay_hud.h"

#include "war_ai.h"
#include "war_commands.h"
#include "war_exp_icons.h"
#include "war_fog.h"
#include "war_font.h"
#include "war_gameplay_selection.h"
#include "war_gameplay_units.h"
#include "war_loc.h"

#include <stdio.h>
#include <string.h>

#define HUD_SCALE 2
#define MINIMAP_ORIGIN_X 3
#define MINIMAP_ORIGIN_Y 6
#define VIEW_TILES_X 15
#define VIEW_TILES_Y 11
#define STATUS_X 0
#define STATUS_Y (72 * HUD_SCALE)
#define STATUS_W (72 * HUD_SCALE)
#define STATUS_H (128 * HUD_SCALE)
#define TEXT_SCALE 2
#define GROUP_PORTRAIT_X 2
#define GROUP_PORTRAIT_Y 0
#define GROUP_ICON_X0 4
#define GROUP_ICON_X1 0x26
#define GROUP_ICON_Y0 1
#define GROUP_ICON_Y1 0x17
#define GROUP_ROSTER_X 3
#define GROUP_ROSTER_Y 0x10
#define GROUP_ICON_W 32
#define GROUP_ICON_H 22
#define GROUP_BAR_X0 4
#define GROUP_BAR_X1 0x26
#define GROUP_BAR_Y0 0x11
#define GROUP_BAR_Y1 0x27

static void unit_name(uint8_t type, int building, char *out, size_t size)
{
    static const char *const unit_names[] = {
        "FOOTMAN", "GRUNT", "PEASANT", "PEON",
        "CATAPULT", "CATAPULT", "KNIGHT", "RAIDER",
        "ARCHER", "SPEARMAN", "CONJURER", "WARLOCK",
        "CLERIC", "NECROLYTE", "MEDIVH", "LOTHAR",
        "WOUNDED", "GRISELDA", "GARONA", "OGRE",
        "SPIDER", "SCORPIONS", "SLIME", "FIRE ELEM",
        "WATER ELEM", "DAEMON", "SKELETON", "BRIGAND",
        "SPIDER", "OGRE", "SLIME", "DAEMON"
    };
    const char *fallback = NULL;
    char key[32];

    if (type < sizeof(unit_names) / sizeof(unit_names[0])) {
        fallback = unit_names[type];
    } else if (type == 0x32) {
        fallback = "GOLD MINE";
    } else if (type == 0x20 || type == 0x21) {
        fallback = "FARM";
    } else if (type == 0x22 || type == 0x23) {
        fallback = "BARRACKS";
    } else if (type == 0x24) {
        fallback = "CHURCH";
    } else if (type == 0x25) {
        fallback = "TEMPLE";
    } else if (type == 0x26 || type == 0x27) {
        fallback = "TOWER";
    } else if (type == 0x28 || type == 0x29) {
        fallback = "TOWN HALL";
    } else if (type == 0x2a || type == 0x2b) {
        fallback = "LUMBER MILL";
    } else if (type == 0x2c) {
        fallback = "STABLE";
    } else if (type == 0x2d) {
        fallback = "KENNEL";
    } else if (type == 0x2e || type == 0x2f) {
        fallback = "BLACKSMITH";
    } else if (type == 0x30) {
        fallback = "STORMWIND KEEP";
    } else if (type == 0x31) {
        fallback = "BLACKROCK SPIRE";
    } else if (type == 0x33) {
        fallback = "CORPSE";
    }
    if (fallback) {
        snprintf(key, sizeof(key), "unit.name.%02x", (unsigned)type);
        snprintf(out, size, "%s", war_loc_get(key, fallback));
    } else {
        snprintf(out, size, "%s %02X",
                 building ? war_loc_get("unit.generic.building", "BUILDING")
                          : war_loc_get("unit.generic.unit", "UNIT"),
                 (unsigned)type);
    }
}

static const uint8_t unit_face[52] = {
    0, 1, 4, 5, 6, 7, 8, 9, 10, 11, 2, 3, 12, 13, 54, 53,
    10, 56, 55, 44, 44, 45, 46, 47, 48, 58, 49, 50, 51, 44,
    44, 52, 14, 15, 16, 17, 28, 29, 18, 19, 20, 21, 22, 23,
    24, 25, 26, 27, 31, 32, 30, 26
};

static void fill_rect(SDL_Renderer *renderer, int x, int y, int w, int h,
                       Uint8 r, Uint8 g, Uint8 b)
{
    SDL_Rect rect;

    rect.x = x;
    rect.y = y;
    rect.w = w;
    rect.h = h;
    SDL_SetRenderDrawColor(renderer, r, g, b, 255);
    SDL_RenderFillRect(renderer, &rect);
}

static void health_color(int value, Uint8 *r, Uint8 *g, Uint8 *b)
{
    if (value >= 75) {
        *r = 0;
        *g = 199;
        *b = 0;
    } else if (value >= 50) {
        *r = 255;
        *g = 255;
        *b = 0;
    } else {
        *r = 255;
        *g = 0;
        *b = 0;
    }
}

static void draw_button(SDL_Renderer *renderer, const SDL_Rect *rect,
                         const char *label, int active)
{
    int text_w = war_font_text_width(label, TEXT_SCALE);
    int text_x = rect->x + (rect->w - text_w) / 2;
    int text_y = rect->y + (rect->h - 8 * TEXT_SCALE) / 2;

    SDL_SetRenderDrawColor(renderer, active ? 90 : 35,
                           active ? 80 : 35, active ? 35 : 35, 255);
    SDL_RenderFillRect(renderer, rect);
    SDL_SetRenderDrawColor(renderer, 190, 180, 120, 255);
    SDL_RenderDrawRect(renderer, rect);
    war_draw_text(renderer, label, text_x, text_y, TEXT_SCALE);
}

static void draw_demolish_bomb_icon(SDL_Renderer *renderer, int ix, int iy,
                                    int active)
{
    int s = HUD_SCALE;
    int cx = ix + 12 * s;
    int cy = iy + 11 * s + (active ? s : 0);
    int r;

    for (r = -5; r <= 5; r++) {
        int half_w = 5;
        SDL_Rect row;

        if (r == -5 || r == 5) {
            half_w = 2;
        } else if (r == -4 || r == 4) {
            half_w = 4;
        }
        row.x = cx - half_w * s;
        row.y = cy + r * s;
        row.w = (half_w * 2 + 1) * s;
        row.h = s;
        SDL_SetRenderDrawColor(renderer, 30, 32, 38, 255);
        SDL_RenderFillRect(renderer, &row);
    }
    /* Specular highlight on upper-left of bomb sphere */
    fill_rect(renderer, cx - 3 * s, cy - 3 * s, 2 * s, 2 * s, 148, 154, 168);
    fill_rect(renderer, cx - 4 * s, cy - 2 * s, s, 2 * s, 110, 116, 128);
    /* Brass fuse neck */
    fill_rect(renderer, cx + 2 * s, cy - 6 * s, 3 * s, 2 * s, 188, 144, 56);
    /* Fuse cord */
    fill_rect(renderer, cx + 4 * s, cy - 7 * s, 2 * s, s, 160, 112, 64);
    fill_rect(renderer, cx + 6 * s, cy - 8 * s, 2 * s, s, 160, 112, 64);
    /* Spark */
    fill_rect(renderer, cx + 8 * s, cy - 9 * s, 2 * s, 2 * s, 255, 110, 32);
    fill_rect(renderer, cx + 8 * s, cy - 8 * s, s, s, 255, 240, 96);
    fill_rect(renderer, cx + 10 * s, cy - 10 * s, s, s, 255, 220, 64);
}

static void draw_formation_button_icon(SDL_Renderer *renderer,
                                       const WarSession *session,
                                       int ix, int iy, uint8_t kind,
                                       uint8_t arg, int active)
{
    int s = HUD_SCALE;
    int yoff = active ? s : 0;
    int bw = 28 * s;
    int bh = 19 * s;
    const char *lbl = "FRM";

    fill_rect(renderer, ix, iy + yoff, bw, bh,
              active ? 44 : 24, active ? 36 : 20, active ? 16 : 14);
    if (kind == WAR_COMMAND_FORM_MENU) {
        for (int dc = 0; dc < 3; dc++) {
            fill_rect(renderer, ix + 11 + dc * 13, iy + yoff + 5, 8, 5,
                      236, 204, 96);
            fill_rect(renderer, ix + 11 + dc * 13, iy + yoff + 13, 8, 5,
                      150, 190, 232);
        }
        lbl = "FRM";
    } else if (arg == WAR_FORMATION_LINE) {
        for (int dc = 0; dc < 4; dc++) {
            fill_rect(renderer, ix + 10 + dc * 10, iy + yoff + 5, 6, 5,
                      active ? 255 : 224, active ? 236 : 200,
                      active ? 112 : 120);
            fill_rect(renderer, ix + 10 + dc * 10, iy + yoff + 13, 6, 5,
                      active ? 255 : 200, active ? 236 : 180,
                      active ? 112 : 112);
        }
        lbl = "LIN";
    } else if (arg == WAR_FORMATION_BOX) {
        for (int dc = 0; dc < 3; dc++) {
            for (int dr = 0; dr < 3; dr++) {
                int inner = (dc == 1 && dr == 1);

                fill_rect(renderer, ix + 15 + dc * 10, iy + yoff + 3 + dr * 5,
                          6, 4,
                          inner ? 96 : (active ? 255 : 224),
                          inner ? 208 : (active ? 236 : 200),
                          inner ? 255 : (active ? 112 : 120));
            }
        }
        lbl = "BOX";
    } else {
        static const int sx[6] = {8, 25, 42, 16, 34, 25};
        static const int sy[6] = {4, 4, 4, 13, 13, 9};

        for (int di = 0; di < 6; di++) {
            fill_rect(renderer, ix + sx[di], iy + yoff + sy[di], 6, 4,
                      active ? 255 : 224, active ? 236 : 200,
                      active ? 112 : 120);
        }
        lbl = "SPR";
    }
    {
        int tw = war_font_score_text_width(lbl, 1);

        war_draw_score_text_ui(renderer, lbl, ix + (bw - tw) / 2,
                               iy + yoff + 24, 1, session->palette, active);
    }
}

#define EXP_ICON_CACHE_OWNERS 2

typedef struct {
    SDL_Renderer *renderer;
    SDL_Texture *tex_near[WAR_EXP_ICON_COUNT + 1];
    SDL_Texture *tex_best[WAR_EXP_ICON_COUNT + 1];
} ExpIconOwnerCache;

static ExpIconOwnerCache exp_icon_caches[EXP_ICON_CACHE_OWNERS];

void war_gameplay_hud_invalidate_renderer(SDL_Renderer *renderer)
{
    int s;
    int i;

    if (!renderer) {
        return;
    }
    for (s = 0; s < EXP_ICON_CACHE_OWNERS; s++) {
        if (exp_icon_caches[s].renderer == renderer) {
            for (i = 0; i <= WAR_EXP_ICON_COUNT; i++) {
                if (exp_icon_caches[s].tex_near[i]) {
                    SDL_DestroyTexture(exp_icon_caches[s].tex_near[i]);
                }
                if (exp_icon_caches[s].tex_best[i]) {
                    SDL_DestroyTexture(exp_icon_caches[s].tex_best[i]);
                }
            }
            memset(&exp_icon_caches[s], 0, sizeof(exp_icon_caches[s]));
        }
    }
}

static SDL_Texture *acquire_exp_icon_texture(SDL_Renderer *renderer,
                                             int icon_id, int best_scale)
{
    const uint8_t *rgb;
    int s;
    int slot = -1;
    int free_slot = -1;
    SDL_Texture **table;
    Uint32 pixels[WAR_EXP_ICON_W * WAR_EXP_ICON_H];
    SDL_Texture *tex;
    int i;

    if (!renderer || icon_id <= 0 || icon_id > WAR_EXP_ICON_COUNT) {
        return NULL;
    }
    for (s = 0; s < EXP_ICON_CACHE_OWNERS; s++) {
        if (exp_icon_caches[s].renderer == renderer) {
            slot = s;
            break;
        }
        if (free_slot < 0 && !exp_icon_caches[s].renderer) {
            free_slot = s;
        }
    }
    if (slot < 0) {
        if (free_slot >= 0) {
            slot = free_slot;
        } else {
            slot = 0;
            war_gameplay_hud_invalidate_renderer(exp_icon_caches[0].renderer);
        }
        exp_icon_caches[slot].renderer = renderer;
    }
    table = best_scale ? exp_icon_caches[slot].tex_best
                       : exp_icon_caches[slot].tex_near;
    if (table[icon_id]) {
        return table[icon_id];
    }
    rgb = war_exp_icon_rgb(icon_id);
    if (!rgb) {
        return NULL;
    }
    for (i = 0; i < WAR_EXP_ICON_W * WAR_EXP_ICON_H; i++) {
        Uint32 r = rgb[i * 3 + 0];
        Uint32 g = rgb[i * 3 + 1];
        Uint32 b = rgb[i * 3 + 2];

        pixels[i] = 0xff000000u | (r << 16) | (g << 8) | b;
    }
    tex = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888,
                            SDL_TEXTUREACCESS_STATIC, WAR_EXP_ICON_W,
                            WAR_EXP_ICON_H);
    if (!tex) {
        return NULL;
    }
    if (best_scale) {
        SDL_SetTextureScaleMode(tex, SDL_ScaleModeBest);
    }
    SDL_UpdateTexture(tex, NULL, pixels, WAR_EXP_ICON_W * (int)sizeof(Uint32));
    table[icon_id] = tex;
    return tex;
}

static int draw_exp_custom_icon_scaled(SDL_Renderer *renderer, int icon_id,
                                       int ix, int iy, int iw, int ih)
{
    int best_scale = (iw != WAR_EXP_ICON_W || ih != WAR_EXP_ICON_H);
    SDL_Texture *tex;
    SDL_Rect dst;

    if (!renderer || iw < 1 || ih < 1) {
        return 0;
    }
    tex = acquire_exp_icon_texture(renderer, icon_id, best_scale);
    if (!tex) {
        return 0;
    }
    dst.x = ix;
    dst.y = iy;
    dst.w = iw;
    dst.h = ih;
    SDL_RenderCopy(renderer, tex, NULL, &dst);
    return 1;
}

static int draw_exp_custom_icon(SDL_Renderer *renderer, int icon_id,
                                int ix, int iy)
{
    return draw_exp_custom_icon_scaled(renderer, icon_id, ix, iy,
                                       WAR_EXP_ICON_W, WAR_EXP_ICON_H);
}

int war_gameplay_hud_exp_portrait_spec_icon(int gameplay_mode,
                                            const WarSimUnit *unit)
{
    WarExpClass cls;

    if (gameplay_mode != WAR_GAMEPLAY_NEW_EXPERIENCE || !unit ||
        war_sim_is_building(unit) || !war_exp_is_eligible_type(unit->type) ||
        unit->exp_is_skeleton || unit->type == 0x1a) {
        return WAR_EXP_ICON_NONE;
    }
    cls = war_exp_class_for_type(unit->type);
    if (!war_exp_class_has_spec_choice(cls) || unit->exp_spec == 0) {
        return WAR_EXP_ICON_NONE;
    }
    return war_exp_spec_custom_icon(cls, unit->exp_spec);
}

static void draw_exp_portrait_spec_badge(SDL_Renderer *renderer,
                                         const WarGameplay *gameplay,
                                         const WarSimUnit *unit, int px, int py,
                                         int pw, int ph)
{
    int icon_id;
    int bw;
    int bh;
    int bx;
    int by;
    SDL_Rect frame;

    if (!renderer || !gameplay || !unit || pw < 10 || ph < 7) {
        return;
    }
    icon_id = war_gameplay_hud_exp_portrait_spec_icon(gameplay->gameplay_new,
                                                      unit);
    if (icon_id == WAR_EXP_ICON_NONE) {
        return;
    }
    if (pw >= 50 && ph >= 34) {
        bw = 20;
        bh = 14;
    } else if (pw >= 36 && ph >= 24) {
        bw = 16;
        bh = 12;
    } else if (pw >= 26 && ph >= 14) {
        bw = 13;
        bh = 10;
    } else if (pw >= 18 && ph >= 10) {
        bw = 10;
        bh = 8;
    } else {
        bw = (pw * 5) / 9;
        bh = (ph * 3) / 4;
        if (bw < 6) {
            bw = 6;
        }
        if (bh < 5) {
            bh = 5;
        }
    }
    bx = px + pw - bw;
    by = py + ph - bh;
    if (bw >= 10 && bh >= 8) {
        frame.x = bx - 1;
        frame.y = by - 1;
        frame.w = bw + 1;
        frame.h = bh + 1;
        SDL_SetRenderDrawColor(renderer, 16, 12, 8, 255);
        SDL_RenderFillRect(renderer, &frame);
        draw_exp_custom_icon_scaled(renderer, icon_id, bx + 1, by + 1, bw - 2,
                                    bh - 2);
        frame.x = bx;
        frame.y = by;
        frame.w = bw;
        frame.h = bh;
        SDL_SetRenderDrawColor(renderer, 240, 204, 88, 255);
        SDL_RenderDrawRect(renderer, &frame);
    } else {
        draw_exp_custom_icon_scaled(renderer, icon_id, bx, by, bw, bh);
        frame.x = bx;
        frame.y = by;
        frame.w = bw;
        frame.h = bh;
        SDL_SetRenderDrawColor(renderer, 240, 204, 88, 255);
        SDL_RenderDrawRect(renderer, &frame);
    }
}

static void draw_exp_ability_button(SDL_Renderer *renderer,
                                    const WarSession *session,
                                    const WarSimUnit *unit, int ab_slot,
                                    int slot, int active)
{
    SDL_Rect rect = war_command_slot_rect(slot);
    int s = HUD_SCALE;
    int ix = rect.x + 2 * s;
    int iy = rect.y + 2 * s + (active ? s : 0);
    int bw = 28 * s;
    int bh = 19 * s;
    WarExpAbilityId ab = war_exp_ability_for_unit(
        unit->type, unit->exp_spec, unit->exp_is_skeleton, ab_slot);
    const WarExpAbilityDef *def = war_exp_ability_def(ab);
    WarExpClass cls = war_exp_class_for_type(unit->type);
    int need_spec = (ab_slot > 0 && war_exp_class_has_spec_choice(cls) &&
                     unit->exp_spec == 0);
    int locked_rank = (def && unit->exp_rank < def->rank_req);
    int spear_done = 0;
    int aoe_busy = (def && def->aoe_limit_id &&
                    war_sim_has_active_aoe(&session->sim, unit->owner,
                                           def->aoe_limit_id));
    uint16_t cd_ticks = unit->exp_cd[ab_slot];
    int auto_on = (unit->exp_autocast & (1u << ab_slot)) != 0;
    SDL_Rect ac_box = {ix + bw - 14, iy + 1, 13, 12};

    if (def && def->shared_cd_group == 1 && unit->exp_shared_cd > cd_ticks) {
        cd_ticks = unit->exp_shared_cd;
    }
    if (session->button_normal.data && session->button_pressed.data) {
        const WarBitmap *background = active ? &session->button_pressed
                                             : &session->button_normal;

        war_bitmap_draw(renderer, background, rect.x, rect.y, session->palette,
                        HUD_SCALE);
    }
    if (!def) {
        char hbuf[4];
        SDL_Rect hbg = {ix + 1, iy + 1, 10, 10};

        fill_rect(renderer, ix, iy, bw, bh, 24, 20, 18);
        if (session->command_icons.frame_count > 0x23) {
            war_grp_draw(renderer, &session->command_icons, 0x23, ix, iy,
                         session->palette, 0, HUD_SCALE);
        }
        {
            SDL_Rect ov = {ix, iy, bw, bh};

            SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
            SDL_SetRenderDrawColor(renderer, 8, 8, 12, 155);
            SDL_RenderFillRect(renderer, &ov);
            SDL_SetRenderDrawColor(renderer, 10, 10, 12, 185);
            SDL_RenderFillRect(renderer, &hbg);
            SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
        }
        snprintf(hbuf, sizeof(hbuf), "%d", ab_slot + 1);
        war_draw_score_text_ui(renderer, hbuf, ix + 3, iy + 2, 1,
                               session->palette, 1);
        war_draw_score_text_ui(renderer, need_spec ? "SPEC" : "LOCK",
                               ix + 10, iy + 14, 1, session->palette, 1);
        return;
    }
    /* Custom Cast icon with DATA.WAR 0x16b fallback */
    if (!draw_exp_custom_icon(renderer, war_exp_ability_custom_icon(ab), ix,
                              iy)) {
        if (def->icon_frame < session->command_icons.frame_count) {
            war_grp_draw(renderer, &session->command_icons, def->icon_frame,
                         ix, iy, session->palette, 0, HUD_SCALE);
        } else {
            fill_rect(renderer, ix, iy, bw, bh, def->icon_rgb[0] / 3,
                      def->icon_rgb[1] / 3, def->icon_rgb[2] / 3);
        }
    }
    /* Hotkey badge (top-left) & Resource cost pill (bottom-left) */
    {
        char hbuf[4];
        char cbuf[12];
        SDL_Rect hbg = {ix + 1, iy + 1, 10, 10};
        SDL_Rect cbg = {ix + 1, iy + bh - 10, 26, 9};

        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(renderer, 10, 10, 12, 185);
        SDL_RenderFillRect(renderer, &hbg);
        SDL_RenderFillRect(renderer, &cbg);
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
        snprintf(hbuf, sizeof(hbuf), "%c",
                 def->hotkey ? (char)def->hotkey : '?');
        war_draw_score_text_ui(renderer, hbuf, ix + 3, iy + 2, 1,
                               session->palette, 1);
        if (ab == WAR_EXP_AB_CHARGE) {
            snprintf(cbuf, sizeof(cbuf), "+%dR", WAR_EXP_RAGE_CHARGE_GAIN);
        } else {
            snprintf(cbuf, sizeof(cbuf), "%c%u",
                     def->is_rage ? 'R' : 'M',
                     (unsigned)war_exp_effective_mana_cost(
                         def, unit->exp_arcane_stacks));
        }
        war_draw_score_text_ui_percent(renderer, cbuf, ix + 3, iy + bh - 9,
                                       100, session->palette, 0);
    }
    /* Lock / Cooldown overlay */
    if (need_spec || locked_rank || spear_done || aoe_busy || cd_ticks > 0) {
        SDL_Rect ov = {ix, iy, bw, bh};
        char obuf[16];
        int ow;

        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(renderer, 8, 8, 12, 160);
        SDL_RenderFillRect(renderer, &ov);
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
        if (need_spec) {
            snprintf(obuf, sizeof(obuf), "SPEC");
        } else if (locked_rank) {
            snprintf(obuf, sizeof(obuf), "R%u", (unsigned)def->rank_req + 1u);
        } else if (spear_done) {
            snprintf(obuf, sizeof(obuf), "DONE");
        } else if (aoe_busy) {
            snprintf(obuf, sizeof(obuf), "1MAX");
        } else {
            int sec = (int)((cd_ticks + WAR_EXP_TICKS_PER_SEC - 1) /
                            WAR_EXP_TICKS_PER_SEC);
            snprintf(obuf, sizeof(obuf), "%dS", sec);
        }
        ow = war_font_score_text_width(obuf, 1);
        war_draw_score_text_ui(renderer, obuf, ix + (bw - ow) / 2, iy + 15, 1,
                               session->palette, 1);
    }
    /* Always show clickable mini Auto-Cast toggle [A] on unlocked abilities */
    if (!need_spec) {
        fill_rect(renderer, ac_box.x, ac_box.y, ac_box.w, ac_box.h,
                  auto_on ? 24 : 20, auto_on ? 104 : 20,
                  auto_on ? 32 : 24);
        SDL_SetRenderDrawColor(renderer, auto_on ? 120 : 112,
                               auto_on ? 245 : 112, auto_on ? 120 : 112, 255);
        SDL_RenderDrawRect(renderer, &ac_box);
        war_draw_score_text_ui(renderer, "A", ac_box.x + 4, ac_box.y + 3, 1,
                               session->palette, auto_on ? 1 : 0);
    }
}

static void draw_exp_skills_button(SDL_Renderer *renderer,
                                   const WarSession *session,
                                   const WarSimUnit *unit, int slot, int active)
{
    SDL_Rect rect = war_command_slot_rect(slot);
    int s = HUD_SCALE;
    int ix = rect.x + 2 * s;
    int iy = rect.y + 2 * s + (active ? s : 0);
    int bw = 28 * s;
    int bh = 19 * s;
    WarExpAbilityId ab0 = war_exp_ability_for_unit(
        unit->type, unit->exp_spec, unit->exp_is_skeleton, 0);
    const WarExpAbilityDef *def0 = war_exp_ability_def(ab0);
    uint8_t icon = def0 ? def0->icon_frame
                        : (session->player_race ? 0x33 : 0x34);
    SDL_Rect hbg = {ix + 1, iy + 1, 10, 10};
    SDL_Rect strip = {ix, iy + bh - 11, bw, 11};
    int tw;

    if (session->button_normal.data && session->button_pressed.data) {
        const WarBitmap *background = active ? &session->button_pressed
                                             : &session->button_normal;

        war_bitmap_draw(renderer, background, rect.x, rect.y, session->palette,
                        HUD_SCALE);
    }
    if (!draw_exp_custom_icon(renderer, WAR_EXP_ICON_CASTS_MENU, ix, iy)) {
        if (icon < session->command_icons.frame_count) {
            war_grp_draw(renderer, &session->command_icons, icon, ix, iy,
                         session->palette, 0, HUD_SCALE);
        }
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, 10, 10, 12, 185);
    SDL_RenderFillRect(renderer, &hbg);
    SDL_SetRenderDrawColor(renderer, 12, 14, 22, 200);
    SDL_RenderFillRect(renderer, &strip);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
    war_draw_score_text_ui(renderer, "Q", ix + 3, iy + 2, 1, session->palette,
                           1);
    tw = war_font_score_text_width("CASTS", 1);
    war_draw_score_text_ui(renderer, "CASTS", ix + (bw - tw) / 2,
                           iy + bh - 9, 1, session->palette, 1);
}

static void draw_exp_spec_menu_button(SDL_Renderer *renderer,
                                      const WarSession *session,
                                      const WarSimUnit *unit,
                                      const WarCommandButton *button, int slot,
                                      int active)
{
    SDL_Rect rect = war_command_slot_rect(slot);
    int s = HUD_SCALE;
    int ix = rect.x + 2 * s;
    int iy = rect.y + 2 * s + (active ? s : 0);
    int bw = 28 * s;
    int bh = 19 * s;
    WarExpClass cls = war_exp_class_for_type(unit->type);
    int orc = session->player_race ? 1 : 0;
    uint8_t icon = 0x23;
    const char *lbl = "";
    char short_buf[16];
    int tw;

    if (session->button_normal.data && session->button_pressed.data) {
        const WarBitmap *background = active ? &session->button_pressed
                                             : &session->button_normal;

        war_bitmap_draw(renderer, background, rect.x, rect.y, session->palette,
                        HUD_SCALE);
    }
    if (button->kind == WAR_COMMAND_EXP_SPEC) {
        int need_sp =
            (war_exp_class_has_spec_choice(cls) && unit->exp_spec == 0);
        int custom_id = unit->exp_spec > 0
                            ? war_exp_spec_custom_icon(cls, unit->exp_spec)
                            : WAR_EXP_ICON_SPEC_MENU;

        if (!draw_exp_custom_icon(renderer, custom_id, ix, iy)) {
            icon = unit->exp_spec > 0
                       ? war_exp_spec_icon(cls, unit->exp_spec, orc)
                       : 0x23;
            if (icon < session->command_icons.frame_count) {
                war_grp_draw(renderer, &session->command_icons, icon, ix, iy,
                             session->palette, 0, HUD_SCALE);
            }
        }
        {
            SDL_Rect hbg = {ix + 1, iy + 1, 10, 10};
            SDL_Rect strip = {ix, iy + bh - 11, bw, 11};

            SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
            SDL_SetRenderDrawColor(renderer, 10, 10, 12, 185);
            SDL_RenderFillRect(renderer, &hbg);
            SDL_SetRenderDrawColor(renderer, 12, 10, 8, 195);
            SDL_RenderFillRect(renderer, &strip);
            SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
            if (need_sp) {
                SDL_SetRenderDrawColor(renderer, 255, 224, 72, 255);
                SDL_RenderDrawRect(renderer, &strip);
            }
            war_draw_score_text_ui(renderer, "G", ix + 3, iy + 2, 1,
                                   session->palette, 1);
        }
        snprintf(short_buf, sizeof(short_buf), "%s",
                 need_sp ? "SPEC!" : "SPEC");
        tw = war_font_score_text_width(short_buf, 1);
        war_draw_score_text_ui(renderer, short_buf, ix + (bw - tw) / 2,
                               iy + bh - 9, 1, session->palette, need_sp ? 1 : 0);
        return;
    }
    if (button->kind == WAR_COMMAND_EXP_RESET) {
        if (session->command_icons.frame_count > 0x23) {
            war_grp_draw(renderer, &session->command_icons, 0x23, ix, iy,
                         session->palette, 0, HUD_SCALE);
        }
        {
            SDL_Rect strip = {ix, iy + bh - 11, bw, 11};

            SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
            SDL_SetRenderDrawColor(renderer, 44, 14, 14, 210);
            SDL_RenderFillRect(renderer, &strip);
            SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
        }
        war_draw_score_text_ui(renderer, "RST200", ix + 5, iy + bh - 9, 1,
                               session->palette, 1);
        return;
    }
    {
        int custom_id = war_exp_spec_custom_icon(cls, button->arg);

        if (!draw_exp_custom_icon(renderer, custom_id, ix, iy)) {
            icon = war_exp_spec_icon(cls, button->arg, orc);
            if (icon < session->command_icons.frame_count) {
                war_grp_draw(renderer, &session->command_icons, icon, ix, iy,
                             session->palette, 0, HUD_SCALE);
            }
        }
    }
    lbl = war_exp_spec_name(cls, button->arg);
    snprintf(short_buf, sizeof(short_buf), "%.5s", lbl);
    {
        char hbuf[4];
        SDL_Rect hbg = {ix + 1, iy + 1, 10, 10};
        SDL_Rect strip = {ix, iy + bh - 11, bw, 11};

        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(renderer, 10, 10, 12, 185);
        SDL_RenderFillRect(renderer, &hbg);
        SDL_SetRenderDrawColor(renderer, 12, 14, 22, 200);
        SDL_RenderFillRect(renderer, &strip);
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
        snprintf(hbuf, sizeof(hbuf), "%c",
                 button->key ? (char)button->key : '1');
        war_draw_score_text_ui(renderer, hbuf, ix + 3, iy + 2, 1,
                               session->palette, 1);
    }
    tw = war_font_score_text_width(short_buf, 1);
    war_draw_score_text_ui(renderer, short_buf, ix + (bw - tw) / 2,
                           iy + bh - 9, 1, session->palette, 1);
}

static void draw_command_button(SDL_Renderer *renderer,
                                const WarSession *session,
                                const WarCommandButton *button, int slot,
                                int active)
{
    SDL_Rect rect = war_command_slot_rect(slot);
    const char *label = war_command_label(button->kind);
    int drawn = 0;

    if (session && session->sim.gameplay_new == WAR_GAMEPLAY_NEW_EXPERIENCE &&
        session->sim.selected_count > 0) {
        const WarSimUnit *u =
            &session->sim.units[session->sim.selected[0]];

        if (button->kind == WAR_COMMAND_EXP_ABILITY) {
            draw_exp_ability_button(renderer, session, u, (int)button->arg,
                                    slot, active);
            return;
        }
        if (button->kind == WAR_COMMAND_EXP_SKILLS_MENU) {
            draw_exp_skills_button(renderer, session, u, slot, active);
            return;
        }
        if (button->kind == WAR_COMMAND_EXP_SPEC ||
            button->kind == WAR_COMMAND_EXP_SPEC_PICK ||
            button->kind == WAR_COMMAND_EXP_RESET) {
            draw_exp_spec_menu_button(renderer, session, u, button, slot,
                                      active);
            return;
        }
    }

    if (session->button_normal.data && session->button_pressed.data) {
        const WarBitmap *background = active ? &session->button_pressed
                                             : &session->button_normal;

        war_bitmap_draw(renderer, background, rect.x, rect.y, session->palette,
                        HUD_SCALE);
        drawn = 1;
    }
    if (button->kind == WAR_COMMAND_DEMOLISH) {
        draw_demolish_bomb_icon(renderer, rect.x + 2 * HUD_SCALE,
                                rect.y + 2 * HUD_SCALE, active);
        drawn = 1;
    } else if (button->kind == WAR_COMMAND_FORM_MENU ||
               button->kind == WAR_COMMAND_FORMATION) {
        draw_formation_button_icon(renderer, session, rect.x + 2 * HUD_SCALE,
                                   rect.y + 2 * HUD_SCALE, button->kind,
                                   button->arg, active);
        drawn = 1;
    } else if (session->command_icons.frame_count > button->icon) {
        war_grp_draw(renderer, &session->command_icons, button->icon,
                     rect.x + 2 * HUD_SCALE,
                     rect.y + (active ? 3 : 2) * HUD_SCALE, session->palette, 0,
                     HUD_SCALE);
        drawn = 1;
    }
    if (!drawn) {
        draw_button(renderer, &rect, label, active);
    }
}

static const char *trained_unit_name(uint8_t train_type, int gameplay_new)
{
    static char exp_train_buf[48];

    if (gameplay_new == WAR_GAMEPLAY_NEW_EXPERIENCE &&
        war_exp_is_eligible_type(train_type)) {
        war_exp_format_unit_name(train_type, 0, 0, exp_train_buf,
                                 sizeof(exp_train_buf));
        if (exp_train_buf[0]) {
            return exp_train_buf;
        }
    }
    switch (train_type) {
    case 0:
        return war_loc_get("hud.train_unit.footman", "footman");
    case 1:
        return war_loc_get("hud.train_unit.grunt", "grunt");
    case 2:
        return war_loc_get("hud.train_unit.peasant", "peasant");
    case 3:
        return war_loc_get("hud.train_unit.peon", "peon");
    case 4:
    case 5:
        return war_loc_get("hud.train_unit.catapult", "catapult");
    case 6:
        return war_loc_get("hud.train_unit.knight", "knight");
    case 7:
        return war_loc_get("hud.train_unit.raider", "raider");
    case 8:
        return war_loc_get("hud.train_unit.archer", "archer");
    case 9:
        return war_loc_get("hud.train_unit.spearman", "spearman");
    case 0x0a:
        return war_loc_get("hud.train_unit.conjurer", "conjurer");
    case 0x0b:
        return war_loc_get("hud.train_unit.warlock", "warlock");
    case 0x0c:
        return war_loc_get("hud.train_unit.cleric", "cleric");
    case 0x0d:
        return war_loc_get("hud.train_unit.necrolyte", "necrolyte");
    default:
        return war_loc_get("hud.train_unit.unit", "unit");
    }
}

int war_gameplay_hud_status_text(const WarGameplay *gameplay, char *out,
                                 size_t size, int *show_costs,
                                 uint32_t *gold_cost, uint32_t *lumber_cost)
{
    const WarSession *session;
    const WarCommandCard *card;

    if (show_costs) {
        *show_costs = 0;
    }
    if (gold_cost) {
        *gold_cost = 0;
    }
    if (lumber_cost) {
        *lumber_cost = 0;
    }
    if (out && size > 0) {
        out[0] = '\0';
    }
    if (!gameplay || !gameplay->session || !out || size == 0) {
        return 0;
    }
    session = gameplay->session;
    if (gameplay->status_notice[0] &&
        SDL_GetTicks() < gameplay->status_notice_until_ms) {
        int hover_slot =
            war_command_slot_at(gameplay->mouse_x, gameplay->mouse_y);

        if (gameplay->status_notice_slot < 0 ||
            hover_slot < 0 ||
            hover_slot == gameplay->status_notice_slot) {
            snprintf(out, size, "%s", gameplay->status_notice);
            return 1;
        }
    }
    if (gameplay->menu_info_hover) {
        snprintf(out, size, "%s",
                 war_loc_get("hud.status.menu_hint", "menu (@1F10@2)"));
        return 1;
    }
    card = war_gameplay_active_card(gameplay);
    if (card) {
        int hover_slot =
            war_command_slot_at(gameplay->mouse_x, gameplay->mouse_y);
        const WarSimUnit *selected_unit =
            session->sim.selected_count > 0
                ? &session->sim.units[session->sim.selected[0]]
                : NULL;

        if (hover_slot >= 0 && hover_slot < card->count &&
            war_command_button_available(&session->sim, selected_unit,
                                         gameplay->command_menu,
                                         &card->buttons[hover_slot])) {
            const WarCommandButton *btn = &card->buttons[hover_slot];
            const char *help;

            if (gameplay->gameplay_new == WAR_GAMEPLAY_NEW_EXPERIENCE &&
                selected_unit) {
                int ac_hover = war_gameplay_hud_exp_autocast_slot_at(
                    gameplay, gameplay->mouse_x, gameplay->mouse_y);

                if (ac_hover >= 0 && ac_hover == hover_slot &&
                    btn->kind == WAR_COMMAND_EXP_ABILITY) {
                    int ab_slot = (int)btn->arg;
                    WarExpAbilityId ab = war_exp_ability_for_unit(
                        selected_unit->type, selected_unit->exp_spec,
                        selected_unit->exp_is_skeleton, ab_slot);
                    const WarExpAbilityDef *def = war_exp_ability_def(ab);
                    int ac_on =
                        (selected_unit->exp_autocast & (1u << ab_slot)) != 0;

                    if (def) {
                        snprintf(out, size, "AUTO-CAST %s: %s (CLICK [A])",
                                 def->name, ac_on ? "ON" : "OFF");
                    } else {
                        snprintf(out, size, "AUTO-CAST SLOT %d: %s",
                                 ab_slot + 1, ac_on ? "ON" : "OFF");
                    }
                    return 1;
                }
                if (btn->kind == WAR_COMMAND_EXP_ABILITY) {
                    int ab_slot = (int)btn->arg;
                    WarExpAbilityId ab = war_exp_ability_for_unit(
                        selected_unit->type, selected_unit->exp_spec,
                        selected_unit->exp_is_skeleton, ab_slot);
                    const WarExpAbilityDef *def = war_exp_ability_def(ab);
                    WarExpClass cls = war_exp_class_for_type(selected_unit->type);
                    int need_spec =
                        (ab_slot > 0 && war_exp_class_has_spec_choice(cls) &&
                         selected_unit->exp_spec == 0);
                    int locked_rank =
                        (def && selected_unit->exp_rank < def->rank_req);
                    int spear_done = 0;
                    int aoe_busy =
                        (def && def->aoe_limit_id &&
                         war_sim_has_active_aoe(&session->sim,
                                                selected_unit->owner,
                                                def->aoe_limit_id));
                    int ac_on =
                        (selected_unit->exp_autocast & (1u << ab_slot)) != 0;

                    if (def) {
                        war_exp_format_ability_tooltip(
                            def, selected_unit->exp_arcane_stacks, ac_on,
                            locked_rank, need_spec, aoe_busy, spear_done, out,
                            size);
                        return 1;
                    }
                    snprintf(out, size, "CHOOSE SPEC FIRST ([G])");
                    return 1;
                }
                if (btn->kind == WAR_COMMAND_EXP_SKILLS_MENU) {
                    snprintf(out, size, "CASTS / ABILITIES [@1Q@2] (1/2/3)");
                    return 1;
                }
                if (btn->kind == WAR_COMMAND_EXP_AUTOCAST) {
                    int ab_slot = (int)btn->arg;
                    WarExpAbilityId ab = war_exp_ability_for_unit(
                        selected_unit->type, selected_unit->exp_spec,
                        selected_unit->exp_is_skeleton, ab_slot);
                    const WarExpAbilityDef *def = war_exp_ability_def(ab);
                    int ac_on =
                        (selected_unit->exp_autocast & (1u << ab_slot)) != 0;

                    if (def) {
                        snprintf(out, size, "AUTO-CAST %s: %s (CLICK)",
                                 def->name, ac_on ? "ON" : "OFF");
                    } else {
                        snprintf(out, size, "AUTO-CAST SLOT %d: %s",
                                 ab_slot + 1, ac_on ? "ON" : "OFF");
                    }
                    return 1;
                }
                if (btn->kind == WAR_COMMAND_EXP_SPEC) {
                    WarExpClass cls =
                        war_exp_class_for_type(selected_unit->type);

                    if (war_exp_class_has_spec_choice(cls) &&
                        selected_unit->exp_spec == 0) {
                        snprintf(out, size, "CHOOSE SPECIALIZATION [@1G@2]");
                    } else {
                        snprintf(out, size,
                                 "SPEC: %s / RESET 200G [@1G@2]",
                                 war_exp_spec_name(cls,
                                                   selected_unit->exp_spec));
                    }
                    return 1;
                }
                if (btn->kind == WAR_COMMAND_EXP_SPEC_PICK) {
                    WarExpClass cls =
                        war_exp_class_for_type(selected_unit->type);

                    war_exp_format_spec_tooltip(cls, btn->arg, btn->key, out,
                                                size);
                    return 1;
                }
                if (btn->kind == WAR_COMMAND_EXP_RESET) {
                    snprintf(out, size, "RESET SPEC & ALL XP (200 GOLD)");
                    return 1;
                }
            }
            help = war_command_button_help_text_ex(
                btn, session->player_race ? 1 : 0, gameplay->gameplay_new);

            if (btn->kind == WAR_COMMAND_BUILD &&
                (btn->arg == 0x28 || btn->arg == 0x29) &&
                gameplay->gameplay_new) {
                help = war_loc_get("cmd.help.build.town_hall_new",
                                   "build town @1h@2all");
            }
            if (help && help[0]) {
                snprintf(out, size, "%s", help);
                if (btn->kind == WAR_COMMAND_TRAIN && btn->arg < 0x20) {
                    if (show_costs) {
                        *show_costs = 1;
                    }
                    if (gold_cost) {
                        *gold_cost = war_sim_gold_cost(btn->arg);
                    }
                    if (lumber_cost) {
                        *lumber_cost = war_sim_lumber_cost(btn->arg);
                    }
                } else if ((btn->kind == WAR_COMMAND_BUILD &&
                            btn->arg >= 0x20 && btn->arg <= 0x31) ||
                           btn->kind == WAR_COMMAND_ROAD ||
                           btn->kind == WAR_COMMAND_WALL) {
                    if (show_costs) {
                        *show_costs = 1;
                    }
                    if (gold_cost) {
                        *gold_cost = war_sim_gold_cost(btn->arg);
                    }
                    if (lumber_cost) {
                        *lumber_cost = war_sim_lumber_cost(btn->arg);
                    }
                } else if (btn->kind == WAR_COMMAND_RESEARCH && selected_unit) {
                    if (show_costs) {
                        *show_costs = 1;
                    }
                    if (gold_cost) {
                        *gold_cost = war_sim_research_gold_cost(
                            &session->sim, selected_unit->owner, btn->arg);
                    }
                    if (lumber_cost) {
                        *lumber_cost = 0;
                    }
                } else if (btn->kind == WAR_COMMAND_SPELL && selected_unit &&
                           selected_unit->mana <
                               war_sim_spell_mana_cost(btn->arg)) {
                    snprintf(out, size,
                             war_loc_get("hud.status.not_enough_mana_fmt",
                                         "not enough mana (%u)"),
                             (unsigned)war_sim_spell_mana_cost(btn->arg));
                }
                return 1;
            }
        }
    }
    if (war_gameplay_hud_exp_spec_hit(gameplay, gameplay->mouse_x,
                                      gameplay->mouse_y)) {
        const WarSimUnit *su =
            session->sim.selected_count > 0
                ? &session->sim.units[session->sim.selected[0]]
                : NULL;

        if (su && su->exp_spec == 0 &&
            war_exp_class_has_spec_choice(war_exp_class_for_type(su->type))) {
            snprintf(out, size, "CHOOSE SPECIALIZATION ([G])");
        } else {
            snprintf(out, size, "SPEC / RESET 200 GOLD ([G])");
        }
        return 1;
    }
    if (war_gameplay_hud_global_prod_hit(gameplay, gameplay->mouse_x,
                                         gameplay->mouse_y, NULL, NULL, NULL,
                                         NULL)) {
        snprintf(out, size, "%s",
                 war_loc_get("hud.status.global_cancel",
                             "click to cancel production"));
        return 1;
    }
    if (war_gameplay_hud_idle_worker_hit(gameplay, gameplay->mouse_x,
                                         gameplay->mouse_y)) {
        int cnt = war_gameplay_hud_idle_worker_count(gameplay, NULL, 0);

        snprintf(out, size,
                 war_loc_get("hud.status.idle_workers_fmt",
                             "idle workers: %d (click or TAB)"),
                 cnt);
        return 1;
    }
    if (gameplay->controls.line_drag_active &&
        (gameplay->controls.target_kind == WAR_COMMAND_ROAD ||
         gameplay->controls.target_kind == WAR_COMMAND_WALL)) {
        int is_wall = gameplay->controls.target_kind == WAR_COMMAND_WALL;
        uint8_t btype = is_wall ? WAR_SIM_WALL_TYPE : WAR_SIM_ROAD_TYPE;
        int16_t lx[128];
        int16_t ly[128];
        int ntiles = war_sim_road_line_tiles(
            gameplay->controls.line_start_x, gameplay->controls.line_start_y,
            gameplay->controls.line_end_x, gameplay->controls.line_end_y,
            lx, ly);
        int valid_n = 0;
        int k;

        for (k = 0; k < ntiles; k++) {
            int already_built =
                session->terrain_ready &&
                (is_wall
                     ? ((session->terrain.flags[ly[k] * WAR_MAP_SIZE + lx[k]] &
                         0x000cu) == 0x000cu)
                     : ((session->terrain.flags[ly[k] * WAR_MAP_SIZE + lx[k]] &
                         0x0003u) != 0));

            if (!already_built &&
                war_controls_build_placement_valid(
                    &gameplay->controls, session, btype, lx[k], ly[k])) {
                valid_n++;
            }
        }
        {
            const char *fmt =
                is_wall
                    ? war_loc_get("hud.status.wall_line_fmt", "build wall x%d")
                    : war_loc_get("hud.status.road_line_fmt",
                                  "build road x%d (+15%% spd)");
            size_t pos = 0;

            while (*fmt && pos + 1 < size) {
                if (fmt[0] == '%' && fmt[1] == 'd') {
                    int n = snprintf(out + pos, size - pos, "%d", valid_n);

                    if (n > 0) {
                        pos += (size_t)n < (size - 1 - pos)
                                   ? (size_t)n
                                   : (size - 1 - pos);
                    }
                    fmt += 2;
                } else if (fmt[0] == '%' && fmt[1] == '%') {
                    out[pos++] = '%';
                    fmt += 2;
                } else {
                    out[pos++] = *fmt++;
                }
            }
            out[pos] = '\0';
        }
        if (show_costs) {
            *show_costs = valid_n > 0 ? 1 : 0;
        }
        if (gold_cost) {
            *gold_cost = (uint32_t)valid_n * war_sim_gold_cost(btype);
        }
        if (lumber_cost) {
            *lumber_cost = 0;
        }
        return 1;
    }
    if (war_controls_target_active(&gameplay->controls)) {
        if (gameplay->controls.target_kind == WAR_COMMAND_ROAD) {
            snprintf(out, size, "%s",
                     war_loc_get("hud.status.select_road",
                                 "build road (+15% speed)"));
            return 1;
        }
        if (gameplay->controls.target_kind == WAR_COMMAND_DEMOLISH) {
            snprintf(out, size, "%s",
                     war_loc_get("hud.status.select_demolish",
                                 "Select structure, road or wall to demolish"));
            return 1;
        }
        snprintf(out, size, "%s",
                 war_loc_get("hud.status.select_target", "Select target"));
        return 1;
    }
    {
        uint32_t now = SDL_GetTicks();
        uint32_t best_age = 2200u;
        int best_i = -1;
        int pi;

        for (pi = 0; pi < WAR_GAMEPLAY_MAX_PINGS; pi++) {
            if (gameplay->pings[pi].active) {
                uint32_t age = now - gameplay->pings[pi].start_ms;

                if (age < best_age) {
                    best_age = age;
                    best_i = pi;
                }
            }
        }
        if (best_i >= 0) {
            uint8_t s = gameplay->pings[best_i].seat;
            const char *pname =
                (s < 4 && session->player_names[s][0])
                    ? session->player_names[s]
                    : (s == 1 ? "P2" : "P1");

            snprintf(out, size, war_loc_get("hud.status.ping_fmt", "ping: %s"),
                     pname);
            return 1;
        }
    }
    if (session->sim.selected_count == 1) {
        const WarSimUnit *unit = &session->sim.units[session->sim.selected[0]];

        if (war_gameplay_is_friendly(session, unit)) {
            if ((unit->type == WAR_SIM_WORKER_TYPE ||
                 unit->type == WAR_SIM_WORKER_TYPE_ALT) &&
                unit->carry > 0) {
                snprintf(out, size, "%s",
                         unit->carry_kind == WAR_HARVEST_LUMBER
                             ? war_loc_get("hud.status.carrying_lumber",
                                           "carrying lumber")
                             : war_loc_get("hud.status.carrying_gold",
                                           "carrying gold"));
                return 1;
            }
            if (war_sim_is_building(unit) && unit->under_construction) {
                snprintf(out, size, "%s",
                         war_loc_get("hud.status.under_construction",
                                     "under construction"));
                return 1;
            }
            if (war_sim_is_building(unit) && unit->train_queued) {
                const char *trained =
                    trained_unit_name(unit->train_type, gameplay->gameplay_new);

                snprintf(out, size,
                         war_loc_get("hud.status.training_fmt",
                                     "training a %s"),
                         trained);
                return 1;
            }
            if (war_sim_is_building(unit) && unit->research_queued) {
                snprintf(out, size, "%s",
                         war_loc_get("hud.status.researching_upgrade",
                                     "researching upgrade"));
                return 1;
            }
            {
                int max_hp = war_sim_unit_max_hp(unit->type);

                if (unit->hp < max_hp) {
                    snprintf(out, size,
                             war_loc_get("hud.status.repair_cost_fmt",
                                         "full repairs will cost %d gold & lumber"),
                             (int)((max_hp - unit->hp) / 8 + 1));
                    return 1;
                }
            }
        }
    }
    if ((session->mission.objectives & WAR_OBJECTIVE_ESCAPE) != 0 &&
        session->mission.result == WAR_MISSION_NONE &&
        session->terrain_ready) {
        int rescued_hero = 0;
        int hero_on_exit = 0;
        int enemies_left = 0;
        int i;

        for (i = 0; i < session->sim.count; i++) {
            const WarSimUnit *u = &session->sim.units[i];

            if (!u->active || u->type == WAR_SIM_GOLD_MINE_TYPE ||
                u->type == WAR_SIM_CORPSE_TYPE || u->owner >= 4) {
                continue;
            }
            if (war_sim_are_allies(&session->sim, u->owner,
                                   session->mission.local_owner)) {
                if (u->type == 0x0fu || u->type == 0x12u) {
                    rescued_hero = 1;
                    if (u->tx >= 0 && u->tx < WAR_MAP_SIZE && u->ty >= 0 &&
                        u->ty < WAR_MAP_SIZE &&
                        (session->terrain.flags[u->ty * WAR_MAP_SIZE + u->tx] &
                         0x0020u) != 0) {
                        hero_on_exit = 1;
                    }
                }
            } else {
                enemies_left = 1;
            }
        }
        if (rescued_hero && !hero_on_exit) {
            if ((session->mission.objectives &
                 (WAR_OBJECTIVE_ELIMINATION | WAR_OBJECTIVE_DESTROY_ENEMY)) !=
                    0 &&
                !enemies_left) {
                snprintf(out, size, "%s",
                         "ALL ENEMIES DEFEATED - BRING HERO TO EXIT");
                return 1;
            }
            snprintf(out, size, "%s", "HERO RESCUED - BRING HERO TO EXIT");
            return 1;
        }
    }
    return 0;
}

static void draw_bottom_status_bar(SDL_Renderer *renderer,
                                   const WarGameplay *gameplay)
{
    const WarSession *session;
    const WarHud *hud;
    char status_text[128];
    int show_costs = 0;
    uint32_t gold_cost = 0;
    uint32_t lumber_cost = 0;

    if (!gameplay || !gameplay->session) {
        return;
    }
    session = gameplay->session;
    hud = &session->hud;
    if (!war_gameplay_hud_status_text(gameplay, status_text,
                                      sizeof(status_text), &show_costs,
                                      &gold_cost, &lumber_cost)) {
        return;
    }
    if (show_costs) {
        int max_w = (WAR_HUD_COST_LUMBER_ICON_X - WAR_HUD_STATUS_TEXT_X - 4) *
                    HUD_SCALE;
        int w1x = war_font_score_text_width(status_text, 1);
        int pct = HUD_SCALE * 100;

        if (w1x > 0 && w1x * pct / 100 > max_w) {
            pct = max_w * 100 / w1x;
            if (pct < 110) {
                pct = 110;
            }
        }
        war_draw_score_text_ui_percent(
            renderer, status_text,
            (WAR_HUD_MESSAGE_X + WAR_HUD_STATUS_TEXT_X) * HUD_SCALE,
            (WAR_HUD_MESSAGE_Y + WAR_HUD_STATUS_TEXT_Y) * HUD_SCALE, pct,
            session->palette, 0);
    } else {
        int max_w = war_session_view_w(session) - 16;
        int w1x = war_font_score_text_width(status_text, 1);
        int pct = HUD_SCALE * 100;

        if (max_w < 200) {
            max_w = 200;
        }
        if (w1x > 0 && w1x * pct / 100 > max_w) {
            pct = max_w * 100 / w1x;
            if (pct < 105) {
                pct = 105;
            }
        }
        war_draw_score_text_ui_percent(
            renderer, status_text,
            (WAR_HUD_MESSAGE_X + WAR_HUD_STATUS_TEXT_X) * HUD_SCALE,
            (WAR_HUD_MESSAGE_Y + WAR_HUD_STATUS_TEXT_Y) * HUD_SCALE, pct,
            session->palette, 0);
    }
    if (show_costs) {
        char cost_buf[16];

        if (hud->cost_lumber_icon.data) {
            war_bitmap_draw(
                renderer, &hud->cost_lumber_icon,
                (WAR_HUD_MESSAGE_X + WAR_HUD_COST_LUMBER_ICON_X) * HUD_SCALE,
                (WAR_HUD_MESSAGE_Y + WAR_HUD_COST_LUMBER_ICON_Y) * HUD_SCALE,
                session->palette, HUD_SCALE);
        }
        snprintf(cost_buf, sizeof(cost_buf), "%u", lumber_cost);
        war_draw_score_text_ui(
            renderer, cost_buf,
            (WAR_HUD_MESSAGE_X + WAR_HUD_COST_LUMBER_TEXT_X) * HUD_SCALE,
            (WAR_HUD_MESSAGE_Y + WAR_HUD_STATUS_TEXT_Y) * HUD_SCALE, HUD_SCALE,
            session->palette, 0);
        if (hud->cost_gold_icon.data) {
            war_bitmap_draw(
                renderer, &hud->cost_gold_icon,
                (WAR_HUD_MESSAGE_X + WAR_HUD_COST_GOLD_ICON_X) * HUD_SCALE,
                (WAR_HUD_MESSAGE_Y + WAR_HUD_COST_GOLD_ICON_Y) * HUD_SCALE,
                session->palette, HUD_SCALE);
        }
        snprintf(cost_buf, sizeof(cost_buf), "%u", gold_cost);
        war_draw_score_text_ui(
            renderer, cost_buf,
            (WAR_HUD_MESSAGE_X + WAR_HUD_COST_GOLD_TEXT_X) * HUD_SCALE,
            (WAR_HUD_MESSAGE_Y + WAR_HUD_STATUS_TEXT_Y) * HUD_SCALE, HUD_SCALE,
            session->palette, 0);
    }
}

static const char *unit_faction_name(const WarSession *session,
                                     const WarSimUnit *unit)
{
    const char *human = war_loc_get("hud.faction.human", "HUMAN");
    const char *orc = war_loc_get("hud.faction.orc", "ORC");
    const char *monster = war_loc_get("hud.faction.monster", "MONSTER");
    const char *neutral = war_loc_get("hud.info.neutral", "NEUTRAL");

    if (!unit) {
        return neutral;
    }
    if (unit->owner == 4 || unit->type == WAR_SIM_GOLD_MINE_TYPE ||
        unit->type == WAR_SIM_CORPSE_TYPE) {
        return neutral;
    }
    if (unit->type < 0x0eu) {
        return (unit->type & 1u) ? orc : human;
    }
    if (unit->type >= 0x0eu && unit->type <= 0x10u) {
        return human;
    }
    if (unit->type == 0x11u || unit->type == 0x12u) {
        return orc;
    }
    if (unit->type == 0x18u) {
        return human;
    }
    if (unit->type == 0x19u || unit->type == 0x1au) {
        return orc;
    }
    if (unit->type >= 0x13u && unit->type <= 0x1fu) {
        return monster;
    }
    if (unit->type >= 0x20u && unit->type <= 0x31u) {
        return (unit->type & 1u) ? orc : human;
    }
    if (session) {
        if (session->sim.lan_mode && unit->owner < 4 &&
            session->lan_active[unit->owner]) {
            return session->lan_races[unit->owner] ? orc : human;
        }
        if (unit->owner == 0) {
            return session->player_race ? orc : human;
        }
        return session->enemy_race ? orc : human;
    }
    return neutral;
}

int war_gameplay_hud_unit_info(const WarSession *session,
                               const WarSimUnit *unit,
                               WarUnitHudInfo *out)
{
    int controllable;
    int is_ai;
    const char *faction;

    if (!out) {
        return 0;
    }
    memset(out, 0, sizeof(*out));
    if (!session || !unit || !unit->active) {
        return 0;
    }
    if (unit->type == WAR_SIM_GOLD_MINE_TYPE) {
        return 1;
    }
    if (unit->type == WAR_SIM_CORPSE_TYPE) {
        out->show_info_panel = 1;
        snprintf(out->owner_line, sizeof(out->owner_line), "%s",
                 war_loc_get("hud.info.neutral", "NEUTRAL"));
        snprintf(out->faction_line, sizeof(out->faction_line), "%s",
                 war_loc_get("hud.info.corpse", "CORPSE"));
        return 1;
    }

    controllable = war_gameplay_is_controllable(session, unit);
    is_ai = (unit->owner < 4 && session->sim.ai_enabled &&
             (session->sim.ai_player_mask & (1u << unit->owner)) != 0);
    faction = unit_faction_name(session, unit);

    if (session->sim.lan_mode) {
        uint8_t viewer = session->fog_owner;
        int ally = war_sim_are_allies(&session->sim, viewer, unit->owner);
        static const char *const short_tags[4] = {"P1", "P2", "AI1", "AI2"};
        static const char *const full_tags[4] = {"P1", "P2", "AI 1", "AI 2"};
        const char *tag_name =
            (unit->owner < 4 && session->player_names[unit->owner][0])
                ? session->player_names[unit->owner]
                : (unit->owner < 4 ? short_tags[unit->owner] : "NEUT");
        const char *full_name =
            (unit->owner < 4 && session->player_names[unit->owner][0])
                ? session->player_names[unit->owner]
                : (unit->owner < 4 ? full_tags[unit->owner] : "NEUTRAL");

        out->show_player_badge = 1;
        if (unit->owner < 4) {
            snprintf(out->badge_top, sizeof(out->badge_top), "%s T%u",
                     tag_name,
                     (unsigned)session->sim.team[unit->owner] + 1u);
            if (unit->owner == viewer) {
                snprintf(out->badge_sub, sizeof(out->badge_sub), "%s",
                         war_loc_get("hud.badge.you", "YOU"));
                out->badge_highlight = 1;
            } else if (ally) {
                snprintf(out->badge_sub, sizeof(out->badge_sub), "%s",
                         war_loc_get("hud.badge.ally", "ALLY"));
                out->badge_highlight = 1;
            } else {
                snprintf(out->badge_sub, sizeof(out->badge_sub), "%s",
                         war_loc_get("hud.badge.enemy", "ENEMY"));
                out->badge_highlight = 0;
            }
        } else {
            snprintf(out->badge_top, sizeof(out->badge_top), "%s",
                     war_loc_get("hud.badge.neut", "NEUT"));
        }

        if (!controllable) {
            out->show_info_panel = 1;
            snprintf(out->faction_line, sizeof(out->faction_line),
                     war_loc_get("hud.info.race_fmt", "RACE: %s"), faction);
            if (unit->owner < 4) {
                snprintf(out->owner_line, sizeof(out->owner_line), "%s (%s)",
                         full_name,
                         ally ? war_loc_get("hud.badge.ally", "ALLY")
                              : war_loc_get("hud.badge.enemy", "ENEMY"));
                if (is_ai) {
                    snprintf(out->detail_line, sizeof(out->detail_line),
                             war_loc_get("hud.info.ai_fmt", "AI: %s"),
                             war_ai_difficulty_name(
                                 war_sim_ai_difficulty(&session->sim,
                                                       unit->owner)));
                } else if ((session->sim.ai_player_mask &
                            (1u << unit->owner)) != 0) {
                    snprintf(out->detail_line, sizeof(out->detail_line), "%s",
                             war_loc_get("hud.info.ai_off", "AI: OFF"));
                } else {
                    snprintf(out->detail_line, sizeof(out->detail_line), "%s",
                             war_loc_get("hud.info.human_player",
                                         "HUMAN PLAYER"));
                }
                snprintf(out->extra_line, sizeof(out->extra_line),
                         war_loc_get("hud.info.team_fmt", "TEAM %u"),
                         (unsigned)session->sim.team[unit->owner] + 1u);
            } else {
                snprintf(out->owner_line, sizeof(out->owner_line), "%s",
                         war_loc_get("hud.info.neutral", "NEUTRAL"));
            }
        }
    } else if (session->sim.coop_mode) {
        out->show_player_badge = 1;
        if (unit->owner == 0) {
            const char *n0 = session->player_names[0][0]
                                 ? session->player_names[0]
                                 : "P1";
            const char *n1 = session->player_names[1][0]
                                 ? session->player_names[1]
                                 : "P2";

            snprintf(out->badge_top, sizeof(out->badge_top), "CO-OP");
            snprintf(out->badge_sub, sizeof(out->badge_sub), "%.7s+%.7s", n0,
                     n1);
            out->badge_highlight = 1;
        } else if (unit->owner == 4) {
            snprintf(out->badge_top, sizeof(out->badge_top), "%s",
                     war_loc_get("hud.badge.neut", "NEUT"));
        } else {
            snprintf(out->badge_top, sizeof(out->badge_top), "%s",
                     is_ai ? war_loc_get("hud.badge.ai", "AI") : "CPU");
            snprintf(out->badge_sub, sizeof(out->badge_sub), "%s",
                     war_loc_get("hud.badge.enemy", "ENEMY"));
            out->badge_highlight = 0;
        }

        if (!controllable) {
            out->show_info_panel = 1;
            snprintf(out->faction_line, sizeof(out->faction_line),
                     war_loc_get("hud.info.race_fmt", "RACE: %s"), faction);
            if (unit->owner == 4) {
                snprintf(out->owner_line, sizeof(out->owner_line), "%s",
                         war_loc_get("hud.info.neutral", "NEUTRAL"));
            } else {
                snprintf(out->owner_line, sizeof(out->owner_line), "%s",
                         is_ai ? war_loc_get("hud.info.enemy_ai", "ENEMY (AI)")
                               : war_loc_get("hud.info.enemy", "ENEMY"));
                if (is_ai) {
                    snprintf(out->detail_line, sizeof(out->detail_line),
                             war_loc_get("hud.info.ai_fmt", "AI: %s"),
                             war_ai_difficulty_name(session->sim.ai_difficulty));
                } else {
                    snprintf(out->detail_line, sizeof(out->detail_line), "%s",
                             war_loc_get("hud.info.ai_off", "AI: OFF"));
                }
            }
        }
    } else if (session->custom_game) {
        out->show_player_badge = 1;
        if (unit->owner == 0) {
            snprintf(out->badge_top, sizeof(out->badge_top), "%s",
                     session->player_names[0][0] ? session->player_names[0]
                                                 : "P1");
            snprintf(out->badge_sub, sizeof(out->badge_sub), "%s",
                     war_loc_get("hud.badge.you", "YOU"));
            out->badge_highlight = 1;
        } else if (unit->owner == 4) {
            snprintf(out->badge_top, sizeof(out->badge_top), "%s",
                     war_loc_get("hud.badge.neut", "NEUT"));
        } else {
            snprintf(out->badge_top, sizeof(out->badge_top), "%s",
                     is_ai ? war_loc_get("hud.badge.ai", "AI") : "CPU");
            snprintf(out->badge_sub, sizeof(out->badge_sub), "%s",
                     war_loc_get("hud.badge.enemy", "ENEMY"));
            out->badge_highlight = 0;
        }

        if (!controllable) {
            out->show_info_panel = 1;
            snprintf(out->faction_line, sizeof(out->faction_line),
                     war_loc_get("hud.info.race_fmt", "RACE: %s"), faction);
            if (unit->owner == 4) {
                snprintf(out->owner_line, sizeof(out->owner_line), "%s",
                         war_loc_get("hud.info.neutral", "NEUTRAL"));
            } else if (unit->owner == 1) {
                snprintf(out->owner_line, sizeof(out->owner_line), "%s",
                         is_ai ? war_loc_get("hud.info.p2_ai", "P2 (AI)")
                               : war_loc_get("hud.info.p2_cpu", "P2 (CPU)"));
                if (is_ai) {
                    snprintf(out->detail_line, sizeof(out->detail_line),
                             war_loc_get("hud.info.ai_fmt", "AI: %s"),
                             war_ai_difficulty_name(session->sim.ai_difficulty));
                } else {
                    snprintf(out->detail_line, sizeof(out->detail_line), "%s",
                             war_loc_get("hud.info.ai_off", "AI: OFF"));
                }
            } else {
                snprintf(out->owner_line, sizeof(out->owner_line), "%s",
                         is_ai ? war_loc_get("hud.info.enemy_ai", "ENEMY (AI)")
                               : war_loc_get("hud.info.enemy", "ENEMY"));
                if (is_ai) {
                    snprintf(out->detail_line, sizeof(out->detail_line),
                             war_loc_get("hud.info.ai_fmt", "AI: %s"),
                             war_ai_difficulty_name(session->sim.ai_difficulty));
                } else {
                    snprintf(out->detail_line, sizeof(out->detail_line), "%s",
                             war_loc_get("hud.info.ai_off", "AI: OFF"));
                }
            }
        }
    } else if (!controllable) {
        out->show_info_panel = 1;
        snprintf(out->faction_line, sizeof(out->faction_line),
                 war_loc_get("hud.info.race_fmt", "RACE: %s"), faction);
        if (unit->owner == 4) {
            snprintf(out->owner_line, sizeof(out->owner_line), "%s",
                     war_loc_get("hud.info.neutral", "NEUTRAL"));
        } else {
            snprintf(out->owner_line, sizeof(out->owner_line), "%s",
                     war_loc_get("hud.info.enemy", "ENEMY"));
            if (is_ai) {
                snprintf(out->detail_line, sizeof(out->detail_line),
                         war_loc_get("hud.info.ai_fmt", "AI: %s"),
                         war_ai_difficulty_name(session->sim.ai_difficulty));
            } else {
                snprintf(out->detail_line, sizeof(out->detail_line), "%s",
                         war_loc_get("hud.info.ai_off", "AI: OFF"));
            }
        }
    }
    return 1;
}

static void draw_score_text_fit(SDL_Renderer *renderer, const char *text,
                                int x, int y, int max_w, int base_percent,
                                const uint8_t *palette, int focus)
{
    int w1x;
    int percent;

    if (!renderer || !text || !text[0]) {
        return;
    }
    w1x = war_font_score_text_width(text, 1);
    percent = base_percent;
    if (w1x > 0 && max_w > 0 && w1x * percent / 100 > max_w) {
        percent = max_w * 100 / w1x;
        if (percent < 100) {
            percent = 100;
        }
    }
    war_draw_score_text_ui_percent(renderer, text, x, y, percent, palette,
                                   focus);
}

static void draw_group_badge(SDL_Renderer *renderer, const uint8_t *palette,
                             int x, int y, int grp)
{
    char buf[4];
    SDL_Rect bg = {x, y, 14, 14};

    if (grp < 1 || grp > 4) {
        return;
    }
    SDL_SetRenderDrawColor(renderer, 16, 12, 8, 255);
    SDL_RenderFillRect(renderer, &bg);
    SDL_SetRenderDrawColor(renderer, 224, 192, 88, 255);
    SDL_RenderDrawRect(renderer, &bg);
    snprintf(buf, sizeof(buf), "%d", grp);
    war_draw_score_text_ui(renderer, buf, x + 2, y + 1, HUD_SCALE, palette, 1);
}

static void group_grid_layout(int slots, int *cols, int *rows, int *cell_w,
                              int *cell_h, int *x0, int *y0)
{
    int c = 2;
    int r = 2;

    if (slots <= 4) {
        c = 2;
        r = 2;
    } else if (slots <= 6) {
        c = 3;
        r = 2;
    } else if (slots <= 9) {
        c = 3;
        r = 3;
    } else if (slots <= 12) {
        c = 4;
        r = 3;
    } else if (slots <= 16) {
        c = 4;
        r = 4;
    } else if (slots <= 20) {
        c = 5;
        r = 4;
    } else if (slots <= 25) {
        c = 5;
        r = 5;
    } else if (slots <= 35) {
        c = 7;
        r = 5;
    } else {
        c = 8;
        r = 5;
    }
    if (cols) {
        *cols = c;
    }
    if (rows) {
        *rows = r;
    }
    if (x0) {
        *x0 = STATUS_X + 6;
    }
    if (y0) {
        *y0 = STATUS_Y + 4;
    }
    if (cell_w) {
        *cell_w = 132 / c;
    }
    if (cell_h) {
        *cell_h = 80 / r;
    }
}

static void draw_status(SDL_Renderer *renderer, const WarGameplay *gameplay)
{
    const WarSession *session;
    const WarCommandCard *card;
    const WarSimUnit *unit;
    const WarHud *hud;
    SDL_Rect clip;
    char name[32];
    Uint8 r;
    Uint8 g;
    Uint8 b;
    int hp;
    int max_hp;
    int value;
    int bar_w;
    int bar_x;
    int bar_y;

    WarUnitHudInfo unit_info;
    int has_unit_info = 0;

    if (!gameplay || !gameplay->session) {
        return;
    }
    session = gameplay->session;
    hud = &session->hud;
    card = war_gameplay_active_card(gameplay);
    memset(&unit_info, 0, sizeof(unit_info));
    clip.x = STATUS_X;
    clip.y = STATUS_Y;
    clip.w = STATUS_W;
    clip.h = STATUS_H;
    SDL_RenderSetClipRect(renderer, &clip);
    war_bitmap_draw(renderer,
                    gameplay->menu_info_hover ? &hud->info_pressed
                                              : &hud->info_normal,
                    3 * HUD_SCALE, 188 * HUD_SCALE, session->palette,
                    HUD_SCALE);
    if (session->sim.selected_count == 0) {
        SDL_RenderSetClipRect(renderer, NULL);
        draw_bottom_status_bar(renderer, gameplay);
        return;
    }
    unit = &session->sim.units[session->sim.selected[0]];
    if (session->sim.selected_count == 1) {
        has_unit_info = war_gameplay_hud_unit_info(session, unit, &unit_info);
        unit_name(unit->type, war_sim_is_building(unit), name, sizeof(name));
        if (unit->type < 52 &&
            unit_face[unit->type] < session->command_icons.frame_count) {
            int grp;

            war_grp_draw(renderer, &session->command_icons, unit_face[unit->type],
                         STATUS_X + 6 * HUD_SCALE, STATUS_Y + 4 * HUD_SCALE,
                         session->palette, 0, HUD_SCALE);
            draw_exp_portrait_spec_badge(
                renderer, gameplay, unit, STATUS_X + 6 * HUD_SCALE,
                STATUS_Y + 4 * HUD_SCALE, 27 * HUD_SCALE, 19 * HUD_SCALE);
            grp = war_controls_unit_group(&gameplay->controls,
                                          session->sim.selected[0]);
            if (grp > 0) {
                draw_group_badge(renderer, session->palette,
                                 STATUS_X + 27 * HUD_SCALE,
                                 STATUS_Y + 4 * HUD_SCALE, grp);
            }
        }
        if (has_unit_info && unit_info.show_player_badge) {
            draw_score_text_fit(renderer, unit_info.badge_top,
                                STATUS_X + 0x25 * HUD_SCALE,
                                STATUS_Y + 4 * HUD_SCALE, 56, 125,
                                session->palette, unit_info.badge_highlight);
            if (unit_info.badge_sub[0]) {
                draw_score_text_fit(renderer, unit_info.badge_sub,
                                    STATUS_X + 0x25 * HUD_SCALE,
                                    STATUS_Y + 11 * HUD_SCALE, 56, 125,
                                    session->palette,
                                    unit_info.badge_highlight);
            }
        }
        if (gameplay->gameplay_new == WAR_GAMEPLAY_NEW_EXPERIENCE &&
            !war_sim_is_building(unit) &&
            war_exp_is_eligible_type(unit->type)) {
            WarExpClass cls = war_exp_class_for_type(unit->type);
            char badge[24];
            char rank_buf[24];
            char hp_txt[16];
            uint8_t max_res =
                war_sim_unit_max_resource_for(&session->sim, unit);
            int is_rage = war_exp_unit_uses_rage(unit->type);
            int res_w = max_res > 0 ? 72 * (int)unit->mana / (int)max_res : 0;
            int xp_w = 0;
            char res_txt[16];
            char xp_txt[16];
            int show_inline_spec =
                (war_gameplay_is_controllable(session, unit) &&
                 !unit->exp_is_skeleton && unit->type != 0x1a &&
                 war_exp_class_has_spec_choice(cls) && unit->exp_spec == 0);

            war_exp_format_unit_name(unit->type, unit->exp_spec,
                                     unit->exp_is_skeleton, name, sizeof(name));
            if (!has_unit_info || !unit_info.show_player_badge) {
                snprintf(badge, sizeof(badge), "%s",
                         (unit->exp_is_skeleton || unit->type == 0x1a)
                             ? war_exp_class_name(WAR_EXP_CLASS_WARRIOR)
                             : war_exp_class_name(cls));
                if (unit->exp_is_skeleton || unit->type == 0x1a) {
                    snprintf(rank_buf, sizeof(rank_buf), "RANK 1 LOW");
                } else {
                    snprintf(rank_buf, sizeof(rank_buf), "%s",
                             war_exp_rank_name(unit->exp_rank));
                }
                draw_score_text_fit(renderer, badge,
                                    STATUS_X + 0x25 * HUD_SCALE,
                                    STATUS_Y + 6, 58, 110,
                                    session->palette, 1);
                draw_score_text_fit(renderer, rank_buf,
                                    STATUS_X + 0x25 * HUD_SCALE,
                                    STATUS_Y + 17, 58, 100,
                                    session->palette, 0);
            }
            max_hp = war_sim_unit_max_hp_for(&session->sim, unit);
            hp = unit->hp > max_hp ? max_hp : unit->hp;
            value = max_hp > 0 ? 100 * hp / max_hp : 0;
            bar_w = max_hp > 0 ? 27 * HUD_SCALE * hp / max_hp : 0;
            if (hp > 0 && bar_w < 1) {
                bar_w = 1;
            }
            health_color(value, &r, &g, &b);
            fill_rect(renderer, STATUS_X + 0x25 * HUD_SCALE,
                      STATUS_Y + 29, bar_w, 5, r, g, b);
            snprintf(hp_txt, sizeof(hp_txt), "%d/%d", hp, max_hp);
            draw_score_text_fit(renderer, hp_txt, STATUS_X + 0x25 * HUD_SCALE,
                                STATUS_Y + 36, 56, 100, session->palette, 0);
            draw_score_text_fit(renderer, name,
                                STATUS_X + 6 * HUD_SCALE,
                                STATUS_Y + 47, show_inline_spec ? 70 : 122,
                                120, session->palette, 1);
            /* Standalone Spec! button in Status Panel while unspecced */
            if (show_inline_spec) {
                SDL_Rect sbtn = {STATUS_X + 86, STATUS_Y + 45, 48, 12};
                int shover =
                    (gameplay->mouse_x >= sbtn.x &&
                     gameplay->mouse_x < sbtn.x + sbtn.w &&
                     gameplay->mouse_y >= sbtn.y &&
                     gameplay->mouse_y < sbtn.y + sbtn.h);
                const char *slbl = "SPEC!";
                int sw;

                fill_rect(renderer, sbtn.x, sbtn.y, sbtn.w, sbtn.h,
                          shover ? 68 : 54, shover ? 52 : 42,
                          shover ? 22 : 18);
                SDL_SetRenderDrawColor(renderer, 255, 224, 72, 255);
                SDL_RenderDrawRect(renderer, &sbtn);
                sw = war_font_score_text_width(slbl, 1);
                war_draw_score_text_ui(renderer, slbl,
                                       sbtn.x + (sbtn.w - sw) / 2, sbtn.y + 2,
                                       1, session->palette, 1);
            }
            /* Resource bar (Red Rage / Blue Mana) */
            if (unit->mana > 0 && res_w < 1) {
                res_w = 1;
            }
            fill_rect(renderer, STATUS_X + 10, STATUS_Y + 61, 72, 6, 16, 14, 18);
            if (res_w > 0) {
                fill_rect(renderer, STATUS_X + 10, STATUS_Y + 61, res_w, 6,
                          is_rage ? 215 : 65, is_rage ? 48 : 140,
                          is_rage ? 38 : 255);
            }
            snprintf(res_txt, sizeof(res_txt), "%c:%u/%u",
                     is_rage ? 'R' : 'M', (unsigned)unit->mana,
                     (unsigned)max_res);
            draw_score_text_fit(renderer, res_txt, STATUS_X + 86, STATUS_Y + 59,
                                50, 100, session->palette, 0);
            /* XP bar */
            if (!unit->exp_is_skeleton && unit->type != 0x1a) {
                uint16_t base_xp =
                    unit->exp_rank == WAR_EXP_RANK_NORMAL ? WAR_EXP_XP_RANK2 : 0;
                uint16_t next_xp = war_exp_xp_for_next_rank(unit->exp_rank);

                if (unit->exp_rank >= WAR_EXP_RANK_EXPERT) {
                    xp_w = 72;
                    snprintf(xp_txt, sizeof(xp_txt), "XP MAX");
                } else {
                    uint16_t span = next_xp > base_xp ? (next_xp - base_xp) : 1;
                    uint16_t prog =
                        unit->exp_xp > base_xp ? (unit->exp_xp - base_xp) : 0;

                    xp_w = (int)(72u * prog / span);
                    if (xp_w > 72) {
                        xp_w = 72;
                    }
                    snprintf(xp_txt, sizeof(xp_txt), "%u/%u",
                             (unsigned)unit->exp_xp, (unsigned)next_xp);
                }
            } else {
                xp_w = 0;
                snprintf(xp_txt, sizeof(xp_txt), "SKEL R1");
            }
            fill_rect(renderer, STATUS_X + 10, STATUS_Y + 73, 72, 5, 16, 14, 18);
            if (xp_w > 0) {
                fill_rect(renderer, STATUS_X + 10, STATUS_Y + 73, xp_w, 5,
                          184, 112, 235);
            }
            draw_score_text_fit(renderer, xp_txt, STATUS_X + 86, STATUS_Y + 71,
                                50, 100, session->palette, 0);
            /* Shield bar (when shielded) */
            {
                uint16_t sh_cur = 0;
                uint16_t sh_max = 0;
                int sh_kind = 0;

                if (war_sim_unit_shield_info(&session->sim, unit, &sh_cur,
                                             &sh_max, &sh_kind) &&
                    sh_max > 0) {
                    int sh_w = 72 * (int)sh_cur / (int)sh_max;
                    char sh_txt[16];
                    Uint8 sr = sh_kind == 2 ? 255 : (sh_kind == 1 ? 80 : 120);
                    Uint8 sg = sh_kind == 2 ? 224 : (sh_kind == 1 ? 228 : 200);
                    Uint8 sb = sh_kind == 2 ? 96 : 255;

                    if (sh_cur > 0 && sh_w < 1) {
                        sh_w = 1;
                    }
                    if (sh_w > 72) {
                        sh_w = 72;
                    }
                    fill_rect(renderer, STATUS_X + 10, STATUS_Y + 80, 72, 5,
                              10, 18, 28);
                    if (sh_w > 0) {
                        fill_rect(renderer, STATUS_X + 10, STATUS_Y + 80, sh_w,
                                  5, sr, sg, sb);
                    }
                    if (sh_kind == 1) {
                        snprintf(sh_txt, sizeof(sh_txt), "S:%u/%u",
                                 (unsigned)sh_cur, (unsigned)sh_max);
                    } else {
                        unsigned sec =
                            ((unsigned)sh_cur + WAR_EXP_TICKS_PER_SEC - 1u) /
                            WAR_EXP_TICKS_PER_SEC;
                        snprintf(sh_txt, sizeof(sh_txt), "%s %us",
                                 sh_kind == 2 ? "INV" : "BLK", sec);
                    }
                    draw_score_text_fit(renderer, sh_txt, STATUS_X + 86,
                                        STATUS_Y + 78, 50, 100,
                                        session->palette, 1);
                }
            }
        } else {
            war_draw_text(renderer, name, STATUS_X + 6 * HUD_SCALE,
                          STATUS_Y + 0x1a * HUD_SCALE, TEXT_SCALE);
            max_hp = war_sim_unit_max_hp(unit->type);
            hp = unit->hp;
            if (hp > max_hp) {
                hp = max_hp;
            }
            value = max_hp > 0 ? 100 * hp / max_hp : 0;
            bar_w = max_hp > 0 ? 27 * HUD_SCALE * hp / max_hp : 0;
            if (hp > 0 && bar_w < 1) {
                bar_w = 1;
            }
            bar_x = STATUS_X + 0x25 * HUD_SCALE;
            bar_y = STATUS_Y + 0x14 * HUD_SCALE;
            health_color(value, &r, &g, &b);
            fill_rect(renderer, bar_x, bar_y, bar_w, 3 * HUD_SCALE, r, g, b);
        }
        if (war_sim_is_building(unit) && unit->under_construction) {
            value = max_hp > 0 ? 100 * hp / max_hp : 0;
            if (value < 0) {
                value = 0;
            } else if (value > 100) {
                value = 100;
            }
            bar_w = 30 * HUD_SCALE * value / 100;
            fill_rect(renderer, STATUS_X + 6 * HUD_SCALE,
                      STATUS_Y + 0x2c * HUD_SCALE, bar_w, 3 * HUD_SCALE,
                      90, 170, 255);
        } else if (war_sim_is_building(unit) && unit->train_queued &&
                   war_gameplay_is_friendly(session, unit)) {
            int total = unit->train_total ? unit->train_total
                                          : WAR_TRAIN_WORKER_TICKS;

            value = 100 * (total - unit->train_ticks) / total;
            if (value < 0) {
                value = 0;
            } else if (value > 100) {
                value = 100;
            }
            bar_w = 30 * HUD_SCALE * value / 100;
            fill_rect(renderer, STATUS_X + 6 * HUD_SCALE,
                      STATUS_Y + 0x2c * HUD_SCALE, bar_w, 3 * HUD_SCALE,
                      90, 170, 255);
            if (unit->train_queue_count > 0) {
                char qbuf[24];

                snprintf(qbuf, sizeof(qbuf),
                         war_loc_get("hud.status.queue_fmt", "QUEUE %d"),
                         (int)unit->train_queue_count + 1);
                war_draw_score_text_ui(renderer, qbuf, STATUS_X + 6 * HUD_SCALE,
                                       STATUS_Y + 0x33 * HUD_SCALE, HUD_SCALE,
                                       session->palette, 0);
            }
        } else if (war_sim_is_building(unit) && unit->research_queued &&
                   war_gameplay_is_friendly(session, unit)) {
            int total = unit->research_total ? unit->research_total : 120;

            value = 100 * (total - unit->research_ticks) / total;
            if (value < 0) {
                value = 0;
            } else if (value > 100) {
                value = 100;
            }
            bar_w = 30 * HUD_SCALE * value / 100;
            fill_rect(renderer, STATUS_X + 6 * HUD_SCALE,
                      STATUS_Y + 0x2c * HUD_SCALE, bar_w, 3 * HUD_SCALE,
                      90, 170, 255);
            if (unit->train_queue_count > 0) {
                char qbuf[24];

                snprintf(qbuf, sizeof(qbuf),
                         war_loc_get("hud.status.queue_fmt", "QUEUE %d"),
                         (int)unit->train_queue_count + 1);
                war_draw_score_text_ui(renderer, qbuf, STATUS_X + 6 * HUD_SCALE,
                                       STATUS_Y + 0x33 * HUD_SCALE, HUD_SCALE,
                                       session->palette, 0);
            }
        } else if (gameplay->gameplay_new != WAR_GAMEPLAY_NEW_EXPERIENCE &&
                   war_sim_is_caster(unit->type) &&
                   war_gameplay_is_friendly(session, unit)) {
            char line[32];
            int mana = unit->mana;

            bar_w = 30 * HUD_SCALE * mana / 255;
            if (mana > 0 && bar_w < 1) {
                bar_w = 1;
            }
            fill_rect(renderer, STATUS_X + 6 * HUD_SCALE,
                      STATUS_Y + 0x2c * HUD_SCALE, bar_w, 3 * HUD_SCALE,
                      70, 130, 255);
            snprintf(line, sizeof(line),
                     war_loc_get("hud.status.mana_fmt", "MANA %d"), mana);
            war_draw_score_text_ui(renderer, line, STATUS_X + 6 * HUD_SCALE,
                                   STATUS_Y + 0x33 * HUD_SCALE, HUD_SCALE,
                                   session->palette, 0);
        } else if ((unit->type == 0x20 || unit->type == 0x21) &&
                   war_gameplay_is_friendly(session, unit)) {
            char line[32];
            int grown = war_sim_player_food(&session->sim, unit->owner);
            int used = war_sim_player_used_food(&session->sim, unit->owner);

            war_draw_score_text_ui(renderer,
                                   war_loc_get("hud.status.food_usage",
                                               "FOOD USAGE:"),
                                   STATUS_X + 3 * HUD_SCALE,
                                   STATUS_Y + 0x2e * HUD_SCALE, HUD_SCALE,
                                   session->palette, 0);
            snprintf(line, sizeof(line),
                     war_loc_get("hud.status.grown_fmt", "GROWN %d"), grown);
            war_draw_score_text_ui(renderer, line, STATUS_X + 3 * HUD_SCALE,
                                   STATUS_Y + 0x38 * HUD_SCALE, HUD_SCALE,
                                   session->palette, used > grown ? 1 : 0);
            snprintf(line, sizeof(line),
                     war_loc_get("hud.status.used_fmt", "USED %d"), used);
            war_draw_score_text_ui(renderer, line, STATUS_X + 0x0b * HUD_SCALE,
                                   STATUS_Y + 0x42 * HUD_SCALE, HUD_SCALE,
                                   session->palette, 0);
        } else if (unit->type == WAR_SIM_GOLD_MINE_TYPE) {
            char line[32];

            war_draw_score_text_ui(renderer,
                                   war_loc_get("hud.status.gold_left",
                                               "GOLD LEFT:"),
                                   STATUS_X + 3 * HUD_SCALE,
                                   STATUS_Y + 0x2e * HUD_SCALE, HUD_SCALE,
                                   session->palette, 0);
            snprintf(line, sizeof(line), "%u", (unsigned)unit->gold);
            war_draw_score_text_ui(renderer, line, STATUS_X + 0x0b * HUD_SCALE,
                                   STATUS_Y + 0x38 * HUD_SCALE, HUD_SCALE,
                                   session->palette, 0);
        }
    } else if (session->sim.selected_count <= 4) {
        static const int icon_x[4] = {
            GROUP_ICON_X0, GROUP_ICON_X1, GROUP_ICON_X0, GROUP_ICON_X1
        };
        static const int icon_y[4] = {
            GROUP_ICON_Y0, GROUP_ICON_Y0, GROUP_ICON_Y1, GROUP_ICON_Y1
        };
        static const int bar_x[4] = {
            GROUP_BAR_X0, GROUP_BAR_X1, GROUP_BAR_X0, GROUP_BAR_X1
        };
        static const int bar_y[4] = {
            GROUP_BAR_Y0, GROUP_BAR_Y0, GROUP_BAR_Y1, GROUP_BAR_Y1
        };
        int slots = session->sim.selected_count;
        int state;

        state = slots + 1;
        if (state < session->portrait_frames.frame_count) {
            war_grp_draw(renderer, &session->portrait_frames, state,
                         STATUS_X + GROUP_PORTRAIT_X * HUD_SCALE,
                         STATUS_Y + GROUP_PORTRAIT_Y * HUD_SCALE,
                         session->palette, 0, HUD_SCALE);
        }
        if (state + 3 < session->portrait_frames.frame_count) {
            war_grp_draw(renderer, &session->portrait_frames, state + 3,
                         STATUS_X + GROUP_ROSTER_X * HUD_SCALE,
                         STATUS_Y + GROUP_ROSTER_Y * HUD_SCALE,
                         session->palette, 0, HUD_SCALE);
        }
        for (int slot = 0; slot < slots; slot++) {
            const WarSimUnit *slot_unit =
                &session->sim.units[session->sim.selected[slot]];

            if (slot_unit->type < 52 &&
                unit_face[slot_unit->type] < session->command_icons.frame_count) {
                int grp;

                war_grp_draw(renderer, &session->command_icons,
                             unit_face[slot_unit->type],
                             STATUS_X + icon_x[slot] * HUD_SCALE,
                             STATUS_Y + icon_y[slot] * HUD_SCALE,
                             session->palette, 0, HUD_SCALE);
                draw_exp_portrait_spec_badge(
                    renderer, gameplay, slot_unit,
                    STATUS_X + icon_x[slot] * HUD_SCALE,
                    STATUS_Y + icon_y[slot] * HUD_SCALE, 27 * HUD_SCALE,
                    19 * HUD_SCALE);
                grp = war_controls_unit_group(&gameplay->controls,
                                              session->sim.selected[slot]);
                if (grp > 0) {
                    draw_group_badge(renderer, session->palette,
                                     STATUS_X + (icon_x[slot] + 1) * HUD_SCALE,
                                     STATUS_Y + (icon_y[slot] + 1) * HUD_SCALE,
                                     grp);
                }
            }
            max_hp = war_sim_unit_max_hp_for(&session->sim, slot_unit);
            hp = slot_unit->hp;
            if (hp > max_hp) {
                hp = max_hp;
            }
            value = max_hp > 0 ? 100 * hp / max_hp : 0;
            bar_w = max_hp > 0 ? 27 * HUD_SCALE * hp / max_hp : 0;
            if (hp > 0 && bar_w < 1) {
                bar_w = 1;
            }
            health_color(value, &r, &g, &b);
            fill_rect(renderer, STATUS_X + bar_x[slot] * HUD_SCALE,
                      STATUS_Y + bar_y[slot] * HUD_SCALE, bar_w,
                      3 * HUD_SCALE, r, g, b);
            {
                uint16_t sh_cur = 0;
                uint16_t sh_max = 0;
                int sh_kind = 0;

                if (war_sim_unit_shield_info(&session->sim, slot_unit, &sh_cur,
                                             &sh_max, &sh_kind) &&
                    sh_max > 0) {
                    int sw = 27 * HUD_SCALE * (int)sh_cur / (int)sh_max;
                    Uint8 sr = sh_kind == 2 ? 255 : (sh_kind == 1 ? 80 : 120);
                    Uint8 sg = sh_kind == 2 ? 224 : (sh_kind == 1 ? 228 : 200);
                    Uint8 sb = sh_kind == 2 ? 96 : 255;

                    if (sh_cur > 0 && sw < 1) {
                        sw = 1;
                    }
                    if (sw > 27 * HUD_SCALE) {
                        sw = 27 * HUD_SCALE;
                    }
                    fill_rect(renderer, STATUS_X + bar_x[slot] * HUD_SCALE,
                              STATUS_Y + bar_y[slot] * HUD_SCALE - 4,
                              27 * HUD_SCALE, 3, 10, 18, 28);
                    fill_rect(renderer, STATUS_X + bar_x[slot] * HUD_SCALE,
                              STATUS_Y + bar_y[slot] * HUD_SCALE - 4, sw, 3,
                              sr, sg, sb);
                }
            }
            if (gameplay->gameplay_new == WAR_GAMEPLAY_NEW_EXPERIENCE &&
                war_exp_is_eligible_type(slot_unit->type)) {
                uint8_t mres =
                    war_sim_unit_max_resource_for(&session->sim, slot_unit);
                int is_rg = war_exp_unit_uses_rage(slot_unit->type);
                int mw = mres > 0
                             ? 27 * HUD_SCALE * (int)slot_unit->mana / (int)mres
                             : 0;

                if (slot_unit->mana > 0 && mw < 1) {
                    mw = 1;
                }
                fill_rect(renderer, STATUS_X + bar_x[slot] * HUD_SCALE,
                          STATUS_Y + (bar_y[slot] + 3) * HUD_SCALE, mw,
                          2 * HUD_SCALE, is_rg ? 215 : 70, is_rg ? 48 : 140,
                          is_rg ? 38 : 255);
            } else if (war_sim_is_caster(slot_unit->type)) {
                int mw = 27 * HUD_SCALE * (int)slot_unit->mana / 255;

                if (slot_unit->mana > 0 && mw < 1) {
                    mw = 1;
                }
                fill_rect(renderer, STATUS_X + bar_x[slot] * HUD_SCALE,
                          STATUS_Y + (bar_y[slot] + 3) * HUD_SCALE, mw,
                          2 * HUD_SCALE, 70, 140, 255);
            }
        }
    } else {
        int slots = session->sim.selected_count;
        int cols = 3;
        int rows = 2;
        int cw = 44;
        int ch = 40;
        int gx0 = STATUS_X + 6;
        int gy0 = STATUS_Y + 4;

        if (slots > WAR_SIM_MAX_SELECTED) {
            slots = WAR_SIM_MAX_SELECTED;
        }
        group_grid_layout(slots, &cols, &rows, &cw, &ch, &gx0, &gy0);
        for (int slot = 0; slot < slots; slot++) {
            const WarSimUnit *slot_unit =
                &session->sim.units[session->sim.selected[slot]];
            int col = slot % cols;
            int row = slot / cols;
            int cx = gx0 + col * cw;
            int cy = gy0 + row * ch;
            int is_caster =
                (gameplay->gameplay_new == WAR_GAMEPLAY_NEW_EXPERIENCE)
                    ? war_exp_is_eligible_type(slot_unit->type)
                    : war_sim_is_caster(slot_unit->type);
            int is_rg =
                (gameplay->gameplay_new == WAR_GAMEPLAY_NEW_EXPERIENCE &&
                 war_exp_unit_uses_rage(slot_unit->type));
            uint8_t mres =
                (gameplay->gameplay_new == WAR_GAMEPLAY_NEW_EXPERIENCE)
                    ? war_sim_unit_max_resource_for(&session->sim, slot_unit)
                    : 255u;
            int iw = cw - 4;
            int ih = ch - (is_caster ? 8 : 7);
            SDL_Rect box = {cx, cy, cw - 2, ch - 2};

            SDL_SetRenderDrawColor(renderer, 16, 12, 8, 255);
            SDL_RenderFillRect(renderer, &box);
            SDL_SetRenderDrawColor(renderer, 176, 144, 72, 255);
            SDL_RenderDrawRect(renderer, &box);
            if (slot_unit->type < 52 &&
                unit_face[slot_unit->type] < session->command_icons.frame_count &&
                iw > 2 && ih > 2) {
                int grp;

                war_grp_draw_scaled_alpha(renderer, &session->command_icons,
                                          unit_face[slot_unit->type],
                                          cx + 1, cy + 1, iw, ih,
                                          session->palette, 255);
                draw_exp_portrait_spec_badge(renderer, gameplay, slot_unit,
                                             cx + 1, cy + 1, iw, ih);
                if (cw >= 24) {
                    grp = war_controls_unit_group(&gameplay->controls,
                                                  session->sim.selected[slot]);
                    if (grp > 0) {
                        draw_group_badge(renderer, session->palette,
                                         cx + 1, cy + 1, grp);
                    }
                }
            }
            max_hp = war_sim_unit_max_hp_for(&session->sim, slot_unit);
            hp = slot_unit->hp;
            if (hp > max_hp) {
                hp = max_hp;
            }
            value = max_hp > 0 ? 100 * hp / max_hp : 0;
            bar_w = max_hp > 0 ? (cw - 4) * hp / max_hp : 0;
            if (hp > 0 && bar_w < 1) {
                bar_w = 1;
            }
            health_color(value, &r, &g, &b);
            fill_rect(renderer, cx + 1, cy + ch - (is_caster ? 7 : 6), bar_w,
                      is_caster ? 2 : 3, r, g, b);
            if (is_caster && mres > 0) {
                int mw = (cw - 4) * (int)slot_unit->mana / (int)mres;

                if (slot_unit->mana > 0 && mw < 1) {
                    mw = 1;
                }
                fill_rect(renderer, cx + 1, cy + ch - 4, mw, 2,
                          is_rg ? 215 : 70, is_rg ? 48 : 140,
                          is_rg ? 38 : 255);
            }
            {
                uint16_t sh_cur = 0;
                uint16_t sh_max = 0;
                int sh_kind = 0;

                if (war_sim_unit_shield_info(&session->sim, slot_unit, &sh_cur,
                                             &sh_max, &sh_kind) &&
                    sh_max > 0) {
                    int sw = (cw - 4) * (int)sh_cur / (int)sh_max;
                    int sy = cy + ch - (is_caster ? 9 : 8);
                    Uint8 sr = sh_kind == 2 ? 255 : (sh_kind == 1 ? 80 : 120);
                    Uint8 sg = sh_kind == 2 ? 224 : (sh_kind == 1 ? 228 : 200);
                    Uint8 sb = sh_kind == 2 ? 96 : 255;

                    if (sh_cur > 0 && sw < 1) {
                        sw = 1;
                    }
                    if (sw > cw - 4) {
                        sw = cw - 4;
                    }
                    fill_rect(renderer, cx + 1, sy, cw - 4, 2, 10, 18, 28);
                    fill_rect(renderer, cx + 1, sy, sw, 2, sr, sg, sb);
                }
            }
        }
    }
    if (card) {
        uint8_t cur_fmt = session->sim.formations[session->sim.local_seat & 3u];

        for (int slot = 0; slot < card->count; slot++) {
            int btn_active;

            if (!war_command_button_available(&session->sim, unit,
                                              gameplay->command_menu,
                                              &card->buttons[slot])) {
                continue;
            }
            btn_active =
                (gameplay->pending_order == card->buttons[slot].kind) ||
                (card->buttons[slot].kind == WAR_COMMAND_FORMATION &&
                 cur_fmt == card->buttons[slot].arg);
            draw_command_button(renderer, session, &card->buttons[slot], slot,
                                btn_active);
        }
    } else if (session->sim.selected_count == 1 && has_unit_info &&
               unit_info.show_info_panel) {
        int y_pos = STATUS_Y + 49 * HUD_SCALE;
        const char *lines[4];
        int focuses[4] = {1, 0, 0, 0};
        int li;

        if (war_gameplay_is_friendly(session, unit) &&
            (unit->type == 0x20 || unit->type == 0x21 ||
             war_sim_is_caster(unit->type))) {
            y_pos = STATUS_Y + 76 * HUD_SCALE;
        }
        lines[0] = unit_info.owner_line;
        lines[1] = unit_info.faction_line;
        lines[2] = unit_info.detail_line;
        lines[3] = unit_info.extra_line;
        for (li = 0; li < 4; li++) {
            if (lines[li][0]) {
                draw_score_text_fit(renderer, lines[li],
                                    STATUS_X + 6 * HUD_SCALE, y_pos, 122,
                                    HUD_SCALE * 100, session->palette,
                                    focuses[li]);
                y_pos += 18;
            }
        }
    }
    SDL_RenderSetClipRect(renderer, NULL);
    draw_bottom_status_bar(renderer, gameplay);
}

static void draw_minimap_points(SDL_Renderer *renderer,
                                const WarGameplay *gameplay)
{
    const WarSession *session;
    int i;

    if (!gameplay || !gameplay->session) {
        return;
    }
    session = gameplay->session;
    if ((session->mission.objectives & WAR_OBJECTIVE_ESCAPE) != 0 &&
        session->terrain_ready) {
        int my;
        int mx;

        for (my = 0; my < WAR_MAP_SIZE; my++) {
            for (mx = 0; mx < WAR_MAP_SIZE; mx++) {
                if ((session->terrain.flags[my * WAR_MAP_SIZE + mx] &
                     0x0020u) != 0 &&
                    war_fog_visible(&session->fog, mx, my,
                                    session->fog_owner)) {
                    SDL_Rect er = {(MINIMAP_ORIGIN_X + mx) * HUD_SCALE,
                                   (MINIMAP_ORIGIN_Y + my) * HUD_SCALE,
                                   HUD_SCALE, HUD_SCALE};

                    SDL_SetRenderDrawColor(renderer, 96, 240, 128, 255);
                    SDL_RenderFillRect(renderer, &er);
                }
            }
        }
    }
    for (i = 0; i < session->sim.count; i++) {
        const WarSimUnit *unit = &session->sim.units[i];
        int size;
        Uint8 r;
        Uint8 g;
        Uint8 b;
        SDL_Rect rect;

        if (!unit->active || unit->tx < 0 || unit->tx >= 64 ||
            unit->ty < 0 || unit->ty >= 64) {
            continue;
        }
        if (!war_fog_in_sight(&session->fog, unit->tx, unit->ty)) {
            continue;
        }
        if (war_gameplay_is_friendly(session, unit)) {
            r = 80;
            g = 220;
            b = 235;
        } else if (unit->owner == 4) {
            r = 230;
            g = 220;
            b = 90;
        } else {
            r = 235;
            g = 70;
            b = 60;
        }
        size = war_gameplay_is_building(unit) ? 2 : 1;
        rect.x = (MINIMAP_ORIGIN_X + unit->tx) * HUD_SCALE;
        rect.y = (MINIMAP_ORIGIN_Y + unit->ty) * HUD_SCALE;
        rect.w = size * HUD_SCALE;
        rect.h = size * HUD_SCALE;
        SDL_SetRenderDrawColor(renderer, r, g, b, 255);
        SDL_RenderFillRect(renderer, &rect);
    }
}

static void draw_minimap_viewport(SDL_Renderer *renderer,
                                  const WarSession *session)
{
    SDL_Rect rect;
    int ww = war_session_world_view_w(session);
    int wh = war_session_world_view_h(session);
    int min_x = MINIMAP_ORIGIN_X * HUD_SCALE;
    int min_y = MINIMAP_ORIGIN_Y * HUD_SCALE;
    int max_x = (MINIMAP_ORIGIN_X + 64) * HUD_SCALE;
    int max_y = (MINIMAP_ORIGIN_Y + 64) * HUD_SCALE;

    rect.x = min_x + (war_session_view_px_x(session) * HUD_SCALE + 8) / 16;
    rect.y = min_y + (war_session_view_px_y(session) * HUD_SCALE + 8) / 16;
    rect.w = (ww + 8) / 16 * HUD_SCALE;
    rect.h = (wh + 8) / 16 * HUD_SCALE;
    if (rect.x < min_x) {
        rect.x = min_x;
    }
    if (rect.y < min_y) {
        rect.y = min_y;
    }
    if (rect.x + rect.w > max_x) {
        rect.w = max_x - rect.x;
    }
    if (rect.y + rect.h > max_y) {
        rect.h = max_y - rect.y;
    }
    if (rect.w < 4 || rect.h < 4) {
        return;
    }
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    SDL_RenderDrawRect(renderer, &rect);
    rect.x++;
    rect.y++;
    rect.w -= 2;
    rect.h -= 2;
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderDrawRect(renderer, &rect);
}

static int research_face_icon(uint8_t row, int orc)
{
    static const uint8_t human_icons[10] = {
        0x48, 0x40, 0x4d, 0x30, 0x58, 0x34, 0x55, 0x56, 0x57, 0x43
    };
    static const uint8_t orc_icons[10] = {
        0x4b, 0x41, 0x45, 0x2d, 0x5c, 0x33, 0x59, 0x5a, 0x5b, 0x44
    };

    if (row >= 10) {
        return 0;
    }
    return orc ? orc_icons[row] : human_icons[row];
}

typedef struct {
    uint8_t kind;
    uint8_t arg;
    uint8_t seat;
    int count;
    int pct;
    uint16_t cancel_bldg_ref;
} GlobalProdEntry;

static void add_global_prod_entry(GlobalProdEntry entries[16], int *n,
                                  int split_by_seat, uint8_t kind, uint8_t arg,
                                  uint8_t seat, int pct, uint16_t bldg_ref,
                                  int is_queued)
{
    int i;

    for (i = 0; i < *n; i++) {
        if (entries[i].kind == kind && entries[i].arg == arg &&
            (!split_by_seat || entries[i].seat == seat)) {
            entries[i].count++;
            if (pct > entries[i].pct) {
                entries[i].pct = pct;
            }
            if (is_queued || entries[i].cancel_bldg_ref == 0) {
                entries[i].cancel_bldg_ref = bldg_ref;
            }
            return;
        }
    }
    if (*n >= 16) {
        return;
    }
    entries[*n].kind = kind;
    entries[*n].arg = arg;
    entries[*n].seat = seat;
    entries[*n].count = 1;
    entries[*n].pct = pct;
    entries[*n].cancel_bldg_ref = bldg_ref;
    (*n)++;
}

static int collect_global_prod_entries(const WarGameplay *gameplay,
                                       GlobalProdEntry entries[16])
{
    const WarSession *session = gameplay ? gameplay->session : NULL;
    uint8_t viewer;
    int split_seat;
    int n = 0;
    int i;

    if (!gameplay || !gameplay->gameplay_new || !session) {
        return 0;
    }
    viewer = session->fog_owner;
    split_seat = session->sim.coop_mode ? 1 : 0;
    for (i = 0; i < session->sim.count; i++) {
        const WarSimUnit *u = &session->sim.units[i];
        uint16_t bref = (uint16_t)(i + 1);
        int q;

        if (!u->active || u->owner != viewer || !war_sim_is_building(u) ||
            u->type == WAR_SIM_GOLD_MINE_TYPE) {
            continue;
        }
        if (u->under_construction) {
            int max_hp = war_sim_unit_max_hp(u->type);
            int pct = max_hp > 0 ? 100 * (int)u->hp / max_hp : 0;

            if (pct < 0) {
                pct = 0;
            } else if (pct > 100) {
                pct = 100;
            }
            add_global_prod_entry(entries, &n, split_seat, 2, u->type,
                                  u->builder_seat & 3u, pct, bref, 0);
            continue;
        }
        if (u->train_queued) {
            int total = u->train_total ? u->train_total
                                       : WAR_TRAIN_WORKER_TICKS;
            int pct = 100 * (total - u->train_ticks) / total;

            if (pct < 0) {
                pct = 0;
            } else if (pct > 100) {
                pct = 100;
            }
            add_global_prod_entry(entries, &n, split_seat, 0, u->train_type,
                                  u->train_seat & 3u, pct, bref, 0);
        }
        if (u->research_queued) {
            int total = u->research_total ? u->research_total : 120;
            int pct = 100 * (total - u->research_ticks) / total;

            if (pct < 0) {
                pct = 0;
            } else if (pct > 100) {
                pct = 100;
            }
            add_global_prod_entry(entries, &n, split_seat, 1, u->research_row,
                                  u->research_seat & 3u, pct, bref, 0);
        }
        for (q = 0; q < (int)u->train_queue_count; q++) {
            add_global_prod_entry(entries, &n, split_seat,
                                  u->train_queue[q].kind,
                                  u->train_queue[q].arg,
                                  u->train_queue[q].seat & 3u, 0, bref, 1);
        }
    }
    return n;
}

int war_gameplay_hud_global_prod_hit(const WarGameplay *gameplay, int x, int y,
                                     uint16_t *out_bldg_ref,
                                     uint8_t *out_kind, uint8_t *out_arg,
                                     uint8_t *out_seat)
{
    GlobalProdEntry entries[16];
    int n = collect_global_prod_entries(gameplay, entries);
    int x0 = WAR_GAMEPLAY_VIEW_X + 4;
    int y0 = WAR_GAMEPLAY_VIEW_Y + 4;
    int max_icons;
    int i;

    if (n <= 0 || !gameplay || !gameplay->session) {
        return 0;
    }
    max_icons = (war_session_view_w(gameplay->session) - 8) / 32;
    if (max_icons > 16) {
        max_icons = 16;
    }
    for (i = 0; i < n && i < max_icons; i++) {
        int bx = x0 + i * 32;

        if (x >= bx && x < bx + 28 && y >= y0 && y < y0 + 24) {
            if (out_bldg_ref) {
                *out_bldg_ref = entries[i].cancel_bldg_ref;
            }
            if (out_kind) {
                *out_kind = entries[i].kind;
            }
            if (out_arg) {
                *out_arg = entries[i].arg;
            }
            if (out_seat) {
                *out_seat = entries[i].seat;
            }
            return 1;
        }
    }
    return 0;
}

static void draw_global_production_bar(SDL_Renderer *renderer,
                                       const WarGameplay *gameplay)
{
    const WarSession *session = gameplay ? gameplay->session : NULL;
    GlobalProdEntry entries[16];
    int n = collect_global_prod_entries(gameplay, entries);
    int i;
    int x0;
    int y0;

    if (n == 0 || !session) {
        return;
    }
    x0 = WAR_GAMEPLAY_VIEW_X + 4;
    y0 = WAR_GAMEPLAY_VIEW_Y + 4;
    {
        int max_icons = (war_session_view_w(session) - 8) / 32;

        if (max_icons > 16) {
            max_icons = 16;
        }
        for (i = 0; i < n && i < max_icons; i++) {
            int bx = x0 + i * 32;
            SDL_Rect box = {bx, y0, 28, 24};
            SDL_Rect bar_bg = {bx + 2, y0 + 20, 24, 2};
            SDL_Rect bar_fg = {bx + 2, y0 + 20, 24 * entries[i].pct / 100, 2};
            int icon = -1;

            if (entries[i].kind == 1) {
                icon = research_face_icon(entries[i].arg,
                                          session->player_race ? 1 : 0);
            } else if (entries[i].arg < 52) {
                icon = unit_face[entries[i].arg];
            }
            SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
            SDL_SetRenderDrawColor(renderer, 16, 12, 8, 150);
            SDL_RenderFillRect(renderer, &box);
            if (session->sim.coop_mode) {
                if (entries[i].seat == 1) {
                    SDL_SetRenderDrawColor(renderer, WAR_GAMEPLAY_P2_SELECT_R,
                                           WAR_GAMEPLAY_P2_SELECT_G,
                                           WAR_GAMEPLAY_P2_SELECT_B, 225);
                } else {
                    SDL_SetRenderDrawColor(renderer, WAR_GAMEPLAY_SELECT_R,
                                           WAR_GAMEPLAY_SELECT_G,
                                           WAR_GAMEPLAY_SELECT_B, 225);
                }
            } else {
                SDL_SetRenderDrawColor(renderer, 212, 180, 84, 175);
            }
            SDL_RenderDrawRect(renderer, &box);
            SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
            if (icon >= 0 && icon < session->command_icons.frame_count) {
                war_grp_draw_scaled_alpha(renderer, &session->command_icons,
                                          icon, bx + 2, y0 + 2, 24, 17,
                                          session->palette, 190);
            }
            SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
            SDL_SetRenderDrawColor(renderer, 20, 20, 20, 180);
            SDL_RenderFillRect(renderer, &bar_bg);
            if (bar_fg.w > 0) {
                SDL_SetRenderDrawColor(renderer, 90, 185, 255, 220);
                SDL_RenderFillRect(renderer, &bar_fg);
            }
            SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
            if (entries[i].count > 1) {
                char cbuf[16];
                int cw;

                snprintf(cbuf, sizeof(cbuf), "%d", entries[i].count);
                cw = war_font_score_text_width(cbuf, 1) * 125 / 100;
                war_draw_score_text_ui_percent(renderer, cbuf, bx + 26 - cw,
                                               y0 + 11, 125, session->palette,
                                               1);
            }
        }
    }
}

int war_gameplay_hud_idle_worker_count(const WarGameplay *gameplay,
                                       uint16_t *out_indices, int cap)
{
    const WarSession *session;
    int count = 0;
    int i;

    if (!gameplay || !gameplay->session) {
        return 0;
    }
    session = gameplay->session;
    for (i = 0; i < session->sim.count; i++) {
        const WarSimUnit *u = &session->sim.units[i];

        if (!u->active || !war_gameplay_is_controllable(session, u)) {
            continue;
        }
        if (u->type != WAR_SIM_WORKER_TYPE &&
            u->type != WAR_SIM_WORKER_TYPE_ALT) {
            continue;
        }
        if (u->order != WAR_ORDER_IDLE || u->order_queue_count > 0) {
            continue;
        }
        if (out_indices && count < cap) {
            out_indices[count] = (uint16_t)i;
        }
        count++;
    }
    return count;
}

static void idle_worker_button_rect(const WarGameplay *gameplay, SDL_Rect *out)
{
    int vh;

    if (!out) {
        return;
    }
    vh = gameplay && gameplay->session
             ? war_session_view_h(gameplay->session)
             : WAR_GAMEPLAY_VIEW_H;
    out->x = WAR_GAMEPLAY_VIEW_X + 4;
    out->y = WAR_GAMEPLAY_VIEW_Y + vh - 28;
    out->w = 40;
    out->h = 24;
}

int war_gameplay_hud_idle_worker_hit(const WarGameplay *gameplay, int x, int y)
{
    SDL_Rect r;

    if (!gameplay || !gameplay->gameplay_new || !gameplay->session) {
        return 0;
    }
    if (war_gameplay_hud_idle_worker_count(gameplay, NULL, 0) <= 0) {
        return 0;
    }
    idle_worker_button_rect(gameplay, &r);
    return x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h;
}

static void draw_idle_worker_button(SDL_Renderer *renderer,
                                    const WarGameplay *gameplay)
{
    const WarSession *session = gameplay ? gameplay->session : NULL;
    int count;
    SDL_Rect box;
    int hover;
    int icon;
    char cbuf[16];
    int cw;

    if (!renderer || !gameplay || !gameplay->gameplay_new || !session) {
        return;
    }
    count = war_gameplay_hud_idle_worker_count(gameplay, NULL, 0);
    if (count <= 0) {
        return;
    }
    idle_worker_button_rect(gameplay, &box);
    hover = war_gameplay_hud_idle_worker_hit(gameplay, gameplay->mouse_x,
                                             gameplay->mouse_y);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, 16, 12, 8, hover ? 220 : 170);
    SDL_RenderFillRect(renderer, &box);
    SDL_SetRenderDrawColor(renderer, hover ? 255 : 212, hover ? 232 : 180,
                           hover ? 128 : 84, 230);
    SDL_RenderDrawRect(renderer, &box);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
    icon = unit_face[session->player_race ? WAR_SIM_WORKER_TYPE_ALT
                                          : WAR_SIM_WORKER_TYPE];
    if (icon >= 0 && icon < session->command_icons.frame_count) {
        war_grp_draw_scaled_alpha(renderer, &session->command_icons, icon,
                                  box.x + 2, box.y + 3, 22, 18,
                                  session->palette, 230);
    }
    snprintf(cbuf, sizeof(cbuf), "%d", count);
    cw = war_font_score_text_width(cbuf, 1) * 135 / 100;
    war_draw_score_text_ui_percent(renderer, cbuf,
                                   box.x + box.w - cw - 3, box.y + 7, 135,
                                   session->palette, 1);
}

static void draw_minimap_pings(SDL_Renderer *renderer,
                               const WarGameplay *gameplay)
{
    uint32_t now = SDL_GetTicks();
    SDL_Rect mm_clip = {
        MINIMAP_ORIGIN_X * HUD_SCALE, MINIMAP_ORIGIN_Y * HUD_SCALE,
        64 * HUD_SCALE, 64 * HUD_SCALE
    };
    int any = 0;
    int i;

    if (!renderer || !gameplay) {
        return;
    }
    for (i = 0; i < WAR_GAMEPLAY_MAX_PINGS; i++) {
        if (gameplay->pings[i].active &&
            now - gameplay->pings[i].start_ms < WAR_GAMEPLAY_PING_DURATION_MS) {
            any = 1;
            break;
        }
    }
    if (!any) {
        return;
    }
    SDL_RenderSetClipRect(renderer, &mm_clip);
    for (i = 0; i < WAR_GAMEPLAY_MAX_PINGS; i++) {
        const WarMapPing *pg = &gameplay->pings[i];
        uint32_t age;
        int rad;
        int mx;
        int my;
        Uint8 pr;
        Uint8 pg_c;
        Uint8 pb;
        SDL_Rect r;

        if (!pg->active) {
            continue;
        }
        age = now - pg->start_ms;
        if (age >= WAR_GAMEPLAY_PING_DURATION_MS) {
            continue;
        }
        mx = (MINIMAP_ORIGIN_X + pg->tx) * HUD_SCALE + 1;
        my = (MINIMAP_ORIGIN_Y + pg->ty) * HUD_SCALE + 1;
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
        rad = 2 + (int)((age % 700u) * 8u / 700u);
        SDL_SetRenderDrawColor(renderer, pr, pg_c, pb, 255);
        r.x = mx - rad;
        r.y = my - rad;
        r.w = rad * 2;
        r.h = rad * 2;
        SDL_RenderDrawRect(renderer, &r);
        SDL_RenderDrawLine(renderer, mx - 3, my, mx + 3, my);
        SDL_RenderDrawLine(renderer, mx, my - 3, mx, my + 3);
    }
    SDL_RenderSetClipRect(renderer, NULL);
}

int war_gameplay_hud_exp_spec_hit(const WarGameplay *gameplay, int x, int y)
{
    const WarSession *session;
    const WarSimUnit *u0;
    WarExpClass cls;

    if (!gameplay || !gameplay->session ||
        gameplay->gameplay_new != WAR_GAMEPLAY_NEW_EXPERIENCE ||
        gameplay->session->sim.selected_count != 1) {
        return 0;
    }
    session = gameplay->session;
    u0 = &session->sim.units[session->sim.selected[0]];
    if (!u0->active || war_sim_is_building(u0) || u0->exp_is_skeleton ||
        u0->type == 0x1a || !war_gameplay_is_controllable(session, u0) ||
        !war_exp_is_eligible_type(u0->type)) {
        return 0;
    }
    cls = war_exp_class_for_type(u0->type);
    if (!war_exp_class_has_spec_choice(cls) || u0->exp_spec != 0) {
        return 0;
    }
    return x >= STATUS_X + 86 && x < STATUS_X + 134 &&
           y >= STATUS_Y + 45 && y < STATUS_Y + 57;
}

int war_gameplay_hud_exp_autocast_slot_at(const WarGameplay *gameplay, int x,
                                           int y)
{
    const WarSession *session;
    const WarCommandCard *card;
    const WarSimUnit *unit;
    int slot;

    if (!gameplay || !gameplay->session ||
        gameplay->gameplay_new != WAR_GAMEPLAY_NEW_EXPERIENCE ||
        gameplay->session->sim.selected_count != 1) {
        return -1;
    }
    session = gameplay->session;
    unit = &session->sim.units[session->sim.selected[0]];
    if (!war_gameplay_is_controllable(session, unit) ||
        !war_exp_is_eligible_type(unit->type)) {
        return -1;
    }
    card = war_gameplay_active_card(gameplay);
    if (!card) {
        return -1;
    }
    for (slot = 0; slot < card->count; slot++) {
        const WarCommandButton *btn = &card->buttons[slot];
        int ab_slot;
        WarExpAbilityId ab;
        SDL_Rect rect;
        int ix;
        int iy;
        int bw;
        int hit_x;
        int hit_y;

        if (btn->kind != WAR_COMMAND_EXP_ABILITY ||
            !war_command_button_available(&session->sim, unit,
                                          gameplay->command_menu, btn)) {
            continue;
        }
        ab_slot = (int)btn->arg;
        ab = war_exp_ability_for_unit(unit->type, unit->exp_spec,
                                      unit->exp_is_skeleton, ab_slot);
        if (ab == WAR_EXP_AB_NONE) {
            continue;
        }
        rect = war_command_slot_rect(slot);
        ix = rect.x + 2 * HUD_SCALE;
        iy = rect.y + 2 * HUD_SCALE;
        bw = 28 * HUD_SCALE;
        hit_x = ix + bw - 16;
        hit_y = iy;
        if (x >= hit_x && x < ix + bw && y >= hit_y && y < hit_y + 15) {
            return slot;
        }
    }
    return -1;
}

void war_gameplay_hud_render(SDL_Renderer *renderer,
                             const WarGameplay *gameplay)
{
    if (!renderer || !gameplay || !gameplay->session ||
        !gameplay->session->terrain_ready) {
        return;
    }
    if (gameplay->session->score.page == 0) {
        draw_minimap_points(renderer, gameplay);
        draw_minimap_viewport(renderer, gameplay->session);
        draw_minimap_pings(renderer, gameplay);
    }
    draw_status(renderer, gameplay);
    draw_global_production_bar(renderer, gameplay);
    draw_idle_worker_button(renderer, gameplay);
}

int war_gameplay_hud_group_slot_at_count(int x, int y, int selected_count)
{
    if (selected_count > 4) {
        int cols = 3;
        int rows = 2;
        int cw = 44;
        int ch = 40;
        int gx0 = STATUS_X + 6;
        int gy0 = STATUS_Y + 4;
        int slots = selected_count > WAR_SIM_MAX_SELECTED
                        ? WAR_SIM_MAX_SELECTED
                        : selected_count;

        group_grid_layout(slots, &cols, &rows, &cw, &ch, &gx0, &gy0);
        for (int slot = 0; slot < slots; slot++) {
            int col = slot % cols;
            int row = slot / cols;
            int cx = gx0 + col * cw;
            int cy = gy0 + row * ch;

            if (x >= cx && x < cx + cw - 2 && y >= cy && y < cy + ch - 2) {
                return slot;
            }
        }
        return -1;
    }
    return war_gameplay_hud_group_slot_at(x, y);
}

int war_gameplay_hud_group_slot_at(int x, int y)
{
    static const int slot_x[4] = {
        GROUP_ICON_X0, GROUP_ICON_X1, GROUP_ICON_X0, GROUP_ICON_X1
    };
    static const int slot_y[4] = {
        GROUP_ICON_Y0, GROUP_ICON_Y0, GROUP_ICON_Y1, GROUP_ICON_Y1
    };

    for (int slot = 0; slot < 4; slot++) {
        int x0 = STATUS_X + slot_x[slot] * HUD_SCALE;
        int y0 = STATUS_Y + slot_y[slot] * HUD_SCALE;

        if (x >= x0 && x < x0 + GROUP_ICON_W * HUD_SCALE &&
            y >= y0 && y < y0 + GROUP_ICON_H * HUD_SCALE) {
            return slot;
        }
    }
    return -1;
}
