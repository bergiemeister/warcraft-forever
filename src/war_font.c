#include "war_font.h"

#include "war_archive.h"

#include <stddef.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    unsigned char *data;
    size_t size;
    unsigned char first;
    unsigned char bytes_per_row;
    unsigned char rows;
    const unsigned char *table;
    int glyph_count;
} WarFont;

static WarFont loaded_font;
static WarFont score_font;

static void set_font_color(SDL_Renderer *renderer, int set, int value);

static const unsigned char GLYPHS[38][7] = {
    {0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11},
    {0x1E, 0x11, 0x11, 0x1E, 0x11, 0x11, 0x1E},
    {0x0F, 0x10, 0x10, 0x10, 0x10, 0x10, 0x0F},
    {0x1E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x1E},
    {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F},
    {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10},
    {0x0F, 0x10, 0x10, 0x13, 0x11, 0x11, 0x0F},
    {0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11},
    {0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x1F},
    {0x07, 0x02, 0x02, 0x02, 0x02, 0x12, 0x0C},
    {0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11},
    {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F},
    {0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11},
    {0x11, 0x19, 0x15, 0x13, 0x11, 0x11, 0x11},
    {0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E},
    {0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10},
    {0x0E, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0D},
    {0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11},
    {0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E},
    {0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04},
    {0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E},
    {0x11, 0x11, 0x11, 0x11, 0x11, 0x0A, 0x04},
    {0x11, 0x11, 0x11, 0x15, 0x15, 0x1B, 0x11},
    {0x11, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x11},
    {0x11, 0x11, 0x0A, 0x04, 0x04, 0x04, 0x04},
    {0x1F, 0x01, 0x02, 0x04, 0x08, 0x10, 0x1F},
    {0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E},
    {0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E},
    {0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F},
    {0x1F, 0x02, 0x04, 0x02, 0x01, 0x11, 0x0E},
    {0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02},
    {0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E},
    {0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E},
    {0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08},
    {0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E},
    {0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C},
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
    {0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x00}
};

static int glyph_index(char c)
{
    if (c >= 'a' && c <= 'z') {
        c = (char)(c - 32);
    }
    if (c >= 'A' && c <= 'Z') {
        return c - 'A';
    }
    if (c >= '0' && c <= '9') {
        return 26 + (c - '0');
    }
    if (c == ' ') {
        return 36;
    }
    if (c == '-') {
        return 37;
    }
    return 36;
}

static int load_font_id(WarFont *font, const unsigned char *war, size_t war_size,
                        unsigned int id)
{
    unsigned char *data;
    size_t size = 0;

    if (!font || !war) {
        return 0;
    }
    data = war_load_resource(war, war_size, id, &size);
    if (!data || size < 7) {
        free(data);
        return 0;
    }
    free(font->data);
    memset(font, 0, sizeof(*font));
    font->data = data;
    font->size = size;
    font->first = data[0];
    font->bytes_per_row = data[1];
    font->rows = data[2];
    font->table = data + 4;
    font->glyph_count = (int)((size - 4) / 3);
    if (font->glyph_count > 256 - font->first) {
        font->glyph_count = 256 - font->first;
    }
    return 1;
}

int war_font_load_resource(const unsigned char *war, size_t war_size)
{
    if (!load_font_id(&loaded_font, war, war_size, 0xd7)) {
        return 0;
    }
    load_font_id(&score_font, war, war_size, 0xd8);
    return 1;
}

int war_font_glyph_count(void)
{
    return loaded_font.glyph_count;
}

