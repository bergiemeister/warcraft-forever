#include "war_graphics.h"

#include "war_archive.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FACE_OFFSET_COUNT 8

static uint16_t rd16(const unsigned char *p)
{
    return (uint16_t)(p[0] | ((uint16_t)p[1] << 8));
}

static uint32_t rd32le(const unsigned char *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static int flic_decode_palette(uint8_t *palette, const uint8_t *src, size_t size,
                               unsigned int pal_last)
{
    uint8_t colors[WAR_PALETTE_SIZE];
    unsigned int packets;
    unsigned int color = 0;
    size_t p = 2;
    unsigned int packet;
    unsigned int i;

    if (size < 2) {
        return 0;
    }
    if (pal_last > 255u) {
        pal_last = 255u;
    }
    memcpy(colors, palette, sizeof(colors));
    packets = rd16(src);
    for (packet = 0; packet < packets; packet++) {
        unsigned int skip;
        unsigned int count;

        if (p + 2 > size) {
            return 0;
        }
        skip = src[p++];
        count = src[p++];
        if (count == 0) {
            count = 256;
        }
        color += skip;
        if (color > 256 || p + count * 3 > size) {
            return 0;
        }
        for (i = 0; i < count; i++) {
            if (color < 256) {
                colors[color * 3 + 0] = (uint8_t)(src[p + 0] >> 2);
                colors[color * 3 + 1] = (uint8_t)(src[p + 1] >> 2);
                colors[color * 3 + 2] = (uint8_t)(src[p + 2] >> 2);
            }
            p += 3;
            color++;
        }
    }
    for (i = 1; i <= pal_last; i++) {
        palette[i * 3 + 0] = colors[i * 3 + 0];
        palette[i * 3 + 1] = colors[i * 3 + 1];
        palette[i * 3 + 2] = colors[i * 3 + 2];
    }
    return 1;
}

static int flic_decode_delta(uint8_t *dst, size_t dst_size, unsigned int width,
                             unsigned int height, const uint8_t *src, size_t size)
{
    size_t p = 0;
    unsigned int lines;
    unsigned int line;
    uint8_t *out = dst;

    if (size < 2 || width == 0 || height == 0 ||
        (size_t)width * height > dst_size) {
        return 0;
    }
    lines = rd16(src);
    p += 2;
    for (line = 0; line < lines; line++) {
        uint8_t *row;
        int packets;

        if (p + 2 > size || (size_t)(out - dst) > dst_size) {
            return 0;
        }
        packets = (int)(int8_t)src[p];
        p += 2;
        if (packets < 0) {
            size_t skip = (size_t)(-packets) * width;

            if ((size_t)(out - dst) + skip > dst_size) {
                return 0;
            }
            out += skip;
            continue;
        }
        row = out;
        while (packets-- > 0) {
            unsigned int skip;
            int count;
            unsigned int words;
            unsigned int i;

            if (p >= size) {
                return 0;
            }
            skip = src[p++];
            if ((size_t)(out - dst) + skip > dst_size) {
                return 0;
            }
            out += skip;
            if (p >= size) {
                return 0;
            }
            count = (int)(int8_t)src[p++];
            if (count == 0) {
                break;
            }
            words = (unsigned int)(count < 0 ? -count : count);
            if ((size_t)(out - dst) + (size_t)words * 2 > dst_size) {
                return 0;
            }
            if (count < 0) {
                if (p + 2 > size) {
                    return 0;
                }
                uint8_t low = src[p];
                uint8_t high = src[p + 1];
                p += 2;
                for (i = 0; i < words; i++) {
                    out[0] = low;
                    out[1] = high;
                    out += 2;
                }
            } else {
                if (p + (size_t)words * 2 > size) {
                    return 0;
                }
                for (i = 0; i < words; i++) {
                    out[0] = src[p];
                    out[1] = src[p + 1];
                    p += 2;
                    out += 2;
                }
            }
        }
        out = row + width;
        if ((size_t)(out - dst) > dst_size) {
            return 0;
        }
    }
    return 1;
}

static int flic_decode_rle(uint8_t *dst, unsigned int width, unsigned int height,
                           const uint8_t *src, size_t size)
{
    size_t s = 0;
    unsigned int row;

    for (row = 0; row < height; row++) {
        uint8_t *line = dst + (size_t)row * width;
        unsigned int x = 0;

        if (s >= size) {
            return 0;
        }
        s++;
        while (x < width) {
            int code;
            unsigned int count;

            if (s >= size) {
                return 0;
            }
            code = (int)(int8_t)src[s++];
            if (code == 0) {
                return 0;
            }
            if (code > 0) {
                if (s >= size) {
                    return 0;
                }
                count = (unsigned int)code;
                if (count > width - x) {
                    count = width - x;
                }
                memset(line + x, src[s++], count);
                x += count;
            } else {
                count = (unsigned int)(-code);
                if (count > width - x) {
                    count = width - x;
                }
                if (s + count > size) {
                    return 0;
                }
                memcpy(line + x, src + s, count);
                s += count;
                x += count;
            }
        }
    }
    return 1;
}

static int flic_decode_chunks(WarFlicFrame *frame, const WarFlicFrame *previous,
                              const uint8_t *initial_palette,
                              unsigned int pal_last,
                              const unsigned char *data, size_t size,
                              size_t offset, uint32_t frame_size)
{
    uint16_t chunks;
    size_t p;
    size_t end;
    unsigned int i;

    if (offset > size || frame_size < 16 || (uint64_t)offset + frame_size > size ||
        rd16(data + offset + 4) != 0xf1fa) {
        return 0;
    }
    if (previous) {
        memcpy(frame->pixels, previous->pixels, sizeof(frame->pixels));
        memcpy(frame->palette, previous->palette, sizeof(frame->palette));
    } else {
        memset(frame->pixels, 0, sizeof(frame->pixels));
        if (initial_palette) {
            memcpy(frame->palette, initial_palette, sizeof(frame->palette));
        } else {
            memset(frame->palette, 0, sizeof(frame->palette));
        }
    }
    chunks = rd16(data + offset + 6);
    p = offset + 16;
    end = offset + frame_size;
    for (i = 0; i < chunks; i++) {
        uint32_t chunk_size;
        uint16_t chunk_type;
        const uint8_t *body;
        size_t body_size;

        if (p + 6 > end) {
            return 0;
        }
        chunk_size = rd32le(data + p);
        chunk_type = rd16(data + p + 4);
        if (chunk_size < 6 || (uint64_t)p + chunk_size > end) {
            return 0;
        }
        body = data + p + 6;
        body_size = chunk_size - 6;
        if (chunk_type == 4) {
            if (!flic_decode_palette(frame->palette, body, body_size, pal_last)) {
                return 0;
            }
        } else if (chunk_type == 7) {
            if (!flic_decode_delta(frame->pixels, sizeof(frame->pixels),
                                   frame->width, frame->height,
                                   body, body_size)) {
                return 0;
            }
        } else if (chunk_type == 15) {
            if (!flic_decode_rle(frame->pixels, frame->width, frame->height,
                                 body, body_size)) {
                return 0;
            }
        } else if (chunk_type == 16) {
            unsigned int row;
            size_t src = 0;
            size_t needed = (size_t)frame->width * frame->height;
            size_t body_offset = (size_t)(body - data);

            if (body_size < needed && body_offset + needed <= end) {
                body_size = needed;
            }
            for (row = 0; row < frame->height; row++) {
                if (src + frame->width > body_size) {
                    return 0;
                }
                memcpy(frame->pixels + (size_t)row * frame->width,
                       body + src, frame->width);
                src += frame->width;
            }
        }
        p += chunk_size;
    }
    return 1;
}

int war_flic_load_first_frame(WarFlicFrame *frame, const char *path)
{
    unsigned char *data;
    size_t size = 0;
    uint32_t rewind;
    uint32_t frame_size;

    if (!frame || !path) {
        return 0;
    }
    memset(frame, 0, sizeof(*frame));
    data = war_read_file(path, &size);
    if (!data || size < 0x90 || rd16(data + 4) != 0xaf12 ||
        rd16(data + 0x0c) != 8 || rd16(data + 0x0e) != 3) {
        free(data);
        return 0;
    }
    frame->width = rd16(data + 8);
    frame->height = rd16(data + 0x0a);
    if (frame->width == 0 || frame->width > WAR_FLIC_WIDTH ||
        frame->height == 0 || frame->height > WAR_FLIC_HEIGHT) {
        free(data);
        return 0;
    }
    rewind = rd32le(data + 0x50);
    frame_size = rd32le(data + rewind);
    if (!flic_decode_chunks(frame, NULL, NULL, 0xefu, data, size, rewind,
                            frame_size)) {
        free(data);
        memset(frame, 0, sizeof(*frame));
        return 0;
    }
    free(data);
    return 1;
}

int war_flic_load_clip_ex(WarFlicClip *clip, const char *path,
                          const uint8_t *initial_palette, unsigned int pal_last)
{
    unsigned char *data;
    size_t size = 0;
    uint16_t frame_count;
    uint32_t rewind;
    size_t offset;
    unsigned int i;

    if (!clip || !path) {
        return 0;
    }
    memset(clip, 0, sizeof(*clip));
    data = war_read_file(path, &size);
    if (!data || size < 0x90 || rd16(data + 4) != 0xaf12 ||
        rd16(data + 0x0c) != 8 || rd16(data + 0x0e) != 3) {
        free(data);
        return 0;
    }
    frame_count = rd16(data + 6);
    clip->speed_ms = rd32le(data + 0x10);
    rewind = rd32le(data + 0x50);
    if (frame_count == 0 || frame_count > 4096 ||
        (uint64_t)rewind + 16 > size) {
        free(data);
        return 0;
    }
    clip->frames = (WarFlicFrame *)calloc(frame_count, sizeof(*clip->frames));
    if (!clip->frames) {
        free(data);
        return 0;
    }
    offset = rewind;
    for (i = 0; i < frame_count; i++) {
        WarFlicFrame *frame = &clip->frames[i];
        uint32_t frame_size = rd32le(data + offset);

        if (i == 0) {
            frame->width = rd16(data + 8);
            frame->height = rd16(data + 0x0a);
            if (frame->width == 0 || frame->width > WAR_FLIC_WIDTH ||
                frame->height == 0 || frame->height > WAR_FLIC_HEIGHT) {
                war_flic_free_clip(clip);
                free(data);
                return 0;
            }
        } else {
            frame->width = clip->frames[0].width;
            frame->height = clip->frames[0].height;
        }
        if (!flic_decode_chunks(frame, i ? &clip->frames[i - 1] : NULL,
                                initial_palette, pal_last,
                                data, size, offset, frame_size)) {
            fprintf(stderr, "flic clip: frame %u decode failed at offset %u size %u\n",
                    i, (unsigned)offset, (unsigned)frame_size);
            war_flic_free_clip(clip);
            free(data);
            return 0;
        }
        offset += frame_size;
    }
    clip->count = frame_count;
    free(data);
    return 1;
}

int war_flic_load_clip(WarFlicClip *clip, const char *path)
{
    return war_flic_load_clip_ex(clip, path, NULL, 0xefu);
}

void war_flic_free(WarFlicFrame *frame)
{
    if (!frame) {
        return;
    }
    if (frame->texture) {
        SDL_DestroyTexture(frame->texture);
        frame->texture = NULL;
    }
    frame->texture_width = 0;
    frame->texture_height = 0;
}

void war_flic_free_clip(WarFlicClip *clip)
{
    unsigned int i;

    if (!clip) {
        return;
    }
    for (i = 0; i < clip->count; i++) {
        war_flic_free(&clip->frames[i]);
    }
    free(clip->frames);
    memset(clip, 0, sizeof(*clip));
}

static uint8_t flic_palette_channel(const uint8_t *palette, unsigned char index,
                                    int channel)
{
    uint8_t value = palette[(size_t)index * 3 + channel];

    return (uint8_t)((value << 2) | (value >> 4));
}

void war_flic_draw_at(SDL_Renderer *renderer, WarFlicFrame *frame,
                      int x, int y, int scale)
{
    SDL_Rect dest;
    void *pixels;
    int pitch;
    unsigned int row_y;

    if (!renderer || !frame || !frame->width || !frame->height || scale < 1) {
        return;
    }
    if (!frame->texture || frame->texture_width != (int)frame->width ||
        frame->texture_height != (int)frame->height) {
        if (frame->texture) {
            SDL_DestroyTexture(frame->texture);
        }
        frame->texture = SDL_CreateTexture(renderer,
                                           SDL_PIXELFORMAT_ARGB8888,
                                           SDL_TEXTUREACCESS_STREAMING,
                                           frame->width, frame->height);
        frame->texture_width = frame->texture ? (int)frame->width : 0;
        frame->texture_height = frame->texture ? (int)frame->height : 0;
    }
    if (!frame->texture) {
        return;
    }
    if (SDL_LockTexture(frame->texture, NULL, &pixels, &pitch) == 0) {
        for (row_y = 0; row_y < frame->height; row_y++) {
            Uint32 *row = (Uint32 *)((unsigned char *)pixels +
                                     (size_t)row_y * pitch);
            unsigned int col_x;

            for (col_x = 0; col_x < frame->width; col_x++) {
                unsigned char index =
                    frame->pixels[(size_t)row_y * frame->width + col_x];
                row[col_x] =
                    0xff000000u |
                    ((Uint32)flic_palette_channel(frame->palette, index, 0) << 16) |
                    ((Uint32)flic_palette_channel(frame->palette, index, 1) << 8) |
                    (Uint32)flic_palette_channel(frame->palette, index, 2);
            }
        }
        SDL_UnlockTexture(frame->texture);
    }
    dest.x = x;
    dest.y = y;
    dest.w = (int)frame->width * scale;
    dest.h = (int)frame->height * scale;
    SDL_RenderCopy(renderer, frame->texture, NULL, &dest);
}

void war_flic_draw(SDL_Renderer *renderer, WarFlicFrame *frame, int scale)
{
    if (!renderer || !frame || !frame->width || !frame->height || scale < 1) {
        return;
    }
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    war_flic_draw_at(renderer, frame, 0, 0, scale);
}

void war_flic_clip_draw_at(SDL_Renderer *renderer, WarFlicClip *clip,
                           int x, int y, int scale)
{
    if (!clip || clip->current >= clip->count) {
        return;
    }
    war_flic_draw_at(renderer, &clip->frames[clip->current], x, y, scale);
}

void war_flic_clip_draw(SDL_Renderer *renderer, WarFlicClip *clip, int scale)
{
    if (!clip || clip->current >= clip->count) {
        return;
    }
    war_flic_draw(renderer, &clip->frames[clip->current], scale);
}

static const uint8_t unit_type_graphics_map[48] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15,
    16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31,
    56, 57, 58, 59, 60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 70, 71
};

