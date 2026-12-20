#include "war_gameplay_selection.h"

#include "war_audio.h"
#include "war_commands.h"
#include "war_fog.h"
#include "war_gameplay_hud.h"
#include "war_gameplay_units.h"
#include "war_loc.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define DRAG_THRESHOLD 6

static int unit_visible(const WarGameplay *gameplay, const WarSimUnit *unit)
{
    return war_gameplay_unit_visible(gameplay, unit);
}

static int unit_selectable(const WarGameplay *gameplay, const WarSimUnit *unit)
{
    return unit && unit->type != WAR_SIM_CORPSE_TYPE &&
           unit_visible(gameplay, unit);
}

static void apply_selection(WarGameplay *gameplay, const uint16_t *indices,
                            int count)
{
    static uint16_t last_unit = 0xffffu;
    static int repeat_clicks = 0;
    WarSession *session;

    if (!gameplay || !gameplay->session) {
        return;
    }
    session = gameplay->session;
    gameplay->command_menu = 0;
    war_sim_select(&session->sim, indices, count);
    if (session->packets.lockstep_enabled) {
        war_packet_enqueue_selection(&session->packets, session->sim.selected,
                                     session->sim.selected_count);
    }
    if (session->war && session->sim.selected_count > 0) {
        uint16_t first_idx = session->sim.selected[0];
        const WarSimUnit *first = &session->sim.units[first_idx];

        if (war_gameplay_is_controllable(session, first)) {
            if (war_sim_is_building(first)) {
                war_audio_play_sfx(session->war, session->war_size, 0x1e7u);
                last_unit = 0xffffu;
                repeat_clicks = 0;
            } else {
                int orc = session->player_race ? 1 : 0;
                unsigned int snd_id;

                if (first_idx == last_unit) {
                    repeat_clicks++;
                } else {
                    last_unit = first_idx;
                    repeat_clicks = 0;
                }
                if (repeat_clicks >= 4) {
                    snd_id = (orc ? 0x20fu : 0x212u) +
                             ((unsigned int)(repeat_clicks - 4) % 3u);
                } else {
                    snd_id = (orc ? 0x205u : 0x20au) +
                             ((unsigned int)(session->tick + repeat_clicks) % 5u);
                }
                war_audio_play_voice(session->war, session->war_size, snd_id);
            }
        }
    }
    fprintf(stderr, "gameplay selection: count=%d", session->sim.selected_count);
    if (session->sim.selected_count > 0) {
        const WarSimUnit *first = &session->sim.units[session->sim.selected[0]];
        SDL_Rect bounds;

        fprintf(stderr, " first=%u owner=%u type=%02x",
                (unsigned)(first - session->sim.units), first->owner,
                first->type);
        if (war_gameplay_unit_screen_bounds(gameplay, first, &bounds)) {
            fprintf(stderr, " screen=%d,%d %dx%d",
                    bounds.x, bounds.y, bounds.w, bounds.h);
        }
    }
    fprintf(stderr, "\n");
}

const WarCommandCard *war_gameplay_active_card(const WarGameplay *gameplay)
{
    const WarSession *session;
    const WarSimUnit *unit;
    const WarCommandCard *card;

    if (!gameplay || !gameplay->session ||
        gameplay->session->sim.selected_count <= 0) {
        return NULL;
    }
    session = gameplay->session;
    unit = &session->sim.units[session->sim.selected[0]];
    if (!war_gameplay_is_controllable(session, unit)) {
        return NULL;
    }
    if (gameplay->command_menu &&
        (gameplay->command_menu == 0x39 ||
         (gameplay->command_menu == 0x3a &&
          gameplay->gameplay_new == WAR_GAMEPLAY_NEW_EXPERIENCE &&
          war_exp_is_eligible_type(unit->type) && !unit->exp_is_skeleton &&
          unit->type != 0x1a) ||
         (gameplay->command_menu == 0x3c &&
          gameplay->gameplay_new == WAR_GAMEPLAY_NEW_EXPERIENCE &&
          war_exp_is_eligible_type(unit->type)) ||
         unit->type == 2 || unit->type == 3)) {
        card = war_command_card(gameplay->command_menu, unit->owner, 0,
                                session->player_race);
        if (card && card->count > 0) {
            return card;
        }
    }
    if ((unit->type == 2 || unit->type == 3) && unit->carry > 0) {
        return war_command_worker_carrying_card(session->player_race);
    }
    if (gameplay->gameplay_new == WAR_GAMEPLAY_NEW_EXPERIENCE &&
        !war_sim_is_building(unit) && war_exp_is_eligible_type(unit->type) &&
        session->sim.selected_count > 1) {
        return war_command_card(0x3b, unit->owner, 0, session->player_race);
    }
    return war_command_card_ex((uint8_t)unit->type, unit->owner,
                               war_sim_is_building(unit), session->player_race,
                               gameplay->gameplay_new);
}

int war_gameplay_find_unit_at_point(const WarGameplay *gameplay, int x, int y)
{
    const WarSession *session;
    int best = -1;
    int best_bottom = -1;
    int i;

    if (!gameplay || !gameplay->session) {
        return -1;
    }
    session = gameplay->session;
    for (i = 0; i < session->sim.count; i++) {
        const WarSimUnit *unit = &session->sim.units[i];
        SDL_Rect bounds;

        if (!unit_selectable(gameplay, unit) ||
            !war_gameplay_unit_screen_bounds(gameplay, unit, &bounds)) {
            continue;
        }
        if (x < bounds.x || x >= bounds.x + bounds.w ||
            y < bounds.y || y >= bounds.y + bounds.h) {
            continue;
        }
        if (bounds.y + bounds.h > best_bottom) {
            best = i;
            best_bottom = bounds.y + bounds.h;
        }
    }
    return best;
}

static int in_view(const WarGameplay *gameplay, int x, int y)
{
    const WarSession *session = gameplay ? gameplay->session : NULL;

    return x >= WAR_GAMEPLAY_VIEW_X &&
           x < WAR_GAMEPLAY_VIEW_X + war_session_view_w(session) &&
           y >= WAR_GAMEPLAY_VIEW_Y &&
           y < WAR_GAMEPLAY_VIEW_Y + war_session_view_h(session);
}

int war_gameplay_find_command_target(const WarGameplay *gameplay, int x, int y)
{
    const WarSession *session;
    int best = -1;
    int best_bottom = -1;
    int i;

    if (!gameplay || !gameplay->session || !in_view(gameplay, x, y)) {
        return -1;
    }
    session = gameplay->session;
    for (i = 0; i < session->sim.count; i++) {
        const WarSimUnit *unit = &session->sim.units[i];
        SDL_Rect bounds;

        if (!unit_visible(gameplay, unit) || war_gameplay_is_friendly(gameplay->session, unit) ||
            unit->type == WAR_SIM_GOLD_MINE_TYPE ||
            unit->type == WAR_SIM_CORPSE_TYPE ||
            !war_gameplay_unit_screen_bounds(gameplay, unit, &bounds)) {
            continue;
        }
        if (x < bounds.x || x >= bounds.x + bounds.w ||
            y < bounds.y || y >= bounds.y + bounds.h) {
            continue;
        }
        if (bounds.y + bounds.h > best_bottom) {
            best = i;
            best_bottom = bounds.y + bounds.h;
        }
    }
    return best;
}

int war_gameplay_find_gold_mine_target(const WarGameplay *gameplay, int x, int y)
{
    const WarSession *session;
    int i;

    if (!gameplay || !gameplay->session || !in_view(gameplay, x, y)) {
        return -1;
    }
    session = gameplay->session;
    for (i = 0; i < session->sim.count; i++) {
        const WarSimUnit *unit = &session->sim.units[i];
        SDL_Rect bounds;

        if (unit->type != WAR_SIM_GOLD_MINE_TYPE ||
            !war_gameplay_unit_visible(gameplay, unit) ||
            !war_gameplay_unit_screen_bounds(gameplay, unit, &bounds)) {
            continue;
        }
        if (x >= bounds.x && x < bounds.x + bounds.w &&
            y >= bounds.y && y < bounds.y + bounds.h) {
            return i;
        }
    }
    return -1;
}

