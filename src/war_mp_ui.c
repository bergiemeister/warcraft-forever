#include "war_mp_ui.h"

#include "war_ai.h"
#include "war_archive.h"
#include "war_experience.h"
#include "war_font.h"
#include "war_loc.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint16_t mp_rd16(const unsigned char *p)
{
    return (uint16_t)(p[0] | ((uint16_t)p[1] << 8));
}

static void sanitize_ascii(char *dst, size_t cap, const char *src)
{
    size_t i = 0;

    if (!dst || cap == 0) {
        return;
    }
    if (!src) {
        dst[0] = '\0';
        return;
    }
    while (*src && i + 1 < cap) {
        unsigned char ch = (unsigned char)*src++;

        if (ch >= 32 && ch < 127) {
            dst[i++] = (char)ch;
        } else if (ch == '\t' || ch == '\n' || ch == '\r') {
            dst[i++] = ' ';
        }
    }
    dst[i] = '\0';
}

void war_mp_lobby_state_reset(WarMpLobbyState *st)
{
    if (!st) {
        return;
    }
    memset(st, 0, sizeof(*st));
    snprintf(st->slot_names[0], sizeof(st->slot_names[0]), "P1");
    snprintf(st->slot_names[1], sizeof(st->slot_names[1]), "P2");
    snprintf(st->slot_names[2], sizeof(st->slot_names[2]), "AI 1");
    snprintf(st->slot_names[3], sizeof(st->slot_names[3]), "AI 2");
}

void war_mp_lobby_set_name(WarMpLobbyState *st, int slot, const char *name)
{
    char clean[16];

    if (!st || slot < 0 || slot >= 4) {
        return;
    }
    sanitize_ascii(clean, sizeof(clean), name);
    if (!clean[0]) {
        snprintf(clean, sizeof(clean),
                 slot == 0 ? "P1" : (slot == 1 ? "P2"
                                               : (slot == 2 ? "AI 1" : "AI 2")));
    }
    snprintf(st->slot_names[slot], sizeof(st->slot_names[slot]), "%s", clean);
}

void war_mp_lobby_chat_push(WarMpLobbyState *st, uint8_t sender,
                            const char *text)
{
    char clean[WAR_MP_CHAT_TEXT_MAX + 1];
    int i;

    if (!st || !text) {
        return;
    }
    sanitize_ascii(clean, sizeof(clean), text);
    if (!clean[0]) {
        return;
    }
    if (st->chat_count < WAR_MP_CHAT_MAX_LINES) {
        st->chat[st->chat_count].sender = sender;
        snprintf(st->chat[st->chat_count].text,
                 sizeof(st->chat[st->chat_count].text), "%s", clean);
        st->chat_count++;
    } else {
        for (i = 1; i < WAR_MP_CHAT_MAX_LINES; i++) {
            st->chat[i - 1] = st->chat[i];
        }
        st->chat[WAR_MP_CHAT_MAX_LINES - 1].sender = sender;
        snprintf(st->chat[WAR_MP_CHAT_MAX_LINES - 1].text,
                 sizeof(st->chat[WAR_MP_CHAT_MAX_LINES - 1].text), "%s", clean);
    }
}

void war_mp_lobby_scan_clear(WarMpLobbyState *st)
{
    if (!st) {
        return;
    }
    memset(st->scan_hosts, 0, sizeof(st->scan_hosts));
    st->scan_count = 0;
}

void war_mp_lobby_scan_add(WarMpLobbyState *st, const char *ip, uint16_t port,
                           const char *label, uint32_t now_ms)
{
    int i;
    int target = -1;

    if (!st || !ip || !*ip) {
        return;
    }
    for (i = 0; i < st->scan_count; i++) {
        if (st->scan_hosts[i].valid &&
            strcmp(st->scan_hosts[i].ip, ip) == 0 &&
            st->scan_hosts[i].port == port) {
            target = i;
            break;
        }
    }
    if (target < 0) {
        if (st->scan_count < WAR_MP_SCAN_MAX_HOSTS) {
            target = st->scan_count++;
        } else {
            for (i = 1; i < WAR_MP_SCAN_MAX_HOSTS; i++) {
                st->scan_hosts[i - 1] = st->scan_hosts[i];
            }
            target = WAR_MP_SCAN_MAX_HOSTS - 1;
        }
    }
    st->scan_hosts[target].valid = 1;
    snprintf(st->scan_hosts[target].ip, sizeof(st->scan_hosts[target].ip),
             "%s", ip);
    st->scan_hosts[target].port = port;
    sanitize_ascii(st->scan_hosts[target].label,
                   sizeof(st->scan_hosts[target].label),
                   label ? label : ip);
    st->scan_hosts[target].last_seen_ms = now_ms;
}

void war_mp_online_state_reset(WarMpOnlineState *st)
{
    if (!st) {
        return;
    }
    memset(st, 0, sizeof(*st));
    st->host_mode = 0;
    st->host_public = 1;
    snprintf(st->status, sizeof(st->status), "READY");
}

static int mp_load_combined_palette(uint8_t out[WAR_PALETTE_SIZE],
                                    const unsigned char *war, size_t war_size,
                                    unsigned int base_id, unsigned int race_id)
{
    unsigned char *base_pal;
    unsigned char *race_pal;
    size_t base_sz = 0;
    size_t race_sz = 0;

    if (!out || !war) {
        return 0;
    }
    memset(out, 0, WAR_PALETTE_SIZE);
    base_pal = war_load_resource(war, war_size, base_id, &base_sz);
    race_pal = war_load_resource(war, war_size, race_id, &race_sz);
    if (!base_pal || base_sz < 384u) {
        free(base_pal);
        free(race_pal);
        return 0;
    }
    memcpy(out, base_pal, 384u);
    if (race_pal && race_sz >= 384u) {
        memcpy(out + 384u, race_pal, 384u);
    }
    free(base_pal);
    free(race_pal);
    return 1;
}

int war_mp_assets_init(WarMpAssets *assets, const unsigned char *war,
                       size_t war_size)
{
    if (!assets || !war) {
        return 0;
    }
    memset(assets, 0, sizeof(*assets));
    if (!mp_load_combined_palette(assets->icon_palette, war, war_size, 0xc1u,
                                  0xd4u)) {
        return 0;
    }
    if (!war_grp_load(&assets->icons, war, war_size, 0x16bu)) {
        return 0;
    }
    assets->ready = 1;
    return 1;
}

void war_mp_assets_free(WarMpAssets *assets)
{
    if (!assets) {
        return;
    }
    war_grp_free(&assets->icons);
    memset(assets, 0, sizeof(*assets));
}

int war_mp_map_preview_load(WarMpMapPreview *prev, const unsigned char *war,
                            size_t war_size, unsigned int scenario_id,
                            int is_lan, int is_random,
                            const WarLanConfig *lan_cfg)
{
    unsigned char *scenario = NULL;
    size_t scenario_size = 0;
    WarTerrain terrain;
    unsigned int pixels_id;
    unsigned int palette_id;
    int tile;

    if (!prev) {
        return 0;
    }
    memset(prev, 0, sizeof(*prev));
    prev->scenario_id = scenario_id;
    prev->is_lan = is_lan ? 1 : 0;
    prev->is_random = is_random ? 1 : 0;
    if (is_random || !war || scenario_id == 0) {
        prev->loaded = 1;
        return 1;
    }
    scenario = war_load_resource(war, war_size, scenario_id, &scenario_size);
    if (!scenario || scenario_size < 0xda) {
        free(scenario);
        return 0;
    }
    if (!war_terrain_load(&terrain, war, war_size, scenario, scenario_size)) {
        free(scenario);
        return 0;
    }
    pixels_id = mp_rd16(scenario + 0xd6);
    palette_id = mp_rd16(scenario + 0xd8);
    if (pixels_id == 0xc0u) {
        prev->terrain_kind = 0;
    } else if (pixels_id == 0xc3u) {
        prev->terrain_kind = 1;
    } else {
        prev->terrain_kind = 2;
    }
    if (!mp_load_combined_palette(prev->palette, war, war_size, palette_id,
                                  0xd4u)) {
        if (terrain.palette && terrain.palette_size >= 384u) {
            memcpy(prev->palette, terrain.palette, 384u);
        }
    }
    for (tile = 0; tile < WAR_MAP_TILES; tile++) {
        uint16_t tile_word = terrain.tiles[tile];
        uint16_t cell;
        size_t base;

        if (!terrain.quads || !terrain.pixels) {
            prev->tiles[tile] = 0;
            continue;
        }
        cell = mp_rd16(terrain.quads + (size_t)(tile_word & 0x7ffu) * 8u);
        base = ((cell & 0xffe0u) >> 5) * 64u;
        if (base + 0x3fu < terrain.pixels_size) {
            prev->tiles[tile] = terrain.pixels[base + 0x3fu];
        } else {
            prev->tiles[tile] = 0;
        }
    }
    if (is_lan && lan_cfg) {
        war_scenario_units_parse_lan(&prev->units, scenario, scenario_size,
                                     lan_cfg->active, lan_cfg->race, 1u);
    } else {
        war_scenario_units_parse(&prev->units, scenario, scenario_size, 0);
    }
    {
        int i;

        for (i = 0; i < prev->units.count; i++) {
            if (prev->units.units[i].type == WAR_SIM_GOLD_MINE_TYPE) {
                prev->mine_count++;
            } else {
                prev->unit_count++;
            }
        }
    }
    if (scenario_size > 0x96u) {
        uint16_t obj_off = mp_rd16(scenario + 0x94);

        if (obj_off > 0 && obj_off < scenario_size) {
            sanitize_ascii(prev->objective_hint, sizeof(prev->objective_hint),
                           (const char *)(scenario + obj_off));
        }
    }
    war_terrain_free(&terrain);
    free(scenario);
    prev->loaded = 1;
    return 1;
}

static void fill_rect(SDL_Renderer *r, int x, int y, int w, int h, int scale,
                      uint8_t cr, uint8_t cg, uint8_t cb)
{
    SDL_Rect rect = {x * scale, y * scale, w * scale, h * scale};

    SDL_SetRenderDrawColor(r, cr, cg, cb, 255);
    SDL_RenderFillRect(r, &rect);
}

static void fill_rect_alpha(SDL_Renderer *r, int x, int y, int w, int h,
                            int scale, uint8_t cr, uint8_t cg, uint8_t cb,
                            uint8_t ca)
{
    SDL_Rect rect = {x * scale, y * scale, w * scale, h * scale};

    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(r, cr, cg, cb, ca);
    SDL_RenderFillRect(r, &rect);
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_NONE);
}

static void draw_rect(SDL_Renderer *r, int x, int y, int w, int h, int scale,
                      uint8_t cr, uint8_t cg, uint8_t cb)
{
    SDL_Rect rect = {x * scale, y * scale, w * scale, h * scale};

    SDL_SetRenderDrawColor(r, cr, cg, cb, 255);
    SDL_RenderDrawRect(r, &rect);
}

static void draw_bevel_panel(SDL_Renderer *r, int x, int y, int w, int h,
                             int scale, uint8_t br, uint8_t bg, uint8_t bb,
                             uint8_t ac_r, uint8_t ac_g, uint8_t ac_b)
{
    fill_rect_alpha(r, x, y, w, h, scale, br, bg, bb, 212);
    draw_rect(r, x, y, w, h, scale, ac_r, ac_g, ac_b);
    if (w > 4 && h > 4) {
        draw_rect(r, x + 1, y + 1, w - 2, h - 2, scale, 28, 22, 16);
    }
}

static int fit_score_percent(const char *text, int max_w, int base_pct,
                             int scale)
{
    int w1x;
    int pct;

    if (!text || !*text || max_w <= 0) {
        return base_pct;
    }
    w1x = war_font_score_text_width(text, 1);
    pct = base_pct;
    if (w1x > 0 && w1x * pct / (scale * 100) > max_w) {
        pct = max_w * scale * 100 / w1x;
        if (pct < 70) {
            pct = 70;
        }
    }
    return pct;
}

static void draw_score_text(SDL_Renderer *r, const WarUiRenderer *ui, int x,
                            int y, const char *text, int focus, int scale,
                            int percent)
{
    if (!text || !*text) {
        return;
    }
    if (percent == 100) {
        war_draw_score_text_ui(r, text, x * scale, y * scale, scale,
                               ui->palette, focus);
    } else {
        war_draw_score_text_ui_percent(r, text, x * scale, y * scale,
                                       percent, ui->palette, focus);
    }
}

static void draw_score_fit(SDL_Renderer *r, const WarUiRenderer *ui, int x,
                           int y, int max_w, const char *text, int focus,
                           int scale)
{
    int pct;

    if (!text || !*text) {
        return;
    }
    pct = fit_score_percent(text, max_w, scale * 100, scale);
    war_draw_score_text_ui_percent(r, text, x * scale, y * scale, pct,
                                   ui->palette, focus);
}

static void draw_score_centered(SDL_Renderer *r, const WarUiRenderer *ui,
                                int cx, int y, const char *text, int focus,
                                int scale)
{
    int w;

    if (!text || !*text) {
        return;
    }
    w = war_font_score_text_width(text, scale) / scale;
    war_draw_score_text_ui(r, text, (cx - w / 2) * scale, y * scale, scale,
                           ui->palette, focus);
}

static void draw_score_centered_fit(SDL_Renderer *r, const WarUiRenderer *ui,
                                    int cx, int y, int max_w, const char *text,
                                    int focus, int scale)
{
    int pct;
    int w;

    if (!text || !*text) {
        return;
    }
    pct = fit_score_percent(text, max_w, scale * 100, scale);
    w = war_font_score_text_width(text, 1) * pct / (scale * 100);
    if (w > max_w) {
        w = max_w;
    }
    war_draw_score_text_ui_percent(r, text, (cx - w / 2) * scale, y * scale,
                                   pct, ui->palette, focus);
}

static void draw_score_right_fit(SDL_Renderer *r, const WarUiRenderer *ui,
                                 int rx, int y, int max_w, const char *text,
                                 int focus, int scale)
{
    int pct;
    int w;

    if (!text || !*text) {
        return;
    }
    pct = fit_score_percent(text, max_w, scale * 100, scale);
    w = war_font_score_text_width(text, 1) * pct / (scale * 100);
    if (w > max_w) {
        w = max_w;
    }
    war_draw_score_text_ui_percent(r, text, (rx - w) * scale, y * scale, pct,
                                   ui->palette, focus);
}