static const uint16_t side_graphics_descriptors[72] = {
    0x4119, 0x811a, 0x411b, 0x811c, 0x411d, 0x811e, 0x411f, 0x8120,
    0x4121, 0x8122, 0x4123, 0x8124, 0x4125, 0x8126, 0x9127, 0x5128,
    0x5129, 0x512a, 0x912a, 0x212b, 0x0000, 0x212c, 0x212d, 0x212e,
    0x212f, 0x2130, 0x8131, 0x2132, 0x8133, 0x0000, 0x0000, 0x4134,
    0x4135, 0x8136, 0x4137, 0x8138, 0x4139, 0x813a, 0x413b, 0x813c,
    0x413d, 0x813e, 0x413f, 0x8140, 0x4141, 0x8142, 0x4143, 0x8144,
    0x5145, 0x9146, 0x2147, 0x2148, 0x4149, 0x814a, 0x414b, 0x814c,
    0x414d, 0x814e, 0x414f, 0x8150, 0x4151, 0x8152, 0x4153, 0x8154,
    0x4155, 0x8156, 0x4157, 0x8158, 0x4159, 0x815a, 0x415b, 0x815c
};

static const uint16_t race_masks[2] = {0x4000, 0x8000};

static const uint8_t facing_offsets[FACE_OFFSET_COUNT] = {0, 1, 2, 3, 4, 3, 2, 1};