int war_gameplay_find_lumber_tile(const WarGameplay *gameplay, int x, int y,
                                  int *tile_x, int *tile_y)
{
    const WarSession *session;
    int tx;
    int ty;

    if (!gameplay || !gameplay->session || !in_view(gameplay, x, y)) {
        return 0;
    }
    session = gameplay->session;
    if (!session->terrain_ready) {
        return 0;
    }
    {
        int wx;
        int wy;

        war_session_screen_to_world_px(session, x, y, &wx, &wy);
        tx = wx / 16;
        ty = wy / 16;
    }
    if (!war_fog_visible(&session->fog, tx, ty, session->fog_owner) ||
        !war_terrain_is_tree(&session->terrain, tx, ty)) {
        return 0;
    }
    if (tile_x) {
        *tile_x = tx;
    }
    if (tile_y) {
        *tile_y = ty;
    }
    return 1;
}

static int find_friendly_repair_target(const WarGameplay *gameplay, int x, int y)
{
    const WarSession *session;
    int i;

    if (!gameplay || !gameplay->session || !in_view(gameplay, x, y)) {
        return -1;
    }
    session = gameplay->session;
    for (i = 0; i < session->sim.count; i++) {
        const WarSimUnit *unit = &session->sim.units[i];
        SDL_Rect bounds;
        uint16_t max_hp;

        if (!unit->active || !war_gameplay_is_friendly(session, unit) ||
            !war_sim_is_building(unit) ||
            unit->type == WAR_SIM_GOLD_MINE_TYPE ||
            !war_gameplay_unit_screen_bounds(gameplay, unit, &bounds)) {
            continue;
        }
        max_hp = war_sim_unit_max_hp(unit->type);
        if (!unit->under_construction && unit->hp >= max_hp) {
            continue;
        }
        if (x >= bounds.x && x < bounds.x + bounds.w &&
            y >= bounds.y && y < bounds.y + bounds.h) {
            return i;
        }
    }
    return -1;
}

static int find_friendly_depot_target(const WarGameplay *gameplay, int x, int y,
                                      int allow_lumber_mill)
{
    const WarSession *session;
    int i;

    if (!gameplay || !gameplay->session || !in_view(gameplay, x, y)) {
        return -1;
    }
    session = gameplay->session;
    for (i = 0; i < session->sim.count; i++) {
        const WarSimUnit *unit = &session->sim.units[i];
        SDL_Rect bounds;

        if (!unit->active || unit->under_construction ||
            !war_gameplay_is_friendly(session, unit) ||
            (unit->type != WAR_SIM_TOWN_HALL_TYPE &&
             unit->type != WAR_SIM_TOWN_HALL_TYPE_ALT &&
             unit->type != WAR_SIM_DEPOT_TYPE_A &&
             unit->type != WAR_SIM_DEPOT_TYPE_B &&
             !(allow_lumber_mill &&
               (unit->type == 0x2au || unit->type == 0x2bu))) ||
            !war_gameplay_unit_screen_bounds(gameplay, unit, &bounds)) {
            continue;
        }
        if (x >= bounds.x && x < bounds.x + bounds.w &&
            y >= bounds.y && y < bounds.y + bounds.h) {
            return i;
        }
    }
    return -1;
}

static int first_visible_enemy(const WarGameplay *gameplay)
{
    const WarSession *session;
    int i;

    if (!gameplay || !gameplay->session) {
        return -1;
    }
    session = gameplay->session;
    for (i = 0; i < session->sim.count; i++) {
        const WarSimUnit *unit = &session->sim.units[i];

        if (unit_visible(gameplay, unit) && !war_gameplay_is_friendly(gameplay->session, unit)) {
            return i;
        }
    }
    return -1;
}

static int all_selected_buildings(const WarSession *session)
{
    int i;

    if (!session || session->sim.selected_count <= 0) {
        return 0;
    }
    for (i = 0; i < session->sim.selected_count; i++) {
        const WarSimUnit *unit =
            &session->sim.units[session->sim.selected[i]];

        if (!war_sim_is_building(unit)) {
            return 0;
        }
    }
    return 1;
}

static int all_selected_production_buildings(const WarSession *session)
{
    int i;

    if (!session || session->sim.selected_count <= 0) {
        return 0;
    }
    for (i = 0; i < session->sim.selected_count; i++) {
        const WarSimUnit *unit =
            &session->sim.units[session->sim.selected[i]];

        if (!war_sim_is_building(unit) || unit->under_construction ||
            (unit->type != 0x22 && unit->type != 0x23 && unit->type != 0x24 &&
             unit->type != 0x25 && unit->type != 0x26 && unit->type != 0x27 &&
             unit->type != 0x28 && unit->type != 0x29 && unit->type != 0x30 &&
             unit->type != 0x31)) {
            return 0;
        }
    }
    return 1;
}

