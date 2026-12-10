#ifndef WAR_GAMEPLAY_HUD_H
#define WAR_GAMEPLAY_HUD_H

#include "war_gameplay.h"

typedef struct {
    int show_player_badge;
    char badge_top[16];
    char badge_sub[16];
    int badge_highlight;
    int show_info_panel;
    char owner_line[32];
    char faction_line[32];
    char detail_line[32];
    char extra_line[32];
} WarUnitHudInfo;

void war_gameplay_hud_render(SDL_Renderer *renderer,
                             const WarGameplay *gameplay);
int war_gameplay_hud_status_text(const WarGameplay *gameplay, char *out,
                                 size_t size, int *show_costs,
                                 uint32_t *gold_cost, uint32_t *lumber_cost);
int war_gameplay_hud_unit_info(const WarSession *session,
                               const WarSimUnit *unit,
                               WarUnitHudInfo *out);
int war_gameplay_hud_group_slot_at(int x, int y);
int war_gameplay_hud_group_slot_at_count(int x, int y, int selected_count);
int war_gameplay_hud_global_prod_hit(const WarGameplay *gameplay, int x, int y,
                                     uint16_t *out_bldg_ref,
                                     uint8_t *out_kind, uint8_t *out_arg,
                                     uint8_t *out_seat);
int war_gameplay_hud_idle_worker_count(const WarGameplay *gameplay,
                                       uint16_t *out_indices, int cap);
int war_gameplay_hud_idle_worker_hit(const WarGameplay *gameplay, int x, int y);
int war_gameplay_hud_exp_spec_hit(const WarGameplay *gameplay, int x, int y);
int war_gameplay_hud_exp_autocast_slot_at(const WarGameplay *gameplay, int x,
                                           int y);
int war_gameplay_hud_exp_portrait_spec_icon(int gameplay_mode,
                                            const WarSimUnit *unit);
void war_gameplay_hud_invalidate_renderer(SDL_Renderer *renderer);

#endif