static Uint8 palette_channel(const uint8_t *palette, unsigned char index, int channel);
static Uint8 ui_palette_channel(const uint8_t *palette, unsigned char index, int channel);

int war_bitmap_load(WarBitmap *bitmap, const unsigned char *war, size_t war_size,
                    unsigned int id)
{
    size_t needed;

    if (!bitmap) {
        return 0;
    }
    memset(bitmap, 0, sizeof(*bitmap));
    bitmap->data = war_load_resource(war, war_size, id, &bitmap->size);
    if (!bitmap->data || bitmap->size < 4) {
        war_bitmap_free(bitmap);
        return 0;
    }
    bitmap->w = rd16(bitmap->data);
    bitmap->h = rd16(bitmap->data + 2);
    needed = 4 + (size_t)bitmap->w * bitmap->h;
    if (bitmap->w == 0 || bitmap->h == 0 || needed > bitmap->size) {
        war_bitmap_free(bitmap);
        return 0;
    }
    return 1;
}

#define BITMAP_TEX_CACHE_SLOTS 32

typedef struct {
    const WarBitmap *bitmap;
    SDL_Renderer *renderer;
    const uint8_t *palette;
    SDL_Texture *tex;
    uint32_t last_use;
} BitmapTexCache;

static BitmapTexCache bitmap_caches[BITMAP_TEX_CACHE_SLOTS];
static uint32_t bitmap_cache_clock = 0;