int war_font_score_glyph_count(void)
{
    return score_font.glyph_count;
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

static void set_ui_font_color(SDL_Renderer *renderer, const uint8_t *palette,
                              unsigned char base, int value)
{
    if (base == 0xfe) {
        if (value == 1) {
            SDL_SetRenderDrawColor(renderer, 255, 64, 56, 255);
        } else {
            SDL_SetRenderDrawColor(renderer, 24, 4, 4, 255);
        }
        return;
    }
    if (!palette) {
        set_font_color(renderer, 0, value);
        return;
    }
    SDL_SetRenderDrawColor(renderer,
                           ui_palette_channel(palette,
                                              (unsigned char)(base + value - 1), 0),
                           ui_palette_channel(palette,
                                              (unsigned char)(base + value - 1), 1),
                           ui_palette_channel(palette,
                                              (unsigned char)(base + value - 1), 2),
                           255);
}

static int resource_text_width_font(const WarFont *font, const char *text,
                                    int scale)
{
    size_t i = 0;
    int line = 0;
    int widest = 0;

    while (text[i]) {
        unsigned char ch = (unsigned char)text[i];
        int glyph;

        if (ch == '@' && text[i + 1]) {
            if (text[i + 1] == '@') {
                ch = '@';
                i += 2;
            } else if (text[i + 1] == '1' || text[i + 1] == '2') {
                i += 2;
                continue;
            } else {
                i++;
                continue;
            }
        } else if (ch == '\n') {
            if (line > widest) {
                widest = line;
            }
            line = 0;
            i++;
            continue;
        } else if (ch == '\t') {
            i++;
            continue;
        }
        glyph = (int)ch - font->first;
        if (glyph >= 0 && glyph < font->glyph_count) {
            line += font->table[glyph * 3 + 2];
        } else {
            line++;
        }
        i++;
    }
    if (line > widest) {
        widest = line;
    }
    return widest * scale;
}

static void draw_resource_text_ui_font_ex(SDL_Renderer *renderer,
                                          const WarFont *font,
                                          const char *text, int x, int y,
                                          int scale, int line_gap,
                                          int tab_width,
                                          const uint8_t *palette, int focus)
{
    unsigned char base = (focus == 2) ? 0xfe : (focus ? 0xf6 : 0xf3);
    unsigned char esc1 = 0xf6;
    unsigned char esc2 = base;
    int column = 0;
    int cur_y = y;
    size_t i = 0;

    while (text[i]) {
        unsigned char ch = (unsigned char)text[i];
        int glyph;
        int glyph_offset;
        int glyph_width;
        int row;
        int col;

        if (ch == '@' && text[i + 1]) {
            if (text[i + 1] == '@') {
                ch = '@';
                i += 2;
            } else if (text[i + 1] == '1') {
                base = esc1;
                i += 2;
                continue;
            } else if (text[i + 1] == '2') {
                base = esc2;
                i += 2;
                continue;
            } else {
                i++;
                continue;
            }
        } else if (ch == '\n') {
            if (line_gap >= 0) {
                cur_y += (font->rows + line_gap) * scale;
                column = 0;
            }
            i++;
            continue;
        } else if (ch == '\t') {
            if (tab_width > 0) {
                column += tab_width - (column % tab_width);
            }
            i++;
            continue;
        }
        glyph = (int)ch - font->first;
        if (glyph < 0 || glyph >= font->glyph_count) {
            column++;
            i++;
            continue;
        }
        glyph_offset = font->table[glyph * 3] |
                       (font->table[glyph * 3 + 1] << 8);
        glyph_width = font->table[glyph * 3 + 2];
        for (row = 0; row < font->rows; row++) {
            for (col = 0; col < glyph_width; col++) {
                unsigned char byte = font->table[glyph_offset +
                    row * ((glyph_width + 3) / 4) + col / 4];
                int value = (byte >> (2 * (col % 4))) & 3;
                SDL_Rect r;

                if (value == 0) {
                    continue;
                }
                set_ui_font_color(renderer, palette, base, value);
                r.x = x + (column + col) * scale;
                r.y = cur_y + row * scale;
                r.w = scale;
                r.h = scale;
                SDL_RenderFillRect(renderer, &r);
            }
        }
        column += glyph_width;
        i++;
    }
}

static void draw_resource_text_ui_font(SDL_Renderer *renderer,
                                       const WarFont *font, const char *text,
                                       int x, int y, int scale,
                                       const uint8_t *palette, int focus)
{
    draw_resource_text_ui_font_ex(renderer, font, text, x, y, scale, -1, 0,
                                  palette, focus);
}

static int scaled_text_width(int width, int percent)
{
    return (width * percent + 99) / 100;
}

static int resource_text_width_percent(const char *text, int percent)
{
    size_t i = 0;
    int line = 0;
    int widest = 0;

    while (text[i]) {
        unsigned char ch = (unsigned char)text[i];
        int glyph;

        if (ch == '@' && text[i + 1]) {
            if (text[i + 1] == '@') {
                ch = '@';
                i += 2;
            } else if (text[i + 1] == '1' || text[i + 1] == '2') {
                i += 2;
                continue;
            } else {
                i++;
                continue;
            }
        } else if (ch == '\n') {
            int line_width = scaled_text_width(line, percent);

            if (line_width > widest) {
                widest = line_width;
            }
            line = 0;
            i++;
            continue;
        } else if (ch == '\t') {
            i++;
            continue;
        }
        glyph = (int)ch - loaded_font.first;
        if (glyph >= 0 && glyph < loaded_font.glyph_count) {
            line += loaded_font.table[glyph * 3 + 2];
        } else {
            line++;
        }
        i++;
    }
    if (scaled_text_width(line, percent) > widest) {
        widest = scaled_text_width(line, percent);
    }
    return widest;
}

static void draw_resource_text_ui_font_percent(SDL_Renderer *renderer,
                                               const WarFont *font,
                                               const char *text, int x, int y,
                                               int percent,
                                               const uint8_t *palette,
                                               int focus)
{
    unsigned char base = (focus == 2) ? 0xfe : (focus ? 0xf6 : 0xf3);
    unsigned char esc1 = 0xf6;
    unsigned char esc2 = base;
    int column = 0;
    size_t i = 0;

    while (text[i]) {
        unsigned char ch = (unsigned char)text[i];
        int glyph;
        int glyph_offset;
        int glyph_width;
        int row;
        int col;

        if (ch == '@' && text[i + 1]) {
            if (text[i + 1] == '@') {
                ch = '@';
                i += 2;
            } else if (text[i + 1] == '1') {
                base = esc1;
                i += 2;
                continue;
            } else if (text[i + 1] == '2') {
                base = esc2;
                i += 2;
                continue;
            } else {
                i++;
                continue;
            }
        } else if (ch == '\n' || ch == '\t') {
            i++;
            continue;
        }
        glyph = (int)ch - font->first;
        if (glyph < 0 || glyph >= font->glyph_count) {
            column++;
            i++;
            continue;
        }
        glyph_offset = font->table[glyph * 3] |
                       (font->table[glyph * 3 + 1] << 8);
        glyph_width = font->table[glyph * 3 + 2];
        for (row = 0; row < font->rows; row++) {
            for (col = 0; col < glyph_width; col++) {
                unsigned char byte = font->table[glyph_offset +
                    row * ((glyph_width + 3) / 4) + col / 4];
                int value = (byte >> (2 * (col % 4))) & 3;
                SDL_Rect r;
                int pos = column + col;

                if (value == 0) {
                    continue;
                }
                set_ui_font_color(renderer, palette, base, value);
                r.x = x + pos * percent / 100;
                r.w = x + (pos + 1) * percent / 100 - r.x;
                r.y = y + row * percent / 100;
                r.h = y + (row + 1) * percent / 100 - r.y;
                if (r.w < 1) {
                    r.w = 1;
                }
                if (r.h < 1) {
                    r.h = 1;
                }
                SDL_RenderFillRect(renderer, &r);
            }
        }
        column += glyph_width;
        i++;
    }
}

static void draw_resource_text_ui_percent(SDL_Renderer *renderer,
                                          const char *text, int x, int y,
                                          int percent,
                                          const uint8_t *palette, int focus)
{
    draw_resource_text_ui_font_percent(renderer, &loaded_font, text, x, y,
                                       percent, palette, focus);
}

static void set_font_color(SDL_Renderer *renderer, int set, int value)
{
    static const SDL_Color colors[2][4] = {
        {{0, 0, 0, 255}, {248, 232, 176, 255},
         {200, 168, 96, 255}, {128, 96, 48, 255}},
        {{0, 0, 0, 255}, {255, 255, 255, 255},
         {208, 208, 208, 255}, {128, 128, 128, 255}}
    };
    SDL_Color c = colors[set & 1][value & 3];

    SDL_SetRenderDrawColor(renderer, c.r, c.g, c.b, 255);
}

static int draw_resource_text(SDL_Renderer *renderer, const char *text,
                              int x, int y, int scale)
{
    int column = 0;
    int set = 0;
    size_t i = 0;

    while (text[i]) {
        unsigned char ch = (unsigned char)text[i];
        int glyph_index_value;
        int glyph_offset;
        int glyph_width;
        int row;
        int col;

        if (ch == '@' && text[i + 1]) {
            if (text[i + 1] == '@') {
                ch = '@';
                i += 2;
            } else if (text[i + 1] == '1' || text[i + 1] == '2') {
                set = text[i + 1] - '1';
                i += 2;
                continue;
            } else {
                i++;
                continue;
            }
        } else if (ch == '\n' || ch == '\t') {
            i++;
            continue;
        }
        glyph_index_value = (int)ch - loaded_font.first;
        if (glyph_index_value < 0 || glyph_index_value >= loaded_font.glyph_count) {
            column++;
            i++;
            continue;
        }
        glyph_offset = loaded_font.table[glyph_index_value * 3] |
                       (loaded_font.table[glyph_index_value * 3 + 1] << 8);
        glyph_width = loaded_font.table[glyph_index_value * 3 + 2];
        for (row = 0; row < loaded_font.rows; row++) {
            for (col = 0; col < glyph_width; col++) {
                unsigned char byte = loaded_font.table[glyph_offset +
                    row * ((glyph_width + 3) / 4) + col / 4];
                int value = (byte >> (2 * (col % 4))) & 3;
                SDL_Rect r;

                if (value == 0) {
                    continue;
                }
                set_font_color(renderer, set, value);
                r.x = x + (column + col) * scale;
                r.y = y + row * scale;
                r.w = scale;
                r.h = scale;
                SDL_RenderFillRect(renderer, &r);
            }
        }
        column += glyph_width;
        i++;
    }
    return column;
}

void war_draw_text(SDL_Renderer *renderer, const char *text,
                   int x, int y, int scale)
{
    size_t i = 0;
    int column = 0;

    if (!renderer || !text || scale < 1) {
        return;
    }
    if (loaded_font.data && loaded_font.glyph_count > 0) {
        draw_resource_text(renderer, text, x, y, scale);
        return;
    }
    SDL_SetRenderDrawColor(renderer, 248, 232, 176, 255);
    while (text[i]) {
        int glyph;
        int row;
        if (text[i] == '@' && text[i + 1] &&
            (text[i + 1] == '1' || text[i + 1] == '2')) {
            i += 2;
            continue;
        }
        glyph = glyph_index(text[i]);
        for (row = 0; row < 7; row++) {
            unsigned char bits = GLYPHS[glyph][row];
            int col;
            for (col = 0; col < 5; col++) {
                if (bits & (1u << (4 - col))) {
                    SDL_Rect r;
                    r.x = x + (column * 6 + col) * scale;
                    r.y = y + row * scale;
                    r.w = scale;
                    r.h = scale;
                    SDL_RenderFillRect(renderer, &r);
                }
            }
        }
        column++;
        i++;
    }
}

int war_font_text_width(const char *text, int scale)
{
    size_t i = 0;
    int count = 0;

    if (!text || scale < 1) {
        return 0;
    }
    if (loaded_font.data && loaded_font.glyph_count > 0) {
        return resource_text_width_font(&loaded_font, text, scale);
    }
    while (text[i]) {
        if (text[i] == '@' && text[i + 1] &&
            (text[i + 1] == '1' || text[i + 1] == '2')) {
            i += 2;
            continue;
        }
        if (text[i] != '\n' && text[i] != '\t') {
            count++;
        }
        i++;
    }
    return count * 6 * scale;
}

int war_font_score_text_width(const char *text, int scale)
{
    if (!text || scale < 1) {
        return 0;
    }
    if (score_font.data && score_font.glyph_count > 0) {
        return resource_text_width_font(&score_font, text, scale);
    }
    return war_font_text_width(text, scale);
}

void war_draw_text_ui(SDL_Renderer *renderer, const char *text,
                      int x, int y, int scale, const uint8_t *palette,
                      int focus)
{
    if (!renderer || !text || scale < 1) {
        return;
    }
    if (loaded_font.data && loaded_font.glyph_count > 0) {
        draw_resource_text_ui_font(renderer, &loaded_font, text, x, y, scale,
                                   palette, focus);
        return;
    }
    war_draw_text(renderer, text, x, y, scale);
}

void war_draw_score_text_ui_percent(SDL_Renderer *renderer, const char *text,
                                    int x, int y, int percent,
                                    const uint8_t *palette, int focus)
{
    if (!renderer || !text || percent < 1) {
        return;
    }
    if (score_font.data && score_font.glyph_count > 0) {
        draw_resource_text_ui_font_percent(renderer, &score_font, text, x, y,
                                           percent, palette, focus);
        return;
    }
    war_draw_text_ui_percent(renderer, text, x, y, percent, palette, focus);
}

void war_draw_score_text_ui(SDL_Renderer *renderer, const char *text,
                            int x, int y, int scale, const uint8_t *palette,
                            int focus)
{
    if (!renderer || !text || scale < 1) {
        return;
    }
    if (score_font.data && score_font.glyph_count > 0) {
        draw_resource_text_ui_font(renderer, &score_font, text, x, y, scale,
                                   palette, focus);
        return;
    }
    war_draw_text_ui(renderer, text, x, y, scale, palette, focus);
}

void war_draw_score_text_ui_multiline(SDL_Renderer *renderer,
                                      const char *text, int x, int y,
                                      int scale, int line_gap, int tab_width,
                                      const uint8_t *palette, int focus)
{
    if (!renderer || !text || scale < 1) {
        return;
    }
    if (score_font.data && score_font.glyph_count > 0) {
        draw_resource_text_ui_font_ex(renderer, &score_font, text, x, y, scale,
                                      line_gap, tab_width, palette, focus);
        return;
    }
    war_draw_text_ui(renderer, text, x, y, scale, palette, focus);
}

int war_font_text_width_percent(const char *text, int percent)
{
    size_t i = 0;
    int count = 0;

    if (!text || percent < 1) {
        return 0;
    }
    if (loaded_font.data && loaded_font.glyph_count > 0) {
        return resource_text_width_percent(text, percent);
    }
    while (text[i]) {
        if (text[i] == '@' && text[i + 1] &&
            (text[i + 1] == '1' || text[i + 1] == '2')) {
            i += 2;
            continue;
        }
        if (text[i] != '\n' && text[i] != '\t') {
            count++;
        }
        i++;
    }
    return count * 6 * percent / 100;
}

void war_draw_text_ui_percent(SDL_Renderer *renderer, const char *text,
                              int x, int y, int percent,
                              const uint8_t *palette, int focus)
{
    if (!renderer || !text || percent < 1) {
        return;
    }
    if (loaded_font.data && loaded_font.glyph_count > 0) {
        draw_resource_text_ui_percent(renderer, text, x, y, percent, palette,
                                      focus);
        return;
    }
    war_draw_text(renderer, text, x, y, percent >= 150 ? 2 : 1);
}
