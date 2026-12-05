#include "war_render.h"

#include "war_archive.h"
#include "war_font.h"
#include "war_loc.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define WAR_UI_BASE_BITMAP_COUNT 18
#define WAR_UI_SCALED_BITMAP_COUNT 4
#define WAR_UI_SCALED_PERCENT 90

static const unsigned int UI_BITMAP_IDS[WAR_UI_BITMAP_COUNT] = {
    0x104, 0xf5, 0xef, 0xf0, 0xf1, 0xf2, 0xf3, 0xf4, 0xfa, 0xfb, 0xed,
    0xf6, 0xf7, 0xf8, 0xf9, 0xeb, 0xec, 0xee,
    WAR_UI_BITMAP_GAME_F1, WAR_UI_BITMAP_GAME_F2,
    WAR_UI_BITMAP_GAME_F3, WAR_UI_BITMAP_GAME_F4
};

static const unsigned int UI_BITMAP_SCALE_SOURCES[WAR_UI_SCALED_BITMAP_COUNT] = {
    0xf1, 0xf2, 0xf3, 0xf4
};

static int war_ui_scale_bitmap(WarBitmap *dst, const WarBitmap *src)
{
    size_t size;
    int x;
    int y;

    if (!dst || !src || !src->data || src->w < 1 || src->h < 1) {
        return 0;
    }
    dst->w = (uint16_t)((src->w * WAR_UI_SCALED_PERCENT + 50) / 100);
    dst->h = (uint16_t)((src->h * WAR_UI_SCALED_PERCENT + 50) / 100);
    if (dst->w < 1 || dst->h < 1) {
        return 0;
    }
    size = (size_t)dst->w * dst->h;
    dst->data = (uint8_t *)malloc(size);
    if (!dst->data) {
        dst->w = 0;
        dst->h = 0;
        return 0;
    }
    for (y = 0; y < dst->h; y++) {
        int src_y = y * src->h / dst->h;

        for (x = 0; x < dst->w; x++) {
            int src_x = x * src->w / dst->w;

            dst->data[y * dst->w + x] =
                src->data[src_y * src->w + src_x];
        }
    }
    dst->size = size;
    return 1;
}

int war_ui_init(WarUiRenderer *ui, const unsigned char *war, size_t war_size)
{
    size_t palette_size = 0;
    unsigned char *palette;
    int loaded = 0;
    int i;

    if (!ui || !war) {
        return 0;
    }
    memset(ui, 0, sizeof(*ui));
    palette = war_load_resource(war, war_size, 0x106, &palette_size);
    if (palette && palette_size >= WAR_PALETTE_SIZE) {
        memcpy(ui->palette, palette, WAR_PALETTE_SIZE);
        ui->palette_ready = 1;
    }
    free(palette);
    for (i = 0; i < WAR_UI_BASE_BITMAP_COUNT; i++) {
        if (war_bitmap_load(&ui->bitmaps[i], war, war_size,
                            UI_BITMAP_IDS[i])) {
            loaded++;
        }
    }
    for (i = 0; i < WAR_UI_SCALED_BITMAP_COUNT; i++) {
        const WarBitmap *src = war_ui_bitmap(ui, UI_BITMAP_SCALE_SOURCES[i]);

        if (war_ui_scale_bitmap(&ui->bitmaps[WAR_UI_BASE_BITMAP_COUNT + i],
                                src)) {
            loaded++;
        }
    }
    ui->loaded = ui->palette_ready && loaded > 0;
    if (!ui->loaded) {
        war_ui_free(ui);
    }
    return ui->loaded;
}

void war_ui_free(WarUiRenderer *ui)
{
    int i;

    if (!ui) {
        return;
    }
    for (i = 0; i < WAR_UI_BITMAP_COUNT; i++) {
        war_bitmap_free(&ui->bitmaps[i]);
    }
    memset(ui, 0, sizeof(*ui));
}

const WarBitmap *war_ui_bitmap(const WarUiRenderer *ui, unsigned int id)
{
    int i;

    if (!ui || id == 0) {
        return NULL;
    }
    for (i = 0; i < WAR_UI_BITMAP_COUNT; i++) {
        if (UI_BITMAP_IDS[i] == id && ui->bitmaps[i].data) {
            return &ui->bitmaps[i];
        }
    }
    return NULL;
}

static const char *dialog_text(const WarDialog *dialog, uint32_t offset)
{
    if (!dialog || offset >= dialog->size) {
        return "";
    }
    return (const char *)(dialog->data + offset);
}

static void draw_dialog_text_scaled(SDL_Renderer *renderer,
                                    const WarUiRenderer *ui, int screen_x,
                                    int screen_y, const char *text, int focus,
                                    int scale, int font_percent)
{
    war_draw_text_ui_percent(renderer, text, screen_x * scale,
                             screen_y * scale, font_percent, ui->palette,
                             focus);
}

