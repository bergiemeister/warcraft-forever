#include "war_hud.h"

#include "war_font.h"
#include "war_loc.h"

#include <stdio.h>

#define HUD_SCALE 2
#define MINIMAP_ORIGIN_X 3
#define MINIMAP_ORIGIN_Y 6
#define MINIMAP_SIZE 64
#define VIEW_TILES_X 15
#define VIEW_TILES_Y 11

static uint16_t rd16(const unsigned char *p)
{
    return (uint16_t)(p[0] | ((uint16_t)p[1] << 8));
}

static Uint8 color_channel(const uint8_t *palette, unsigned char index,
                           int channel)
{
    if (!palette) {
        return 0;
    }
    return (Uint8)((palette[(size_t)index * 3 + channel] << 2) |
                   (palette[(size_t)index * 3 + channel] >> 4));
}

static void set_color(SDL_Renderer *renderer, const uint8_t *palette,
                      unsigned char index)
{
    SDL_SetRenderDrawColor(renderer, color_channel(palette, index, 0),
                           color_channel(palette, index, 1),
                           color_channel(palette, index, 2), 255);
}

int war_hud_init_race(WarHud *hud, const unsigned char *war, size_t war_size,
                      const unsigned char *scenario, size_t scenario_size,
                      unsigned int player_race)
{
    unsigned int race;
    int ok = 1;

    if (!hud || !scenario || scenario_size < 0x86) {
        return 0;
    }
    memset(hud, 0, sizeof(*hud));
    race = player_race & 1u;
    hud->race = (int)race;
    ok &= war_bitmap_load(&hud->minimap_panel, war, war_size, 0xe2 + race);
    war_bitmap_load(&hud->score_panel, war, war_size, 0xe6 + race);
    ok &= war_bitmap_load(&hud->status_panel, war, war_size, 0xe4 + race);
    ok &= war_bitmap_load(&hud->counter_panel, war, war_size, 0xdc + race);
    ok &= war_bitmap_load(&hud->message_panel, war, war_size, 0xe0 + race);
    ok &= war_bitmap_load(&hud->right_strip, war, war_size, 0xde + race);
    ok &= war_bitmap_load(&hud->info_normal, war, war_size, 0x16c);
    ok &= war_bitmap_load(&hud->info_pressed, war, war_size, 0x16d);
    war_bitmap_load(&hud->cost_lumber_icon, war, war_size, 0x199);
    war_bitmap_load(&hud->cost_gold_icon, war, war_size, 0x198);
    hud->lumber = rd16(scenario + 0x3e);
    hud->gold = rd16(scenario + 0x40);
    if (scenario_size >= 0x96) {
        uint16_t obj_off = rd16(scenario + 0x94);

        if (obj_off > 0 && obj_off < scenario_size) {
            size_t cap = sizeof(hud->objectives_text) - 1;
            size_t avail = scenario_size - obj_off;
            size_t i;

            if (avail < cap) {
                cap = avail;
            }
            for (i = 0; i < cap && scenario[obj_off + i] != '\0'; i++) {
                hud->objectives_text[i] = (char)scenario[obj_off + i];
            }
            hud->objectives_text[i] = '\0';
        }
    }
    hud->ready = ok;
    return ok;
}

int war_hud_init(WarHud *hud, const unsigned char *war, size_t war_size,
                 const unsigned char *scenario, size_t scenario_size)
{
    if (!scenario || scenario_size < 0x86) {
        return 0;
    }
    return war_hud_init_race(hud, war, war_size, scenario, scenario_size,
                             rd16(scenario + 0x84) & 1u);
}

#define HUD_MINIMAP_CACHE_SLOTS 4

typedef struct {
    const WarHud *hud;
    SDL_Renderer *renderer;
    SDL_Texture *tex;
} HudMinimapCache;

static HudMinimapCache minimap_caches[HUD_MINIMAP_CACHE_SLOTS];

void war_hud_invalidate_renderer(SDL_Renderer *renderer)
{
    int i;

    if (!renderer) {
        return;
    }
    for (i = 0; i < HUD_MINIMAP_CACHE_SLOTS; i++) {
        if (minimap_caches[i].renderer == renderer) {
            if (minimap_caches[i].tex) {
                SDL_DestroyTexture(minimap_caches[i].tex);
            }
            memset(&minimap_caches[i], 0, sizeof(minimap_caches[i]));
        }
    }
}