static void issue_order(WarGameplay *gameplay, int x, int y,
                        uint8_t forced_order, int queued)
{
    WarSession *session;
    int target;
    int command_target;
    int mine_target;
    int lumber_hit;
    int depot_target;
    int repair_target;
    int has_worker = 0;
    int has_carrying_worker = 0;
    int has_lumber_worker = 0;
    int i;

    if (!gameplay || !gameplay->session || !in_view(gameplay, x, y)) {
        return;
    }
    session = gameplay->session;
    if (session->sim.selected_count <= 0) {
        return;
    }
    if (!war_gameplay_is_controllable(
            session, &session->sim.units[session->sim.selected[0]])) {
        gameplay->pending_order = 0;
        return;
    }
    for (i = 0; i < session->sim.selected_count; i++) {
        const WarSimUnit *unit =
            &session->sim.units[session->sim.selected[i]];

        if (unit->type == WAR_SIM_WORKER_TYPE ||
            unit->type == WAR_SIM_WORKER_TYPE_ALT) {
            has_worker = 1;
            if (unit->carry > 0) {
                has_carrying_worker = 1;
                if (unit->carry_kind == WAR_HARVEST_LUMBER) {
                    has_lumber_worker = 1;
                }
            }
        }
    }
    command_target = war_gameplay_find_command_target(gameplay, x, y);
    mine_target = war_gameplay_find_gold_mine_target(gameplay, x, y);
    lumber_hit = war_gameplay_find_lumber_tile(gameplay, x, y, NULL, NULL);
    depot_target = find_friendly_depot_target(gameplay, x, y, has_lumber_worker);
    repair_target = find_friendly_repair_target(gameplay, x, y);
    if (forced_order == WAR_ORDER_EXP_CAST) {
        int slot = (int)gameplay->controls.target_arg;
        const WarSimUnit *first = &session->sim.units[session->sim.selected[0]];
        WarExpAbilityId ab = war_exp_ability_for_unit(
            first->type, first->exp_spec, first->exp_is_skeleton, slot);
        const WarExpAbilityDef *def = war_exp_ability_def(ab);
        int tx = 0;
        int ty = 0;
        uint16_t tref = 0;

        if (!def) {
            gameplay->pending_order = 0;
            return;
        }
        if (def->target_mode == WAR_EXP_TGT_ENEMY ||
            def->target_mode == WAR_EXP_TGT_FRIENDLY ||
            def->target_mode == WAR_EXP_TGT_ANY_UNIT) {
            int hit = war_gameplay_find_unit_at_point(gameplay, x, y);

            if (def->target_mode == WAR_EXP_TGT_FRIENDLY ||
                def->target_mode == WAR_EXP_TGT_ANY_UNIT) {
                int is_pure_heal =
                    (def->target_mode == WAR_EXP_TGT_FRIENDLY &&
                     def->effect_id < 0) ||
                    ab == WAR_EXP_AB_HOLY_SHOCK;
                int best_inj = -1;
                int best_score = 0x7fffffff;
                int wx;
                int wy;
                int ui;

                war_session_screen_to_world_px(session, x, y, &wx, &wy);
                for (ui = 0; ui < session->sim.count; ui++) {
                    const WarSimUnit *cand = &session->sim.units[ui];
                    SDL_Rect b;
                    int under;
                    int ddx;
                    int ddy;
                    int d2;
                    int injured;

                    if (!cand->active || war_sim_is_building(cand) ||
                        cand->type == WAR_SIM_CORPSE_TYPE ||
                        !war_gameplay_is_friendly(session, cand) ||
                        !war_gameplay_unit_screen_bounds(gameplay, cand, &b)) {
                        continue;
                    }
                    injured =
                        cand->hp < war_sim_unit_max_hp_for(&session->sim, cand);
                    if (is_pure_heal && !injured &&
                        def->target_mode == WAR_EXP_TGT_ANY_UNIT) {
                        continue;
                    }
                    under = (x >= b.x && x < b.x + b.w &&
                             y >= b.y && y < b.y + b.h);
                    ddx = (cand->px + 8) - wx;
                    ddy = (cand->py + 8) - wy;
                    d2 = ddx * ddx + ddy * ddy;
                    if ((under && injured) || (hit < 0 && d2 <= 24 * 24)) {
                        int sc = (injured ? 0 : 100000) +
                                 (under ? d2 : (10000 + d2));

                        if (sc < best_score) {
                            best_score = sc;
                            best_inj = ui;
                        }
                    }
                }
                if (best_inj >= 0 &&
                    (hit < 0 ||
                     (is_pure_heal &&
                      war_gameplay_is_friendly(session,
                                               &session->sim.units[hit])))) {
                    hit = best_inj;
                }
            }
            if (hit < 0) {
                gameplay->pending_order = 0;
                return;
            }
            {
                const WarSimUnit *tu = &session->sim.units[hit];

                if (war_sim_is_building(tu) || tu->type == WAR_SIM_CORPSE_TYPE ||
                    tu->type == WAR_SIM_GOLD_MINE_TYPE) {
                    gameplay->pending_order = 0;
                    return;
                }
                if (def->target_mode == WAR_EXP_TGT_FRIENDLY &&
                    !war_gameplay_is_friendly(session, tu)) {
                    gameplay->pending_order = 0;
                    return;
                }
                if (def->target_mode == WAR_EXP_TGT_ENEMY &&
                    war_gameplay_is_friendly(session, tu)) {
                    gameplay->pending_order = 0;
                    return;
                }
                tx = tu->tx;
                ty = tu->ty;
                tref = (uint16_t)(hit + 1);
            }
        } else {
            int wx;
            int wy;

            war_session_screen_to_world_px(session, x, y, &wx, &wy);
            tx = wx / 16;
            ty = wy / 16;
            if (tx < 0) {
                tx = 0;
            } else if (tx >= WAR_MAP_SIZE) {
                tx = WAR_MAP_SIZE - 1;
            }
            if (ty < 0) {
                ty = 0;
            } else if (ty >= WAR_MAP_SIZE) {
                ty = WAR_MAP_SIZE - 1;
            }
        }
        war_packet_enqueue_order(
            &session->packets,
            (int16_t)(((uint16_t)(slot & 3) << 8) | ((uint16_t)tx & 0xffu)),
            (int16_t)(ty & 0xff), tref,
            (uint8_t)(WAR_ORDER_EXP_CAST |
                      (queued ? WAR_ORDER_QUEUE_FLAG : 0u)));
        gameplay->pending_order = 0;
        return;
    }
    if (forced_order == WAR_ORDER_SPELL) {
        uint8_t spell_id = gameplay->controls.target_arg;
        uint16_t encoded = (uint16_t)((uint16_t)spell_id << 8);

        if (war_sim_spell_targets_unit(spell_id)) {
            int hit = war_gameplay_find_unit_at_point(gameplay, x, y);
            const WarSimUnit *tu;

            if (spell_id == 0x11) {
                int best_inj = -1;
                int best_score = 0x7fffffff;
                int wx;
                int wy;
                int ui;

                war_session_screen_to_world_px(session, x, y, &wx, &wy);
                for (ui = 0; ui < session->sim.count; ui++) {
                    const WarSimUnit *cand = &session->sim.units[ui];
                    SDL_Rect b;
                    int under;
                    int near_px;

                    if (!cand->active || war_sim_is_building(cand) ||
                        cand->type == WAR_SIM_CORPSE_TYPE ||
                        !war_gameplay_is_friendly(session, cand) ||
                        !war_gameplay_unit_screen_bounds(gameplay, cand, &b)) {
                        continue;
                    }
                    if (cand->hp >= war_sim_unit_max_hp(cand->type)) {
                        continue;
                    }
                    under = (x >= b.x && x < b.x + b.w &&
                             y >= b.y && y < b.y + b.h);
                    {
                        int ddx = (cand->px + 8) - wx;
                        int ddy = (cand->py + 8) - wy;
                        int d2 = ddx * ddx + ddy * ddy;

                        near_px = (d2 <= 24 * 24);
                        if (under || (hit < 0 && near_px)) {
                            int sc = under ? d2 : (10000 + d2);

                            if (sc < best_score) {
                                best_score = sc;
                                best_inj = ui;
                            }
                        }
                    }
                }
                if (best_inj >= 0) {
                    hit = best_inj;
                }
            }
            if (hit < 0) {
                gameplay->pending_order = 0;
                return;
            }
            tu = &session->sim.units[hit];
            if (war_sim_is_building(tu) || tu->type == WAR_SIM_CORPSE_TYPE ||
                (spell_id != 0x11 && !war_gameplay_is_friendly(session, tu))) {
                gameplay->pending_order = 0;
                return;
            }
            {
                int16_t sx = (int16_t)(((uint16_t)spell_id << 8) |
                                       ((uint16_t)tu->tx & 0xffu));

                war_packet_enqueue_order(
                    &session->packets, sx, tu->ty, (uint16_t)(hit + 1),
                    (uint8_t)(WAR_ORDER_SPELL |
                              (queued ? WAR_ORDER_QUEUE_FLAG : 0u)));
                gameplay->pending_order = 0;
                return;
            }
        }
        war_session_order_click(
            session, x, y, encoded,
            (uint8_t)(WAR_ORDER_SPELL | (queued ? WAR_ORDER_QUEUE_FLAG : 0u)));
        gameplay->pending_order = 0;
        return;
    }
    if (forced_order == WAR_ORDER_RALLY) {
        target = mine_target >= 0 ? mine_target : command_target;
        war_session_order_click(
            session, x, y,
            target >= 0 ? (uint16_t)(target + 1) : 0, WAR_ORDER_RALLY);
        gameplay->pending_order = 0;
        return;
    }
    if (gameplay->gameplay_new && forced_order == 0 &&
        all_selected_production_buildings(session)) {
        target = mine_target >= 0 ? mine_target : command_target;
        war_session_order_click(
            session, x, y,
            target >= 0 ? (uint16_t)(target + 1) : 0, WAR_ORDER_RALLY);
        gameplay->pending_order = 0;
        return;
    }
    if (forced_order == WAR_ORDER_HARVEST) {
        target = mine_target;
    } else if (forced_order == WAR_ORDER_REPAIR) {
        target = repair_target;
    } else if (forced_order != 0) {
        target = command_target;
    } else if (command_target >= 0) {
        target = command_target;
    } else if (mine_target >= 0 && has_worker) {
        target = mine_target;
        forced_order = WAR_ORDER_HARVEST;
    } else if (lumber_hit && has_worker) {
        target = -1;
        forced_order = WAR_ORDER_HARVEST;
    } else if (depot_target >= 0 && has_carrying_worker) {
        target = depot_target;
        forced_order = WAR_ORDER_RETURN;
    } else if (repair_target >= 0 && has_worker) {
        target = repair_target;
        forced_order = WAR_ORDER_REPAIR;
    } else {
        target = -1;
    }
    if (target < 0 && session->terrain_ready &&
        (forced_order == 0 || forced_order == WAR_ORDER_ATTACK)) {
        int wx;
        int wy;
        int tx;
        int ty;

        war_session_screen_to_world_px(session, x, y, &wx, &wy);
        tx = wx / 16;
        ty = wy / 16;
        if (tx >= 0 && tx < WAR_MAP_SIZE && ty >= 0 && ty < WAR_MAP_SIZE &&
            war_fog_visible(&session->fog, tx, ty, session->fog_owner) &&
            (session->terrain.flags[ty * WAR_MAP_SIZE + tx] & 0x000cu) ==
                0x000cu) {
            int is_siege_wall = war_sim_is_wall_tile(&session->sim, tx, ty);
            int has_siege = 0;
            int si;

            for (si = 0; si < session->sim.selected_count; si++) {
                uint16_t idx = session->sim.selected[si];

                if (idx < (uint16_t)session->sim.count) {
                    const WarSimUnit *su = &session->sim.units[idx];

                    if (su->active && war_gameplay_is_controllable(session, su) &&
                        war_sim_is_siege(su->type)) {
                        has_siege = 1;
                        break;
                    }
                }
            }
            if (forced_order == WAR_ORDER_ATTACK && is_siege_wall &&
                !has_siege) {
                gameplay->pending_order = 0;
                return;
            }
            if (forced_order == 0 && !all_selected_buildings(session) &&
                (!is_siege_wall || has_siege)) {
                uint8_t wowner =
                    session->sim.wall_owner[ty * WAR_MAP_SIZE + tx];

                if (wowner == 0 ||
                    !war_sim_are_allies(&session->sim,
                                        (uint8_t)((wowner - 1u) & 3u),
                                        session->fog_owner)) {
                    forced_order = WAR_ORDER_ATTACK;
                }
            }
        }
    }
    if (target < 0 && all_selected_buildings(session)) {
        fprintf(stderr, "order ignored: selected buildings cannot move\n");
        gameplay->pending_order = 0;
        return;
    }
    if (queued) {
        if (forced_order == 0) {
            forced_order = target >= 0 ? WAR_ORDER_ATTACK : WAR_ORDER_MOVE;
        }
        forced_order = (uint8_t)(forced_order | WAR_ORDER_QUEUE_FLAG);
    }
    war_session_order_click(session, x, y,
                            target >= 0 ? (uint16_t)(target + 1) : 0,
                            forced_order);
    gameplay->pending_order = 0;
}