static void draw_text_fit(SDL_Renderer *r, const WarUiRenderer *ui, int x,
                          int y, int max_w, const char *text, int focus,
                          int scale, int base_pct)
{
    int pct;
    int w1x;

    if (!text || !*text) {
        return;
    }
    w1x = war_font_text_width(text, 1);
    pct = base_pct;
    if (w1x > 0 && max_w > 0 && w1x * pct / (scale * 100) > max_w) {
        pct = max_w * scale * 100 / w1x;
        if (pct < 80) {
            pct = 80;
        }
    }
    war_draw_text_ui_percent(r, text, x * scale, y * scale, pct, ui->palette,
                             focus);
}

static void draw_font_centered(SDL_Renderer *r, const WarUiRenderer *ui,
                               int cx, int y, const char *text, int focus,
                               int scale, int pct)
{
    int w;

    if (!text || !*text) {
        return;
    }
    w = war_font_text_width(text, scale) * pct / (100 * scale);
    war_draw_text_ui_percent(r, text, (cx - w / 2) * scale, y * scale, pct,
                             ui->palette, focus);
}

static void draw_styled_btn(SDL_Renderer *r, const WarUiRenderer *ui,
                            const WarDialog *dlg, int idx, int hover,
                            int highlight, int active_toggle, int scale)
{
    const WarDialogItem *it = &dlg->items[idx];
    int focus = (idx == hover || idx == highlight);
    const char *label = war_loc_translate_en(war_dialog_item_text(dlg, idx));
    const WarBitmap *art = NULL;

    if (it->art) {
        unsigned int art_id = focus ? it->art_pressed : it->art;
        art = war_ui_bitmap(ui, art_id);
        if (!art) {
            art = war_ui_bitmap(ui, it->art);
        }
    }
    if (art && art->w == it->w && art->h == it->h) {
        war_bitmap_draw_ui(r, art, it->x * scale, it->y * scale, ui->palette,
                           scale);
    } else {
        uint8_t br = focus ? 56 : (active_toggle ? 28 : 26);
        uint8_t bg = focus ? 44 : (active_toggle ? 54 : 22);
        uint8_t bb = focus ? 26 : (active_toggle ? 30 : 18);
        uint8_t er = focus ? 240 : (active_toggle ? 84 : 156);
        uint8_t eg = focus ? 204 : (active_toggle ? 216 : 128);
        uint8_t eb = focus ? 92 : (active_toggle ? 104 : 60);

        fill_rect_alpha(r, it->x, it->y, it->w, it->h, scale, br, bg, bb, 232);
        draw_rect(r, it->x, it->y, it->w, it->h, scale, er, eg, eb);
        if (active_toggle) {
            fill_rect(r, it->x + 1, it->y + 1, 2, it->h - 2, scale, 72, 212,
                      96);
        }
    }
    if (label && *label) {
        int pct = it->text_scale ? it->text_scale : 140;
        int w1x = war_font_text_width(label, 1);
        int max_w = it->w - 4;
        int tw;
        int th;
        int tx;
        int ty;

        if (w1x > 0 && max_w > 0 && w1x * pct / (scale * 100) > max_w) {
            pct = max_w * scale * 100 / w1x;
            if (pct < 75) {
                pct = 75;
            }
        }
        tw = w1x * pct / (scale * 100);
        th = 8 * pct / (scale * 100);
        tx = it->x + (it->w - tw) / 2;
        ty = it->y + (it->h - th) / 2;
        if (tx < it->x + 2) {
            tx = it->x + 2;
        }
        war_draw_text_ui_percent(r, label, tx * scale, ty * scale, pct,
                                 ui->palette, focus || active_toggle);
    }
}

static void draw_mp_backdrop(SDL_Renderer *r, const WarUiRenderer *ui,
                             int scale)
{
    const WarBitmap *top;
    const WarBitmap *body;

    SDL_SetRenderDrawColor(r, 0, 0, 0, 255);
    SDL_RenderClear(r);
    top = war_ui_bitmap(ui, 0x104);
    body = war_ui_bitmap(ui, 0xf5);
    if (top) {
        war_bitmap_draw_ui(r, top, 0, 0, ui->palette, scale);
    }
    if (body) {
        war_bitmap_draw_ui(r, body, 0, 70 * scale, ui->palette, scale);
    }
}

static void draw_frame_header(SDL_Renderer *r, const WarUiRenderer *ui,
                              const char *title, const char *right_text,
                              int title_max_w, int right_max_w, int scale)
{
    draw_mp_backdrop(r, ui, scale);
    fill_rect_alpha(r, 2, 2, 316, 196, scale, 10, 9, 7, 168);
    draw_rect(r, 2, 2, 316, 196, scale, 140, 110, 48);
    draw_rect(r, 4, 4, 312, 192, scale, 208, 170, 76);

    fill_rect_alpha(r, 5, 5, 310, 18, scale, 26, 20, 14, 224);
    fill_rect(r, 5, 22, 310, 1, scale, 208, 170, 76);
    if (title && *title) {
        draw_text_fit(r, ui, 8, 8, title_max_w, title, 1, scale, 145);
    }
    if (right_text && *right_text) {
        draw_score_right_fit(r, ui, 313, 10, right_max_w, right_text, 0, scale);
    }
}

static void draw_unit_icon_box(SDL_Renderer *r, const WarMpAssets *assets,
                               int x, int y, unsigned int frame_id,
                               uint8_t ac_r, uint8_t ac_g, uint8_t ac_b,
                               int scale)
{
    fill_rect(r, x, y, 16, 12, scale, 16, 14, 12);
    draw_rect(r, x, y, 16, 12, scale, ac_r, ac_g, ac_b);
    if (assets && assets->ready && frame_id < assets->icons.frame_count) {
        war_grp_draw(r, &assets->icons, frame_id, (x + 1) * scale,
                     (y + 1) * scale, assets->icon_palette, 0, 1);
    }
}

static void draw_map_preview_box(SDL_Renderer *r, const WarUiRenderer *ui,
                                 const WarMpMapPreview *prev, int x, int y,
                                 int w, int h, int is_lan,
                                 const WarLanConfig *cfg, const char *title,
                                 const char *sub1, const char *sub2, int scale)
{
    int mx = x + (w - WAR_MAP_SIZE) / 2;
    int my = y + 11;
    int row;
    int col;

    draw_bevel_panel(r, x, y, w, h, scale, 20, 17, 13, 168, 136, 62);
    draw_score_centered(r, ui, x + w / 2, y + 3,
                        war_loc_get("ui.mp_ui.map_preview", "MAP PREVIEW"), 1,
                        scale);

    draw_rect(r, mx - 1, my - 1, WAR_MAP_SIZE + 2, WAR_MAP_SIZE + 2, scale, 212,
              176, 80);
    if (!prev || !prev->loaded || prev->is_random) {
        fill_rect(r, mx, my, WAR_MAP_SIZE, WAR_MAP_SIZE, scale, 24, 28, 22);
        draw_font_centered(r, ui, mx + WAR_MAP_SIZE / 2, my + 20, "?", 1, scale,
                           240);
        draw_score_centered(r, ui, mx + WAR_MAP_SIZE / 2, my + 42,
                            war_loc_get("ui.custom.random", "RANDOM"), 0,
                            scale);
    } else {
        int i;

        for (row = 0; row < WAR_MAP_SIZE; row++) {
            for (col = 0; col < WAR_MAP_SIZE; col++) {
                unsigned char idx = prev->tiles[row * WAR_MAP_SIZE + col];
                uint8_t cr = (uint8_t)(prev->palette[idx * 3u + 0u] << 2);
                uint8_t cg = (uint8_t)(prev->palette[idx * 3u + 1u] << 2);
                uint8_t cb = (uint8_t)(prev->palette[idx * 3u + 2u] << 2);

                fill_rect(r, mx + col, my + row, 1, 1, scale, cr, cg, cb);
            }
        }
        for (i = 0; i < prev->units.count; i++) {
            const WarUnit *u = &prev->units.units[i];
            int ux = (int)(u->px >> 4);
            int uy = (int)(u->py >> 4);
            uint8_t cr = 224;
            uint8_t cg = 56;
            uint8_t cb = 48;

            if (ux < 0 || ux >= WAR_MAP_SIZE || uy < 0 || uy >= WAR_MAP_SIZE) {
                continue;
            }
            if (u->type == WAR_SIM_GOLD_MINE_TYPE) {
                cr = 248;
                cg = 216;
                cb = 48;
                fill_rect(r, mx + ux, my + uy, 2, 2, scale, cr, cg, cb);
                continue;
            }
            if (u->owner == 0) {
                cr = 48;
                cg = 232;
                cb = 80;
            } else if (is_lan && u->owner == 1) {
                cr = 48;
                cg = 220;
                cb = 248;
            } else if (is_lan && cfg && u->owner < 4 &&
                       cfg->team[u->owner] == cfg->team[0]) {
                cr = 48;
                cg = 220;
                cb = 248;
            } else if (u->owner == 4) {
                cr = 180;
                cg = 180;
                cb = 180;
            }
            fill_rect(r, mx + ux, my + uy, 2, 2, scale, cr, cg, cb);
        }
    }

    if (title && *title) {
        draw_score_centered_fit(r, ui, x + w / 2, my + WAR_MAP_SIZE + 4, w - 6,
                                title, 1, scale);
    }
    if (sub1 && *sub1) {
        draw_score_centered_fit(r, ui, x + w / 2, my + WAR_MAP_SIZE + 13, w - 6,
                                sub1, 0, scale);
    }
    if (sub2 && *sub2) {
        draw_score_centered_fit(r, ui, x + w / 2, my + WAR_MAP_SIZE + 22, w - 6,
                                sub2, 0, scale);
    }
}

static void draw_chat_panel(SDL_Renderer *r, const WarUiRenderer *ui,
                            const WarDialog *dlg, int chat_item_idx, int hover,
                            int highlight, const WarMpLobbyState *st, int x,
                            int y, int w, int h, int scale)
{
    int i;
    char line[80];

    draw_bevel_panel(r, x, y, w, h, scale, 16, 14, 11, 136, 112, 54);
    for (i = 0; i < WAR_MP_CHAT_MAX_LINES - 1 && st && i < st->chat_count;
         i++) {
        int src = st->chat_count > (WAR_MP_CHAT_MAX_LINES - 1)
                      ? st->chat_count - (WAR_MP_CHAT_MAX_LINES - 1) + i
                      : i;
        const WarMpChatLine *cl = &st->chat[src];
        const char *tag = "SYS";

        if (cl->sender == 1) {
            tag = st->slot_names[0][0] ? st->slot_names[0] : "P1";
            fill_rect(r, x + 4, y + 5 + i * 10, 2, 5, scale, 48, 224, 80);
        } else if (cl->sender == 2) {
            tag = st->slot_names[1][0] ? st->slot_names[1] : "P2";
            fill_rect(r, x + 4, y + 5 + i * 10, 2, 5, scale, 48, 216, 244);
        } else {
            fill_rect(r, x + 4, y + 5 + i * 10, 2, 5, scale, 224, 184, 72);
        }
        snprintf(line, sizeof(line), "[%s] %s", tag, cl->text);
        draw_score_fit(r, ui, x + 9, y + 4 + i * 10, w - 13, line,
                       cl->sender == 0 ? 1 : 0, scale);
    }
    if (!st || st->chat_count == 0) {
        draw_score_fit(
            r, ui, x + 8, y + 14, w - 16,
            war_loc_get("ui.mp_ui.chat_empty", "LOBBY CHAT READY - SAY HI!"), 0,
            scale);
    }

    if (chat_item_idx >= 0 && chat_item_idx < dlg->count) {
        const WarDialogItem *it = &dlg->items[chat_item_idx];
        int focus = (chat_item_idx == hover || chat_item_idx == highlight ||
                     (st && st->chat_editing));

        fill_rect_alpha(r, it->x, it->y, it->w, it->h, scale,
                        (st && st->chat_editing) ? 34 : 22,
                        (st && st->chat_editing) ? 28 : 19,
                        (st && st->chat_editing) ? 20 : 15, 232);
        draw_rect(r, it->x, it->y, it->w, it->h, scale,
                  focus ? 236 : 136, focus ? 200 : 110, focus ? 88 : 54);
        if (st && st->chat_editing) {
            snprintf(line, sizeof(line), "SAY: %s_", st->chat_input);
        } else {
            snprintf(line, sizeof(line), "%s",
                     war_loc_get("ui.mp_ui.chat_prompt",
                                 "CLICK OR [T] TO CHAT..."));
        }
        draw_score_fit(r, ui, it->x + 4, it->y + 4, it->w - 8, line,
                       st && st->chat_editing ? 1 : 0, scale);
    }
}

static int find_item_by_code(const WarDialog *dlg, uint16_t code)
{
    int i;

    if (!dlg) {
        return -1;
    }
    for (i = 0; i < dlg->count; i++) {
        if (dlg->items[i].code == code) {
            return i;
        }
    }
    return -1;
}