static void hud_minimap_drop_hud(const WarHud *hud)
{
    int i;

    if (!hud) {
        return;
    }
    for (i = 0; i < HUD_MINIMAP_CACHE_SLOTS; i++) {
        if (minimap_caches[i].hud == hud) {
            if (minimap_caches[i].tex) {
                SDL_DestroyTexture(minimap_caches[i].tex);
            }
            memset(&minimap_caches[i], 0, sizeof(minimap_caches[i]));
        }
    }
}

static SDL_Texture *hud_minimap_tex_acquire(SDL_Renderer *renderer,
                                            const WarHud *hud)
{
    int i;
    int free_idx = -1;
    SDL_Texture *tex;

    for (i = 0; i < HUD_MINIMAP_CACHE_SLOTS; i++) {
        if (minimap_caches[i].hud == hud &&
            minimap_caches[i].renderer == renderer && minimap_caches[i].tex) {
            return minimap_caches[i].tex;
        }
        if (free_idx < 0 && !minimap_caches[i].tex) {
            free_idx = i;
        }
    }
    if (free_idx < 0) {
        free_idx = 0;
        if (minimap_caches[0].tex) {
            SDL_DestroyTexture(minimap_caches[0].tex);
        }
        memset(&minimap_caches[0], 0, sizeof(minimap_caches[0]));
    }
    tex = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888,
                            SDL_TEXTUREACCESS_STREAMING, MINIMAP_SIZE,
                            MINIMAP_SIZE);
    if (!tex) {
        return NULL;
    }
    minimap_caches[free_idx].hud = hud;
    minimap_caches[free_idx].renderer = renderer;
    minimap_caches[free_idx].tex = tex;
    return tex;
}

void war_hud_free(WarHud *hud)
{
    if (!hud) {
        return;
    }
    hud_minimap_drop_hud(hud);
    war_bitmap_free(&hud->minimap_panel);
    war_bitmap_free(&hud->score_panel);
    war_bitmap_free(&hud->status_panel);
    war_bitmap_free(&hud->counter_panel);
    war_bitmap_free(&hud->message_panel);
    war_bitmap_free(&hud->right_strip);
    war_bitmap_free(&hud->info_normal);
    war_bitmap_free(&hud->info_pressed);
    war_bitmap_free(&hud->cost_lumber_icon);
    war_bitmap_free(&hud->cost_gold_icon);
    memset(hud, 0, sizeof(*hud));
}

static unsigned char terrain_minimap_color(const WarTerrain *terrain,
                                            int tile)
{
    uint16_t tile_word;
    uint16_t cell;
    size_t base;

    if (!terrain || !terrain->quads || !terrain->pixels) {
        return 0;
    }
    tile_word = terrain->tiles[tile];
    cell = rd16(terrain->quads + (size_t)(tile_word & 0x7ff) * 8);
    base = ((cell & 0xffe0u) >> 5) * 64;
    if (base + 0x3f >= terrain->pixels_size) {
        return 0;
    }
    return terrain->pixels[base + 0x3f];
}

static void draw_rect(SDL_Renderer *renderer, const uint8_t *palette,
                      unsigned char index, int x, int y, int w, int h)
{
    SDL_Rect rect;

    rect.x = x * HUD_SCALE;
    rect.y = y * HUD_SCALE;
    rect.w = w * HUD_SCALE;
    rect.h = h * HUD_SCALE;
    set_color(renderer, palette, index);
    SDL_RenderFillRect(renderer, &rect);
}

static void draw_outline(SDL_Renderer *renderer, const uint8_t *palette,
                         unsigned char index, int x, int y, int w, int h)
{
    SDL_Rect rect;

    rect.x = x * HUD_SCALE;
    rect.y = y * HUD_SCALE;
    rect.w = w * HUD_SCALE;
    rect.h = h * HUD_SCALE;
    set_color(renderer, palette, index);
    SDL_RenderDrawRect(renderer, &rect);
}