void war_gameplay_issue_order_ex(WarGameplay *gameplay, int x, int y,
                                 int queued)
{
    issue_order(gameplay, x, y, 0, queued);
}

void war_gameplay_issue_order(WarGameplay *gameplay, int x, int y)
{
    issue_order(gameplay, x, y, 0, 0);
}

void war_gameplay_issue_order_forced_ex(WarGameplay *gameplay, int x, int y,
                                        uint8_t order, int queued)
{
    issue_order(gameplay, x, y, order, queued);
}

void war_gameplay_issue_order_forced(WarGameplay *gameplay, int x, int y,
                                     uint8_t order)
{
    issue_order(gameplay, x, y, order, 0);
}

int war_gameplay_exp_trigger_ability(WarGameplay *gameplay, int ab_slot, int slot)
{
    WarSession *session;
    const WarSimUnit *unit;
    int reason = 0;
    WarExpAbilityId ab;
    const WarExpAbilityDef *def;

    if (!gameplay || !gameplay->session ||
        gameplay->gameplay_new != WAR_GAMEPLAY_NEW_EXPERIENCE ||
        gameplay->session->sim.selected_count <= 0 ||
        ab_slot < 0 || ab_slot >= 3) {
        return 0;
    }
    session = gameplay->session;
    unit = &session->sim.units[session->sim.selected[0]];
    if (!unit->active || war_sim_is_building(unit) ||
        !war_gameplay_is_controllable(session, unit) ||
        !war_exp_is_eligible_type(unit->type)) {
        return 0;
    }
    if (ab_slot > 0 && (unit->exp_is_skeleton || unit->type == 0x1a)) {
        return 0;
    }
    ab = war_exp_ability_for_unit(unit->type, unit->exp_spec,
                                  unit->exp_is_skeleton, ab_slot);
    def = war_exp_ability_def(ab);
    if (!war_sim_can_cast_exp_ability(&session->sim, unit, ab_slot, &reason)) {
        const char *msg = "ability unavailable";
        char mbuf[64];

        if (reason == 2) {
            msg = "choose spec first ([G])";
        } else if (reason == 1) {
            msg = def && def->rank_req == WAR_EXP_RANK_EXPERT
                      ? "requires rank 3 (expert)"
                      : "requires rank 2 (normal)";
        } else if (reason == 3) {
            msg = "ability on cooldown";
        } else if (reason == 4) {
            msg = "aoe limit: 1 active caster";
        } else if (reason == 5) {
            msg = "spear already thrown";
        } else if (reason == 6 && def) {
            snprintf(mbuf, sizeof(mbuf),
                     def->is_rage ? "not enough rage (%u)"
                                  : "not enough mana (%u)",
                     (unsigned)war_exp_effective_mana_cost(
                         def, unit->exp_arcane_stacks));
            msg = mbuf;
        }
        war_gameplay_set_status_notice(gameplay, msg, slot);
        if (session->war) {
            war_audio_play_sfx(session->war, session->war_size, 0x1ddu);
        }
        return 1;
    }
    if (def && (def->target_mode == WAR_EXP_TGT_SELF ||
                def->target_mode == WAR_EXP_TGT_INSTANT_AOE)) {
        war_packet_enqueue_order(
            &session->packets,
            (int16_t)(((uint16_t)(ab_slot & 3) << 8) |
                      ((uint16_t)unit->tx & 0xffu)),
            (int16_t)(unit->ty & 0xff), 0, WAR_ORDER_EXP_CAST);
        war_controls_cancel(&gameplay->controls, gameplay);
        return 1;
    }
    war_gameplay_set_status_notice(gameplay, NULL, -1);
    war_controls_begin(&gameplay->controls, gameplay, WAR_COMMAND_EXP_ABILITY,
                       (uint8_t)ab_slot);
    return 1;
}

