#ifndef WAR_GAMEPLAY_HUD_H
#define WAR_GAMEPLAY_HUD_H

#include "war_gameplay.h"

void war_gameplay_hud_render(SDL_Renderer *renderer,
                             const WarGameplay *gameplay);
int war_gameplay_hud_status_text(const WarGameplay *gameplay, char *out,
                                 size_t size, int *show_costs,
                                 uint32_t *gold_cost, uint32_t *lumber_cost);
int war_gameplay_hud_group_slot_at(int x, int y);

#endif