static void draw_minimap(SDL_Renderer *renderer, const WarHud *hud,
                         const WarTerrain *terrain, const WarFog *fog,
                         const WarSim *sim, const uint8_t *palette,
                         int scroll_x, int scroll_y, int world_w, int world_h)
{
    int row;
    int col;
    int box_w = (world_w > 0 ? (world_w + 8) / 16 : VIEW_TILES_X);
    int box_h = (world_h > 0 ? (world_h + 8) / 16 : VIEW_TILES_Y);

    if (!hud->ready || !terrain || !fog || !sim) {
        return;
    }
    war_bitmap_draw(renderer, &hud->minimap_panel, 0, 0, palette, HUD_SCALE);
    {
        SDL_Texture *mm_tex = hud_minimap_tex_acquire(renderer, hud);

        if (mm_tex) {
            uint32_t pal32[256];
            uint32_t pixels[MINIMAP_SIZE * MINIMAP_SIZE];
            uint16_t fog_mask = (fog->viewer_owner == 1) ? 0x1f00u : 0x001fu;
            SDL_Rect dst = {MINIMAP_ORIGIN_X * HUD_SCALE,
                            MINIMAP_ORIGIN_Y * HUD_SCALE,
                            MINIMAP_SIZE * HUD_SCALE,
                            MINIMAP_SIZE * HUD_SCALE};
            int p;

            for (p = 0; p < 256; p++) {
                uint8_t r = color_channel(palette, (unsigned char)p, 0);
                uint8_t g = color_channel(palette, (unsigned char)p, 1);
                uint8_t b = color_channel(palette, (unsigned char)p, 2);

                pal32[p] = 0xff000000u | ((uint32_t)r << 16) |
                           ((uint32_t)g << 8) | b;
            }
            for (row = 0; row < MINIMAP_SIZE; row++) {
                for (col = 0; col < MINIMAP_SIZE; col++) {
                    int tile = row * 64 + col;
                    unsigned char index = terrain_minimap_color(terrain, tile);

                    if ((fog->map[tile] & fog_mask) != 0) {
                        index = 0x60;
                    }
                    pixels[tile] = pal32[index];
                }
            }
            SDL_UpdateTexture(mm_tex, NULL, pixels,
                              MINIMAP_SIZE * (int)sizeof(uint32_t));
            SDL_RenderCopy(renderer, mm_tex, NULL, &dst);
        } else {
            for (row = 0; row < MINIMAP_SIZE; row++) {
                for (col = 0; col < MINIMAP_SIZE; col++) {
                    int tile = row * 64 + col;
                    unsigned char index = terrain_minimap_color(terrain, tile);
                    uint16_t fog_mask =
                        (fog->viewer_owner == 1) ? 0x1f00u : 0x001fu;

                    if ((fog->map[tile] & fog_mask) != 0) {
                        index = 0x60;
                    }
                    draw_rect(renderer, palette, index, MINIMAP_ORIGIN_X + col,
                              MINIMAP_ORIGIN_Y + row, 1, 1);
                }
            }
        }
    }
    for (int i = 0; i < sim->count; i++) {
        const WarSimUnit *unit = &sim->units[i];
        int size = unit->type >= 32 && unit->type <= 49 ? 2 : 1;
        SDL_Rect rect;

        if (!unit->active || unit->type == WAR_SIM_CORPSE_TYPE) {
            continue;
        }
        if (unit->owner == 4 || unit->type == WAR_SIM_GOLD_MINE_TYPE) {
            if (!war_fog_visible(fog, unit->tx, unit->ty, fog->viewer_owner)) {
                continue;
            }
        } else if (!war_fog_in_sight(fog, unit->tx, unit->ty)) {
            continue;
        }
        rect.x = (MINIMAP_ORIGIN_X + unit->tx) * HUD_SCALE;
        rect.y = (MINIMAP_ORIGIN_Y + unit->ty) * HUD_SCALE;
        rect.w = size * HUD_SCALE;
        rect.h = size * HUD_SCALE;
        if (unit->owner == 4 || unit->type == WAR_SIM_GOLD_MINE_TYPE) {
            SDL_SetRenderDrawColor(renderer, 252, 232, 48, 255);
        } else if (unit->owner == (uint8_t)fog->viewer_owner) {
            SDL_SetRenderDrawColor(renderer, 0, 224, 0, 255);
        } else if (war_sim_are_allies(sim, (uint8_t)fog->viewer_owner,
                                      unit->owner)) {
            SDL_SetRenderDrawColor(renderer, 64, 224, 255, 255);
        } else {
            SDL_SetRenderDrawColor(renderer, 252, 48, 48, 255);
        }
        SDL_RenderFillRect(renderer, &rect);
    }
    {
        int vx = scroll_x;
        int vy = scroll_y;
        int vw = box_w;
        int vh = box_h;

        if (vx < 0) {
            vx = 0;
        }
        if (vy < 0) {
            vy = 0;
        }
        if (vw > MINIMAP_SIZE - vx) {
            vw = MINIMAP_SIZE - vx;
        }
        if (vh > MINIMAP_SIZE - vy) {
            vh = MINIMAP_SIZE - vy;
        }
        draw_outline(renderer, palette, 0xdb,
                     MINIMAP_ORIGIN_X + vx, MINIMAP_ORIGIN_Y + vy, vw, vh);
    }
}