static void draw_dialog_text(SDL_Renderer *renderer, const WarUiRenderer *ui,
                             int screen_x, int screen_y, const char *text,
                             int focus, int scale)
{
    draw_dialog_text_scaled(renderer, ui, screen_x, screen_y, text, focus,
                            scale, scale * 100);
}

static void draw_item_caption(SDL_Renderer *renderer, const WarDialog *dialog,
                              const WarUiRenderer *ui, const WarDialogItem *item,
                              const WarBitmap *art, int focus, int scale)
{
    const char *text = war_dialog_item_text(dialog,
        (int)(item - dialog->items));
    int text_percent = item->text_scale ? item->text_scale : scale * 100;
    int width;
    int x;
    int y;

    if (!text || !*text) {
        return;
    }
    text = war_loc_translate_en(text);
    width = war_font_text_width_percent(text, text_percent) / scale;
    if (item->kind == 9) {
        x = item->x + 10;
    } else {
        int art_width = art ? art->w : item->w;

        x = item->x + art_width / 2 - width / 2;
    }
    y = item->y + 3;
    draw_dialog_text_scaled(renderer, ui, dialog->x + x, dialog->y + y, text,
                            focus, scale, text_percent);
}

static void draw_dialog_text_entries(SDL_Renderer *renderer,
                                     const WarDialog *dialog,
                                     const WarUiRenderer *ui, int scale)
{
    int i;

    for (i = 0; i < dialog->text_count; i++) {
        const WarDialogText *entry = &dialog->texts[i];
        const char *text = dialog_text(dialog, entry->text);
        int width;
        int x = entry->x;

        if (!text || !*text || entry->type == 4) {
            continue;
        }
        text = war_loc_translate_en(text);
        if (entry->type == 5) {
            width = war_font_score_text_width(text, scale) / scale;
            x -= width / 2;
            war_draw_score_text_ui(renderer, text, (dialog->x + x) * scale,
                                   (dialog->y + entry->y) * scale, scale,
                                   ui->palette, 0);
            continue;
        }
        width = war_font_text_width(text, scale) / scale;
        if (entry->type == 0 || entry->type == 3) {
            x -= width / 2;
        } else if (entry->type == 2) {
            x -= width;
        }
        draw_dialog_text(renderer, ui, dialog->x + x, dialog->y + entry->y,
                         text, 0, scale);
    }
}

static void draw_dialog_contents(SDL_Renderer *renderer,
                                 const WarDialog *dialog, int hover,
                                 int highlight, const WarUiRenderer *ui,
                                 int scale)
{
    int i;

    if (!dialog) {
        return;
    }
    if (dialog->art_count > 0) {
        const WarBitmap *frame = war_ui_bitmap(ui, dialog->arts[0].id);

        if (frame) {
            war_bitmap_draw_ui(renderer, frame, dialog->x * scale,
                               dialog->y * scale, ui->palette, scale);
        }
    }
    draw_dialog_text_entries(renderer, dialog, ui, scale);

    for (i = 0; i < dialog->count; i++) {
        const WarDialogItem *item = &dialog->items[i];
        int focus = (i == hover || i == highlight);
        unsigned int id = focus ? item->art_pressed : item->art;
        const WarBitmap *art = war_ui_bitmap(ui, id);

        if (!art && item->art) {
            art = war_ui_bitmap(ui, item->art);
        }
        if (art) {
            war_bitmap_draw_ui(renderer, art,
                               (dialog->x + item->x) * scale,
                               (dialog->y + item->y) * scale,
                               ui->palette, scale);
        }
        if (item->kind == 0 || item->kind == 6 || item->kind == 7 ||
            item->kind == 9 || item->kind == 10) {
            draw_item_caption(renderer, dialog, ui, item, art, focus, scale);
        } else if (item->kind == 3) {
            const char *text =
                war_loc_translate_en(war_dialog_item_text(dialog, i));
            int width = war_font_text_width(text, scale) / scale;

            draw_dialog_text(renderer, ui, dialog->x + item->x - width / 2,
                             dialog->y + item->y, text, focus, scale);
        } else if (item->kind == 8 || item->kind == 11) {
            const char *text =
                war_loc_translate_en(war_dialog_item_text(dialog, i));

            draw_dialog_text(renderer, ui, dialog->x + item->x,
                             dialog->y + item->y, text, focus, scale);
        }
    }
}