int war_gameplay_command_slot(WarGameplay *gameplay, int slot)
{
    const WarCommandCard *card;
    const WarCommandButton *button;
    const WarSimUnit *unit;
    WarSession *session;

    if (!gameplay || !gameplay->session ||
        gameplay->session->sim.selected_count <= 0 || slot < 0) {
        return 0;
    }
    session = gameplay->session;
    unit = &session->sim.units[session->sim.selected[0]];
    if (!war_gameplay_is_controllable(session, unit)) {
        return 0;
    }
    card = war_gameplay_active_card(gameplay);
    if (!card || slot >= card->count) {
        return 0;
    }
    button = &card->buttons[slot];
    if (!war_command_button_available(&session->sim, unit,
                                      gameplay->command_menu, button)) {
        return 0;
    }
    if (button->kind == WAR_COMMAND_STOP) {
        if (!war_packet_enqueue_order(&session->packets, 0, 0, 0,
                                      WAR_ORDER_STOP)) {
            return 1;
        }
        war_controls_cancel(&gameplay->controls, gameplay);
        fprintf(stderr, "command button: stop selected=%d\n",
                session->sim.selected_count);
        return 1;
    }
    if (button->kind == WAR_COMMAND_EXPLORE) {
        if (!war_packet_enqueue_order(&session->packets, 0, 0, 0,
                                      WAR_ORDER_EXPLORE)) {
            return 1;
        }
        war_controls_cancel(&gameplay->controls, gameplay);
        if (session->war) {
            unsigned int r = (unsigned int)session->tick;
            unsigned int vid = session->player_race ? (0x1ffu + (r % 4u))
                                                    : (0x203u + (r % 2u));

            war_audio_play_voice(session->war, session->war_size, vid);
        }
        fprintf(stderr, "command button: explore selected=%d\n",
                session->sim.selected_count);
        return 1;
    }
    if (button->kind == WAR_COMMAND_TRAIN && button->arg < 0x20 &&
        war_sim_is_building(unit)) {
        uint32_t gcost = war_sim_gold_cost(button->arg);
        uint32_t lcost = war_sim_lumber_cost(button->arg);
        int used_food = war_sim_player_used_food(&session->sim, unit->owner);
        int cap_food = war_sim_player_food(&session->sim, unit->owner);
        int raw_food = war_sim_player_raw_food(&session->sim, unit->owner);

        if ((unit->train_queued || unit->research_queued) &&
            (!session->sim.gameplay_new ||
             unit->train_queue_count + 1 >= WAR_SIM_TRAIN_QUEUE_CAP)) {
            war_gameplay_set_status_notice(
                gameplay,
                war_loc_get("hud.error.queue_full", "production queue full"),
                slot);
            if (session->war) {
                war_audio_play_sfx(session->war, session->war_size, 0x1ddu);
            }
            return 1;
        }

        if (used_food >= cap_food) {
            if (session->sim.pop_limit > 0 && raw_food >= (int)session->sim.pop_limit &&
                used_food >= (int)session->sim.pop_limit) {
                war_gameplay_set_status_notice(
                    gameplay,
                    war_loc_get("hud.error.pop_limit",
                                "population limit reached"),
                    slot);
            } else {
                war_gameplay_set_status_notice(
                    gameplay,
                    war_loc_get("hud.error.not_enough_food",
                                "not enough food - build more farms"),
                    slot);
            }
            if (session->war) {
                war_audio_play_sfx(session->war, session->war_size, 0x1ddu);
            }
            return 1;
        }
        if (war_sim_player_gold(&session->sim, unit->owner) < gcost) {
            war_gameplay_set_status_notice(
                gameplay,
                war_loc_get("hud.error.not_enough_gold", "not enough gold"),
                slot);
            if (session->war) {
                war_audio_play_sfx(session->war, session->war_size, 0x1ddu);
            }
            return 1;
        }
        if (lcost > 0 &&
            (unit->owner >= 5 || session->sim.lumber[unit->owner] < lcost)) {
            war_gameplay_set_status_notice(
                gameplay,
                war_loc_get("hud.error.not_enough_lumber", "not enough lumber"),
                slot);
            if (session->war) {
                war_audio_play_sfx(session->war, session->war_size, 0x1ddu);
            }
            return 1;
        }
        war_gameplay_set_status_notice(gameplay, NULL, -1);
        if (!war_packet_enqueue_order(&session->packets, button->arg, 0, 0,
                                      WAR_ORDER_TRAIN)) {
            return 1;
        }
        war_controls_cancel(&gameplay->controls, gameplay);
        fprintf(stderr, "command button: train type=%d selected=%d\n",
                (int)button->arg, session->sim.selected_count);
        return 1;
    }
    if (button->kind == WAR_COMMAND_RESEARCH && war_sim_is_building(unit)) {
        uint32_t gcost = war_sim_research_gold_cost(&session->sim, unit->owner,
                                                    button->arg);

        if ((unit->train_queued || unit->research_queued) &&
            (!session->sim.gameplay_new ||
             unit->train_queue_count + 1 >= WAR_SIM_TRAIN_QUEUE_CAP)) {
            war_gameplay_set_status_notice(
                gameplay,
                war_loc_get("hud.error.queue_full", "production queue full"),
                slot);
            if (session->war) {
                war_audio_play_sfx(session->war, session->war_size, 0x1ddu);
            }
            return 1;
        }

        if (gcost > 0 &&
            war_sim_player_gold(&session->sim, unit->owner) < gcost) {
            war_gameplay_set_status_notice(
                gameplay,
                war_loc_get("hud.error.not_enough_gold", "not enough gold"),
                slot);
            if (session->war) {
                war_audio_play_sfx(session->war, session->war_size, 0x1ddu);
            }
            return 1;
        }
        war_gameplay_set_status_notice(gameplay, NULL, -1);
        if (!war_packet_enqueue_order(&session->packets, button->arg, 0, 0,
                                      WAR_ORDER_RESEARCH)) {
            return 1;
        }
        war_controls_cancel(&gameplay->controls, gameplay);
        fprintf(stderr, "command button: research row=%d selected=%d\n",
                (int)button->arg, session->sim.selected_count);
        return 1;
    }
    if (button->kind == WAR_COMMAND_CANCEL) {
        if (gameplay->command_menu) {
            gameplay->command_menu = 0;
            war_controls_cancel(&gameplay->controls, gameplay);
            fprintf(stderr, "command button: build menu cancel\n");
            return 1;
        }
        if (war_sim_is_building(unit)) {
            if (!war_packet_enqueue_order(&session->packets, 0, 0, 0,
                                          WAR_ORDER_CANCEL)) {
                return 1;
            }
            war_controls_cancel(&gameplay->controls, gameplay);
            fprintf(stderr, "command button: building cancel\n");
            return 1;
        }
    }
    if (button->kind == WAR_COMMAND_FORM_MENU &&
        session->sim.selected_count > 1 && !war_sim_is_building(unit)) {
        gameplay->command_menu = button->arg;
        war_controls_cancel(&gameplay->controls, gameplay);
        fprintf(stderr, "command button: formation menu=%02x\n",
                (unsigned)button->arg);
        return 1;
    }
    if (button->kind == WAR_COMMAND_FORMATION &&
        session->sim.selected_count > 1 && !war_sim_is_building(unit)) {
        if (war_packet_enqueue_order(&session->packets, (int16_t)button->arg, 1,
                                     0, WAR_ORDER_FORMATION)) {
            if (session->war) {
                war_audio_play_sfx(session->war, session->war_size, 0x1e7u);
            }
        }
        gameplay->command_menu = 0;
        war_controls_cancel(&gameplay->controls, gameplay);
        fprintf(stderr, "command button: formation=%u selected=%d\n",
                (unsigned)button->arg, session->sim.selected_count);
        return 1;
    }
    if (button->kind == WAR_COMMAND_BUILD &&
        (button->arg == 0x35 || button->arg == 0x36 ||
         button->arg == 0x37 || button->arg == 0x38)) {
        gameplay->command_menu = button->arg;
        war_controls_cancel(&gameplay->controls, gameplay);
        fprintf(stderr, "command button: build menu=%02x\n",
                (unsigned)button->arg);
        return 1;
    }
    if (button->kind == WAR_COMMAND_NONE) {
        return 0;
    }
    if (button->kind == WAR_COMMAND_EXP_SPEC) {
        gameplay->command_menu = 0x3a;
        war_controls_cancel(&gameplay->controls, gameplay);
        return 1;
    }
    if (button->kind == WAR_COMMAND_EXP_SKILLS_MENU) {
        gameplay->command_menu = 0x3c;
        war_controls_cancel(&gameplay->controls, gameplay);
        return 1;
    }
    if (button->kind == WAR_COMMAND_EXP_AUTOCAST) {
        war_packet_enqueue_order(&session->packets, (int16_t)button->arg, -1,
                                 0, WAR_ORDER_EXP_AUTOCAST);
        if (session->war) {
            war_audio_play_sfx(session->war, session->war_size, 0x1e7u);
        }
        return 1;
    }
    if (button->kind == WAR_COMMAND_EXP_SPEC_PICK) {
        if (war_packet_enqueue_order(&session->packets, (int16_t)button->arg,
                                     0, 0, WAR_ORDER_EXP_SPEC)) {
            if (session->war) {
                war_audio_play_sfx(session->war, session->war_size, 0x1e7u);
            }
        }
        gameplay->command_menu = 0;
        war_controls_cancel(&gameplay->controls, gameplay);
        return 1;
    }
    if (button->kind == WAR_COMMAND_EXP_RESET) {
        if (war_sim_player_gold(&session->sim, unit->owner) <
            WAR_EXP_RESET_GOLD_COST) {
            war_gameplay_set_status_notice(
                gameplay,
                war_loc_get("hud.error.not_enough_gold_200",
                            "need 200 gold to reset spec"),
                slot);
            if (session->war) {
                war_audio_play_sfx(session->war, session->war_size, 0x1ddu);
            }
            return 1;
        }
        if (war_packet_enqueue_order(&session->packets, 0, 0, 0,
                                     WAR_ORDER_EXP_RESET)) {
            if (session->war) {
                war_audio_play_sfx(session->war, session->war_size, 0x1e7u);
            }
        }
        gameplay->command_menu = 0;
        war_controls_cancel(&gameplay->controls, gameplay);
        return 1;
    }
    if (button->kind == WAR_COMMAND_EXP_ABILITY) {
        return war_gameplay_exp_trigger_ability(gameplay, (int)button->arg,
                                                slot);
    }
    if (button->kind == WAR_COMMAND_SPELL) {
        uint8_t cost = war_sim_spell_mana_cost(button->arg);

        if (unit->mana < cost) {
            char mbuf[64];

            snprintf(mbuf, sizeof(mbuf),
                     war_loc_get("hud.status.not_enough_mana_fmt",
                                 "not enough mana (%u)"),
                     (unsigned)cost);
            war_gameplay_set_status_notice(gameplay, mbuf, slot);
            if (session->war) {
                war_audio_play_sfx(session->war, session->war_size, 0x1ddu);
            }
            fprintf(stderr, "command button: spell=%02x insufficient mana %u < %u\n",
                    (unsigned)button->arg, (unsigned)unit->mana, (unsigned)cost);
            return 1;
        }
        if (!war_sim_spell_is_targeted(button->arg)) {
            war_packet_enqueue_order(
                &session->packets, 0, 0,
                (uint16_t)((uint16_t)button->arg << 8), WAR_ORDER_SPELL);
            war_controls_cancel(&gameplay->controls, gameplay);
            fprintf(stderr, "command button: instant spell=%02x\n",
                    (unsigned)button->arg);
            return 1;
        }
        war_controls_begin(&gameplay->controls, gameplay, button->kind,
                           button->arg);
        return 1;
    }
    if (button->kind == WAR_COMMAND_DEMOLISH && war_sim_is_building(unit)) {
        if (!war_sim_can_demolish_unit(&session->sim, unit)) {
            war_gameplay_set_status_notice(
                gameplay,
                war_loc_get("hud.error.cannot_demolish_last_hall",
                            "cannot demolish last town hall"),
                slot);
            if (session->war) {
                war_audio_play_sfx(session->war, session->war_size, 0x1ddu);
            }
            return 1;
        }
        if (!war_packet_enqueue_order(&session->packets, -1, -1, 0,
                                      WAR_ORDER_DEMOLISH)) {
            return 1;
        }
        war_controls_cancel(&gameplay->controls, gameplay);
        fprintf(stderr, "command button: demolish building selected=%d\n",
                session->sim.selected_count);
        return 1;
    }
    if (war_controls_target_command(button->kind)) {
        if ((button->kind == WAR_COMMAND_BUILD &&
             button->arg >= 0x20 && button->arg <= 0x31) ||
            button->kind == WAR_COMMAND_ROAD ||
            button->kind == WAR_COMMAND_WALL) {
            uint32_t gcost = war_sim_gold_cost(button->arg);
            uint32_t lcost = war_sim_lumber_cost(button->arg);

            if (war_sim_player_gold(&session->sim, unit->owner) < gcost) {
                war_gameplay_set_status_notice(
                    gameplay,
                    war_loc_get("hud.error.not_enough_gold", "not enough gold"),
                    slot);
                if (session->war) {
                    war_audio_play_sfx(session->war, session->war_size, 0x1ddu);
                }
                return 1;
            }
            if (lcost > 0 && (unit->owner >= 5 ||
                              session->sim.lumber[unit->owner] < lcost)) {
                war_gameplay_set_status_notice(
                    gameplay,
                    war_loc_get("hud.error.not_enough_lumber",
                                "not enough lumber"),
                    slot);
                if (session->war) {
                    war_audio_play_sfx(session->war, session->war_size, 0x1ddu);
                }
                return 1;
            }
        }
        war_gameplay_set_status_notice(gameplay, NULL, -1);
        war_controls_begin(&gameplay->controls, gameplay, button->kind,
                           button->arg);
        return 1;
    }
    war_controls_cancel(&gameplay->controls, gameplay);
    fprintf(stderr, "command button: immediate kind=%d arg=%d\n",
            (int)button->kind, (int)button->arg);
    return 1;
}