static void draw_food_icon(SDL_Renderer *renderer, int x, int y, int scale)
{
    static const char *const art[9] = {
        "..#####....",
        ".#HHMMM#...",
        "#HHMMMMB#..",
        "#MMMMMMB#..",
        ".#MMMMBB#W.",
        "..#BBBB#WW#",
        "...####.#W#",
        ".........#.",
        "..........."
    };
    int row;
    int col;

    for (row = 0; row < 9; row++) {
        for (col = 0; col < 11; col++) {
            char c = art[row][col];
            SDL_Rect r;

            if (c == '.') {
                continue;
            }
            if (c == '#') {
                SDL_SetRenderDrawColor(renderer, 36, 18, 12, 255);
            } else if (c == 'H') {
                SDL_SetRenderDrawColor(renderer, 236, 132, 88, 255);
            } else if (c == 'M') {
                SDL_SetRenderDrawColor(renderer, 196, 68, 44, 255);
            } else if (c == 'B') {
                SDL_SetRenderDrawColor(renderer, 132, 40, 24, 255);
            } else {
                SDL_SetRenderDrawColor(renderer, 244, 232, 200, 255);
            }
            r.x = x + col * scale;
            r.y = y + row * scale;
            r.w = scale;
            r.h = scale;
            SDL_RenderFillRect(renderer, &r);
        }
    }
}

static void draw_wide_bar(SDL_Renderer *renderer, const WarBitmap *bmp,
                          int x, int y, int total_w, int fill_src_x,
                          int fill_src_w, const uint8_t *palette)
{
    int base_w;

    if (!bmp || !bmp->data) {
        return;
    }
    base_w = (int)bmp->w * HUD_SCALE;
    if (total_w <= base_w || bmp->w < 8 || fill_src_w <= 0) {
        war_bitmap_draw(renderer, bmp, x, y, palette, HUD_SCALE);
        return;
    }
    {
        int cap_src = 4;
        int body_src = (int)bmp->w - cap_src;
        int cur_x = x + body_src * HUD_SCALE;
        int end_x = x + total_w - cap_src * HUD_SCALE;

        war_bitmap_draw_part(renderer, bmp, 0, 0, body_src, (int)bmp->h,
                             x, y, palette, HUD_SCALE);
        while (cur_x < end_x) {
            int rem_src = (end_x - cur_x + HUD_SCALE - 1) / HUD_SCALE;
            int chunk = rem_src < fill_src_w ? rem_src : fill_src_w;

            war_bitmap_draw_part(renderer, bmp, fill_src_x, 0, chunk,
                                 (int)bmp->h, cur_x, y, palette, HUD_SCALE);
            cur_x += chunk * HUD_SCALE;
        }
        war_bitmap_draw_part(renderer, bmp, body_src, 0, cap_src, (int)bmp->h,
                             end_x, y, palette, HUD_SCALE);
    }
}