void war_mp_render_hub(SDL_Renderer *renderer, const WarUiRenderer *ui,
                       const WarMpAssets *assets, const WarDialog *dialog,
                       int hover, int highlight, const char *local_ip,
                       const char *player_name, int name_editing,
                       const char *notice, int scale)
{
    char hdr[64];
    char nbuf[40];
    int i;
    int name_idx;
    static const char *const titles[2] = {"LAN", "ONLINE"};
    static const char *const title_keys[2] = {"ui.mp_ui.conn_lan_title",
                                              "ui.mp_ui.conn_online_title"};
    static const char *const badges[2] = {"LOCAL NETWORK", "INTERNET RELAY"};
    static const char *const badge_keys[2] = {"ui.mp_ui.conn_lan_badge",
                                              "ui.mp_ui.conn_online_badge"};
    static const char *const desc1[2] = {"CO-OP & SKIRMISH",
                                         "CO-OP & SKIRMISH"};
    static const char *const desc1_keys[2] = {"ui.mp_ui.conn_lan_d1",
                                              "ui.mp_ui.conn_online_d1"};
    static const char *const desc2[2] = {"DIRECT IP OR LAN SCAN",
                                         "ROOM CODES & BROWSER"};
    static const char *const desc2_keys[2] = {"ui.mp_ui.conn_lan_d2",
                                              "ui.mp_ui.conn_online_d2"};
    static const char *const desc3[2] = {"NO INTERNET NEEDED",
                                         "NO PORT FORWARDING"};
    static const char *const desc3_keys[2] = {"ui.mp_ui.conn_lan_d3",
                                              "ui.mp_ui.conn_online_d3"};

    if (!renderer || !ui || !dialog || scale < 1) {
        return;
    }
    draw_mp_backdrop(renderer, ui, scale);

    /* Compact translucent bar below Warcraft logo (y=47..65) */
    draw_bevel_panel(renderer, 8, 47, 304, 18, scale, 18, 15, 12, 196, 160, 72);
    draw_text_fit(renderer, ui, 13, 51, 84,
                  war_loc_get("ui.mp.title", "MULTIPLAYER"), 1, scale, 135);
    snprintf(hdr, sizeof(hdr), "IP: %s",
             local_ip && *local_ip ? local_ip : "127.0.0.1");
    draw_score_right_fit(renderer, ui, 307, 53, 86, hdr, 0, scale);

    name_idx = find_item_by_code(dialog, 6u);
    if (name_idx >= 0) {
        const WarDialogItem *nit = &dialog->items[name_idx];
        int nfocus = (name_idx == hover || name_idx == highlight || name_editing);

        fill_rect_alpha(renderer, nit->x, nit->y, nit->w, nit->h, scale,
                        name_editing ? 36 : 24, name_editing ? 30 : 20,
                        name_editing ? 20 : 15, 232);
        draw_rect(renderer, nit->x, nit->y, nit->w, nit->h, scale,
                  nfocus ? 240 : 152, nfocus ? 204 : 122, nfocus ? 88 : 56);
        snprintf(nbuf, sizeof(nbuf), "%s %s%s",
                 war_loc_get("ui.mp_ui.name_label", "NAME:"),
                 player_name && *player_name ? player_name : "PLAYER",
                 name_editing ? "_" : "");
        draw_score_fit(renderer, ui, nit->x + 4, nit->y + 4, nit->w - 8, nbuf,
                       name_editing || nfocus, scale);
    }

    for (i = 0; i < dialog->count; i++) {
        const WarDialogItem *it = &dialog->items[i];
        int focus = (i == hover || i == highlight);

        if (it->code == 6u) {
            continue;
        }
        if (i < 2) {
            uint8_t br = focus ? 44 : 22;
            uint8_t bg = focus ? 40 : 20;
            uint8_t bb = focus ? 24 : 16;
            uint8_t er = focus ? 240 : 186;
            uint8_t eg = focus ? 204 : 152;
            uint8_t eb = focus ? 92 : 68;

            draw_bevel_panel(renderer, it->x, it->y, it->w, it->h, scale, br,
                             bg, bb, er, eg, eb);
            if (i == 0) {
                fill_rect(renderer, it->x + 1, it->y + 1, it->w - 2, 2, scale,
                          48, 212, 80);
                draw_unit_icon_box(renderer, assets, it->x + 8, it->y + 8, 0u,
                                   48, 212, 80, scale);
            } else {
                fill_rect(renderer, it->x + 1, it->y + 1, it->w - 2, 2, scale,
                          232, 184, 56);
                draw_unit_icon_box(renderer, assets, it->x + 8, it->y + 8,
                                   0x1au, 232, 184, 56, scale);
            }
            draw_text_fit(renderer, ui, it->x + 28, it->y + 8, it->w - 36,
                          war_loc_get(title_keys[i], titles[i]), 1, scale, 145);
            draw_score_fit(renderer, ui, it->x + 28, it->y + 19, it->w - 36,
                           war_loc_get(badge_keys[i], badges[i]), 1, scale);
            fill_rect(renderer, it->x + 8, it->y + 32, it->w - 16, 1, scale,
                      96, 78, 40);
            draw_score_fit(renderer, ui, it->x + 10, it->y + 39, it->w - 20,
                           war_loc_get(desc1_keys[i], desc1[i]), 1, scale);
            draw_score_fit(renderer, ui, it->x + 10, it->y + 52, it->w - 20,
                           war_loc_get(desc2_keys[i], desc2[i]), 0, scale);
            draw_score_fit(renderer, ui, it->x + 10, it->y + 65, it->w - 20,
                           war_loc_get(desc3_keys[i], desc3[i]), 0, scale);
        } else {
            draw_styled_btn(renderer, ui, dialog, i, hover, highlight, 0,
                            scale);
        }
    }
    if (notice && *notice) {
        draw_score_centered_fit(renderer, ui, 160, 166, 300, notice, 1, scale);
    }
}

void war_mp_render_mode_select(SDL_Renderer *renderer, const WarUiRenderer *ui,
                               const WarMpAssets *assets,
                               const WarDialog *dialog, int hover,
                               int highlight, int is_online,
                               const char *local_ip, const char *player_name,
                               const char *notice, int scale)
{
    char hdr[64];
    int i;

    if (!renderer || !ui || !dialog || scale < 1) {
        return;
    }
    if (is_online) {
        snprintf(hdr, sizeof(hdr), "%s",
                 player_name && *player_name ? player_name : "PLAYER");
    } else {
        snprintf(hdr, sizeof(hdr), "%s | IP:%s",
                 player_name && *player_name ? player_name : "PLAYER",
                 local_ip && *local_ip ? local_ip : "127.0.0.1");
    }
    draw_frame_header(renderer, ui,
                      is_online ? war_loc_get("ui.mp_ui.mode_online_hdr",
                                              "ONLINE MULTIPLAYER")
                                : war_loc_get("ui.mp_ui.mode_lan_hdr",
                                              "LAN MULTIPLAYER"),
                      hdr, 140, 160, scale);

    for (i = 0; i < dialog->count; i++) {
        const WarDialogItem *it = &dialog->items[i];
        int focus = (i == hover || i == highlight);

        if (it->code == 1u || it->code == 2u) {
            int is_skirm = (it->code == 2u);
            uint8_t br = focus ? 44 : 22;
            uint8_t bg = focus ? 40 : 20;
            uint8_t bb = focus ? 24 : 16;
            uint8_t er = focus ? 240 : 186;
            uint8_t eg = focus ? 204 : 152;
            uint8_t eb = focus ? 92 : 68;

            draw_bevel_panel(renderer, it->x, it->y, it->w, it->h, scale, br,
                             bg, bb, er, eg, eb);
            if (!is_skirm) {
                fill_rect(renderer, it->x + 1, it->y + 1, it->w - 2, 2, scale,
                          48, 212, 80);
                draw_unit_icon_box(renderer, assets, it->x + 8, it->y + 8, 0u,
                                   48, 212, 80, scale);
                draw_text_fit(renderer, ui, it->x + 28, it->y + 8, it->w - 36,
                              war_loc_get("ui.mp_ui.hub_coop_title",
                                          "CO-OP CAMPAIGN"),
                              1, scale, 130);
                draw_score_fit(renderer, ui, it->x + 28, it->y + 19, it->w - 36,
                               war_loc_get("ui.mp_ui.hub_coop_badge",
                                           "2P TEAM"),
                               1, scale);
                fill_rect(renderer, it->x + 8, it->y + 32, it->w - 16, 1, scale,
                          96, 78, 40);
                draw_score_fit(renderer, ui, it->x + 10, it->y + 38, it->w - 20,
                               war_loc_get("ui.mp_ui.hub_coop_d1",
                                           "PLAY BOTH CAMPAIGNS"),
                               0, scale);
                draw_score_fit(
                    renderer, ui, it->x + 10, it->y + 50, it->w - 20,
                    is_online ? war_loc_get("ui.mp_ui.mode_coop_onl",
                                            "ONLINE WITH ROOM CODES")
                              : war_loc_get("ui.mp_ui.hub_coop_d2",
                                            "TOGETHER IN LOCKSTEP"),
                    0, scale);
            } else {
                fill_rect(renderer, it->x + 1, it->y + 1, it->w - 2, 2, scale,
                          48, 204, 240);
                draw_unit_icon_box(renderer, assets, it->x + 8, it->y + 8, 1u,
                                   48, 204, 240, scale);
                draw_text_fit(renderer, ui, it->x + 28, it->y + 8, it->w - 36,
                              war_loc_get("ui.mp_ui.mode_skirm_title",
                                          "SKIRMISH"),
                              1, scale, 130);
                draw_score_fit(renderer, ui, it->x + 28, it->y + 19, it->w - 36,
                               war_loc_get("ui.mp_ui.hub_lan_badge",
                                           "UP TO 4 SLOTS"),
                               1, scale);
                fill_rect(renderer, it->x + 8, it->y + 32, it->w - 16, 1, scale,
                          96, 78, 40);
                draw_score_fit(renderer, ui, it->x + 10, it->y + 38, it->w - 20,
                               war_loc_get("ui.mp_ui.hub_lan_d1",
                                           "CUSTOM 4-SLOT SKIRMISH"),
                               0, scale);
                draw_score_fit(
                    renderer, ui, it->x + 10, it->y + 50, it->w - 20,
                    is_online ? war_loc_get("ui.mp_ui.mode_skirm_onl",
                                            "1V1, 2P OR VS AI ONLINE")
                              : war_loc_get("ui.mp_ui.hub_lan_d2",
                                            "2P + 2 AI OR SOLO VS AI"),
                    0, scale);
            }
        } else if (it->code == 3u) {
            draw_bevel_panel(renderer, it->x, it->y, it->w, it->h, scale,
                             focus ? 38 : 18, focus ? 32 : 16, focus ? 24 : 14,
                             focus ? 220 : 104, focus ? 184 : 88,
                             focus ? 80 : 52);
            draw_unit_icon_box(renderer, assets, it->x + 8, it->y + 10, 0x0au,
                               128, 108, 64, scale);
            draw_text_fit(renderer, ui, it->x + 30, it->y + 7, 130,
                          war_loc_get("ui.mp_ui.hub_ranked_title",
                                      "RANKED (SOON)"),
                          focus ? 1 : 0, scale, 120);
            draw_score_fit(renderer, ui, it->x + 30, it->y + 18, 160,
                           war_loc_get("ui.mp_ui.hub_ranked_d1",
                                       "SEASONAL 1V1 & 2V2"),
                           0, scale);
            draw_score_right_fit(renderer, ui, it->x + it->w - 10, it->y + 13,
                                 90,
                                 war_loc_get("ui.mp_ui.hub_ranked_d2",
                                             "COMPETITIVE LADDER"),
                                 0, scale);
        } else {
            draw_styled_btn(renderer, ui, dialog, i, hover, highlight, 0,
                            scale);
        }
    }
    if (notice && *notice) {
        draw_score_centered_fit(renderer, ui, 160, 163, 300, notice, 1, scale);
    }
}

void war_mp_render_online_browser(SDL_Renderer *renderer,
                                  const WarUiRenderer *ui,
                                  const WarMpAssets *assets,
                                  const WarDialog *dialog, int hover,
                                  int highlight, const WarMpOnlineState *st,
                                  const char *player_name, int scale)
{
    char hdr[48];
    int i;

    if (!renderer || !ui || !dialog || !st || scale < 1) {
        return;
    }
    snprintf(hdr, sizeof(hdr), "%s",
             player_name && *player_name ? player_name : "PLAYER");
    draw_frame_header(
        renderer, ui,
        st->host_mode == 0 ? war_loc_get("ui.coop.online_title", "ONLINE CO-OP")
                           : war_loc_get("ui.lan.online_title",
                                         "ONLINE SKIRMISH"),
        hdr, 170, 100, scale);

    /* Left Host & Code Panel (x=8, y=26, w=146, h=167) */
    draw_bevel_panel(renderer, 8, 26, 146, 167, scale, 18, 16, 13, 168, 136,
                     62);
    fill_rect(renderer, 9, 27, 144, 2, scale, 232, 184, 56);
    draw_unit_icon_box(renderer, assets, 13, 32, st->host_mode ? 1u : 0u, 232,
                       184, 56, scale);
    draw_score_fit(renderer, ui, 32, 34, 116,
                   war_loc_get("ui.online.host_section", "CREATE ROOM"), 1,
                   scale);

    fill_rect(renderer, 14, 94, 134, 1, scale, 96, 78, 40);
    draw_score_fit(renderer, ui, 14, 102, 134,
                   war_loc_get("ui.online.join_code_hdr", "JOIN BY ROOM CODE"),
                   1, scale);
    draw_score_text(renderer, ui, 14, 118, "CODE:", 0, scale, 100);

    /* Right Public Rooms Panel (x=158, y=26, w=154, h=167) */
    draw_bevel_panel(renderer, 158, 26, 154, 167, scale, 18, 16, 13, 152, 122,
                     56);
    fill_rect(renderer, 159, 27, 152, 2, scale, 48, 204, 240);
    draw_score_fit(renderer, ui, 164, 34, 94,
                   war_loc_get("ui.online.rooms_hdr", "PUBLIC ROOMS"), 1,
                   scale);
    if (st->room_count == 0) {
        draw_score_centered_fit(
            renderer, ui, 235, 104, 142,
            war_loc_get("ui.online.no_rooms", "NO PUBLIC ROOMS"), 0, scale);
    }

    draw_score_centered_fit(renderer, ui, 235, 178, 144,
                            war_loc_translate_en(st->status), 1, scale);

    /* Interactive Buttons & Inputs */
    for (i = 0; i < dialog->count; i++) {
        const WarDialogItem *it = &dialog->items[i];
        int active_toggle = 0;

        if (it->code == 264u && st->code_editing) {
            active_toggle = 1;
        } else if (it->code == 262u && st->host_public) {
            active_toggle = 1;
        }
        draw_styled_btn(renderer, ui, dialog, i, hover, highlight,
                        active_toggle, scale);
    }
}

static const char *mp_gameplay_short(int gameplay_mode)
{
    if (gameplay_mode >= WAR_GAMEPLAY_NEW_EXPERIENCE) {
        return "NEW EXP";
    }
    if (gameplay_mode == WAR_GAMEPLAY_CLASSIC) {
        return "CLASSIC";
    }
    return "NEW";
}