int war_gameplay_command_click(WarGameplay *gameplay, int x, int y)
{
    int slot;
    int ac_slot;

    if (war_gameplay_hud_exp_spec_hit(gameplay, x, y)) {
        if (gameplay && gameplay->session &&
            gameplay->session->sim.selected_count > 0) {
            const WarSimUnit *u =
                &gameplay->session->sim
                     .units[gameplay->session->sim.selected[0]];
            WarExpClass cls = war_exp_class_for_type(u->type);

            if (!u->exp_is_skeleton && u->type != 0x1a &&
                war_exp_is_eligible_type(u->type)) {
                if (gameplay->command_menu == 0x3a) {
                    gameplay->command_menu = 0;
                } else if (war_exp_class_has_spec_choice(cls) ||
                           u->exp_xp > 0 || u->exp_spear_thrown != 0) {
                    gameplay->command_menu = 0x3a;
                    war_controls_cancel(&gameplay->controls, gameplay);
                }
                return 1;
            }
        }
    }
    ac_slot = war_gameplay_hud_exp_autocast_slot_at(gameplay, x, y);
    if (ac_slot >= 0 && gameplay && gameplay->session) {
        const WarCommandCard *card = war_gameplay_active_card(gameplay);

        if (card && ac_slot < card->count &&
            card->buttons[ac_slot].kind == WAR_COMMAND_EXP_ABILITY) {
            int ab_slot = (int)card->buttons[ac_slot].arg;

            war_packet_enqueue_order(&gameplay->session->packets,
                                     (int16_t)ab_slot, -1, 0,
                                     WAR_ORDER_EXP_AUTOCAST);
            if (gameplay->session->war) {
                war_audio_play_sfx(gameplay->session->war,
                                   gameplay->session->war_size, 0x1e7u);
            }
            return 1;
        }
    }
    slot = war_command_slot_at(x, y);
    if (slot < 0) {
        return 0;
    }
    return war_gameplay_command_slot(gameplay, slot);
}

static int selection_limit(const WarGameplay *gameplay)
{
    if (gameplay && gameplay->gameplay_new) {
        return WAR_GAMEPLAY_MAX_SELECTION;
    }
    if (gameplay && gameplay->controls.rules &&
        gameplay->controls.rules->max_selection > 0 &&
        gameplay->controls.rules->max_selection < 4) {
        return gameplay->controls.rules->max_selection;
    }
    return 4;
}

static int selection_contains(const uint16_t *indices, int count, uint16_t unit)
{
    for (int i = 0; i < count; i++) {
        if (indices[i] == unit) {
            return 1;
        }
    }
    return 0;
}

static void apply_selection_merged(WarGameplay *gameplay,
                                   const uint16_t *indices, int count)
{
    WarSession *session;
    uint16_t merged[WAR_GAMEPLAY_MAX_SELECTION];
    int merged_count = 0;
    int limit;

    if (!gameplay || !gameplay->session) {
        return;
    }
    session = gameplay->session;
    limit = selection_limit(gameplay);
    for (int i = 0; i < session->sim.selected_count && merged_count < limit;
         i++) {
        uint16_t unit = session->sim.selected[i];
        const WarSimUnit *sim_unit;

        if (unit >= session->sim.count) {
            continue;
        }
        sim_unit = &session->sim.units[unit];
        if (!war_gameplay_is_controllable(session, sim_unit) ||
            war_sim_is_building(sim_unit)) {
            continue;
        }
        if (!selection_contains(merged, merged_count, unit)) {
            merged[merged_count++] = unit;
        }
    }
    for (int i = 0; i < count && merged_count < limit; i++) {
        if (!selection_contains(merged, merged_count, indices[i])) {
            merged[merged_count++] = indices[i];
        }
    }
    apply_selection(gameplay, merged, merged_count);
}