#define GRP_TEX_CACHE_SLOTS 192

typedef struct {
    const WarGrp *grp;
    int frame;
    SDL_Renderer *renderer;
    const uint8_t *palette;
    SDL_Texture *tex;
    uint32_t last_use;
} GrpTexCache;

static GrpTexCache grp_caches[GRP_TEX_CACHE_SLOTS];
static uint32_t grp_cache_clock = 0;

void war_graphics_invalidate_renderer(SDL_Renderer *renderer)
{
    int i;

    if (!renderer) {
        return;
    }
    for (i = 0; i < BITMAP_TEX_CACHE_SLOTS; i++) {
        if (bitmap_caches[i].renderer == renderer) {
            if (bitmap_caches[i].tex) {
                SDL_DestroyTexture(bitmap_caches[i].tex);
            }
            memset(&bitmap_caches[i], 0, sizeof(bitmap_caches[i]));
        }
    }
    for (i = 0; i < GRP_TEX_CACHE_SLOTS; i++) {
        if (grp_caches[i].renderer == renderer) {
            if (grp_caches[i].tex) {
                SDL_DestroyTexture(grp_caches[i].tex);
            }
            memset(&grp_caches[i], 0, sizeof(grp_caches[i]));
        }
    }
}

static void grp_cache_drop(const WarGrp *grp)
{
    int i;

    if (!grp) {
        return;
    }
    for (i = 0; i < GRP_TEX_CACHE_SLOTS; i++) {
        if (grp_caches[i].grp == grp) {
            if (grp_caches[i].tex) {
                SDL_DestroyTexture(grp_caches[i].tex);
            }
            memset(&grp_caches[i], 0, sizeof(grp_caches[i]));
        }
    }
}

static void bitmap_cache_drop(const WarBitmap *bitmap)
{
    int i;

    if (!bitmap) {
        return;
    }
    for (i = 0; i < BITMAP_TEX_CACHE_SLOTS; i++) {
        if (bitmap_caches[i].bitmap == bitmap) {
            if (bitmap_caches[i].tex) {
                SDL_DestroyTexture(bitmap_caches[i].tex);
            }
            memset(&bitmap_caches[i], 0, sizeof(bitmap_caches[i]));
        }
    }
}