void war_mp_render_coop_lobby(
    SDL_Renderer *renderer, const WarUiRenderer *ui, const WarMpAssets *assets,
    const WarDialog *dialog, int hover, int highlight,
    const WarMpLobbyState *st, const WarMpMapPreview *prev, int role_host,
    int hosting, int joining, int connected, unsigned int race,
    unsigned int mission, uint8_t diff, int pop_limit, int speed,
    int gameplay_mode, const char *local_ip, const char *join_ip,
    int ip_editing, unsigned int port, const char *online_code,
    const char *status_text, const char *scan_text, const char *mission_name,
    int scale)
{
    char hdr[64];
    char buf[96];
    const char *terrain_str = "FOREST";
    const char *p1n = (st && st->slot_names[0][0]) ? st->slot_names[0] : "P1";
    const char *p2n = (st && st->slot_names[1][0]) ? st->slot_names[1] : "P2";
    char sub1[32];
    char sub2[32];
    int i;
    int chat_idx;
    int is_online = (online_code && *online_code);

    if (!renderer || !ui || !dialog || scale < 1) {
        return;
    }
    if (is_online) {
        snprintf(hdr, sizeof(hdr), "ONLINE CODE: %s", online_code);
    } else if (role_host) {
        snprintf(hdr, sizeof(hdr), "%s:%u",
                 local_ip && *local_ip ? local_ip : "127.0.0.1", port);
    } else {
        snprintf(hdr, sizeof(hdr), "PORT:%u", port);
    }
    draw_frame_header(renderer, ui,
                      is_online ? war_loc_get("ui.coop.online_title",
                                              "ONLINE CO-OP")
                                : war_loc_get("ui.coop.title", "CO-OP CAMPAIGN"),
                      hdr, is_online ? 92 : 78, is_online ? 156 : 115, scale);

    /* P1 Card (x=8, y=26, w=93, h=46) */
    draw_bevel_panel(renderer, 8, 26, 93, 46, scale, 20, 24, 18, 48, 212, 80);
    fill_rect(renderer, 9, 27, 91, 2, scale, 48, 224, 80);
    draw_unit_icon_box(renderer, assets, 13, 32, race ? 1u : 0u, 48, 212, 80,
                       scale);
    draw_score_fit(renderer, ui, 32, 32, 65, p1n, 1, scale);
    draw_score_fit(renderer, ui, 32, 41, 65,
                   role_host ? (hosting ? "HOST (GREEN)" : "LOCAL (GREEN)")
                             : "HOST (GREEN)",
                   0, scale);
    draw_score_fit(renderer, ui, 13, 51, 83,
                   race ? war_loc_get("hud.faction.orc", "ORC")
                        : war_loc_get("hud.faction.human", "HUMAN"),
                   0, scale);
    {
        int p1_rdy = st ? st->p1_ready : 0;

        fill_rect(renderer, 13, 61, 83, 8, scale, p1_rdy ? 24 : 36,
                  p1_rdy ? 68 : 30, p1_rdy ? 28 : 20);
        draw_score_centered_fit(
            renderer, ui, 54, 62, 80,
            p1_rdy ? war_loc_get("ui.mp_ui.ready", "READY")
                   : war_loc_get("ui.mp_ui.standby", "STANDBY"),
            p1_rdy, scale);
    }

    /* P2 Card (x=105, y=26, w=93, h=46) */
    draw_bevel_panel(renderer, 105, 26, 93, 46, scale, 16, 22, 26,
                     connected ? 48 : 88, connected ? 212 : 120,
                     connected ? 244 : 140);
    fill_rect(renderer, 106, 27, 91, 2, scale, 48, 212, 244);
    draw_unit_icon_box(renderer, assets, 110, 32, race ? 3u : 2u, 48, 212, 244,
                       scale);
    draw_score_fit(renderer, ui, 129, 32, 65,
                   connected ? p2n : (!role_host ? p2n : "P2 SLOT"), 1, scale);
    draw_score_fit(renderer, ui, 129, 41, 65,
                   connected ? "CYAN ALLY" : "CYAN SLOT", 0, scale);
    draw_score_fit(renderer, ui, 110, 51, 83,
                   connected ? "CONNECTED"
                             : (hosting || joining ? "WAITING..." : "OPEN"),
                   0, scale);
    {
        int p2_rdy = connected && st && st->p2_ready;

        fill_rect(renderer, 110, 61, 83, 8, scale, p2_rdy ? 24 : 36,
                  p2_rdy ? 68 : 30, p2_rdy ? 28 : 20);
        draw_score_centered_fit(
            renderer, ui, 151, 62, 80,
            !connected ? war_loc_get("ui.mp_ui.empty", "NO PEER")
                       : (p2_rdy ? war_loc_get("ui.mp_ui.ready", "READY")
                                 : war_loc_get("ui.mp_ui.not_ready",
                                               "NOT READY")),
            p2_rdy, scale);
    }

    /* Match Settings / Join Panel (x=8, y=75, w=190, h=51) */
    draw_bevel_panel(renderer, 8, 75, 190, 51, scale, 20, 17, 13, 152, 122, 56);
    if (role_host) {
        draw_score_fit(renderer, ui, 11, 81, 28, "CAMP:", 0, scale);
        draw_score_centered_fit(renderer, ui, 69, 81, 32,
                                race ? war_loc_get("ui.race.orc", "ORC")
                                     : war_loc_get("ui.race.human", "HUMAN"),
                                1, scale);
        draw_score_fit(renderer, ui, 101, 81, 18, "AI:", 0, scale);
        draw_score_centered_fit(renderer, ui, 157, 81, 48,
                                war_ai_difficulty_name(diff), 1, scale);
        draw_score_fit(renderer, ui, 11, 97, 28, "MISS:", 0, scale);
        snprintf(buf, sizeof(buf), "%02u %s", mission,
                 mission_name ? mission_name : "");
        draw_score_centered_fit(renderer, ui, 117, 97, 128, buf, 1, scale);
        draw_score_centered_fit(renderer, ui, 103, 114, 182,
                                war_loc_translate_en(status_text), 0, scale);
    } else {
        if (connected) {
            snprintf(buf, sizeof(buf), "%s %02u %s",
                     race ? "ORC" : "HUMAN", mission,
                     mission_name ? mission_name : "");
            draw_score_centered_fit(renderer, ui, 103, 81, 182, buf, 1, scale);
            if (pop_limit <= 0) {
                snprintf(buf, sizeof(buf), "AI:%s  %s  SPD:%d",
                         war_ai_difficulty_name(diff),
                         mp_gameplay_short(gameplay_mode), speed);
            } else {
                snprintf(buf, sizeof(buf), "AI:%s  %s  POP:%d",
                         war_ai_difficulty_name(diff),
                         mp_gameplay_short(gameplay_mode), pop_limit);
            }
            draw_score_centered_fit(renderer, ui, 103, 97, 182, buf, 0, scale);
            draw_score_centered_fit(renderer, ui, 103, 114, 182,
                                    war_loc_translate_en(status_text), 0,
                                    scale);
        } else {
            if (!is_online) {
                draw_score_text(renderer, ui, 12, 82, "IP:", 0, scale, 100);
                if (!st || st->scan_count == 0) {
                    draw_score_centered_fit(
                        renderer, ui, 103, 100, 182,
                        scan_text && *scan_text ? war_loc_translate_en(scan_text)
                                                : "",
                        0, scale);
                }
            } else {
                draw_score_centered_fit(
                    renderer, ui, 103, 92, 182,
                    war_loc_get("ui.online.connecting_room",
                                "CONNECTING TO ROOM..."),
                    1, scale);
            }
            draw_score_centered_fit(renderer, ui, 103, 114, 182,
                                    war_loc_translate_en(status_text), 0,
                                    scale);
        }
    }

    /* Map Preview (x=204, y=26, w=108, h=106) */
    if (prev && prev->loaded) {
        terrain_str = prev->terrain_kind == 1
                          ? "SWAMP"
                          : (prev->terrain_kind == 2 ? "DUNGEON" : "FOREST");
        snprintf(sub1, sizeof(sub1), "%s  MINES:%d", terrain_str,
                 prev->mine_count);
        snprintf(sub2, sizeof(sub2), "%s  SPD:%d",
                 mp_gameplay_short(gameplay_mode), speed);
    } else {
        snprintf(sub1, sizeof(sub1), "MISSION %02u", mission);
        snprintf(sub2, sizeof(sub2), "%s  POP:%d",
                 mp_gameplay_short(gameplay_mode), pop_limit);
    }
    draw_map_preview_box(renderer, ui, prev, 204, 26, 108, 106, 0, NULL,
                         mission_name ? mission_name : "", sub1, sub2, scale);

    /* Chat Panel (x=8, y=129, w=190, h=64) */
    chat_idx = find_item_by_code(dialog, 214u);
    draw_chat_panel(renderer, ui, dialog, chat_idx, hover, highlight, st, 8,
                    129, 190, 64, scale);

    /* Render interactive dialog buttons */
    for (i = 0; i < dialog->count; i++) {
        const WarDialogItem *it = &dialog->items[i];
        int active_toggle = 0;

        if (it->code == 214u) {
            continue;
        }
        if (it->code == 200u && role_host) {
            active_toggle = 1;
        } else if (it->code == 201u && !role_host) {
            active_toggle = 1;
        } else if (it->code == 210u && ip_editing) {
            active_toggle = 1;
        } else if (it->code == 213u && st &&
                   ((role_host && st->p1_ready) ||
                    (!role_host && st->p2_ready))) {
            active_toggle = 1;
        }
        draw_styled_btn(renderer, ui, dialog, i, hover, highlight,
                        active_toggle, scale);
    }
    (void)join_ip;
}

static const char *mp_diff_short(uint8_t d)
{
    switch (d) {
    case WAR_AI_EASY:
        return "EASY";
    case WAR_AI_MEDIUM:
        return "NORM";
    case WAR_AI_HARD:
        return "HARD";
    default:
        return "CLSC";
    }
}