void war_gameplay_selection_add_unit(WarGameplay *gameplay, int index)
{
    WarSession *session;
    uint16_t selection[WAR_GAMEPLAY_MAX_SELECTION];
    int count;
    int limit;
    int found = -1;

    if (!gameplay || !gameplay->session || index < 0 ||
        index >= gameplay->session->sim.count) {
        return;
    }
    session = gameplay->session;
    count = session->sim.selected_count;
    limit = selection_limit(gameplay);
    for (int i = 0; i < count; i++) {
        if (session->sim.selected[i] == (uint16_t)index) {
            found = i;
            break;
        }
    }
    if (found >= 0) {
        count--;
        for (int i = found; i < count; i++) {
            selection[i] = session->sim.selected[i + 1];
        }
        fprintf(stderr, "gameplay selection: ctrl toggle off unit=%d count=%d\n",
                index, count);
        apply_selection(gameplay, selection, count);
        return;
    }
    if (count >= limit) {
        return;
    }
    for (int i = 0; i < count; i++) {
        selection[i] = session->sim.selected[i];
    }
    selection[count++] = (uint16_t)index;
    fprintf(stderr, "gameplay selection: ctrl toggle on unit=%d count=%d\n",
            index, count);
    apply_selection(gameplay, selection, count);
}

void war_gameplay_selection_begin_ex(WarGameplay *gameplay, int x, int y,
                                     int additive)
{
    uint16_t selection[1];
    int index;

    if (!gameplay || !gameplay->session || !in_view(gameplay, x, y)) {
        return;
    }
    {
        int show_box = additive;

        if (gameplay->controls.rules &&
            gameplay->controls.rules->drag_box_without_modifier) {
            show_box = 1;
        }
        gameplay->drag.visible = show_box ? 1 : 0;
        gameplay->drag.box_enabled = show_box ? 1 : 0;
    }
    gameplay->drag.active = 1;
    gameplay->drag.dragged = 0;
    gameplay->drag.additive = additive ? 1 : 0;
    gameplay->drag.press_unit = -1;
    gameplay->drag.start_x = x;
    gameplay->drag.start_y = y;
    gameplay->drag.x = x;
    gameplay->drag.y = y;
    index = war_gameplay_find_unit_at_point(gameplay, x, y);
    gameplay->drag.press_unit = index;
    if (additive) {
        return;
    }
    if (index >= 0) {
        uint32_t now = SDL_GetTicks();
        const WarSimUnit *clicked = &gameplay->session->sim.units[index];
        int dx = x - gameplay->last_click_x;
        int dy = y - gameplay->last_click_y;
        int is_double = gameplay->gameplay_new &&
                        !war_sim_is_building(clicked) &&
                        war_gameplay_is_controllable(gameplay->session, clicked) &&
                        gameplay->last_click_unit == index &&
                        dx >= -6 && dx <= 6 && dy >= -6 && dy <= 6 &&
                        now - gameplay->last_click_ms <= 350u;

        if (is_double) {
            uint16_t batch[WAR_GAMEPLAY_MAX_SELECTION];
            int count = 0;
            int limit = selection_limit(gameplay);
            int i;

            batch[count++] = (uint16_t)index;
            for (i = 0; i < gameplay->session->sim.count && count < limit; i++) {
                const WarSimUnit *cand = &gameplay->session->sim.units[i];

                if (i == index || !cand->active ||
                    cand->type != clicked->type ||
                    !war_gameplay_is_controllable(gameplay->session, cand) ||
                    !unit_visible(gameplay, cand)) {
                    continue;
                }
                batch[count++] = (uint16_t)i;
            }
            apply_selection(gameplay, batch, count);
            gameplay->last_click_ms = 0;
            gameplay->last_click_unit = -1;
            fprintf(stderr, "gameplay selection: double-click type=%02x count=%d\n",
                    (unsigned)clicked->type, count);
        } else {
            selection[0] = (uint16_t)index;
            apply_selection(gameplay, selection, 1);
            gameplay->last_click_ms = now;
            gameplay->last_click_unit = index;
            gameplay->last_click_x = x;
            gameplay->last_click_y = y;
        }
    } else {
        apply_selection(gameplay, NULL, 0);
        gameplay->last_click_ms = 0;
        gameplay->last_click_unit = -1;
    }
}

void war_gameplay_selection_begin(WarGameplay *gameplay, int x, int y)
{
    war_gameplay_selection_begin_ex(gameplay, x, y, 0);
}

void war_gameplay_selection_move(WarGameplay *gameplay, int x, int y)
{
    if (!gameplay || !gameplay->drag.active) {
        return;
    }
    gameplay->drag.x = x;
    gameplay->drag.y = y;
    if (gameplay->drag.box_enabled) {
        gameplay->drag.visible = 1;
    }
    if (!gameplay->drag.dragged) {
        int dx = x - gameplay->drag.start_x;
        int dy = y - gameplay->drag.start_y;
        if (dx < -DRAG_THRESHOLD || dx > DRAG_THRESHOLD ||
            dy < -DRAG_THRESHOLD || dy > DRAG_THRESHOLD) {
            gameplay->drag.dragged = 1;
        }
    }
}

void war_gameplay_selection_finish(WarGameplay *gameplay)
{
    const WarSession *session;
    uint16_t selection[WAR_GAMEPLAY_MAX_SELECTION];
    int count = 0;
    int x0;
    int x1;
    int y0;
    int y1;
    int i;

    if (!gameplay || !gameplay->session || !gameplay->drag.active) {
        return;
    }
    gameplay->drag.active = 0;
    gameplay->drag.visible = 0;
    if (!gameplay->drag.dragged || !gameplay->drag.box_enabled) {
        if (gameplay->drag.additive && gameplay->drag.press_unit >= 0) {
            war_gameplay_selection_add_unit(gameplay, gameplay->drag.press_unit);
        }
        gameplay->drag.additive = 0;
        gameplay->drag.box_enabled = 0;
        gameplay->drag.press_unit = -1;
        return;
    }
    session = gameplay->session;
    x0 = gameplay->drag.start_x < gameplay->drag.x
             ? gameplay->drag.start_x : gameplay->drag.x;
    x1 = gameplay->drag.start_x > gameplay->drag.x
             ? gameplay->drag.start_x : gameplay->drag.x;
    y0 = gameplay->drag.start_y < gameplay->drag.y
             ? gameplay->drag.start_y : gameplay->drag.y;
    y1 = gameplay->drag.start_y > gameplay->drag.y
             ? gameplay->drag.start_y : gameplay->drag.y;
    {
        int limit = selection_limit(gameplay);
        int allow_workers = 1;

        if (gameplay->controls.rules) {
            allow_workers = gameplay->controls.rules->allow_worker_multiselection;
        }
        for (i = 0; i < session->sim.count && count < limit; i++) {
            const WarSimUnit *unit = &session->sim.units[i];
            SDL_Rect bounds;
            int worker;

            if (!unit_visible(gameplay, unit) ||
                !war_gameplay_unit_screen_bounds(gameplay, unit, &bounds)) {
                continue;
            }
            if (bounds.x >= x1 || bounds.x + bounds.w <= x0 ||
                bounds.y >= y1 || bounds.y + bounds.h <= y0) {
                continue;
            }
            if (!war_gameplay_is_controllable(session, unit) ||
                war_sim_is_building(unit)) {
                continue;
            }
            worker = unit->type == 2 || unit->type == 3;
            if (worker && !allow_workers && count > 0) {
                continue;
            }
            selection[count++] = (uint16_t)i;
        }
    }
    if (gameplay->drag.additive) {
        apply_selection_merged(gameplay, selection, count);
    } else {
        if (count == 0 && gameplay->drag.press_unit >= 0 &&
            gameplay->drag.press_unit < session->sim.count) {
            const WarSimUnit *pu =
                &session->sim.units[gameplay->drag.press_unit];

            if (unit_selectable(gameplay, pu) &&
                (!war_gameplay_is_controllable(session, pu) ||
                 war_sim_is_building(pu))) {
                selection[0] = (uint16_t)gameplay->drag.press_unit;
                count = 1;
            }
        }
        apply_selection(gameplay, selection, count);
    }
    gameplay->drag.additive = 0;
    gameplay->drag.box_enabled = 0;
    gameplay->drag.press_unit = -1;
}