static void draw_panels(SDL_Renderer *renderer, const WarHud *hud,
                        const uint8_t *palette, const WarFog *fog,
                        const WarSim *sim, int scroll_x, int scroll_y,
                        int view_w, int zoom_percent)
{
    char text[128];

    uint8_t viewer;
    int pop_used;
    int pop_cap;
    int lw;
    int gw;
    int bar_w;

    if (!hud->ready || !sim) {
        return;
    }
    bar_w = view_w > 0 ? view_w : 240 * HUD_SCALE;
    draw_wide_bar(renderer, &hud->counter_panel, 72 * HUD_SCALE, 0, bar_w,
                  220, 16, palette);
    draw_wide_bar(renderer, &hud->message_panel, 72 * HUD_SCALE,
                  188 * HUD_SCALE, bar_w, 80, 120, palette);
    war_bitmap_draw(renderer, &hud->right_strip, 72 * HUD_SCALE + bar_w, 0,
                    palette, HUD_SCALE);
    war_bitmap_draw(renderer, &hud->status_panel, 0, 72 * HUD_SCALE,
                    palette, HUD_SCALE);

    viewer = (fog && fog->viewer_owner >= 0 && fog->viewer_owner < 4)
                 ? (uint8_t)fog->viewer_owner
                 : 0u;
    pop_used = war_sim_player_used_food(sim, viewer);
    pop_cap = war_sim_player_food(sim, viewer);
    draw_food_icon(renderer, (WAR_HUD_COUNTER_X + 3) * HUD_SCALE,
                   2 * HUD_SCALE, HUD_SCALE);
    {
        int food_focus =
            (pop_used >= pop_cap)
                ? 2
                : ((pop_cap > 0 && pop_used + 3 >= pop_cap) ? 1 : 0);

        snprintf(text, sizeof(text), "%d/%d", pop_used, pop_cap);
        war_draw_score_text_ui(renderer, text,
                               (WAR_HUD_COUNTER_X + 16) * HUD_SCALE,
                               WAR_HUD_COUNTER_TEXT_Y * HUD_SCALE, HUD_SCALE,
                               palette, food_focus);
    }
    snprintf(text, sizeof(text), "%d", hud->lumber);
    lw = war_font_score_text_width(text, 1);
    war_draw_score_text_ui(renderer, text,
                           (WAR_HUD_COUNTER_X + 97 - lw) * HUD_SCALE,
                           WAR_HUD_COUNTER_TEXT_Y * HUD_SCALE, HUD_SCALE,
                           palette, 0);
    {
        int live_gold = (int)war_sim_player_gold(sim, viewer);

        snprintf(text, sizeof(text), "%d", live_gold);
        gw = war_font_score_text_width(text, 1);
        war_draw_score_text_ui(renderer, text,
                               (WAR_HUD_COUNTER_X + 197 - gw) * HUD_SCALE,
                               WAR_HUD_COUNTER_TEXT_Y * HUD_SCALE, HUD_SCALE,
                               palette, 0);
    }
    if (sim->gameplay_new) {
        uint32_t g_min = 0;
        uint32_t l_min = 0;
        int gx = (WAR_HUD_COUNTER_X + 214) * HUD_SCALE;

        war_sim_player_income_per_min(sim, viewer, &g_min, &l_min);
        snprintf(text, sizeof(text), "+%u/m", (unsigned)l_min);
        war_draw_score_text_ui_percent(renderer, text,
                                       (WAR_HUD_COUNTER_X + 114) * HUD_SCALE,
                                       3 * HUD_SCALE, 130, palette, 0);
        snprintf(text, sizeof(text), "+%u/m", (unsigned)g_min);
        if (bar_w < 528 &&
            gx + war_font_score_text_width(text, 1) * 130 / 100 >
                WAR_HUD_COUNTER_X * HUD_SCALE + bar_w - 4) {
            gx = WAR_HUD_COUNTER_X * HUD_SCALE + bar_w -
                 war_font_score_text_width(text, 1) * 130 / 100 - 4;
        }
        war_draw_score_text_ui_percent(renderer, text, gx, 3 * HUD_SCALE, 130,
                                       palette, 0);
    }
    if (zoom_percent > 100 && bar_w >= 528) {
        int zw;

        snprintf(text, sizeof(text), "%d.%02dX", zoom_percent / 100,
                 zoom_percent % 100);
        zw = war_font_score_text_width(text, 1) * 130 / 100;
        war_draw_score_text_ui_percent(
            renderer, text, WAR_HUD_COUNTER_X * HUD_SCALE + bar_w - zw - 8,
            3 * HUD_SCALE, 130, palette, 1);
    }
    (void)scroll_x;
    (void)scroll_y;
}