void war_mp_render_lan_lobby(
    SDL_Renderer *renderer, const WarUiRenderer *ui, const WarMpAssets *assets,
    const WarDialog *dialog, int hover, int highlight,
    const WarMpLobbyState *st, const WarMpMapPreview *prev, int role_host,
    int hosting, int joining, int connected, const WarLanConfig *cfg,
    const char *local_ip, const char *join_ip, int ip_editing,
    unsigned int port, const char *online_code, const char *status_text,
    const char *scan_text, const char *map_name, int army_total, int pop_limit,
    int speed, int gameplay_mode, int scale)
{
    char hdr[64];
    char sub1[32];
    char sub2[32];
    const char *terrain_str = "FOREST";
    int i;
    int slot;
    int chat_idx;
    int p1_rdy = st ? st->p1_ready : 0;
    int p2_rdy = connected && st && st->p2_ready;
    int is_online = (online_code && *online_code);
    static const uint16_t mode_codes[4] = {0, 243u, 244u, 245u};
    static const uint16_t race_codes[4] = {222u, 224u, 226u, 227u};
    static const uint16_t team_codes[4] = {223u, 225u, 248u, 249u};
    static const uint16_t diff_codes[4] = {0, 247u, 250u, 251u};

    if (!renderer || !ui || !dialog || !cfg || scale < 1) {
        return;
    }
    if (is_online) {
        snprintf(hdr, sizeof(hdr), "ONLINE CODE: %s", online_code);
    } else if (role_host) {
        snprintf(hdr, sizeof(hdr), "%s:%u",
                 local_ip && *local_ip ? local_ip : "127.0.0.1", port);
    } else {
        snprintf(hdr, sizeof(hdr), "PORT:%u", port);
    }
    draw_frame_header(renderer, ui,
                      is_online ? war_loc_get("ui.lan.online_title",
                                              "ONLINE SKIRMISH")
                                : war_loc_get("ui.lan.title", "LAN SKIRMISH"),
                      hdr, is_online ? 92 : 78, is_online ? 156 : 115, scale);

    /* 4-Slot Roster Panel (x=8, y=26, w=193, h=70) */
    draw_bevel_panel(renderer, 8, 26, 193, 70, scale, 18, 16, 13, 152, 122, 56);

    for (slot = 0; slot < 4; slot++) {
        int ry = 29 + slot * 16;
        uint8_t cr = 224, cg = 80, cb = 64;
        unsigned int icon_id = cfg->race[slot] ? 1u : 0u;
        const char *sname = "AI";
        int slot_active = cfg->active[slot] != 0;
        int slot_ai = slot_active && cfg->is_ai[slot];
        int slot_show_detail =
            slot == 0 || (slot == 1 ? (connected || slot_ai) : slot_active);

        if (slot == 0) {
            cr = 48;
            cg = 224;
            cb = 80;
            sname = (st && st->slot_names[0][0]) ? st->slot_names[0] : "P1";
        } else if (slot == 1) {
            cr = slot_active ? 48 : 96;
            cg = slot_active ? 212 : 88;
            cb = slot_active ? 244 : 76;
            icon_id = slot_active ? (cfg->race[1] ? 3u : 2u) : 0x0au;
            if (connected) {
                sname = (st && st->slot_names[1][0]) ? st->slot_names[1] : "P2";
            } else if (slot_ai) {
                sname = "AI";
            } else if (slot_active) {
                sname = (!role_host && st && st->slot_names[1][0])
                            ? st->slot_names[1]
                            : "P2";
            } else {
                sname = "SLOT2";
            }
        } else {
            cr = slot_active ? 224 : 90;
            cg = slot_active ? 80 : 80;
            cb = slot_active ? 64 : 72;
            icon_id = slot_active ? (cfg->race[slot] ? 1u : 0u) : 0x0au;
            sname = slot == 2 ? "AI 1" : "AI 2";
        }

        fill_rect(renderer, 10, ry + 1, 2, 11, scale, cr, cg, cb);
        draw_unit_icon_box(renderer, assets, 13, ry, icon_id, cr, cg, cb,
                           scale);
        draw_score_fit(renderer, ui, 31, ry + 3, 41, sname,
                       (slot == 0 || (slot == 1 && connected)) ? 1 : 0, scale);

        /* Mode column (x=74..102) if not drawn as interactive button */
        if (mode_codes[slot] == 0 ||
            find_item_by_code(dialog, mode_codes[slot]) < 0) {
            const char *mlbl = "HOST";

            if (slot == 1) {
                mlbl = connected ? "JOIN"
                                 : (slot_active ? (slot_ai ? "AI" : "OPEN")
                                                : "CLSD");
            } else if (slot >= 2) {
                mlbl = slot_active ? "AI" : "CLSD";
            }
            draw_score_centered_fit(renderer, ui, 88, ry + 3, 28, mlbl,
                                    slot == 0 || (slot == 1 && connected),
                                    scale);
        }

        /* Race column (x=104..136) if not drawn as interactive button */
        if (find_item_by_code(dialog, race_codes[slot]) < 0) {
            const char *rlbl =
                slot_show_detail ? (cfg->race[slot] ? "ORC" : "HUMAN") : "---";
            draw_score_centered_fit(renderer, ui, 120, ry + 3, 30, rlbl,
                                    slot_show_detail, scale);
        }

        /* Team column (x=138..158) if not drawn as interactive button */
        if (find_item_by_code(dialog, team_codes[slot]) < 0) {
            char tbuf[8];

            if (slot_show_detail) {
                snprintf(tbuf, sizeof(tbuf), "T%u",
                         (unsigned)(cfg->team[slot] & 3u) + 1u);
            } else {
                snprintf(tbuf, sizeof(tbuf), "-");
            }
            draw_score_centered_fit(renderer, ui, 148, ry + 3, 18, tbuf,
                                    slot_show_detail, scale);
        }

        /* Difficulty / Ready column (x=160..198) if not interactive button */
        if (diff_codes[slot] == 0 ||
            find_item_by_code(dialog, diff_codes[slot]) < 0) {
            const char *dlbl = "---";
            int dfocus = 0;

            if (slot == 0) {
                dlbl = p1_rdy ? "READY" : "WAIT";
                dfocus = p1_rdy;
            } else if (slot == 1) {
                if (connected) {
                    dlbl = p2_rdy ? "READY" : "WAIT";
                    dfocus = p2_rdy;
                } else if (slot_ai) {
                    dlbl = mp_diff_short(cfg->slot_diff[1]);
                } else if (slot_active) {
                    dlbl = "OPEN";
                }
            } else if (slot_active) {
                dlbl = mp_diff_short(cfg->slot_diff[slot]);
            }
            draw_score_centered_fit(renderer, ui, 179, ry + 3, 36, dlbl, dfocus,
                                    scale);
        }
    }

    /* Settings / Join Strip (x=8, y=99, w=193, h=27) */
    draw_bevel_panel(renderer, 8, 99, 193, 27, scale, 20, 17, 13, 136, 112, 54);
    if (role_host) {
        draw_score_centered_fit(renderer, ui, 104, 117, 185,
                                war_loc_translate_en(status_text), 0, scale);
    } else if (connected) {
        char info[64];

        if (pop_limit <= 0) {
            snprintf(info, sizeof(info), "%s  ARMY:%d  SPD:%d",
                     mp_gameplay_short(gameplay_mode), army_total, speed);
        } else {
            snprintf(info, sizeof(info), "%s  POP:%d  SPD:%d",
                     mp_gameplay_short(gameplay_mode), pop_limit, speed);
        }
        draw_score_centered_fit(renderer, ui, 104, 104, 185, info, 1, scale);
        draw_score_centered_fit(renderer, ui, 104, 116, 185,
                                war_loc_translate_en(status_text), 0, scale);
    } else {
        if (!is_online) {
            draw_score_text(renderer, ui, 12, 104, "IP:", 0, scale, 100);
            if (!st || st->scan_count == 0) {
                draw_score_centered_fit(
                    renderer, ui, 104, 117, 185,
                    scan_text && *scan_text ? war_loc_translate_en(scan_text)
                                            : war_loc_translate_en(status_text),
                    0, scale);
            }
        } else {
            draw_score_centered_fit(
                renderer, ui, 104, 110, 185,
                war_loc_translate_en(status_text), 1, scale);
        }
    }

    /* Map Preview (x=205, y=26, w=107, h=106) */
    if (prev && prev->loaded && !prev->is_random) {
        terrain_str = prev->terrain_kind == 1
                          ? "SWAMP"
                          : (prev->terrain_kind == 2 ? "DUNGEON" : "FOREST");
        snprintf(sub1, sizeof(sub1), "%s  MINES:%d", terrain_str,
                 prev->mine_count);
    } else {
        snprintf(sub1, sizeof(sub1), "ARMY:%d  SLOTS:%d", army_total,
                 (int)(cfg->active[0] + cfg->active[1] + cfg->active[2] +
                       cfg->active[3]));
    }
    if (pop_limit <= 0) {
        snprintf(sub2, sizeof(sub2), "%s  SPD:%d",
                 mp_gameplay_short(gameplay_mode), speed);
    } else {
        snprintf(sub2, sizeof(sub2), "%s  POP:%d",
                 mp_gameplay_short(gameplay_mode), pop_limit);
    }
    draw_map_preview_box(renderer, ui, prev, 205, 26, 107, 106, 1, cfg,
                         map_name ? map_name : "", sub1, sub2, scale);

    /* Chat Panel (x=8, y=129, w=193, h=64) */
    chat_idx = find_item_by_code(dialog, 238u);
    draw_chat_panel(renderer, ui, dialog, chat_idx, hover, highlight, st, 8,
                    129, 193, 64, scale);

    /* Interactive Buttons */
    for (i = 0; i < dialog->count; i++) {
        const WarDialogItem *it = &dialog->items[i];
        int active_toggle = 0;

        if (it->code == 238u) {
            continue;
        }
        if (it->code == 220u && role_host) {
            active_toggle = 1;
        } else if (it->code == 221u && !role_host) {
            active_toggle = 1;
        } else if (it->code == 233u && ip_editing) {
            active_toggle = 1;
        } else if (it->code == 237u && st &&
                   ((role_host && st->p1_ready) ||
                    (!role_host && st->p2_ready))) {
            active_toggle = 1;
        }
        draw_styled_btn(renderer, ui, dialog, i, hover, highlight,
                        active_toggle, scale);
    }
    (void)hosting;
    (void)joining;
    (void)join_ip;
}

void war_mp_render_custom_game(
    SDL_Renderer *renderer, const WarUiRenderer *ui, const WarMpAssets *assets,
    const WarDialog *dialog, int hover, int highlight,
    const WarMpMapPreview *prev, const WarLanConfig *cfg,
    const char *player_name, const char *map_name, int army_total,
    int zero_warn, int enemy_warn, int is_dungeon, int pop_limit, int speed,
    int gameplay_mode, int scale)
{
    static const uint8_t hum_icons[7] = {0x04, 0x00, 0x0a, 0x08, 0x06, 0x0c, 0x02};
    static const uint8_t orc_icons[7] = {0x05, 0x01, 0x0b, 0x09, 0x07, 0x0d, 0x03};
    static const uint8_t hum_types[7] = {0x02, 0x00, 0x08, 0x06, 0x04, 0x0c, 0x0a};
    static const uint8_t orc_types[7] = {0x03, 0x01, 0x09, 0x07, 0x05, 0x0d, 0x0b};
    static const char *const hum_names[7] = {
        "Peasants", "Footmen", "Archers", "Knights",
        "Catapults", "Clerics", "Conjurers"
    };
    static const char *const orc_names[7] = {
        "Peons", "Grunts", "Spearmen", "Raiders",
        "Catapults", "Necrolytes", "Warlocks"
    };
    const char *pname = (player_name && *player_name) ? player_name : "YOU";
    const char *terrain_str = "FOREST";
    char sub1[32];
    char sub2[32];
    char buf[48];
    int slot;
    int row;
    int i;
    int active_slots = 0;

    if (!renderer || !ui || !dialog || !cfg || scale < 1) {
        return;
    }
    for (slot = 0; slot < 4; slot++) {
        if (cfg->active[slot]) {
            active_slots++;
        }
    }
    draw_frame_header(renderer, ui,
                      war_loc_get("ui.custom.title_short", "CUSTOM GAME"),
                      war_loc_get("ui.custom.singleplayer", "SINGLEPLAYER"),
                      140, 104, scale);

    /* 4-Slot Matchup Panel (x=8, y=26, w=193, h=68) */
    draw_bevel_panel(renderer, 8, 26, 193, 68, scale, 18, 16, 13, 152, 122, 56);
    for (slot = 0; slot < 4; slot++) {
        int ry = 29 + slot * 16;
        int slot_active = cfg->active[slot] != 0;
        int is_ally = slot_active && slot > 0 &&
                      (cfg->team[slot] & 3u) == (cfg->team[0] & 3u);
        uint8_t cr = 90, cg = 80, cb = 72;
        unsigned int icon_id = slot_active ? (cfg->race[slot] ? 1u : 0u) : 0x0au;
        const char *sname;

        if (slot == 0) {
            cr = 48;
            cg = 224;
            cb = 80;
            sname = pname;
        } else if (slot_active && is_ally) {
            cr = 48;
            cg = 212;
            cb = 244;
        } else if (slot_active) {
            cr = 224;
            cg = 80;
            cb = 64;
        }
        if (slot == 1) {
            sname = "AI 1";
        } else if (slot == 2) {
            sname = "AI 2";
        } else if (slot == 3) {
            sname = "AI 3";
        }
        fill_rect(renderer, 10, ry + 1, 2, 11, scale, cr, cg, cb);
        draw_unit_icon_box(renderer, assets, 13, ry, icon_id, cr, cg, cb,
                           scale);
        draw_score_fit(renderer, ui, 31, ry + 3, 41, sname, slot == 0, scale);
        if (slot == 0) {
            draw_score_centered_fit(
                renderer, ui, 88, ry + 3, 28,
                war_loc_get("ui.custom.player_badge", "PLAYER"), 1, scale);
            fill_rect_alpha(renderer, 160, ry, 36, 13, scale, 22, 50, 28, 220);
            draw_rect(renderer, 160, ry, 36, 13, scale, 72, 200, 92);
            draw_score_centered_fit(renderer, ui, 178, ry + 3, 32,
                                    war_loc_get("hud.badge.you", "YOU"), 1,
                                    scale);
        } else if (slot == 3 && is_dungeon) {
            draw_score_centered_fit(renderer, ui, 88, ry + 3, 28, "CLSD", 0,
                                    scale);
            draw_score_centered_fit(renderer, ui, 148, ry + 3, 72,
                                    "3P MAX (DUNGEON)", 0, scale);
        } else if (!slot_active) {
            draw_score_centered_fit(renderer, ui, 120, ry + 3, 30, "---", 0,
                                    scale);
            draw_score_centered_fit(renderer, ui, 148, ry + 3, 18, "-", 0,
                                    scale);
            draw_score_centered_fit(renderer, ui, 178, ry + 3, 36, "---", 0,
                                    scale);
        }
    }

    /* Starting Army Panel (x=8, y=96, w=193, h=98) */
    draw_bevel_panel(renderer, 8, 96, 193, 98, scale, 18, 16, 13, 152, 122, 56);
    draw_score_fit(renderer, ui, 13, 99, 86,
                   war_loc_get("ui.custom.starting_army", "STARTING ARMY"),
                   1, scale);
    if (army_total <= 0 || zero_warn) {
        draw_score_centered_fit(renderer, ui, 124, 99, 48,
                                war_loc_get("ui.custom.need_unit_short",
                                            "NEED >= 1"),
                                2, scale);
    } else if (enemy_warn) {
        draw_score_centered_fit(renderer, ui, 124, 99, 48,
                                war_loc_get("ui.custom.need_enemy_short",
                                            "NEED ENEMY"),
                                2, scale);
    } else {
        snprintf(buf, sizeof(buf),
                 war_loc_get("ui.custom.total_short_fmt", "TOTAL: %d"),
                 army_total);
        draw_score_centered_fit(renderer, ui, 124, 99, 48, buf, 0, scale);
    }
    fill_rect(renderer, 12, 108, 185, 1, scale, 96, 78, 40);

    for (row = 0; row < 7; row++) {
        int ry = 110 + row * 12;
        uint8_t val = cfg->army[row];
        uint8_t icon_id = cfg->race[0] ? orc_icons[row] : hum_icons[row];
        const char *label;
        char nexp_buf[48];
        char akey[40];

        draw_unit_icon_box(renderer, assets, 13, ry, icon_id, 176, 144, 68,
                           scale);
        if (gameplay_mode == WAR_GAMEPLAY_NEW_EXPERIENCE &&
            row != 0 && row != 4) {
            uint8_t utype = cfg->race[0] ? orc_types[row] : hum_types[row];

            war_exp_format_unit_name(utype, 0, 0, nexp_buf, sizeof(nexp_buf));
            label = nexp_buf[0] ? nexp_buf
                                : (cfg->race[0] ? orc_names[row]
                                                : hum_names[row]);
        } else {
            snprintf(akey, sizeof(akey), "ui.custom.army_%s_%d",
                     cfg->race[0] ? "orc" : "human", row);
            label = war_loc_get(akey, cfg->race[0] ? orc_names[row]
                                                   : hum_names[row]);
        }
        draw_score_fit(renderer, ui, 32, ry + 3, 104, label, 0, scale);

        if (val == 0) {
            snprintf(buf, sizeof(buf), "%s",
                     war_loc_get("ui.custom.off", "Off"));
        } else {
            snprintf(buf, sizeof(buf), "%u", (unsigned)(val - 1u));
        }
        draw_score_centered_fit(renderer, ui, 166, ry + 3, 22, buf,
                                val > 1u ? 1 : 0, scale);
    }

    /* Map Preview Box (x=205, y=26, w=107, h=104) */
    if (prev && prev->loaded && !prev->is_random) {
        terrain_str = prev->terrain_kind == 1
                          ? "SWAMP"
                          : (prev->terrain_kind == 2 ? "DUNGEON" : "FOREST");
        snprintf(sub1, sizeof(sub1), "%s  MINES:%d", terrain_str,
                 prev->mine_count);
    } else {
        snprintf(sub1, sizeof(sub1), "ARMY:%d  SLOTS:%d", army_total,
                 active_slots);
    }
    if (pop_limit <= 0) {
        snprintf(sub2, sizeof(sub2), "%s  SPD:%d",
                 mp_gameplay_short(gameplay_mode), speed);
    } else {
        snprintf(sub2, sizeof(sub2), "%s  POP:%d",
                 mp_gameplay_short(gameplay_mode), pop_limit);
    }
    draw_map_preview_box(renderer, ui, prev, 205, 26, 107, 104, 1, cfg,
                         map_name ? map_name : "", sub1, sub2, scale);

    /* Interactive Buttons */
    for (i = 0; i < dialog->count; i++) {
        const WarDialogItem *it = &dialog->items[i];
        int active_toggle = 0;

        if (it->code == 0u && army_total > 0 && !enemy_warn) {
            active_toggle = 1;
        } else if (it->code == 5u &&
                   gameplay_mode >= WAR_GAMEPLAY_NEW_EXPERIENCE) {
            active_toggle = 1;
        }
        draw_styled_btn(renderer, ui, dialog, i, hover, highlight,
                        active_toggle, scale);
    }
}