void war_render_dialog(SDL_Renderer *renderer, const WarDialog *dialog,
                       int hover, int highlight, const WarUiRenderer *ui,
                       int scale)
{
    const WarBitmap *top;
    const WarBitmap *body;

    if (!renderer || !ui || scale < 1) {
        return;
    }
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);

    top = war_ui_bitmap(ui, 0x104);
    body = war_ui_bitmap(ui, 0xf5);
    if (top) {
        war_bitmap_draw_ui(renderer, top, 0, 0, ui->palette, scale);
    }
    if (body) {
        war_bitmap_draw_ui(renderer, body, 0, 70 * scale, ui->palette, scale);
    }
    draw_dialog_contents(renderer, dialog, hover, highlight, ui, scale);
}

void war_render_dialog_overlay(SDL_Renderer *renderer,
                               const WarDialog *dialog, int hover,
                               int highlight, const WarUiRenderer *ui,
                               int scale)
{
    if (!renderer || !ui || scale < 1) {
        return;
    }
    if (getenv("WAR_NATIVE_DEBUG_INPUT")) {
        fprintf(stderr,
                "overlay dialog: x=%d y=%d arts=%d id=%04x palette=%02x%02x%02x\n",
                dialog ? dialog->x : -1, dialog ? dialog->y : -1,
                dialog ? dialog->art_count : -1,
                dialog && dialog->art_count ? dialog->arts[0].id : 0,
                ui->palette[0xe6 * 3], ui->palette[0xe6 * 3 + 1],
                ui->palette[0xe6 * 3 + 2]);
    }
    draw_dialog_contents(renderer, dialog, hover, highlight, ui, scale);
}

static void put16(unsigned char *p, uint16_t value)
{
    p[0] = (unsigned char)(value & 0xff);
    p[1] = (unsigned char)(value >> 8);
}

static void put32(unsigned char *p, uint32_t value)
{
    p[0] = (unsigned char)(value & 0xff);
    p[1] = (unsigned char)((value >> 8) & 0xff);
    p[2] = (unsigned char)((value >> 16) & 0xff);
    p[3] = (unsigned char)((value >> 24) & 0xff);
}

int war_render_dump_bmp(SDL_Renderer *renderer, const char *path)
{
    unsigned char header[54];
    unsigned char *pixels;
    FILE *file;
    int w;
    int h;
    int row;
    size_t stride;
    uint32_t image_size;
    SDL_Texture *old_target;
    SDL_Rect old_viewport;
    int old_logical_w = 0;
    int old_logical_h = 0;

    if (!renderer || !path) {
        return 0;
    }
    old_target = SDL_GetRenderTarget(renderer);
    SDL_RenderGetViewport(renderer, &old_viewport);
    SDL_RenderGetLogicalSize(renderer, &old_logical_w, &old_logical_h);
    SDL_SetRenderTarget(renderer, NULL);
    if (SDL_GetRendererOutputSize(renderer, &w, &h) != 0 || w <= 0 || h <= 0) {
        SDL_SetRenderTarget(renderer, old_target);
        SDL_RenderSetLogicalSize(renderer, old_logical_w, old_logical_h);
        SDL_RenderSetViewport(renderer, &old_viewport);
        return 0;
    }
    stride = (size_t)w * 4;
    image_size = (uint32_t)(stride * (size_t)h);
    pixels = (unsigned char *)malloc(stride * (size_t)h);
    if (!pixels) {
        SDL_SetRenderTarget(renderer, old_target);
        SDL_RenderSetLogicalSize(renderer, old_logical_w, old_logical_h);
        SDL_RenderSetViewport(renderer, &old_viewport);
        return 0;
    }
    SDL_RenderSetLogicalSize(renderer, w, h);
    SDL_RenderSetViewport(renderer, NULL);
    if (SDL_RenderReadPixels(renderer, NULL, SDL_PIXELFORMAT_ABGR8888,
                             pixels, (int)stride) != 0) {
        SDL_SetRenderTarget(renderer, old_target);
        SDL_RenderSetLogicalSize(renderer, old_logical_w, old_logical_h);
        SDL_RenderSetViewport(renderer, &old_viewport);
        free(pixels);
        return 0;
    }
    SDL_SetRenderTarget(renderer, old_target);
    SDL_RenderSetLogicalSize(renderer, old_logical_w, old_logical_h);
    SDL_RenderSetViewport(renderer, &old_viewport);
    memset(header, 0, sizeof(header));
    put16(header, 0x4d42);
    put32(header + 2, (uint32_t)(sizeof(header) + image_size));
    put32(header + 10, sizeof(header));
    put32(header + 14, 40);
    put32(header + 18, (uint32_t)w);
    put32(header + 22, (uint32_t)h);
    put16(header + 26, 1);
    put16(header + 28, 32);
    put32(header + 34, image_size);

    file = fopen(path, "wb");
    if (!file) {
        free(pixels);
        return 0;
    }
    fwrite(header, 1, sizeof(header), file);
    for (row = h - 1; row >= 0; row--) {
        fwrite(pixels + (size_t)row * stride, 1, stride, file);
    }
    fclose(file);
    free(pixels);
    return 1;
}