static SDL_Texture *bitmap_tex_acquire(SDL_Renderer *renderer,
                                       const WarBitmap *bitmap,
                                       const uint8_t *palette)
{
    int i;
    int free_idx = -1;
    int oldest_idx = 0;
    uint32_t oldest_use = 0xffffffffu;
    SDL_Texture *tex;
    uint32_t *pixels;
    uint32_t pal32[256];
    int has_alpha = 0;
    size_t count;
    size_t k;

    if (!renderer || !bitmap || !bitmap->data || !palette) {
        return NULL;
    }
    bitmap_cache_clock++;
    for (i = 0; i < BITMAP_TEX_CACHE_SLOTS; i++) {
        if (bitmap_caches[i].bitmap == bitmap &&
            bitmap_caches[i].renderer == renderer &&
            bitmap_caches[i].palette == palette && bitmap_caches[i].tex) {
            bitmap_caches[i].last_use = bitmap_cache_clock;
            return bitmap_caches[i].tex;
        }
        if (free_idx < 0 && !bitmap_caches[i].tex) {
            free_idx = i;
        }
        if (bitmap_caches[i].tex && bitmap_caches[i].last_use < oldest_use) {
            oldest_use = bitmap_caches[i].last_use;
            oldest_idx = i;
        }
    }
    if (free_idx < 0) {
        free_idx = oldest_idx;
        if (bitmap_caches[free_idx].tex) {
            SDL_DestroyTexture(bitmap_caches[free_idx].tex);
        }
        memset(&bitmap_caches[free_idx], 0, sizeof(bitmap_caches[free_idx]));
    }
    count = (size_t)bitmap->w * bitmap->h;
    pixels = (uint32_t *)malloc(count * sizeof(uint32_t));
    if (!pixels) {
        return NULL;
    }
    for (i = 0; i < 256; i++) {
        uint8_t r = palette_channel(palette, (unsigned char)i, 0);
        uint8_t g = palette_channel(palette, (unsigned char)i, 1);
        uint8_t b = palette_channel(palette, (unsigned char)i, 2);

        pal32[i] = 0xff000000u | ((uint32_t)r << 16) | ((uint32_t)g << 8) | b;
    }
    for (k = 0; k < count; k++) {
        unsigned char idx = bitmap->data[4 + k];

        if (idx == 0) {
            pixels[k] = 0x00000000u;
            has_alpha = 1;
        } else {
            pixels[k] = pal32[idx];
        }
    }
    tex = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888,
                            SDL_TEXTUREACCESS_STATIC, bitmap->w, bitmap->h);
    if (!tex) {
        free(pixels);
        return NULL;
    }
    SDL_SetTextureBlendMode(tex, has_alpha ? SDL_BLENDMODE_BLEND
                                           : SDL_BLENDMODE_NONE);
    SDL_UpdateTexture(tex, NULL, pixels, (int)bitmap->w * (int)sizeof(uint32_t));
    free(pixels);
    bitmap_caches[free_idx].bitmap = bitmap;
    bitmap_caches[free_idx].renderer = renderer;
    bitmap_caches[free_idx].palette = palette;
    bitmap_caches[free_idx].tex = tex;
    bitmap_caches[free_idx].last_use = bitmap_cache_clock;
    return tex;
}

void war_bitmap_free(WarBitmap *bitmap)
{
    if (!bitmap) {
        return;
    }
    bitmap_cache_drop(bitmap);
    free(bitmap->data);
    memset(bitmap, 0, sizeof(*bitmap));
}

void war_bitmap_draw(SDL_Renderer *renderer, const WarBitmap *bitmap,
                     int x, int y, const uint8_t *palette, int scale)
{
    war_bitmap_draw_part(renderer, bitmap, 0, 0,
                         bitmap ? (int)bitmap->w : 0,
                         bitmap ? (int)bitmap->h : 0, x, y, palette, scale);
}

void war_bitmap_draw_part(SDL_Renderer *renderer, const WarBitmap *bitmap,
                          int src_x, int src_y, int src_w, int src_h,
                          int dst_x, int dst_y, const uint8_t *palette,
                          int scale)
{
    int row;
    int col;
    int x_end;
    int y_end;

    if (!renderer || !bitmap || !bitmap->data || scale < 1) {
        return;
    }
    if (src_x < 0) {
        src_w += src_x;
        src_x = 0;
    }
    if (src_y < 0) {
        src_h += src_y;
        src_y = 0;
    }
    if (src_w <= 0 || src_h <= 0) {
        return;
    }
    x_end = src_x + src_w;
    y_end = src_y + src_h;
    if (x_end > (int)bitmap->w) {
        x_end = (int)bitmap->w;
    }
    if (y_end > (int)bitmap->h) {
        y_end = (int)bitmap->h;
    }
    if (palette) {
        SDL_Texture *tex = bitmap_tex_acquire(renderer, bitmap, palette);

        if (tex) {
            SDL_Rect src = {src_x, src_y, x_end - src_x, y_end - src_y};
            SDL_Rect dst = {dst_x, dst_y, (x_end - src_x) * scale,
                            (y_end - src_y) * scale};

            if (src.w > 0 && src.h > 0) {
                SDL_RenderCopy(renderer, tex, &src, &dst);
            }
            return;
        }
    }
    for (row = src_y; row < y_end; row++) {
        for (col = src_x; col < x_end; col++) {
            unsigned char index = bitmap->data[4 + row * bitmap->w + col];
            SDL_Rect r;

            if (index == 0) {
                continue;
            }
            r.x = dst_x + (col - src_x) * scale;
            r.y = dst_y + (row - src_y) * scale;
            r.w = scale;
            r.h = scale;
            SDL_SetRenderDrawColor(renderer,
                                   palette_channel(palette, index, 0),
                                   palette_channel(palette, index, 1),
                                   palette_channel(palette, index, 2), 255);
            SDL_RenderFillRect(renderer, &r);
        }
    }
}

void war_bitmap_draw_ui(SDL_Renderer *renderer, const WarBitmap *bitmap,
                        int x, int y, const uint8_t *palette, int scale)
{
    int row;
    int col;

    if (!renderer || !bitmap || !bitmap->data || !palette) {
        return;
    }
    for (row = 0; row < bitmap->h; row++) {
        for (col = 0; col < bitmap->w; col++) {
            unsigned char index = bitmap->data[4 + row * bitmap->w + col];
            SDL_Rect r;

            if (index == 0) {
                continue;
            }
            r.x = x + col * scale;
            r.y = y + row * scale;
            r.w = scale;
            r.h = scale;
            SDL_SetRenderDrawColor(renderer,
                                   ui_palette_channel(palette, index, 0),
                                   ui_palette_channel(palette, index, 1),
                                   ui_palette_channel(palette, index, 2), 255);
            SDL_RenderFillRect(renderer, &r);
        }
    }
}