void war_mp_render_missions(
    SDL_Renderer *renderer, const WarUiRenderer *ui, const WarDialog *dialog,
    int hover, int highlight, const WarMpMapPreview *prev, unsigned int race,
    unsigned int unlocked_count, int unlock_all, unsigned int preview_mission,
    const char *preview_name, const char *const mission_names[12],
    int pop_limit, int speed, int gameplay_mode, int scale)
{
    char hdr[48];
    char title_buf[48];
    char sub1[32];
    char sub2[32];
    const char *terrain_str = "FOREST";
    int m;
    int i;

    if (!renderer || !ui || !dialog || scale < 1) {
        return;
    }
    if (unlock_all) {
        snprintf(hdr, sizeof(hdr),
                 war_loc_get("ui.missions.all_open", "12/12 ALL OPEN"));
    } else {
        snprintf(hdr, sizeof(hdr),
                 war_loc_get("ui.missions.unlocked_fmt", "UNLOCKED: %u/12"),
                 unlocked_count > 12u ? 12u : unlocked_count);
    }
    draw_frame_header(renderer, ui,
                      race ? war_loc_get("ui.missions.orc_title",
                                         "ORC CAMPAIGN")
                           : war_loc_get("ui.missions.human_title",
                                         "HUMAN CAMPAIGN"),
                      hdr, 130, 74, scale);

    /* Left 12-Mission List Panel (x=8, y=26, w=193, h=168) */
    draw_bevel_panel(renderer, 8, 26, 193, 168, scale, 18, 16, 13, 152, 122, 56);
    draw_score_fit(renderer, ui, 13, 30, 96,
                   war_loc_get("ui.missions.select", "SELECT MISSION"), 1,
                   scale);
    draw_score_right_fit(
        renderer, ui, 196, 30, 86,
        unlock_all ? war_loc_get("ui.missions.unlock_on", "[U] ALL OPEN")
                   : war_loc_get("ui.missions.unlock_hint", "[U] UNLOCK ALL"),
        0, scale);
    fill_rect(renderer, 12, 41, 185, 1, scale, 96, 78, 40);

    for (m = 1; m <= 12; m++) {
        int ry = 44 + (m - 1) * 12;
        int unlocked = (m <= (int)unlocked_count);
        int is_latest = (unlocked && m == (int)unlocked_count && !unlock_all);
        int is_selected = ((unsigned int)m == preview_mission);
        int item_idx = -1;
        int focus = 0;
        char row_lbl[48];
        const char *mname =
            (mission_names && mission_names[m - 1]) ? mission_names[m - 1] : "";

        if (unlocked) {
            item_idx = find_item_by_code(dialog, (uint16_t)m);
            focus = (item_idx >= 0 && (item_idx == hover || item_idx == highlight));
        }
        snprintf(row_lbl, sizeof(row_lbl), "%02d  %s", m, mname);
        if (unlocked) {
            uint8_t br = focus ? 52 : (is_selected ? 34 : 24);
            uint8_t bg = focus ? 44 : (is_latest ? 42 : 21);
            uint8_t bb = focus ? 24 : (is_latest ? 26 : 16);
            uint8_t er = focus ? 240 : (is_latest ? 72 : 140);
            uint8_t eg = focus ? 204 : (is_latest ? 204 : 114);
            uint8_t eb = focus ? 92 : (is_latest ? 96 : 54);
            const char *tag =
                is_latest ? war_loc_get("ui.missions.tag_next", "NEXT")
                          : (unlock_all
                                 ? war_loc_get("ui.missions.tag_play", "PLAY")
                                 : war_loc_get("ui.missions.tag_done", "DONE"));

            fill_rect_alpha(renderer, 12, ry, 185, 11, scale, br, bg, bb, 224);
            draw_rect(renderer, 12, ry, 185, 11, scale, er, eg, eb);
            fill_rect(renderer, 13, ry + 1, 2, 9, scale,
                      is_latest ? 48 : 212, is_latest ? 224 : 176,
                      is_latest ? 80 : 72);
            draw_score_fit(renderer, ui, 19, ry + 3, 140, row_lbl,
                           focus || is_latest || is_selected, scale);
            draw_score_right_fit(renderer, ui, 193, ry + 3, 32, tag,
                                 is_latest || focus, scale);
        } else {
            fill_rect_alpha(renderer, 12, ry, 185, 11, scale, 16, 14, 12, 180);
            draw_rect(renderer, 12, ry, 185, 11, scale, 64, 54, 42);
            draw_score_fit(renderer, ui, 19, ry + 3, 132, row_lbl, 0, scale);
            draw_score_right_fit(
                renderer, ui, 193, ry + 3, 40,
                war_loc_get("ui.missions.tag_locked", "LOCKED"), 0, scale);
        }
    }

    /* Right Column: Live 64x64 Map Preview (x=205, y=26, w=107, h=104) */
    if (prev && prev->loaded) {
        terrain_str = prev->terrain_kind == 1
                          ? "SWAMP"
                          : (prev->terrain_kind == 2 ? "DUNGEON" : "FOREST");
        snprintf(sub1, sizeof(sub1), "%s  MINES:%d", terrain_str,
                 prev->mine_count);
    } else {
        snprintf(sub1, sizeof(sub1), "MISSION %02u", preview_mission);
    }
    if (pop_limit <= 0) {
        snprintf(sub2, sizeof(sub2), "%s  SPD:%d",
                 mp_gameplay_short(gameplay_mode), speed);
    } else {
        snprintf(sub2, sizeof(sub2), "%s  POP:%d",
                 mp_gameplay_short(gameplay_mode), pop_limit);
    }
    snprintf(title_buf, sizeof(title_buf), "%02u %s", preview_mission,
             preview_name ? preview_name : "");
    draw_map_preview_box(renderer, ui, prev, 205, 26, 107, 104, 0, NULL,
                         title_buf, sub1, sub2, scale);

    /* Interactive right-column & header buttons (skipping 1..12 custom rows) */
    for (i = 0; i < dialog->count; i++) {
        const WarDialogItem *it = &dialog->items[i];
        int active_toggle = 0;

        if (it->code >= 1u && it->code <= 12u) {
            continue;
        }
        if (it->code == 104u) {
            active_toggle = 1;
        } else if (it->code == 103u &&
                   gameplay_mode >= WAR_GAMEPLAY_NEW_EXPERIENCE) {
            active_toggle = 1;
        }
        draw_styled_btn(renderer, ui, dialog, i, hover, highlight,
                        active_toggle, scale);
    }
}

void war_mp_render_campaign_select(
    SDL_Renderer *renderer, const WarUiRenderer *ui, const WarMpAssets *assets,
    const WarDialog *dialog, int hover, int highlight, const char *player_name,
    unsigned int unlocked_human, unsigned int unlocked_orc, int unlock_all,
    int scale)
{
    char sub_buf[32];
    int i;

    if (!renderer || !ui || !dialog || scale < 1) {
        return;
    }
    draw_frame_header(renderer, ui,
                      war_loc_get("ui.campaign.title", "SINGLEPLAYER"),
                      player_name && *player_name ? player_name : "PLAYER",
                      160, 130, scale);

    for (i = 0; i < dialog->count; i++) {
        const WarDialogItem *it = &dialog->items[i];
        int focus = (i == hover || i == highlight);

        if (it->code == 1u || it->code == 0u) {
            int is_orc = (it->code == 0u);
            uint8_t br = focus ? 44 : 22;
            uint8_t bg = focus ? 40 : 20;
            uint8_t bb = focus ? 24 : 16;
            uint8_t er = focus ? 240 : 186;
            uint8_t eg = focus ? 204 : 152;
            uint8_t eb = focus ? 92 : 68;
            unsigned int unl = is_orc ? unlocked_orc : unlocked_human;

            if (unl > 12u) {
                unl = 12u;
            }
            draw_bevel_panel(renderer, it->x, it->y, it->w, it->h, scale, br,
                             bg, bb, er, eg, eb);
            if (!is_orc) {
                fill_rect(renderer, it->x + 1, it->y + 1, it->w - 2, 2, scale,
                          72, 160, 240);
                draw_unit_icon_box(renderer, assets, it->x + 8, it->y + 8, 0u,
                                   72, 160, 240, scale);
                draw_text_fit(renderer, ui, it->x + 28, it->y + 8, it->w - 36,
                              war_loc_get("ui.campaign.human_title", "HUMAN"),
                              1, scale, 140);
                draw_score_fit(renderer, ui, it->x + 28, it->y + 19, it->w - 36,
                               war_loc_get("ui.campaign.human_badge",
                                           "ALLIANCE"),
                               1, scale);
            } else {
                fill_rect(renderer, it->x + 1, it->y + 1, it->w - 2, 2, scale,
                          224, 80, 64);
                draw_unit_icon_box(renderer, assets, it->x + 8, it->y + 8, 1u,
                                   224, 80, 64, scale);
                draw_text_fit(renderer, ui, it->x + 28, it->y + 8, it->w - 36,
                              war_loc_get("ui.campaign.orc_title", "ORCS"),
                              1, scale, 140);
                draw_score_fit(renderer, ui, it->x + 28, it->y + 19, it->w - 36,
                               war_loc_get("ui.campaign.orc_badge", "HORDE"),
                               1, scale);
            }
            fill_rect(renderer, it->x + 8, it->y + 32, it->w - 16, 1, scale,
                      96, 78, 40);
            if (unlock_all) {
                snprintf(sub_buf, sizeof(sub_buf), "%s",
                         war_loc_get("ui.missions.all_open", "12/12 ALL OPEN"));
            } else {
                snprintf(sub_buf, sizeof(sub_buf),
                         war_loc_get("ui.missions.unlocked_fmt",
                                     "UNLOCKED: %u/12"),
                         unl);
            }
            draw_score_fit(renderer, ui, it->x + 10, it->y + 40, it->w - 20,
                           sub_buf, 1, scale);
            draw_score_fit(
                renderer, ui, it->x + 10, it->y + 54, it->w - 20,
                is_orc ? war_loc_get("ui.campaign.orc_d1", "CONQUER AZEROTH")
                       : war_loc_get("ui.campaign.human_d1",
                                     "DEFEND THE KINGDOM"),
                0, scale);
            draw_score_fit(renderer, ui, it->x + 10, it->y + 67, it->w - 20,
                           war_loc_get("ui.campaign.missions_12",
                                       "12 STORY MISSIONS"),
                           0, scale);
        } else if (it->code == 2u) {
            draw_bevel_panel(renderer, it->x, it->y, it->w, it->h, scale,
                             focus ? 44 : 20, focus ? 38 : 18, focus ? 24 : 15,
                             focus ? 240 : 168, focus ? 204 : 136,
                             focus ? 92 : 62);
            draw_unit_icon_box(renderer, assets, it->x + 8, it->y + 10, 0x08u,
                               232, 184, 56, scale);
            draw_text_fit(renderer, ui, it->x + 30, it->y + 7, 150,
                          war_loc_get("ui.campaign.custom_title",
                                      "CUSTOM GAME"),
                          1, scale, 125);
            draw_score_fit(renderer, ui, it->x + 30, it->y + 19, 175,
                           war_loc_get("ui.campaign.custom_d1",
                                       "4-SLOT SKIRMISH (1P + UP TO 3 AI)"),
                           0, scale);
            draw_score_right_fit(
                renderer, ui, it->x + it->w - 10, it->y + 13, 88,
                war_loc_get("ui.campaign.custom_d2", "TEAMS & MAPS"), 0, scale);
        } else {
            draw_styled_btn(renderer, ui, dialog, i, hover, highlight, 0,
                            scale);
        }
    }
}

static const char *mp_display_mode_label(int mode)
{
    if (mode == 1) {
        return war_loc_get("ui.options.fullscreen", "FULLSCREEN");
    }
    if (mode == 2) {
        return war_loc_get("ui.options.borderless", "BORDERLESS");
    }
    return war_loc_get("ui.options.windowed", "WINDOWED");
}

static const char *mp_scale_mode_label(int mode)
{
    if (mode == 1) {
        return war_loc_get("ui.options.scale_integer", "INTEGER");
    }
    if (mode == 2) {
        return war_loc_get("ui.options.scale_sharp", "SHARP");
    }
    return war_loc_get("ui.options.scale_off", "OFF");
}

static const char *mp_gameplay_full_label(int mode)
{
    if (mode == WAR_GAMEPLAY_NEW_EXPERIENCE) {
        return "NEW EXPERIENCE";
    }
    if (mode == WAR_GAMEPLAY_CLASSIC) {
        return "CLASSIC";
    }
    return "NEW";
}

