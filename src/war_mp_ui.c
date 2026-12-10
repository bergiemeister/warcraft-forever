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
    const WarMpMapPreview *prev, const WarCustomConfig *cfg,
    const char *player_name, const char *map_name, int army_total,
    int zero_warn, int pop_limit, int speed, int gameplay_mode, int scale)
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
    int row;
    int i;

    if (!renderer || !ui || !dialog || !cfg || scale < 1) {
        return;
    }
    draw_frame_header(renderer, ui,
                      war_loc_get("ui.custom.title_short", "CUSTOM GAME"),
                      war_loc_get("ui.custom.singleplayer", "SINGLEPLAYER"),
                      140, 104, scale);

    /* Matchup Panel (x=8, y=26, w=193, h=41) */
    draw_bevel_panel(renderer, 8, 26, 193, 41, scale, 18, 16, 13, 152, 122, 56);

    /* Row 0: Player (Green) */
    fill_rect(renderer, 10, 30, 2, 11, scale, 48, 224, 80);
    draw_unit_icon_box(renderer, assets, 13, 29, cfg->player_race ? 1u : 0u,
                       48, 224, 80, scale);
    draw_score_fit(renderer, ui, 32, 32, 56, pname, 1, scale);
    fill_rect_alpha(renderer, 144, 29, 52, 13, scale, 22, 50, 28, 220);
    draw_rect(renderer, 144, 29, 52, 13, scale, 72, 200, 92);
    draw_score_centered_fit(renderer, ui, 170, 32, 48,
                            war_loc_get("ui.custom.player_badge", "PLAYER"),
                            1, scale);

    /* Row 1: Enemy AI (Red) */
    fill_rect(renderer, 10, 48, 2, 11, scale, 224, 80, 64);
    draw_unit_icon_box(renderer, assets, 13, 47, cfg->enemy_race ? 1u : 0u,
                       224, 80, 64, scale);
    draw_score_fit(renderer, ui, 32, 50, 56,
                   war_loc_get("ui.custom.enemy_ai", "ENEMY AI"), 0, scale);

    /* Starting Army Panel (x=8, y=70, w=193, h=123) */
    draw_bevel_panel(renderer, 8, 70, 193, 123, scale, 18, 16, 13, 152, 122, 56);
    draw_score_fit(renderer, ui, 13, 75, 86,
                   war_loc_get("ui.custom.starting_army", "STARTING ARMY"),
                   1, scale);
    if (army_total <= 0 || zero_warn) {
        draw_score_centered_fit(renderer, ui, 124, 75, 48,
                                war_loc_get("ui.custom.need_unit_short",
                                            "NEED >= 1"),
                                2, scale);
    } else {
        snprintf(buf, sizeof(buf),
                 war_loc_get("ui.custom.total_short_fmt", "TOTAL: %d"),
                 army_total);
        draw_score_centered_fit(renderer, ui, 124, 75, 48, buf, 0, scale);
    }
    fill_rect(renderer, 12, 86, 185, 1, scale, 96, 78, 40);

    for (row = 0; row < 7; row++) {
        int ry = 89 + row * 14;
        uint8_t val = cfg->army[row];
        uint8_t icon_id = cfg->player_race ? orc_icons[row] : hum_icons[row];
        const char *label;
        char nexp_buf[48];
        char akey[40];

        draw_unit_icon_box(renderer, assets, 13, ry, icon_id, 176, 144, 68,
                           scale);
        if (gameplay_mode == WAR_GAMEPLAY_NEW_EXPERIENCE &&
            row != 0 && row != 4) {
            uint8_t utype =
                cfg->player_race ? orc_types[row] : hum_types[row];

            war_exp_format_unit_name(utype, 0, 0, nexp_buf, sizeof(nexp_buf));
            label = nexp_buf[0] ? nexp_buf
                                : (cfg->player_race ? orc_names[row]
                                                    : hum_names[row]);
        } else {
            snprintf(akey, sizeof(akey), "ui.custom.army_%s_%d",
                     cfg->player_race ? "orc" : "human", row);
            label = war_loc_get(akey, cfg->player_race ? orc_names[row]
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
        snprintf(sub1, sizeof(sub1), "ARMY:%d  DIFF:%s", army_total,
                 mp_diff_short(cfg->difficulty));
    }
    if (pop_limit <= 0) {
        snprintf(sub2, sizeof(sub2), "%s  SPD:%d",
                 mp_gameplay_short(gameplay_mode), speed);
    } else {
        snprintf(sub2, sizeof(sub2), "%s  POP:%d",
                 mp_gameplay_short(gameplay_mode), pop_limit);
    }
    draw_map_preview_box(renderer, ui, prev, 205, 26, 107, 104, 0, NULL,
                         map_name ? map_name : "", sub1, sub2, scale);

    /* Interactive Buttons */
    for (i = 0; i < dialog->count; i++) {
        const WarDialogItem *it = &dialog->items[i];
        int active_toggle = 0;

        if (it->code == 0u && army_total > 0) {
            active_toggle = 1;
        } else if (it->code == 5u &&
                   gameplay_mode >= WAR_GAMEPLAY_NEW_EXPERIENCE) {
            active_toggle = 1;
        }
        draw_styled_btn(renderer, ui, dialog, i, hover, highlight,
                        active_toggle, scale);
    }
}