int war_grp_load(WarGrp *grp, const unsigned char *war, size_t war_size,
                 unsigned int id)
{
    uint16_t frames;
    uint8_t max_w;
    uint8_t max_h;
    int i;

    if (!grp) {
        return 0;
    }
    memset(grp, 0, sizeof(*grp));
    grp->data = war_load_resource(war, war_size, id, &grp->size);
    if (!grp->data || grp->size < 4) {
        war_grp_free(grp);
        return 0;
    }
    frames = rd16(grp->data);
    max_w = grp->data[2];
    max_h = grp->data[3];
    if (frames == 0 || frames > WAR_GRP_MAX_FRAMES ||
        grp->size < 4 + (size_t)frames * 8) {
        war_grp_free(grp);
        return 0;
    }
    grp->frame_count = frames;
    grp->max_w = max_w;
    grp->max_h = max_h;
    for (i = 0; i < frames; i++) {
        const unsigned char *record = grp->data + 4 + i * 8;
        uint32_t offset = (uint32_t)record[4] |
                          ((uint32_t)record[5] << 8) |
                          ((uint32_t)record[6] << 16) |
                          ((uint32_t)record[7] << 24);
        size_t pixel_size = (size_t)record[2] * record[3];

        if (offset + pixel_size > grp->size) {
            war_grp_free(grp);
            return 0;
        }
        grp->frames[i].xoff = record[0];
        grp->frames[i].yoff = record[1];
        grp->frames[i].w = record[2];
        grp->frames[i].h = record[3];
        grp->frames[i].pixels = grp->data + offset;
    }
    return 1;
}

void war_grp_free(WarGrp *grp)
{
    if (!grp) {
        return;
    }
    grp_cache_drop(grp);
    free(grp->data);
    memset(grp, 0, sizeof(*grp));
}

int war_cursor_load(WarCursor *cursor, const unsigned char *war, size_t war_size,
                    unsigned int id)
{
    if (!cursor) {
        return 0;
    }
    memset(cursor, 0, sizeof(*cursor));
    cursor->data = war_load_resource(war, war_size, id, &cursor->size);
    if (!cursor->data || cursor->size < 8) {
        war_cursor_free(cursor);
        return 0;
    }
    cursor->hot_x = (int16_t)rd16(cursor->data);
    cursor->hot_y = (int16_t)rd16(cursor->data + 2);
    cursor->w = rd16(cursor->data + 4);
    cursor->h = rd16(cursor->data + 6);
    if (cursor->w == 0 || cursor->h == 0 ||
        (size_t)cursor->w * cursor->h + 8 > cursor->size) {
        war_cursor_free(cursor);
        return 0;
    }
    cursor->pixels = cursor->data + 8;
    return 1;
}

void war_cursor_free(WarCursor *cursor)
{
    if (!cursor) {
        return;
    }
    free(cursor->data);
    memset(cursor, 0, sizeof(*cursor));
}

void war_cursor_draw(SDL_Renderer *renderer, const WarCursor *cursor,
                     int x, int y, const uint8_t *palette, int scale)
{
    int px;
    int py;

    if (!renderer || !cursor || !cursor->pixels) {
        return;
    }
    for (py = 0; py < cursor->h; py++) {
        for (px = 0; px < cursor->w; px++) {
            unsigned char index = cursor->pixels[py * cursor->w + px];
            SDL_Rect r;
            Uint8 red;
            Uint8 green;
            Uint8 blue;

            if (index == 0) {
                continue;
            }
            if (palette) {
                red = palette_channel(palette, index, 0);
                green = palette_channel(palette, index, 1);
                blue = palette_channel(palette, index, 2);
            } else {
                red = index == 1 ? 0 : 255;
                green = index == 1 ? 0 : 255;
                blue = index == 1 ? 0 : 255;
            }
            r.x = x + px * scale;
            r.y = y + py * scale;
            r.w = scale;
            r.h = scale;
            SDL_SetRenderDrawColor(renderer, red, green, blue, 255);
            SDL_RenderFillRect(renderer, &r);
        }
    }
}

static Uint8 palette_channel(const uint8_t *palette, unsigned char index, int channel)
{
    if (!palette) {
        return 0;
    }
    return (Uint8)((palette[(size_t)index * 3 + channel] << 2) |
                   (palette[(size_t)index * 3 + channel] >> 4));
}

static Uint8 ui_palette_channel(const uint8_t *palette, unsigned char index,
                                int channel)
{
    if (!palette) {
        return 0;
    }
    return (Uint8)((palette[(size_t)index * 3 + channel] << 2) |
                   (palette[(size_t)index * 3 + channel] >> 4));
}