void war_mp_render_load_game(
    SDL_Renderer *renderer, const WarUiRenderer *ui, const WarDialog *dialog,
    int hover, int highlight, const WarMpLoadSlotInfo slots[7],
    int preview_slot, const WarMpMapPreview *prev, const char *notice,
    const char *player_name, int scale)
{
    int i;
    int occupied_count = 0;
    char hdr_r[48];
    char title_buf[32];
    char sub1[32];
    char sub2[32];
    const WarMpLoadSlotInfo *sel;

    if (!renderer || !ui || !dialog || !slots || scale < 1) {
        return;
    }
    for (i = 0; i < 7; i++) {
        if (slots[i].occupied) {
            occupied_count++;
        }
    }
    if (preview_slot < 0 || preview_slot >= 7) {
        preview_slot = 0;
    }
    sel = &slots[preview_slot];

    if (notice && *notice) {
        snprintf(hdr_r, sizeof(hdr_r), "%s", war_loc_translate_en(notice));
    } else if (player_name && *player_name) {
        snprintf(hdr_r, sizeof(hdr_r), "%d/7  %s", occupied_count, player_name);
    } else {
        snprintf(hdr_r, sizeof(hdr_r), "%d/7 SAVED", occupied_count);
    }
    draw_frame_header(renderer, ui,
                      war_loc_get("ui.load.title_upper", "LOAD GAME"), hdr_r,
                      150, 140, scale);

    /* Left 7-Slot List Panel (x=8, y=26, w=193, h=168) */
    draw_bevel_panel(renderer, 8, 26, 193, 168, scale, 18, 16, 13, 152, 122, 56);
    draw_score_fit(renderer, ui, 13, 30, 114,
                   war_loc_get("ui.save.select_slot", "SELECT A SAVE SLOT"), 1,
                   scale);
    draw_score_right_fit(renderer, ui, 196, 30, 68,
                         war_loc_get("ui.load.hint_keys", "CLICK OR 1-7"), 0,
                         scale);
    fill_rect(renderer, 12, 41, 185, 1, scale, 96, 78, 40);

    for (i = 0; i < 7; i++) {
        int ry = 44 + i * 21;
        int item_idx = find_item_by_code(dialog, (uint16_t)(260u + i));
        int focus = (item_idx >= 0 && (item_idx == hover || item_idx == highlight));
        int is_sel = (i == preview_slot);
        int occ = slots[i].occupied;
        char row_lbl[48];
        char tag_buf[24];

        if (occ) {
            unsigned int secs = slots[i].tick / 30u;
            uint8_t br = focus ? 52 : (is_sel ? 34 : 24);
            uint8_t bg = focus ? 44 : (is_sel ? 38 : 22);
            uint8_t bb = focus ? 24 : (is_sel ? 24 : 16);
            uint8_t er = focus ? 240 : (is_sel ? 204 : 140);
            uint8_t eg = focus ? 204 : (is_sel ? 172 : 114);
            uint8_t eb = focus ? 92 : (is_sel ? 76 : 54);

            snprintf(row_lbl, sizeof(row_lbl), "%d. %s", i + 1,
                     slots[i].name[0] ? slots[i].name : "SAVED GAME");
            snprintf(tag_buf, sizeof(tag_buf), "%02u:%02u", secs / 60u,
                     secs % 60u);
            fill_rect_alpha(renderer, 12, ry, 185, 18, scale, br, bg, bb, 226);
            draw_rect(renderer, 12, ry, 185, 18, scale, er, eg, eb);
            fill_rect(renderer, 13, ry + 1, 2, 16, scale, 48, 224, 80);
            draw_score_fit(renderer, ui, 19, ry + 6, 132, row_lbl,
                           focus || is_sel, scale);
            draw_score_right_fit(renderer, ui, 193, ry + 6, 40, tag_buf,
                                 focus, scale);
        } else {
            uint8_t br = focus ? 38 : 16;
            uint8_t bg = focus ? 32 : 14;
            uint8_t bb = focus ? 22 : 12;
            uint8_t er = focus ? 184 : 68;
            uint8_t eg = focus ? 152 : 58;
            uint8_t eb = focus ? 72 : 44;

            snprintf(row_lbl, sizeof(row_lbl), "%d. %s", i + 1,
                     war_loc_get("ui.save.empty", "[EMPTY]"));
            fill_rect_alpha(renderer, 12, ry, 185, 18, scale, br, bg, bb, 190);
            draw_rect(renderer, 12, ry, 185, 18, scale, er, eg, eb);
            draw_score_fit(renderer, ui, 19, ry + 6, 132, row_lbl, focus, scale);
            draw_score_right_fit(renderer, ui, 193, ry + 6, 40, "---", 0, scale);
        }
    }

    /* Right Column: Map Preview / Slot Details (x=205, y=26, w=107, h=104) */
    if (sel->occupied) {
        const char *terrain_str = "FOREST";
        unsigned int secs = sel->tick / 30u;

        if (prev && prev->loaded) {
            terrain_str = prev->terrain_kind == 1
                              ? "SWAMP"
                              : (prev->terrain_kind == 2 ? "DUNGEON" : "FOREST");
            snprintf(sub1, sizeof(sub1), "%s  MINES:%d", terrain_str,
                     prev->mine_count);
        } else {
            snprintf(sub1, sizeof(sub1), "SCENARIO %02X",
                     (unsigned)sel->scenario_id);
        }
        snprintf(title_buf, sizeof(title_buf), "SLOT %d", preview_slot + 1);
        snprintf(sub2, sizeof(sub2), "TIME %02u:%02u", secs / 60u, secs % 60u);
        draw_map_preview_box(renderer, ui, prev, 205, 26, 107, 104, 0, NULL,
                             title_buf, sub1, sub2, scale);
    } else {
        draw_bevel_panel(renderer, 205, 26, 107, 104, scale, 20, 17, 13, 168,
                         136, 62);
        snprintf(title_buf, sizeof(title_buf), "SLOT %d", preview_slot + 1);
        draw_score_centered(renderer, ui, 258, 32, title_buf, 1, scale);
        fill_rect(renderer, 212, 43, 93, 1, scale, 96, 78, 40);
        draw_score_centered_fit(renderer, ui, 258, 66, 95,
                                war_loc_get("ui.save.empty", "[EMPTY]"), 0,
                                scale);
        draw_score_centered_fit(renderer, ui, 258, 82, 95,
                                war_loc_get("ui.load.no_save", "NO SAVED GAME"),
                                0, scale);
    }

    /* Slot Status / Notice Box (x=205, y=133, w=107, h=43) */
    draw_bevel_panel(renderer, 205, 133, 107, 43, scale, 18, 16, 13, 136, 110,
                     54);
    if (notice && *notice) {
        draw_score_centered_fit(renderer, ui, 258, 144, 98,
                                war_loc_translate_en(notice), 2, scale);
        draw_score_centered_fit(renderer, ui, 258, 158, 98,
                                sel->occupied ? sel->name : "CHOOSE SLOT 1-7",
                                0, scale);
    } else if (sel->occupied) {
        draw_score_centered_fit(renderer, ui, 258, 140, 98, sel->name, 1,
                                scale);
        draw_score_centered_fit(
            renderer, ui, 258, 154, 98,
            war_loc_get("ui.load.click_ready", "CLICK TO LOAD"), 0, scale);
    } else {
        draw_score_centered_fit(
            renderer, ui, 258, 146, 98,
            war_loc_get("ui.load.select_occupied", "SELECT SAVED SLOT"), 0,
            scale);
    }

    /* Interactive Back button (and any non-slot items) */
    for (i = 0; i < dialog->count; i++) {
        const WarDialogItem *it = &dialog->items[i];

        if (it->code >= 260u && it->code < 267u) {
            continue;
        }
        draw_styled_btn(renderer, ui, dialog, i, hover, highlight, 0, scale);
    }
}