static void draw_score_page(SDL_Renderer *renderer, const WarHud *hud,
                            const WarFog *fog, const WarSim *sim,
                            const WarScore *score, const uint8_t *palette)
{
    char text[256];
    const WarBitmap *bg;
    uint8_t viewer;

    if (!hud || !hud->ready || !sim || !score) {
        return;
    }
    viewer = (fog && fog->viewer_owner >= 0 && fog->viewer_owner < 4)
                 ? (uint8_t)fog->viewer_owner
                 : 0u;
    bg = hud->score_panel.data ? &hud->score_panel : &hud->minimap_panel;
    war_bitmap_draw(renderer, bg, 0, 0, palette, HUD_SCALE);
    text[0] = '\0';
    if (score->page == 1) {
        int active_men = 0;
        int active_bld = 0;
        int killed_men = 0;
        int killed_bld = 0;
        int i;

        for (i = 0; i < 4; i++) {
            int is_enemy = sim->lan_mode
                               ? !war_sim_are_allies(sim, viewer, (uint8_t)i)
                               : (i != (int)viewer);

            if (is_enemy) {
                killed_men += (int)sim->dead_men[i];
                killed_bld += (int)sim->dead_buildings[i];
            }
        }
        for (i = 0; i < sim->count; i++) {
            const WarSimUnit *u = &sim->units[i];

            if (!u->active || u->owner != viewer) {
                continue;
            }
            if (u->type < 32) {
                active_men++;
            } else if (u->type >= 0x20 && u->type <= 0x31) {
                active_bld++;
            }
        }
        snprintf(text, sizeof(text),
                 war_loc_get(
                     "hud.score.page1_fmt",
                     "active\n men: \t%d\n bldg:\t%d\ndead\n men: \t%d\n bldg:\t%d\nkilled\n men: \t%d\n bldg:\t%d"),
                 active_men, active_bld, (int)sim->dead_men[viewer],
                 (int)sim->dead_buildings[viewer], killed_men, killed_bld);
    } else if (score->page == 2) {
        snprintf(text, sizeof(text),
                 war_loc_get(
                     "hud.score.page2_fmt",
                     "gold\n harvested\n %lu\n\nlumber\n harvested\n %lu"),
                 (unsigned long)sim->harvested_gold[viewer],
                 (unsigned long)sim->harvested_lumber[viewer]);
    } else {
        const char *rank = war_score_rank_for(score, hud->race, viewer);
        const char *obj = war_loc_translate_en(hud->objectives_text);

        snprintf(text, sizeof(text),
                 war_loc_get("hud.score.page3_fmt", "score:\n %u\n%s\n\n%s"),
                 (unsigned)score->player[viewer], rank ? rank : "",
                 obj ? obj : "");
    }
    war_draw_score_text_ui_multiline(renderer, text, 6 * HUD_SCALE,
                                     6 * HUD_SCALE, HUD_SCALE, 1, 8, palette,
                                     0);
}

void war_hud_render_ex(SDL_Renderer *renderer, const WarHud *hud,
                       const WarTerrain *terrain, const WarFog *fog,
                       const WarSim *sim, const WarScore *score,
                       const uint8_t *palette, int scroll_x, int scroll_y,
                       int view_w, int view_h, int world_w, int world_h,
                       int zoom_percent)
{
    if (!renderer || !hud) {
        return;
    }
    (void)view_h;
    if (score && score->page > 0) {
        draw_score_page(renderer, hud, fog, sim, score, palette);
    } else {
        draw_minimap(renderer, hud, terrain, fog, sim, palette,
                     scroll_x, scroll_y, world_w, world_h);
    }
    draw_panels(renderer, hud, palette, fog, sim, scroll_x, scroll_y, view_w,
                zoom_percent);
}

void war_hud_render(SDL_Renderer *renderer, const WarHud *hud,
                    const WarTerrain *terrain, const WarFog *fog,
                    const WarSim *sim, const WarScore *score,
                    const uint8_t *palette, int scroll_x, int scroll_y)
{
    war_hud_render_ex(renderer, hud, terrain, fog, sim, score, palette,
                      scroll_x, scroll_y, 240 * HUD_SCALE, 176 * HUD_SCALE,
                      240, 176, 100);
}

int war_hud_score_panel_hit(int screen_x, int screen_y)
{
    int x = screen_x / HUD_SCALE;
    int y = screen_y / HUD_SCALE;

    return screen_x >= 0 && screen_y >= 0 && x >= 0 && x < 72 && y >= 0 &&
           y < 72;
}

int war_hud_minimap_tile(int screen_x, int screen_y, int *tile_x, int *tile_y)
{
    int x;
    int y;

    if (!tile_x || !tile_y) {
        return 0;
    }
    x = screen_x / HUD_SCALE - MINIMAP_ORIGIN_X;
    y = screen_y / HUD_SCALE - MINIMAP_ORIGIN_Y;
    if (screen_x < 0 || screen_y < 0 || x < 0 || y < 0 ||
        x >= MINIMAP_SIZE || y >= MINIMAP_SIZE) {
        return 0;
    }
    *tile_x = x;
    *tile_y = y;
    return 1;
}
