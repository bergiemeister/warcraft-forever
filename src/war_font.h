#ifndef WAR_FONT_H
#define WAR_FONT_H

#include <SDL.h>

#include <stddef.h>
#include <stdint.h>

int war_font_load_resource(const unsigned char *war, size_t war_size);
void war_draw_text(SDL_Renderer *renderer, const char *text,
                   int x, int y, int scale);
int war_font_glyph_count(void);
int war_font_score_glyph_count(void);
int war_font_text_width(const char *text, int scale);
int war_font_score_text_width(const char *text, int scale);
int war_font_text_width_percent(const char *text, int percent);
void war_draw_text_ui(SDL_Renderer *renderer, const char *text,
                      int x, int y, int scale, const uint8_t *palette,
                      int focus);
void war_draw_score_text_ui(SDL_Renderer *renderer, const char *text,
                            int x, int y, int scale, const uint8_t *palette,
                            int focus);
void war_draw_score_text_ui_multiline(SDL_Renderer *renderer,
                                      const char *text, int x, int y,
                                      int scale, int line_gap, int tab_width,
                                      const uint8_t *palette, int focus);
void war_draw_text_ui_percent(SDL_Renderer *renderer, const char *text,
                              int x, int y, int percent,
                              const uint8_t *palette, int focus);
void war_draw_score_text_ui_percent(SDL_Renderer *renderer, const char *text,
                                    int x, int y, int percent,
                                    const uint8_t *palette, int focus);

#endif