void war_mp_render_options(SDL_Renderer *renderer, const WarUiRenderer *ui,
                           const WarMpAssets *assets, const WarDialog *dialog,
                           int hover, int highlight,
                           const WarMpOptionsSummary *opt, int scale)
{
    int i;
    const char *pname;
    const char *right_hdr;

    if (!renderer || !ui || !dialog || !opt || scale < 1) {
        return;
    }
    pname = (opt->player_name && *opt->player_name) ? opt->player_name : "PLAYER";

    if (opt->kind == WAR_MP_OPT_HUB) {
        char s1[48];
        char s2[48];

        draw_frame_header(renderer, ui,
                          war_loc_get("ui.options.title", "OPTIONS"), pname,
                          160, 120, scale);

        for (i = 0; i < dialog->count; i++) {
            const WarDialogItem *it = &dialog->items[i];
            int focus = (i == hover || i == highlight);

            if (it->code == 0x200u) {
                draw_styled_btn(renderer, ui, dialog, i, hover, highlight, 0,
                                scale);
                continue;
            }
            {
                uint8_t br = focus ? 44 : 20;
                uint8_t bg = focus ? 38 : 18;
                uint8_t bb = focus ? 24 : 14;
                uint8_t er = focus ? 240 : 168;
                uint8_t eg = focus ? 204 : 136;
                uint8_t eb = focus ? 92 : 62;
                unsigned int icon_id = 0x04u;
                uint8_t ar = 212, ag = 176, ab = 72;
                const char *title = war_loc_translate_en(
                    war_dialog_item_text(dialog, i));

                s1[0] = '\0';
                s2[0] = '\0';
                if (it->code == 1u) {
                    icon_id = 0x02u;
                    ar = 96;
                    ag = 180;
                    ab = 240;
                    snprintf(s1, sizeof(s1), "%s",
                             mp_display_mode_label(opt->display_mode));
                    snprintf(s2, sizeof(s2), "%dX%d  %s  %s", opt->res_w,
                             opt->res_h,
                             opt->graphics_new ? "NEW" : "CLASSIC",
                             mp_scale_mode_label(opt->graphics_scale));
                } else if (it->code == 2u) {
                    icon_id = 0x0cu;
                    ar = 104;
                    ag = 216;
                    ab = 128;
                    snprintf(s1, sizeof(s1), "MASTER %d%%  MUSIC %d%%",
                             opt->volumes[0], opt->volumes[1]);
                    snprintf(s2, sizeof(s2), "SOUNDS %d%%  VOICE %d%%",
                             opt->volumes[2], opt->volumes[3]);
                } else if (it->code == 6u) {
                    icon_id = 0x00u;
                    ar = 232;
                    ag = 184;
                    ab = 64;
                    snprintf(s1, sizeof(s1), "MODE: %s",
                             mp_gameplay_full_label(opt->gameplay_mode));
                    if (opt->pop_limit <= 0) {
                        snprintf(s2, sizeof(s2), "AI:%s  POP:OFF  SPD:%d",
                                 war_ai_difficulty_name((uint8_t)opt->difficulty),
                                 opt->speed);
                    } else {
                        snprintf(s2, sizeof(s2), "AI:%s  POP:%d  SPD:%d",
                                 war_ai_difficulty_name((uint8_t)opt->difficulty),
                                 opt->pop_limit, opt->speed);
                    }
                } else if (it->code == 3u) {
                    icon_id = 0x0du;
                    ar = 196;
                    ag = 148;
                    ab = 232;
                    snprintf(s1, sizeof(s1), "%s",
                             opt->language == 1 ? "DEUTSCH (DE)"
                                                : "ENGLISH (EN)");
                    snprintf(s2, sizeof(s2), "%s",
                             war_loc_get("ui.options.loc_active",
                                         "INTERFACE LANGUAGE"));
                } else if (it->code == 4u) {
                    icon_id = 0x04u;
                    ar = 212;
                    ag = 176;
                    ab = 72;
                    snprintf(s1, sizeof(s1), "CONTROLS: %s",
                             opt->controls_new ? "NEW" : "CLASSIC");
                    snprintf(s2, sizeof(s2), "SCROLL %d/%d  HOTKEYS",
                             opt->scroll_speed, opt->key_scroll_speed);
                } else if (it->code == 0x57u) {
                    icon_id = 0x06u;
                    ar = 72;
                    ag = 212;
                    ab = 232;
                    snprintf(s1, sizeof(s1), "%s",
                             war_loc_get("ui.coop.roles_btn", "CO-OP UNITS"));
                    snprintf(s2, sizeof(s2), "P1 / P2 / BOTH");
                }
                draw_bevel_panel(renderer, it->x, it->y, it->w, it->h, scale,
                                 br, bg, bb, er, eg, eb);
                fill_rect(renderer, it->x + 1, it->y + 1, it->w - 2, 2, scale,
                          ar, ag, ab);
                draw_unit_icon_box(renderer, assets, it->x + 7, it->y + 7,
                                   icon_id, ar, ag, ab, scale);
                draw_text_fit(renderer, ui, it->x + 27, it->y + 7, it->w - 34,
                              title, 1, scale, 120);
                draw_score_fit(renderer, ui, it->x + 8, it->y + 22, it->w - 16,
                               s1, focus, scale);
                draw_score_fit(renderer, ui, it->x + 8, it->y + 32, it->w - 16,
                               s2, 0, scale);
            }
        }
        if (!opt->show_coop_roles) {
            draw_bevel_panel(renderer, 162, 122, 148, 42, scale, 16, 15, 12,
                             104, 86, 44);
            draw_score_fit(renderer, ui, 170, 129, 132,
                           war_loc_get("ui.options.profile_hdr", "PROFILE"), 1,
                           scale);
            draw_score_fit(renderer, ui, 170, 141, 132, pname, 0, scale);
            snprintf(s1, sizeof(s1), "%s  |  %dX%d",
                     mp_gameplay_short(opt->gameplay_mode), opt->res_w,
                     opt->res_h);
            draw_score_fit(renderer, ui, 170, 151, 132, s1, 0, scale);
        }
        return;
    }

    switch (opt->kind) {
    case WAR_MP_OPT_GRAPHICS:
        right_hdr = war_loc_get("ui.options.graphics", "GRAPHICS");
        break;
    case WAR_MP_OPT_RESOLUTION:
        right_hdr = war_loc_get("ui.options.resolution", "RESOLUTION");
        break;
    case WAR_MP_OPT_AUDIO:
        right_hdr = war_loc_get("ui.options.audio", "AUDIO");
        break;
    case WAR_MP_OPT_GAMEPLAY:
        right_hdr = war_loc_get("ui.options.gameplay", "GAMEPLAY");
        break;
    case WAR_MP_OPT_LANGUAGE:
        right_hdr = war_loc_get("ui.options.language", "LANGUAGE");
        break;
    case WAR_MP_OPT_MISC:
        right_hdr = war_loc_get("ui.options.other", "OTHER");
        break;
    case WAR_MP_OPT_KEYS:
        right_hdr = war_loc_get("ui.options.keybindings", "KEYBINDINGS");
        break;
    case WAR_MP_OPT_COOP_ROLES:
        right_hdr = war_loc_get("ui.coop.roles_title", "CO-OP UNITS");
        break;
    default:
        right_hdr = pname;
        break;
    }
    draw_frame_header(renderer, ui,
                      war_loc_get("ui.options.title", "OPTIONS"), right_hdr,
                      150, 140, scale);

    /* Left Main Settings Panel (x=8, y=26, w=193, h=168) */
    draw_bevel_panel(renderer, 8, 26, 193, 168, scale, 18, 16, 13, 152, 122, 56);
    draw_score_fit(renderer, ui, 13, 30, 180, right_hdr, 1, scale);
    fill_rect(renderer, 12, 41, 185, 1, scale, 96, 78, 40);

    /* Right Info / Summary Panel (x=205, y=26, w=107, h=146) */
    draw_bevel_panel(renderer, 205, 26, 107, 146, scale, 20, 17, 13, 168, 136,
                     62);
    draw_score_centered(renderer, ui, 258, 30,
                        war_loc_get("ui.options.summary", "SUMMARY"), 1, scale);
    fill_rect(renderer, 211, 41, 95, 1, scale, 96, 78, 40);

    if (opt->kind == WAR_MP_OPT_GRAPHICS) {
        char buf[32];

        draw_score_fit(renderer, ui, 14, 46, 180,
                       war_loc_get("ui.options.display_mode", "DISPLAY MODE"),
                       0, scale);
        draw_score_fit(renderer, ui, 14, 102, 180,
                       war_loc_get("ui.options.resolution", "RESOLUTION"), 0,
                       scale);
        draw_score_fit(renderer, ui, 14, 132, 180,
                       war_loc_get("ui.options.graphics_mode", "GRAPHICS MODE"),
                       0, scale);

        draw_score_fit(renderer, ui, 211, 48, 95, "MODE:", 1, scale);
        draw_score_fit(renderer, ui, 211, 58, 95,
                       mp_display_mode_label(opt->display_mode), 0, scale);
        draw_score_fit(renderer, ui, 211, 74, 95, "SIZE:", 1, scale);
        snprintf(buf, sizeof(buf), "%d X %d", opt->res_w, opt->res_h);
        draw_score_fit(renderer, ui, 211, 84, 95, buf, 0, scale);
        draw_score_fit(renderer, ui, 211, 100, 95, "STYLE:", 1, scale);
        draw_score_fit(renderer, ui, 211, 110, 95,
                       opt->graphics_new ? "NEW (WIDESCREEN)" : "CLASSIC", 0,
                       scale);
        draw_score_fit(renderer, ui, 211, 126, 95, "SCALE:", 1, scale);
        draw_score_fit(renderer, ui, 211, 136, 95,
                       mp_scale_mode_label(opt->graphics_scale), 0, scale);
    } else if (opt->kind == WAR_MP_OPT_AUDIO) {
        static const char *const vdef[4] = {"MASTER", "MUSIC", "SOUNDS", "VOICE"};
        int v;

        for (v = 0; v < 4; v++) {
            int ry = 46 + v * 35;
            char vkey[32];
            char pct[16];
            int focus = (hover == v || highlight == v);

            snprintf(vkey, sizeof(vkey), "ui.audio.vol_%d", v);
            fill_rect_alpha(renderer, 12, ry, 185, 30, scale,
                            focus ? 38 : 24, focus ? 33 : 21, focus ? 21 : 16,
                            224);
            draw_rect(renderer, 12, ry, 185, 30, scale, focus ? 240 : 120,
                      focus ? 204 : 98, focus ? 92 : 48);
            draw_score_fit(renderer, ui, 17, ry + 5, 110,
                           war_loc_get(vkey, vdef[v]), focus ? 1 : 0, scale);
            snprintf(pct, sizeof(pct), "%3d%%", opt->volumes[v]);
            draw_score_right_fit(renderer, ui, 191, ry + 5, 42, pct, 1, scale);
        }
        draw_score_fit(renderer, ui, 211, 48, 95, "LEFT CLICK:", 1, scale);
        draw_score_fit(renderer, ui, 211, 58, 95, "DRAG SLIDER", 0, scale);
        draw_score_fit(renderer, ui, 211, 76, 95, "RIGHT CLICK:", 1, scale);
        draw_score_fit(renderer, ui, 211, 86, 95, "-10% VOLUME", 0, scale);
        draw_score_fit(renderer, ui, 211, 104, 95, "SCROLL WHEEL:", 1, scale);
        draw_score_fit(renderer, ui, 211, 114, 95, "ADJUST +/-10%", 0, scale);
    } else if (opt->kind == WAR_MP_OPT_GAMEPLAY) {
        char spd[24];
        int focus = 0;
        int spd_idx = find_item_by_code(dialog, 0x70u);

        if (spd_idx >= 0 && (spd_idx == hover || spd_idx == highlight)) {
            focus = 1;
        }
        fill_rect_alpha(renderer, 14, 134, 181, 34, scale,
                        focus ? 38 : 24, focus ? 33 : 21, focus ? 21 : 16,
                        224);
        draw_rect(renderer, 14, 134, 181, 34, scale, focus ? 240 : 120,
                  focus ? 204 : 98, focus ? 92 : 48);
        draw_score_fit(renderer, ui, 19, 139, 90,
                       war_loc_get("ui.options.speed", "SPEED"), focus, scale);
        if (opt->speed == 30) {
            snprintf(spd, sizeof(spd), "%s",
                     war_loc_get("ui.options.speed_normal", "30 (NORMAL)"));
        } else {
            snprintf(spd, sizeof(spd), "%d", opt->speed);
        }
        draw_score_right_fit(renderer, ui, 190, 139, 86, spd, 1, scale);

        draw_score_fit(renderer, ui, 211, 48, 95, "ACTIVE MODE:", 1, scale);
        draw_score_fit(renderer, ui, 211, 58, 95,
                       mp_gameplay_full_label(opt->gameplay_mode), 1, scale);
        if (opt->gameplay_mode == WAR_GAMEPLAY_NEW_EXPERIENCE) {
            draw_score_fit(renderer, ui, 211, 74, 95, "RPG RANKS & XP", 0,
                           scale);
            draw_score_fit(renderer, ui, 211, 84, 95, "UNIT SPECS/CASTS", 0,
                           scale);
            draw_score_fit(renderer, ui, 211, 94, 95, "NO CLASSIC AI", 0,
                           scale);
        } else if (opt->gameplay_mode == WAR_GAMEPLAY_NEW) {
            draw_score_fit(renderer, ui, 211, 74, 95, "MODERN HUD & AI", 0,
                           scale);
            draw_score_fit(renderer, ui, 211, 84, 95, "FORMATIONS & PING", 0,
                           scale);
            draw_score_fit(renderer, ui, 211, 94, 95, "NO RPG CLASSES", 0,
                           scale);
        } else {
            draw_score_fit(renderer, ui, 211, 74, 95, "ORIGINAL 1994", 0,
                           scale);
            draw_score_fit(renderer, ui, 211, 84, 95, "DOS BALANCE", 0, scale);
            draw_score_fit(renderer, ui, 211, 94, 95, "CLASSIC AI", 0, scale);
        }
        if (opt->mp_locked) {
            draw_score_fit(renderer, ui, 211, 118, 95, "MP: HOST CONTROLS", 2,
                           scale);
        } else if (opt->mode_locked) {
            draw_score_fit(renderer, ui, 211, 118, 95, "IN-GAME LOCKED", 0,
                           scale);
        }
    } else if (opt->kind == WAR_MP_OPT_LANGUAGE) {
        draw_score_fit(renderer, ui, 211, 48, 95, "ACTIVE:", 1, scale);
        draw_score_fit(renderer, ui, 211, 58, 95,
                       opt->language == 1 ? "DEUTSCH (DE)" : "ENGLISH (EN)", 1,
                       scale);
        draw_score_fit(renderer, ui, 211, 76, 95, "APPLIES INSTANTLY", 0,
                       scale);
        draw_score_fit(renderer, ui, 211, 86, 95, "TO MENUS & HUD", 0, scale);
    } else if (opt->kind == WAR_MP_OPT_MISC) {
        char buf1[24];
        char buf2[24];
        int s1_idx = find_item_by_code(dialog, 0x55u);
        int s2_idx = find_item_by_code(dialog, 0x58u);
        int f1 = (s1_idx >= 0 && (s1_idx == hover || s1_idx == highlight));
        int f2 = (s2_idx >= 0 && (s2_idx == hover || s2_idx == highlight));

        fill_rect_alpha(renderer, 14, 102, 181, 34, scale,
                        f1 ? 38 : 24, f1 ? 33 : 21, f1 ? 21 : 16, 224);
        draw_rect(renderer, 14, 102, 181, 34, scale, f1 ? 240 : 120,
                  f1 ? 204 : 98, f1 ? 92 : 48);
        draw_score_fit(renderer, ui, 19, 107, 92,
                       war_loc_get("ui.options.scroll_speed", "SCROLL"), f1,
                       scale);
        if (opt->scroll_speed == 50) {
            snprintf(buf1, sizeof(buf1), "%s",
                     war_loc_get("ui.options.scroll_normal", "50 (NORMAL)"));
        } else {
            snprintf(buf1, sizeof(buf1), "%d", opt->scroll_speed);
        }
        draw_score_right_fit(renderer, ui, 190, 107, 82, buf1, 1, scale);

        fill_rect_alpha(renderer, 14, 140, 181, 34, scale,
                        f2 ? 38 : 24, f2 ? 33 : 21, f2 ? 21 : 16, 224);
        draw_rect(renderer, 14, 140, 181, 34, scale, f2 ? 240 : 120,
                  f2 ? 204 : 98, f2 ? 92 : 48);
        draw_score_fit(renderer, ui, 19, 145, 92,
                       war_loc_get("ui.options.key_scroll_speed", "KEY SCROLL"),
                       f2, scale);
        if (opt->key_scroll_speed == 50) {
            snprintf(buf2, sizeof(buf2), "%s",
                     war_loc_get("ui.options.scroll_normal", "50 (NORMAL)"));
        } else {
            snprintf(buf2, sizeof(buf2), "%d", opt->key_scroll_speed);
        }
        draw_score_right_fit(renderer, ui, 190, 145, 82, buf2, 1, scale);

        draw_score_fit(renderer, ui, 211, 48, 95, "CONTROLS:", 1, scale);
        draw_score_fit(renderer, ui, 211, 58, 95,
                       opt->controls_new ? "NEW (MODERN)" : "CLASSIC", 1,
                       scale);
        if (opt->controls_new) {
            draw_score_fit(renderer, ui, 211, 74, 95, "LMB: SELECT / BOX", 0,
                           scale);
            draw_score_fit(renderer, ui, 211, 84, 95, "RMB: MOVE / ATTACK", 0,
                           scale);
        } else {
            draw_score_fit(renderer, ui, 211, 74, 95, "DOS 1994 INPUT", 0,
                           scale);
            draw_score_fit(renderer, ui, 211, 84, 95, "LMB ORDERS", 0, scale);
        }
    } else if (opt->kind == WAR_MP_OPT_KEYS) {
        draw_score_fit(renderer, ui, 211, 48, 95, "REBIND:", 1, scale);
        draw_score_fit(renderer, ui, 211, 58, 95, "CLICK ROW + KEY", 0, scale);
        draw_score_fit(renderer, ui, 211, 74, 95, "CLEAR:", 1, scale);
        draw_score_fit(renderer, ui, 211, 84, 95, "RMB OR BACKSPACE", 0,
                       scale);
        draw_score_fit(renderer, ui, 211, 100, 95, "CANCEL:", 1, scale);
        draw_score_fit(renderer, ui, 211, 110, 95, "PRESS ESC", 0, scale);
    } else if (opt->kind == WAR_MP_OPT_COOP_ROLES) {
        draw_score_fit(renderer, ui, 211, 48, 95, "ACCESS:", 1, scale);
        draw_score_fit(renderer, ui, 211, 58, 95,
                       opt->coop_host_can_edit ? "HOST EDITABLE"
                                               : "HOST ONLY (VIEW)",
                       1, scale);
        draw_score_fit(renderer, ui, 211, 76, 95, "CLICK TO CYCLE", 0, scale);
        draw_score_fit(renderer, ui, 211, 86, 95, "BOTH / P1 / P2", 0, scale);
    } else if (opt->kind == WAR_MP_OPT_RESOLUTION) {
        draw_score_fit(renderer, ui, 211, 48, 95, "SELECT WINDOW", 0, scale);
        draw_score_fit(renderer, ui, 211, 58, 95, "OR SCREEN SIZE", 0, scale);
    }

    for (i = 0; i < dialog->count; i++) {
        const WarDialogItem *it = &dialog->items[i];
        int active_toggle = 0;

        if ((opt->kind == WAR_MP_OPT_AUDIO &&
             it->code >= 0x30u && it->code < 0x34u) ||
            (opt->kind == WAR_MP_OPT_GAMEPLAY && it->code == 0x70u) ||
            (opt->kind == WAR_MP_OPT_MISC &&
             (it->code == 0x55u || it->code == 0x58u))) {
            continue;
        }
        if (opt->kind == WAR_MP_OPT_GRAPHICS) {
            if (it->code >= 0x10u && it->code <= 0x12u &&
                opt->display_mode == (int)(it->code - 0x10u)) {
                active_toggle = 1;
            } else if (it->code == 0x54u && opt->graphics_new) {
                active_toggle = 1;
            } else if (it->code == 0x56u && opt->graphics_scale != 0) {
                active_toggle = 1;
            }
        } else if (opt->kind == WAR_MP_OPT_LANGUAGE) {
            if (it->code >= 0x40u && it->code < 0x42u &&
                opt->language == (int)(it->code - 0x40u)) {
                active_toggle = 1;
            }
        } else if (opt->kind == WAR_MP_OPT_MISC) {
            if (it->code == 0x50u && opt->controls_new) {
                active_toggle = 1;
            }
        } else if (opt->kind == WAR_MP_OPT_KEYS) {
            if (it->code >= 0x60u && it->code < 0x66u &&
                opt->keys_capturing_slot == (int)(it->code - 0x60u)) {
                active_toggle = 1;
            }
        }
        draw_styled_btn(renderer, ui, dialog, i, hover, highlight,
                        active_toggle, scale);
    }
}
