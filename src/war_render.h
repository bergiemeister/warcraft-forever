#ifndef WAR_RENDER_H
#define WAR_RENDER_H

#include <SDL.h>

#include "war_dialog.h"
#include "war_graphics.h"

#define WAR_UI_BITMAP_COUNT 20
#define WAR_UI_BITMAP_GAME_F1 0x1001
#define WAR_UI_BITMAP_GAME_F2 0x1002
#define WAR_UI_BITMAP_GAME_F3 0x1003
#define WAR_UI_BITMAP_GAME_F4 0x1004

typedef struct {
    uint8_t palette[WAR_PALETTE_SIZE];
    int palette_ready;
    WarBitmap bitmaps[WAR_UI_BITMAP_COUNT];
    int loaded;
} WarUiRenderer;

int war_ui_init(WarUiRenderer *ui, const unsigned char *war, size_t war_size);
void war_ui_free(WarUiRenderer *ui);
const WarBitmap *war_ui_bitmap(const WarUiRenderer *ui, unsigned int id);
void war_render_dialog(SDL_Renderer *renderer, const WarDialog *dialog,
                       int hover, int highlight, const WarUiRenderer *ui,
                       int scale);
void war_render_dialog_overlay(SDL_Renderer *renderer,
                               const WarDialog *dialog, int hover,
                               int highlight, const WarUiRenderer *ui,
                               int scale);
int war_render_dump_bmp(SDL_Renderer *renderer, const char *path);

#endif
