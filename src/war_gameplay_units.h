#ifndef WAR_GAMEPLAY_UNITS_H
#define WAR_GAMEPLAY_UNITS_H

#include "war_gameplay.h"

#define WAR_GAMEPLAY_SELECT_R 0
#define WAR_GAMEPLAY_SELECT_G 255
#define WAR_GAMEPLAY_SELECT_B 0
#define WAR_GAMEPLAY_P2_SELECT_R 64
#define WAR_GAMEPLAY_P2_SELECT_G 224
#define WAR_GAMEPLAY_P2_SELECT_B 255

int war_gameplay_is_friendly(const WarSession *session, const WarSimUnit *unit);
int war_gameplay_is_controllable(const WarSession *session,
                                 const WarSimUnit *unit);
int war_gameplay_is_building(const WarSimUnit *unit);
int war_gameplay_unit_visible(const WarGameplay *gameplay,
                              const WarSimUnit *unit);
int war_gameplay_unit_frame(const WarSimUnit *unit);
int war_gameplay_unit_selection_rect(const WarGameplay *gameplay,
                                     const WarSimUnit *unit, SDL_Rect *rect);
const WarGrp *war_gameplay_unit_sprite(const WarGameplay *gameplay,
                                       const WarSimUnit *unit);
int war_gameplay_unit_screen_bounds(const WarGameplay *gameplay,
                                     const WarSimUnit *unit, SDL_Rect *bounds);
int war_gameplay_drag_box_rect(const WarGameplay *gameplay, SDL_Rect *rect);
int war_gameplay_place_box_rect(const WarGameplay *gameplay, SDL_Rect *rect,
                                int *valid);
void war_gameplay_drag_box_color(uint8_t *r, uint8_t *g, uint8_t *b);
void war_gameplay_units_render(SDL_Renderer *renderer,
                               const WarGameplay *gameplay);
void war_gameplay_units_render_scaled(SDL_Renderer *renderer,
                                      const WarGameplay *gameplay,
                                      int origin_x, int origin_y, int scale);
void war_gameplay_units_render_drag_box(SDL_Renderer *renderer,
                                        const WarGameplay *gameplay);
void war_gameplay_units_render_place_box(SDL_Renderer *renderer,
                                         const WarGameplay *gameplay);
void war_gameplay_units_render_place_box_scaled(SDL_Renderer *renderer,
                                                const WarGameplay *gameplay,
                                                int origin_x, int origin_y,
                                                int scale);

#endif