static SDL_Texture *grp_tex_acquire(SDL_Renderer *renderer, const WarGrp *grp,
                                    int frame, const uint8_t *palette)
{
    const WarGrpFrame *f;
    int i;
    int free_idx = -1;
    int oldest_idx = 0;
    uint32_t oldest_use = 0xffffffffu;
    SDL_Texture *tex;
    uint32_t *pixels;
    uint32_t pal32[256];
    int has_alpha = 0;
    size_t count;
    size_t k;

    if (!renderer || !grp || !palette || frame < 0 || frame >= grp->frame_count) {
        return NULL;
    }
    f = &grp->frames[frame];
    if (f->w == 0 || f->h == 0 || !f->pixels) {
        return NULL;
    }
    grp_cache_clock++;
    for (i = 0; i < GRP_TEX_CACHE_SLOTS; i++) {
        if (grp_caches[i].grp == grp && grp_caches[i].frame == frame &&
            grp_caches[i].renderer == renderer &&
            grp_caches[i].palette == palette && grp_caches[i].tex) {
            grp_caches[i].last_use = grp_cache_clock;
            return grp_caches[i].tex;
        }
        if (free_idx < 0 && !grp_caches[i].tex) {
            free_idx = i;
        }
        if (grp_caches[i].tex && grp_caches[i].last_use < oldest_use) {
            oldest_use = grp_caches[i].last_use;
            oldest_idx = i;
        }
    }
    if (free_idx < 0) {
        free_idx = oldest_idx;
        if (grp_caches[free_idx].tex) {
            SDL_DestroyTexture(grp_caches[free_idx].tex);
        }
        memset(&grp_caches[free_idx], 0, sizeof(grp_caches[free_idx]));
    }
    count = (size_t)f->w * f->h;
    pixels = (uint32_t *)malloc(count * sizeof(uint32_t));
    if (!pixels) {
        return NULL;
    }
    for (i = 0; i < 256; i++) {
        uint8_t r = palette_channel(palette, (unsigned char)i, 0);
        uint8_t g = palette_channel(palette, (unsigned char)i, 1);
        uint8_t b = palette_channel(palette, (unsigned char)i, 2);

        pal32[i] = 0xff000000u | ((uint32_t)r << 16) | ((uint32_t)g << 8) | b;
    }
    for (k = 0; k < count; k++) {
        unsigned char idx = f->pixels[k];

        if (idx == 0) {
            pixels[k] = 0x00000000u;
            has_alpha = 1;
        } else {
            pixels[k] = pal32[idx];
        }
    }
    tex = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888,
                            SDL_TEXTUREACCESS_STATIC, f->w, f->h);
    if (!tex) {
        free(pixels);
        return NULL;
    }
    SDL_SetTextureBlendMode(tex, has_alpha ? SDL_BLENDMODE_BLEND
                                           : SDL_BLENDMODE_NONE);
    SDL_UpdateTexture(tex, NULL, pixels, (int)f->w * (int)sizeof(uint32_t));
    free(pixels);
    grp_caches[free_idx].grp = grp;
    grp_caches[free_idx].frame = frame;
    grp_caches[free_idx].renderer = renderer;
    grp_caches[free_idx].palette = palette;
    grp_caches[free_idx].tex = tex;
    grp_caches[free_idx].last_use = grp_cache_clock;
    return tex;
}

void war_grp_draw(SDL_Renderer *renderer, const WarGrp *grp, int frame,
                  int x, int y, const uint8_t *palette, int flip_x, int scale)
{
    const WarGrpFrame *f;
    int px;
    int py;

    if (!renderer || !grp || frame < 0 || frame >= grp->frame_count) {
        return;
    }
    f = &grp->frames[frame];
    if (palette && scale > 0) {
        SDL_Texture *tex = grp_tex_acquire(renderer, grp, frame, palette);

        if (tex) {
            SDL_Rect dst = {x, y, (int)f->w * scale, (int)f->h * scale};

            SDL_RenderCopyEx(renderer, tex, NULL, &dst, 0.0, NULL,
                             flip_x ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE);
            return;
        }
    }
    for (py = 0; py < f->h; py++) {
        for (px = 0; px < f->w; px++) {
            unsigned char index = f->pixels[py * f->w + px];
            SDL_Rect r;

            if (index == 0) {
                continue;
            }
            r.x = x + (flip_x ? (f->w - 1 - px) : px) * scale;
            r.y = y + py * scale;
            r.w = scale;
            r.h = scale;
            SDL_SetRenderDrawColor(renderer,
                                   palette_channel(palette, index, 0),
                                   palette_channel(palette, index, 1),
                                   palette_channel(palette, index, 2), 255);
            SDL_RenderFillRect(renderer, &r);
        }
    }
}

void war_grp_draw_scaled_alpha(SDL_Renderer *renderer, const WarGrp *grp,
                               int frame, int x, int y, int dst_w, int dst_h,
                               const uint8_t *palette, Uint8 alpha)
{
    const WarGrpFrame *f;
    int dy;
    int dx;

    if (!renderer || !grp || frame < 0 || frame >= grp->frame_count ||
        dst_w <= 0 || dst_h <= 0) {
        return;
    }
    f = &grp->frames[frame];
    if (f->w == 0 || f->h == 0) {
        return;
    }
    if (palette) {
        SDL_Texture *tex = grp_tex_acquire(renderer, grp, frame, palette);

        if (tex) {
            SDL_Rect dst = {x, y, dst_w, dst_h};

            if (alpha < 255) {
                SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
                SDL_SetTextureAlphaMod(tex, alpha);
            }
            SDL_RenderCopy(renderer, tex, NULL, &dst);
            if (alpha < 255) {
                SDL_SetTextureAlphaMod(tex, 255);
            }
            return;
        }
    }
    if (alpha < 255) {
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    }
    for (dy = 0; dy < dst_h; dy++) {
        int sy = dy * f->h / dst_h;

        for (dx = 0; dx < dst_w; dx++) {
            int sx = dx * f->w / dst_w;
            unsigned char index = f->pixels[sy * f->w + sx];
            SDL_Rect r;

            if (index == 0) {
                continue;
            }
            r.x = x + dx;
            r.y = y + dy;
            r.w = 1;
            r.h = 1;
            SDL_SetRenderDrawColor(renderer,
                                   palette_channel(palette, index, 0),
                                   palette_channel(palette, index, 1),
                                   palette_channel(palette, index, 2), alpha);
            SDL_RenderFillRect(renderer, &r);
        }
    }
    if (alpha < 255) {
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
    }
}