static int select_first(WarGameplay *gameplay, int buildings, int enemy)
{
    const WarSession *session;
    int i;

    if (!gameplay || !gameplay->session) {
        return 0;
    }
    session = gameplay->session;
    for (i = 0; i < session->sim.count; i++) {
        const WarSimUnit *unit = &session->sim.units[i];
        uint16_t selection[1];

        if (!unit_selectable(gameplay, unit) ||
            war_gameplay_is_building(unit) != buildings) {
            continue;
        }
        if (enemy && war_gameplay_is_friendly(gameplay->session, unit)) {
            continue;
        }
        if (!enemy && !war_gameplay_is_controllable(gameplay->session, unit)) {
            continue;
        }
        selection[0] = (uint16_t)i;
        apply_selection(gameplay, selection, 1);
        return 1;
    }
    return 0;
}

static int select_first_worker(WarGameplay *gameplay)
{
    const WarSession *session;
    uint16_t selection[1];
    int i;

    if (!gameplay || !gameplay->session) {
        return 0;
    }
    session = gameplay->session;
    for (i = 0; i < session->sim.count; i++) {
        const WarSimUnit *unit = &session->sim.units[i];

        if (!unit_selectable(gameplay, unit) ||
            !war_gameplay_is_controllable(session, unit) ||
            war_sim_is_building(unit) ||
            (unit->type != 2 && unit->type != 3)) {
            continue;
        }
        selection[0] = (uint16_t)i;
        apply_selection(gameplay, selection, 1);
        return 1;
    }
    return 0;
}

static void select_box(WarGameplay *gameplay)
{
    const WarSession *session;
    uint16_t selection[WAR_GAMEPLAY_MAX_SELECTION];
    int count = 0;
    int i;

    if (!gameplay || !gameplay->session) {
        return;
    }
    session = gameplay->session;
    for (i = 0; i < session->sim.count && count < WAR_GAMEPLAY_MAX_SELECTION;
         i++) {
        const WarSimUnit *unit = &session->sim.units[i];
        SDL_Rect bounds;

        if (!unit_selectable(gameplay, unit) ||
            !war_gameplay_is_controllable(gameplay->session, unit) ||
            war_gameplay_is_building(unit) ||
            !war_gameplay_unit_screen_bounds(gameplay, unit, &bounds)) {
            continue;
        }
        selection[count++] = (uint16_t)i;
        if (count == 1) {
            gameplay->drag.start_x = bounds.x + bounds.w / 2 - 4;
            gameplay->drag.start_y = bounds.y + bounds.h / 2 - 4;
            gameplay->drag.x = gameplay->drag.start_x;
            gameplay->drag.y = gameplay->drag.start_y;
        }
        {
            int cx = bounds.x + bounds.w / 2;
            int cy = bounds.y + bounds.h / 2;

            if (cx - 4 < gameplay->drag.start_x) {
                gameplay->drag.start_x = cx - 4;
            }
            if (cy - 4 < gameplay->drag.start_y) {
                gameplay->drag.start_y = cy - 4;
            }
            if (cx + 4 > gameplay->drag.x) {
                gameplay->drag.x = cx + 4;
            }
            if (cy + 4 > gameplay->drag.y) {
                gameplay->drag.y = cy + 4;
            }
        }
    }
    if (count > 0) {
        gameplay->drag.active = 1;
        gameplay->drag.dragged = 1;
        gameplay->drag.visible = 1;
    }
    apply_selection(gameplay, selection, count);
}

static int spawn_test_enemy(WarGameplay *gameplay)
{
    WarSession *session;
    const WarSimUnit *friend;
    WarSimUnit *enemy;
    int px;
    int index;

    if (!gameplay || !gameplay->session) {
        return -1;
    }
    session = gameplay->session;
    if (session->sim.selected_count <= 0 ||
        session->sim.count >= WAR_SIM_MAX_UNITS) {
        return -1;
    }
    friend = &session->sim.units[session->sim.selected[0]];
    enemy = &session->sim.units[session->sim.count];
    px = friend->px - 32;
    if (px < 16) {
        px = friend->px + 32;
    }
    memset(enemy, 0, sizeof(*enemy));
    enemy->active = 1;
    enemy->owner = 1;
    enemy->type = 3;
    enemy->px = px;
    enemy->py = friend->py;
    enemy->tx = (int16_t)(px / 16);
    enemy->ty = friend->ty;
    enemy->hp = 20;
    index = session->sim.count++;
    fprintf(stderr, "order test enemy: index=%d px=%d py=%d\n", index, px,
            enemy->py);
    return index;
}

void war_gameplay_selection_test(WarGameplay *gameplay, const char *mode)
{
    int ok = 0;

    if (!mode || !*mode) {
        return;
    }
    if (strcmp(mode, "unit") == 0) {
        ok = select_first(gameplay, 0, 0);
    } else if (strcmp(mode, "building") == 0) {
        ok = select_first(gameplay, 1, 0);
    } else if (strcmp(mode, "worker") == 0) {
        ok = select_first_worker(gameplay);
    } else if (strcmp(mode, "enemy") == 0) {
        ok = select_first(gameplay, 0, 1);
    } else if (strcmp(mode, "box") == 0) {
        select_box(gameplay);
        ok = gameplay->session && gameplay->session->sim.selected_count > 0;
    } else if (strcmp(mode, "clear") == 0) {
        apply_selection(gameplay, NULL, 0);
        ok = 1;
    }
    fprintf(stderr, "selection test: mode=%s ok=%d\n", mode, ok);
    if (ok && getenv("WAR_NATIVE_TEST_SPAWN_ENEMY")) {
        spawn_test_enemy(gameplay);
    }
    {
        const char *order = getenv("WAR_NATIVE_TEST_ORDER");

        if (ok && order && *order && gameplay && gameplay->session) {
            WarSession *session = gameplay->session;
            int issued = 0;

            if (strcmp(order, "move") == 0 &&
                session->sim.selected_count > 0) {
                SDL_Rect bounds;

                if (war_gameplay_unit_screen_bounds(
                        gameplay,
                        &session->sim.units[session->sim.selected[0]],
                        &bounds)) {
                    int x = bounds.x + bounds.w / 2 - 160;

                    if (x < WAR_GAMEPLAY_VIEW_X + 8) {
                        x = WAR_GAMEPLAY_VIEW_X + 8;
                    }
                    war_gameplay_issue_order(gameplay, x,
                                             bounds.y + bounds.h / 2);
                    issued = 1;
                }
            } else if (strcmp(order, "attack") == 0) {
                int target = first_visible_enemy(gameplay);

                if (target < 0) {
                    target = spawn_test_enemy(gameplay);
                }
                if (target >= 0 && session->sim.selected_count > 0) {
                    SDL_Rect bounds;

                    if (war_gameplay_unit_screen_bounds(
                            gameplay, &session->sim.units[target], &bounds)) {
                        war_gameplay_issue_order(
                            gameplay, bounds.x + bounds.w / 2,
                            bounds.y + bounds.h / 2);
                        issued = 1;
                    }
                }
            }
            fprintf(stderr, "order test: mode=%s ok=%d\n", order, issued);
        }
    }
    {
        const char *button = getenv("WAR_NATIVE_TEST_COMMAND_BUTTON");

        if (ok && button && *button) {
            int slot = atoi(button);
            SDL_Rect rect = war_command_slot_rect(slot);
            int handled = war_gameplay_command_click(
                gameplay, rect.x + rect.w / 2, rect.y + rect.h / 2);

            fprintf(stderr, "command button test: slot=%d handled=%d\n",
                    slot, handled);
        }
    }
}
