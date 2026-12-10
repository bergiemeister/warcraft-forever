#ifndef WAR_GRAPHICS_H
#define WAR_GRAPHICS_H

#include <SDL.h>

#include <stddef.h>
#include <stdint.h>

#define WAR_GRP_MAX_FRAMES 128
#define WAR_PALETTE_SIZE 768
#define WAR_SIDE_GRAPHICS_COUNT 144
#define WAR_FLIC_WIDTH 320
#define WAR_FLIC_HEIGHT 200

typedef struct {
    uint8_t xoff;
    uint8_t yoff;
    uint8_t w;
    uint8_t h;
    const uint8_t *pixels;
} WarGrpFrame;

typedef struct {
    uint16_t w;
    uint16_t h;
    uint8_t *data;
    size_t size;
} WarBitmap;

typedef struct {
    int16_t hot_x;
    int16_t hot_y;
    uint16_t w;
    uint16_t h;
    const uint8_t *pixels;
    uint8_t *data;
    size_t size;
} WarCursor;

typedef struct {
    uint8_t pixels[WAR_FLIC_WIDTH * WAR_FLIC_HEIGHT];
    uint8_t palette[WAR_PALETTE_SIZE];
    uint16_t width;
    uint16_t height;
    SDL_Texture *texture;
    int texture_width;
    int texture_height;
} WarFlicFrame;

typedef struct {
    WarFlicFrame *frames;
    unsigned int count;
    unsigned int current;
    uint32_t speed_ms;
} WarFlicClip;

typedef struct {
    uint8_t *data;
    size_t size;
    uint16_t frame_count;
    uint8_t max_w;
    uint8_t max_h;
    WarGrpFrame frames[WAR_GRP_MAX_FRAMES];
} WarGrp;

int war_flic_load_first_frame(WarFlicFrame *frame, const char *path);
int war_flic_load_clip(WarFlicClip *clip, const char *path);
int war_flic_load_clip_ex(WarFlicClip *clip, const char *path,
                          const uint8_t *initial_palette, unsigned int pal_last);
void war_flic_free(WarFlicFrame *frame);
void war_flic_free_clip(WarFlicClip *clip);
void war_flic_draw(SDL_Renderer *renderer, WarFlicFrame *frame, int scale);
void war_flic_draw_at(SDL_Renderer *renderer, WarFlicFrame *frame,
                      int x, int y, int scale);
void war_flic_clip_draw(SDL_Renderer *renderer, WarFlicClip *clip, int scale);
void war_flic_clip_draw_at(SDL_Renderer *renderer, WarFlicClip *clip,
                           int x, int y, int scale);
int war_bitmap_load(WarBitmap *bitmap, const unsigned char *war, size_t war_size,
                    unsigned int id);
void war_bitmap_free(WarBitmap *bitmap);
void war_graphics_invalidate_renderer(SDL_Renderer *renderer);
void war_bitmap_draw(SDL_Renderer *renderer, const WarBitmap *bitmap,
                     int x, int y, const uint8_t *palette, int scale);
void war_bitmap_draw_part(SDL_Renderer *renderer, const WarBitmap *bitmap,
                          int src_x, int src_y, int src_w, int src_h,
                          int dst_x, int dst_y, const uint8_t *palette,
                          int scale);
void war_bitmap_draw_ui(SDL_Renderer *renderer, const WarBitmap *bitmap,
                        int x, int y, const uint8_t *palette, int scale);
int war_grp_load(WarGrp *grp, const unsigned char *war, size_t war_size,
                 unsigned int id);
void war_grp_free(WarGrp *grp);
int war_cursor_load(WarCursor *cursor, const unsigned char *war, size_t war_size,
                    unsigned int id);
void war_cursor_free(WarCursor *cursor);
void war_cursor_draw(SDL_Renderer *renderer, const WarCursor *cursor,
                     int x, int y, const uint8_t *palette, int scale);
void war_grp_draw(SDL_Renderer *renderer, const WarGrp *grp, int frame,
                  int x, int y, const uint8_t *palette, int flip_x, int scale);
void war_grp_draw_scaled_alpha(SDL_Renderer *renderer, const WarGrp *grp,
                               int frame, int x, int y, int dst_w, int dst_h,
                               const uint8_t *palette, Uint8 alpha);
unsigned char *war_scenario_palette_load(const unsigned char *war,
                                         size_t war_size,
                                         const unsigned char *scenario,
                                         size_t scenario_size);
unsigned char *war_scenario_palette_load_race(const unsigned char *war,
                                              size_t war_size,
                                              const unsigned char *scenario,
                                              size_t scenario_size,
                                              unsigned int player_race);
void war_build_side_graphics(uint16_t out[WAR_SIDE_GRAPHICS_COUNT],
                             unsigned int player_race, unsigned int enemy_race);
unsigned int war_unit_graphics_index(uint8_t type, uint8_t owner);
unsigned int war_unit_carrying_graphics_index(uint8_t type, uint8_t owner,
                                              uint8_t carry_kind);
unsigned int war_unit_building_graphics_index(uint8_t type, uint8_t owner,
                                              int finished);
int war_unit_animation_frame(uint8_t anim, uint8_t facing);

#endif