unsigned char *war_scenario_palette_load_race(const unsigned char *war,
                                              size_t war_size,
                                              const unsigned char *scenario,
                                              size_t scenario_size,
                                              unsigned int player_race)
{
    unsigned char *result;
    unsigned char *scenario_half;
    unsigned char *race_half;
    size_t scenario_size_out = 0;
    size_t race_size_out = 0;
    unsigned int scenario_id;
    unsigned int race_id;

    if (!war || !scenario || scenario_size < 0x86) {
        return NULL;
    }
    scenario_id = rd16(scenario + 0xd8);
    race_id = 0xd4 + (player_race & 1u);
    scenario_half = war_load_resource(war, war_size, scenario_id,
                                      &scenario_size_out);
    race_half = war_load_resource(war, war_size, race_id, &race_size_out);
    if (!scenario_half || scenario_size_out < 384 ||
        !race_half || race_size_out < 384) {
        free(scenario_half);
        free(race_half);
        return NULL;
    }
    result = (unsigned char *)malloc(WAR_PALETTE_SIZE);
    if (!result) {
        free(scenario_half);
        free(race_half);
        return NULL;
    }
    memcpy(result, scenario_half, 384);
    memcpy(result + 384, race_half, 384);
    free(scenario_half);
    free(race_half);
    return result;
}

unsigned char *war_scenario_palette_load(const unsigned char *war,
                                         size_t war_size,
                                         const unsigned char *scenario,
                                         size_t scenario_size)
{
    if (!scenario || scenario_size < 0x86) {
        return NULL;
    }
    return war_scenario_palette_load_race(war, war_size, scenario,
                                          scenario_size, rd16(scenario + 0x84));
}

void war_build_side_graphics(uint16_t out[WAR_SIDE_GRAPHICS_COUNT],
                             unsigned int player_race, unsigned int enemy_race)
{
    unsigned int player_mask;
    unsigned int enemy_mask;
    unsigned int mask;
    int i;

    if (!out) {
        return;
    }
    player_race &= 1;
    enemy_race &= 1;
    player_mask = race_masks[player_race];
    enemy_mask = race_masks[enemy_race] | 0x2000;
    mask = player_mask | enemy_mask;
    for (i = 0; i < 72; i++) {
        unsigned int entry = side_graphics_descriptors[i];
        unsigned int id = entry & 0x0fff;

        if ((entry & mask) == 0 || id == 0) {
            out[i * 2] = 0;
            out[i * 2 + 1] = 0;
            continue;
        }
        out[i * 2] = (entry & enemy_mask) ? (uint16_t)id : 0;
        out[i * 2 + 1] = (entry & player_mask) ? (uint16_t)id : 0;
    }
}

static unsigned int side_graphics_slot(uint8_t type, uint8_t owner,
                                       unsigned int sprite_set)
{
    sprite_set *= 2;
    if (owner == 0) {
        if (type != 0x33 && type != 0x15 && type != 0x18) {
            sprite_set++;
        }
    } else if (owner == 4) {
        if (type != 0x0f && type != 0x32 && type != 0x33) {
            sprite_set++;
        }
    }
    return sprite_set % WAR_SIDE_GRAPHICS_COUNT;
}

unsigned int war_unit_graphics_index(uint8_t type, uint8_t owner)
{
    unsigned int sprite_set;

    if (type >= 0x20 && type <= 0x31) {
        sprite_set = type;
    } else if (type == 2 || type == 3) {
        sprite_set = type == 2 ? 0x34 : 0x35;
    } else if (type < sizeof(unit_type_graphics_map)) {
        sprite_set = unit_type_graphics_map[type];
    } else {
        sprite_set = type;
    }
    return side_graphics_slot(type, owner, sprite_set);
}

unsigned int war_unit_building_graphics_index(uint8_t type, uint8_t owner,
                                              int finished)
{
    if (!finished && type >= 0x20 && type <= 0x2f) {
        return side_graphics_slot(type, owner,
                                  (unsigned int)(56u + (type - 0x20u)));
    }
    return war_unit_graphics_index(type, owner);
}

unsigned int war_unit_carrying_graphics_index(uint8_t type, uint8_t owner,
                                              uint8_t carry_kind)
{
    unsigned int sprite_set;

    if (type != 2 && type != 3) {
        return war_unit_graphics_index(type, owner);
    }
    if (carry_kind == 0x80u) {
        sprite_set = type == 2 ? 0x36 : 0x37;
    } else if (carry_kind == 0x40u) {
        sprite_set = type == 2 ? 0x34 : 0x35;
    } else {
        sprite_set = type;
    }
    return side_graphics_slot(type, owner, sprite_set);
}

int war_unit_animation_frame(uint8_t anim, uint8_t facing)
{
    if (facing >= FACE_OFFSET_COUNT) {
        return anim;
    }
    return (anim + facing_offsets[facing]) & 0xff;
}
