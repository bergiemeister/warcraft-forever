#include "war_controls.h"

#include "war_audio.h"
#include "war_commands.h"
#include "war_gameplay.h"
#include "war_gameplay_hud.h"
#include "war_gameplay_selection.h"
#include "war_gameplay_units.h"
#include "war_hud.h"
#include "war_loc.h"
#include "war_map.h"
#include "war_session.h"
#include "war_sim.h"

#include <stdio.h>
#include <string.h>

static const WarControlRules classic_rules = {
    4,
    1,
    0,
    1,
    0,
    0,
    WAR_CONTROL_ADD_CTRL
};

static const WarControlRules new_rules = {
    4,
    1,
    1,
    1,
    1,
    1,
    WAR_CONTROL_ADD_SHIFT
};

const WarControlRules *war_controls_classic_rules(void)
{
    return &classic_rules;
}

const WarControlRules *war_controls_new_rules(void)
{
    return &new_rules;
}

void war_controls_init(WarControls *controls, const WarControlRules *rules)
{
    if (!controls) {
        return;
    }
    memset(controls, 0, sizeof(*controls));
    controls->rules = rules ? rules : &classic_rules;
    controls->cursor_shape = WAR_CONTROL_CURSOR_NORMAL;
    controls->gameplay_new = 1;
}

void war_controls_set_building_keys(WarControls *controls,
                                    const int keys[WAR_BUILDING_BIND_COUNT])
{
    int i;

    if (!controls) {
        return;
    }
    if (!keys) {
        memset(controls->building_keys, 0, sizeof(controls->building_keys));
        return;
    }
    for (i = 0; i < WAR_BUILDING_BIND_COUNT; i++) {
        controls->building_keys[i] = keys[i];
    }
}

int war_controls_unit_group(const WarControls *controls, uint16_t unit_index)
{
    int slot;
    int i;

    if (!controls || !controls->gameplay_new ||
        !controls->rules || !controls->rules->allow_control_groups) {
        return 0;
    }
    for (slot = 0; slot < WAR_CONTROL_GROUP_COUNT; slot++) {
        for (i = 0; i < controls->group_counts[slot] && i < WAR_CONTROL_GROUP_CAP; i++) {
            if (controls->groups[slot][i] == unit_index) {
                return slot + 1;
            }
        }
    }
    return 0;
}

int war_controls_target_active(const WarControls *controls)
{
    return controls && controls->target_kind != 0;
}

int war_controls_target_command(uint8_t kind)
{
    return kind == WAR_COMMAND_MOVE || kind == WAR_COMMAND_ATTACK ||
           kind == WAR_COMMAND_HARVEST || kind == WAR_COMMAND_RETURN ||
           kind == WAR_COMMAND_REPAIR || kind == WAR_COMMAND_BUILD ||
           kind == WAR_COMMAND_ADVANCED || kind == WAR_COMMAND_SPELL ||
           kind == WAR_COMMAND_ROAD || kind == WAR_COMMAND_WALL ||
           kind == WAR_COMMAND_RALLY || kind == WAR_COMMAND_DEMOLISH ||
           kind == WAR_COMMAND_EXP_ABILITY;
}

int war_controls_cursor_shape(const WarControls *controls)
{
    return controls ? controls->cursor_shape : WAR_CONTROL_CURSOR_NORMAL;
}

static uint8_t target_order(uint8_t kind)
{
    switch (kind) {
    case WAR_COMMAND_MOVE:
        return WAR_ORDER_MOVE;
    case WAR_COMMAND_ATTACK:
        return WAR_ORDER_ATTACK;
    case WAR_COMMAND_HARVEST:
        return WAR_ORDER_HARVEST;
    case WAR_COMMAND_RETURN:
        return WAR_ORDER_RETURN;
    case WAR_COMMAND_REPAIR:
        return WAR_ORDER_REPAIR;
    case WAR_COMMAND_BUILD:
    case WAR_COMMAND_ADVANCED:
    case WAR_COMMAND_ROAD:
    case WAR_COMMAND_WALL:
        return WAR_ORDER_BUILD;
    case WAR_COMMAND_SPELL:
        return WAR_ORDER_SPELL;
    case WAR_COMMAND_EXP_ABILITY:
        return WAR_ORDER_EXP_CAST;
    case WAR_COMMAND_RALLY:
        return WAR_ORDER_RALLY;
    case WAR_COMMAND_DEMOLISH:
        return WAR_ORDER_DEMOLISH;
    default:
        return 0;
    }
}

static int tile_passable(const WarSession *session, int tile_x, int tile_y)
{
    if (!session || !session->terrain_ready || tile_x < 0 ||
        tile_x >= WAR_MAP_SIZE || tile_y < 0 || tile_y >= WAR_MAP_SIZE) {
        return 0;
    }
    if (session->sim.terrain_flags &&
        (session->sim.terrain_flags[tile_y * WAR_MAP_SIZE + tile_x] &
         0x03ccu) != 0) {
        return 0;
    }
    return 1;
}

int war_controls_build_placement_valid(const WarControls *controls,
                                       const WarSession *session, uint8_t type,
                                       int tile_x, int tile_y)
{
    uint8_t check_type;
    uint8_t actor_owner = 0;
    int width;
    int height;
    int tx;
    int ty;
    int x;
    int y;

    if (!session || !session->terrain_ready) {
        return 0;
    }
    check_type = (type == WAR_SIM_ROAD_TYPE || type == WAR_SIM_WALL_TYPE)
                     ? 0x33u
                     : type;
    war_sim_unit_footprint(check_type, &width, &height);
    if (session->sim.selected_count > 0) {
        const WarSimUnit *sel = &session->sim.units[session->sim.selected[0]];

        if (sel->active) {
            actor_owner = sel->owner;
        }
    } else if (session->fog_owner < 5) {
        actor_owner = session->fog_owner;
    }
    if (type == WAR_SIM_ROAD_TYPE) {
        if (!war_sim_can_place_road(&session->sim, tile_x, tile_y)) {
            return 0;
        }
    } else if (type == WAR_SIM_WALL_TYPE) {
        if (!war_sim_can_place_wall(&session->sim, actor_owner, tile_x,
                                    tile_y)) {
            return 0;
        }
    } else if (!war_sim_can_place_building_displacing(
                   &session->sim, check_type, actor_owner, tile_x, tile_y)) {
        return 0;
    }
    for (ty = tile_y; ty < tile_y + height; ty++) {
        for (tx = tile_x; tx < tile_x + width; tx++) {
            if (!war_fog_visible(&session->fog, tx, ty, session->fog_owner)) {
                return 0;
            }
        }
    }
    if (type == WAR_SIM_ROAD_TYPE || type == WAR_SIM_WALL_TYPE) {
        return 1;
    }
    if (!controls || !controls->rules ||
        !controls->rules->require_road_adjacency_for_buildings) {
        return 1;
    }
    for (y = tile_y - 1; y <= tile_y + height; y++) {
        for (x = tile_x - 1; x <= tile_x + width; x++) {
            if (x >= tile_x && x < tile_x + width &&
                y >= tile_y && y < tile_y + height) {
                continue;
            }
            if ((x == tile_x - 1 || x == tile_x + width) &&
                (y == tile_y - 1 || y == tile_y + height)) {
                continue;
            }
            if (tile_passable(session, x, y)) {
                return 1;
            }
        }
    }
    return 0;
}

static int building_placement_valid(const WarControls *controls,
                                    const WarSession *session, int tile_x,
                                    int tile_y)
{
    if (!controls) {
        return 0;
    }
    return war_controls_build_placement_valid(controls, session,
                                              controls->target_arg, tile_x,
                                              tile_y);
}

static int view_tile(const WarGameplay *gameplay, int x, int y, int *tile_x,
                     int *tile_y)
{
    const WarSession *session = gameplay ? gameplay->session : NULL;

    if (!session || !tile_x || !tile_y ||
        x < WAR_GAMEPLAY_VIEW_X || y < WAR_GAMEPLAY_VIEW_Y ||
        x >= WAR_GAMEPLAY_VIEW_X + war_session_view_w(session) ||
        y >= WAR_GAMEPLAY_VIEW_Y + war_session_view_h(session)) {
        return 0;
    }
    {
        int wx;
        int wy;

        war_session_screen_to_world_px(session, x, y, &wx, &wy);
        *tile_x = wx / 16;
        *tile_y = wy / 16;
    }
    return 1;
}

static int in_view_for_controls(const WarGameplay *gameplay, int x, int y)
{
    const WarSession *session = gameplay ? gameplay->session : NULL;

    return x >= WAR_GAMEPLAY_VIEW_X &&
           y >= WAR_GAMEPLAY_VIEW_Y &&
           x < WAR_GAMEPLAY_VIEW_X + war_session_view_w(session) &&
           y < WAR_GAMEPLAY_VIEW_Y + war_session_view_h(session);
}

static int find_friendly_target(const WarGameplay *gameplay, int x, int y)
{
    const WarSession *session;
    int best = -1;
    int best_bottom = -1;
    int i;

    if (!gameplay || !gameplay->session || !in_view_for_controls(gameplay, x, y)) {
        return -1;
    }
    session = gameplay->session;
    for (i = 0; i < session->sim.count; i++) {
        const WarSimUnit *unit = &session->sim.units[i];
        SDL_Rect bounds;

        if (!unit->active || !war_gameplay_is_friendly(session, unit) ||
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

static int find_demolish_building(const WarGameplay *gameplay, int x, int y)
{
    const WarSession *session;
    int best = -1;
    int best_bottom = -1;
    int i;

    if (!gameplay || !gameplay->session ||
        !in_view_for_controls(gameplay, x, y)) {
        return -1;
    }
    session = gameplay->session;
    for (i = 0; i < session->sim.count; i++) {
        const WarSimUnit *unit = &session->sim.units[i];
        SDL_Rect bounds;

        if (!unit->active || !war_sim_is_building(unit) ||
            unit->type == WAR_SIM_GOLD_MINE_TYPE ||
            !war_gameplay_is_controllable(session, unit) ||
            !war_sim_can_demolish_unit(&session->sim, unit) ||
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

static int tile_is_road_or_wall(const WarSession *session, int tx, int ty)
{
    uint16_t fl;

    if (!session || !session->terrain_ready || tx < 0 || ty < 0 ||
        tx >= WAR_MAP_SIZE || ty >= WAR_MAP_SIZE) {
        return 0;
    }
    if (!war_fog_visible(&session->fog, tx, ty, session->fog_owner)) {
        return 0;
    }
    fl = session->terrain.flags[ty * WAR_MAP_SIZE + tx];
    return (fl & 0x0003u) != 0 || (fl & 0x000cu) == 0x000cu;
}

static int cycle_idle_worker(WarControls *controls, WarGameplay *gameplay)
{
    uint16_t workers[WAR_SIM_MAX_UNITS];
    int count;
    uint16_t pick;
    const WarSimUnit *u;

    if (!controls || !gameplay || !gameplay->session) {
        return 0;
    }
    count = war_gameplay_hud_idle_worker_count(gameplay, workers,
                                               WAR_SIM_MAX_UNITS);
    if (count <= 0) {
        return 0;
    }
    if (gameplay->idle_worker_cycle < 0) {
        gameplay->idle_worker_cycle = 0;
    }
    pick = workers[gameplay->idle_worker_cycle % count];
    gameplay->idle_worker_cycle = (gameplay->idle_worker_cycle + 1) % count;
    u = &gameplay->session->sim.units[pick];
    gameplay->command_menu = 0;
    war_controls_cancel(controls, gameplay);
    war_sim_select(&gameplay->session->sim, &pick, 1);
    if (gameplay->session->packets.lockstep_enabled) {
        war_packet_enqueue_selection(&gameplay->session->packets, &pick, 1);
    }
    war_session_center_on_tile(gameplay->session, u->tx, u->ty);
    gameplay->scroll_x = gameplay->session->scroll_x;
    gameplay->scroll_y = gameplay->session->scroll_y;
    return 1;
}

void war_controls_begin(WarControls *controls, WarGameplay *gameplay,
                        uint8_t kind, uint8_t arg)
{
    if (!controls || !gameplay || !war_controls_target_command(kind)) {
        return;
    }
    controls->target_kind = kind;
    controls->target_arg = arg;
    controls->cursor_shape = WAR_CONTROL_CURSOR_TARGET;
    controls->shift_build_used = 0;
    controls->line_drag_active = 0;
    gameplay->command_menu = 0;
    gameplay->pending_order = kind;
    fprintf(stderr, "control target: enter kind=%d arg=%d cursor=%d\n",
            (int)kind, (int)arg, (int)controls->cursor_shape);
}

void war_controls_cancel(WarControls *controls, WarGameplay *gameplay)
{
    if (!controls) {
        return;
    }
    if (controls->target_kind) {
        fprintf(stderr, "control target: cancel kind=%d\n",
                (int)controls->target_kind);
    }
    controls->target_kind = 0;
    controls->target_arg = 0;
    controls->cursor_shape = WAR_CONTROL_CURSOR_NORMAL;
    controls->shift_build_used = 0;
    controls->line_drag_active = 0;
    if (gameplay) {
        gameplay->pending_order = 0;
    }
}

static int group_index(int key)
{
    if (key >= '1' && key <= '0' + WAR_CONTROL_GROUP_COUNT) {
        return key - '1';
    }
    return -1;
}

static void sync_coop_group_claims(WarControls *controls, WarSession *session,
                                   const uint16_t *prev_indices,
                                   int prev_count, int claim_selected)
{
    uint8_t my_claim;
    int i;

    if (!controls || !session || !session->sim.coop_mode) {
        return;
    }
    my_claim = (uint8_t)((session->sim.local_seat & 3u) + 1u);
    for (i = 0; i < prev_count; i++) {
        uint16_t old_idx = prev_indices[i];

        if (war_controls_unit_group(controls, old_idx) <= 0 &&
            old_idx < (uint16_t)session->sim.count &&
            (session->sim.units[old_idx].coop_group_owner == my_claim ||
             session->packets.lockstep_enabled)) {
            war_packet_enqueue_order(&session->packets, 0, 0,
                                     (uint16_t)(old_idx + 1u),
                                     WAR_ORDER_COOP_GROUP);
        }
    }
    if (claim_selected) {
        war_packet_enqueue_order(&session->packets, 1, 0, 0,
                                 WAR_ORDER_COOP_GROUP);
    }
}

static void assign_group(WarControls *controls, WarGameplay *gameplay, int slot)
{
    WarSession *session = gameplay->session;
    uint16_t prev[WAR_CONTROL_GROUP_CAP];
    int prev_count = controls->group_counts[slot];
    uint16_t filtered[WAR_CONTROL_GROUP_CAP];
    int count = 0;
    int limit = controls->gameplay_new ? WAR_CONTROL_GROUP_CAP : 4;
    int i;

    if (prev_count > WAR_CONTROL_GROUP_CAP) {
        prev_count = WAR_CONTROL_GROUP_CAP;
    }
    if (prev_count > 0) {
        memcpy(prev, controls->groups[slot],
               (size_t)prev_count * sizeof(uint16_t));
    }
    for (i = 0; i < session->sim.selected_count && count < limit;
         i++) {
        uint16_t idx = session->sim.selected[i];
        const WarSimUnit *u;

        if (idx >= session->sim.count) {
            continue;
        }
        u = &session->sim.units[idx];
        if (!u->active || war_sim_is_building(u) ||
            !war_gameplay_is_controllable(session, u)) {
            continue;
        }
        filtered[count++] = idx;
    }
    if (count == 0) {
        return;
    }
    memcpy(controls->groups[slot], filtered, (size_t)count * sizeof(uint16_t));
    controls->group_counts[slot] = (uint8_t)count;
    if (session->sim.coop_mode) {
        if (session->packets.lockstep_enabled) {
            war_packet_enqueue_selection(&session->packets, filtered, count);
        }
        sync_coop_group_claims(controls, session, prev, prev_count, 1);
    }
    fprintf(stderr, "control group: assign %d count=%d\n", slot + 1, count);
}

static void unassign_group(WarControls *controls, WarGameplay *gameplay,
                           int slot)
{
    WarSession *session = gameplay->session;
    uint16_t prev[WAR_CONTROL_GROUP_CAP];
    int prev_count = controls->group_counts[slot];
    uint16_t kept[WAR_CONTROL_GROUP_CAP];
    int kept_count = 0;
    int i;

    if (prev_count <= 0) {
        return;
    }
    if (prev_count > WAR_CONTROL_GROUP_CAP) {
        prev_count = WAR_CONTROL_GROUP_CAP;
    }
    memcpy(prev, controls->groups[slot],
           (size_t)prev_count * sizeof(uint16_t));
    for (i = 0; i < prev_count; i++) {
        uint16_t idx = prev[i];
        int remove_it = 0;
        int j;

        if (session->sim.selected_count > 0) {
            for (j = 0; j < session->sim.selected_count; j++) {
                if (session->sim.selected[j] == idx) {
                    remove_it = 1;
                    break;
                }
            }
        }
        if (!remove_it) {
            kept[kept_count++] = idx;
        }
    }
    if (kept_count == prev_count) {
        return;
    }
    if (kept_count > 0) {
        memcpy(controls->groups[slot], kept,
               (size_t)kept_count * sizeof(uint16_t));
    }
    controls->group_counts[slot] = (uint8_t)kept_count;
    sync_coop_group_claims(controls, session, prev, prev_count, 0);
    fprintf(stderr, "control group: unassign %d count=%d\n", slot + 1,
            kept_count);
}

static void select_group(WarControls *controls, WarGameplay *gameplay, int slot)
{
    const WarSession *session = gameplay->session;
    uint16_t live[WAR_CONTROL_GROUP_CAP];
    int live_count = 0;
    int count = controls->group_counts[slot];
    int limit = controls->gameplay_new ? WAR_CONTROL_GROUP_CAP : 4;
    int i;

    if (count <= 0) {
        return;
    }
    for (i = 0; i < count && i < limit; i++) {
        uint16_t idx = controls->groups[slot][i];
        const WarSimUnit *u;

        if (idx >= session->sim.count) {
            continue;
        }
        u = &session->sim.units[idx];
        if (!u->active || war_sim_is_building(u) ||
            !war_gameplay_is_controllable(session, u)) {
            continue;
        }
        live[live_count++] = idx;
    }
    if (live_count == 0) {
        controls->group_counts[slot] = 0;
        return;
    }
    if (live_count != count) {
        memcpy(controls->groups[slot], live,
               (size_t)live_count * sizeof(uint16_t));
        controls->group_counts[slot] = (uint8_t)live_count;
    }
    war_sim_select(&gameplay->session->sim, live, live_count);
    if (gameplay->session->packets.lockstep_enabled) {
        war_packet_enqueue_selection(&gameplay->session->packets, live,
                                     live_count);
    }
    fprintf(stderr, "control group: select %d count=%d\n", slot + 1,
            live_count);
}

static void issue_tile_order(WarControls *controls, WarGameplay *gameplay,
                             int tile_x, int tile_y, uint16_t target_ref,
                             int queued)
{
    uint8_t order;
    WarSession *session;

    if (!controls || !gameplay || !gameplay->session) {
        return;
    }
    session = gameplay->session;
    order = target_order(controls->target_kind);
    if (!order) {
        return;
    }
    if (order == WAR_ORDER_BUILD &&
        !building_placement_valid(controls, session, tile_x, tile_y)) {
        war_gameplay_set_status_notice(
            gameplay,
            war_loc_get("hud.error.cannot_build_there", "cannot build there"),
            -1);
        if (session->war) {
            war_audio_play_sfx(session->war, session->war_size, 0x1ddu);
        }
        fprintf(stderr, "control target: rejected build tile=%d,%d\n",
                tile_x, tile_y);
        return;
    }
    fprintf(stderr, "control target: confirm kind=%d tile=%d,%d target=%u\n",
            (int)controls->target_kind, tile_x, tile_y, (unsigned)target_ref);
    if (order == WAR_ORDER_BUILD) {
        target_ref = (uint16_t)(WAR_SIM_BUILD_TARGET_FLAG |
                                controls->target_arg);
    } else if (order == WAR_ORDER_SPELL) {
        if (war_sim_spell_targets_unit(controls->target_arg)) {
            war_controls_cancel(controls, gameplay);
            return;
        }
        target_ref = (uint16_t)((uint16_t)controls->target_arg << 8);
    }
    war_session_order_tile(
        gameplay->session, tile_x, tile_y, target_ref,
        (uint8_t)(order | (queued ? WAR_ORDER_QUEUE_FLAG : 0u)));
    if (order == WAR_ORDER_BUILD && queued) {
        controls->shift_build_used = 1;
    } else {
        war_controls_cancel(controls, gameplay);
    }
}

int war_controls_handle_click(WarControls *controls, WarGameplay *gameplay,
                              int x, int y, int right_button, int ctrl_held,
                              int shift_held)
{
    WarSession *session;
    int tile_x;
    int tile_y;
    int queued;

    if (!controls || !gameplay || !gameplay->session) {
        return 0;
    }
    session = gameplay->session;
    queued = (controls->gameplay_new && controls->rules &&
              controls->rules->additive_modifier == WAR_CONTROL_ADD_SHIFT &&
              shift_held)
                 ? 1
                 : 0;
    if (session->score.page != 0 && war_hud_score_panel_hit(x, y)) {
        session->score.page = 0;
        return 1;
    }
    if (war_hud_minimap_tile(x, y, &tile_x, &tile_y)) {
        session->score.page = 0;
        if (right_button) {
            if (war_controls_target_active(controls)) {
                war_controls_cancel(controls, gameplay);
            } else if (controls->rules->right_click_orders &&
                       session->sim.selected_count > 0 &&
                       war_gameplay_is_controllable(
                           session,
                           &session->sim.units[session->sim.selected[0]])) {
                const WarSimUnit *first =
                    &session->sim.units[session->sim.selected[0]];
                int is_prod = war_sim_is_building(first) &&
                              !first->under_construction &&
                              (first->type == 0x22 || first->type == 0x23 ||
                               first->type == 0x24 || first->type == 0x25 ||
                               first->type == 0x26 || first->type == 0x27 ||
                               first->type == 0x28 || first->type == 0x29 ||
                               first->type == 0x30 || first->type == 0x31);
                uint8_t mm_order =
                    (controls->gameplay_new && is_prod)
                        ? WAR_ORDER_RALLY
                        : (uint8_t)(WAR_ORDER_MOVE |
                                    (queued ? WAR_ORDER_QUEUE_FLAG : 0u));

                war_session_order_tile(session, tile_x, tile_y, 0, mm_order);
                fprintf(stderr, "minimap order: move=%d,%d\n", tile_x, tile_y);
            }
            return 1;
        }
        if (war_controls_target_active(controls)) {
            issue_tile_order(controls, gameplay, tile_x, tile_y, 0, queued);
        } else if (ctrl_held) {
            war_gameplay_trigger_ping(gameplay, (int16_t)tile_x,
                                      (int16_t)tile_y);
        } else {
            controls->minimap_drag = 1;
            war_session_center_on_tile(session, tile_x, tile_y);
            fprintf(stderr, "minimap camera: %d,%d\n", tile_x, tile_y);
        }
        return 1;
    }
    if (right_button) {
        if (controls->line_drag_active) {
            controls->line_drag_active = 0;
            war_controls_cancel(controls, gameplay);
            return 1;
        }
        if (war_controls_target_active(controls)) {
            war_controls_cancel(controls, gameplay);
            return 1;
        }
        if (gameplay->gameplay_new == WAR_GAMEPLAY_NEW_EXPERIENCE &&
            session->sim.selected_count > 0) {
            int rslot = war_command_slot_at(x, y);
            const WarCommandCard *card = war_gameplay_active_card(gameplay);

            if (rslot >= 0 && card && rslot < card->count &&
                card->buttons[rslot].kind == WAR_COMMAND_EXP_ABILITY) {
                war_packet_enqueue_order(&session->packets,
                                         (int16_t)card->buttons[rslot].arg, -1,
                                         0, WAR_ORDER_EXP_AUTOCAST);
                if (session->war) {
                    war_audio_play_sfx(session->war, session->war_size, 0x1e7u);
                }
                return 1;
            }
        }
        if (gameplay->command_menu && x < WAR_GAMEPLAY_VIEW_X) {
            gameplay->command_menu = 0;
            return 1;
        }
        if (!controls->rules->right_click_orders) {
            return 1;
        }
        war_gameplay_issue_order_ex(gameplay, x, y, queued);
        return 1;
    }
    if (war_gameplay_command_click(gameplay, x, y)) {
        return 1;
    }
    if (!war_controls_target_active(controls)) {
        uint16_t gp_bref = 0;
        uint8_t gp_kind = 0;
        uint8_t gp_arg = 0;
        uint8_t gp_seat = 0;

        if (war_gameplay_hud_idle_worker_hit(gameplay, x, y)) {
            cycle_idle_worker(controls, gameplay);
            return 1;
        }
        if (war_gameplay_hud_global_prod_hit(gameplay, x, y, &gp_bref,
                                             &gp_kind, &gp_arg, &gp_seat) &&
            gp_bref > 0) {
            int16_t cx = session->sim.coop_mode ? (int16_t)(gp_seat + 1u) : 0;
            int16_t cy =
                (int16_t)(0x4000u | ((uint16_t)(gp_kind & 3u) << 8) | gp_arg);

            war_packet_enqueue_order(&session->packets, cx, cy, gp_bref,
                                     WAR_ORDER_CANCEL);
            if (session->war) {
                war_audio_play_sfx(session->war, session->war_size, 0x1e7u);
            }
            return 1;
        }
    }
    if (war_controls_target_active(controls)) {
        uint8_t order = target_order(controls->target_kind);
        int tile_x_view;
        int tile_y_view;

        if ((controls->target_kind == WAR_COMMAND_ROAD ||
             controls->target_kind == WAR_COMMAND_WALL) &&
            view_tile(gameplay, x, y, &tile_x_view, &tile_y_view)) {
            controls->line_drag_active = 1;
            controls->line_start_x = (int16_t)tile_x_view;
            controls->line_start_y = (int16_t)tile_y_view;
            controls->line_end_x = (int16_t)tile_x_view;
            controls->line_end_y = (int16_t)tile_y_view;
            war_gameplay_set_status_notice(gameplay, NULL, -1);
            return 1;
        }
        if (controls->target_kind == WAR_COMMAND_DEMOLISH &&
            view_tile(gameplay, x, y, &tile_x_view, &tile_y_view)) {
            int b = find_demolish_building(gameplay, x, y);

            if (b >= 0) {
                war_packet_enqueue_order(&session->packets,
                                         (int16_t)tile_x_view,
                                         (int16_t)tile_y_view,
                                         (uint16_t)(b + 1),
                                         WAR_ORDER_DEMOLISH);
                if (!queued) {
                    war_controls_cancel(controls, gameplay);
                }
                return 1;
            }
            if (tile_is_road_or_wall(session, tile_x_view, tile_y_view)) {
                war_packet_enqueue_order(&session->packets,
                                         (int16_t)tile_x_view,
                                         (int16_t)tile_y_view, 0,
                                         WAR_ORDER_DEMOLISH);
                if (!queued) {
                    war_controls_cancel(controls, gameplay);
                }
                return 1;
            }
            {
                int ft = find_friendly_target(gameplay, x, y);

                if (ft >= 0 && war_sim_is_building(&session->sim.units[ft]) &&
                    !war_sim_can_demolish_unit(&session->sim,
                                               &session->sim.units[ft])) {
                    war_gameplay_set_status_notice(
                        gameplay,
                        war_loc_get("hud.error.cannot_demolish_last_hall",
                                    "cannot demolish last town hall"),
                        -1);
                } else {
                    war_gameplay_set_status_notice(
                        gameplay,
                        war_loc_get("hud.error.cannot_demolish_there",
                                    "nothing to demolish there"),
                        -1);
                }
            }
            if (session->war) {
                war_audio_play_sfx(session->war, session->war_size, 0x1ddu);
            }
            return 1;
        }
        if (order == WAR_ORDER_BUILD &&
            view_tile(gameplay, x, y, &tile_x_view, &tile_y_view)) {
            if (!building_placement_valid(controls, session, tile_x_view,
                                          tile_y_view)) {
                war_gameplay_set_status_notice(
                    gameplay,
                    war_loc_get("hud.error.cannot_build_there",
                                "cannot build there"),
                    -1);
                if (session->war) {
                    war_audio_play_sfx(session->war, session->war_size,
                                       0x1ddu);
                }
                fprintf(stderr, "control target: rejected build tile=%d,%d\n",
                        tile_x_view, tile_y_view);
                return 1;
            }
            war_gameplay_set_status_notice(gameplay, NULL, -1);
            war_session_order_tile(
                session, tile_x_view, tile_y_view,
                (uint16_t)(WAR_SIM_BUILD_TARGET_FLAG | controls->target_arg),
                (uint8_t)(order | (queued ? WAR_ORDER_QUEUE_FLAG : 0u)));
            if (queued) {
                controls->shift_build_used = 1;
            } else {
                war_controls_cancel(controls, gameplay);
            }
            return 1;
        }
        war_gameplay_issue_order_forced_ex(gameplay, x, y, order, queued);
        war_controls_cancel(controls, gameplay);
        return 1;
    }
    {
        int additive = 0;

        if (ctrl_held && controls->rules &&
            controls->rules->additive_modifier != WAR_CONTROL_ADD_CTRL &&
            view_tile(gameplay, x, y, &tile_x, &tile_y)) {
            war_gameplay_trigger_ping(gameplay, (int16_t)tile_x,
                                      (int16_t)tile_y);
            return 1;
        }
        if (controls->rules) {
            if (controls->rules->additive_modifier == WAR_CONTROL_ADD_SHIFT) {
                additive = shift_held;
            } else if (controls->rules->additive_modifier ==
                       WAR_CONTROL_ADD_CTRL) {
                additive = ctrl_held;
            }
        }
        if (additive) {
            war_gameplay_selection_begin_ex(gameplay, x, y, 1);
            return 1;
        }
    }
    if (session->sim.selected_count > 1) {
        int slot = war_gameplay_hud_group_slot_at_count(
            x, y, session->sim.selected_count);

        if (slot >= 0 && slot < session->sim.selected_count) {
            uint16_t only = session->sim.selected[slot];

            gameplay->command_menu = 0;
            war_controls_cancel(controls, gameplay);
            war_sim_select(&session->sim, &only, 1);
            if (session->packets.lockstep_enabled) {
                war_packet_enqueue_selection(&session->packets, &only, 1);
            }
            fprintf(stderr, "gameplay selection: group slot=%d count=1\n", slot);
            return 1;
        }
    }
    war_gameplay_selection_begin_ex(gameplay, x, y, 0);
    return 1;
}

static int building_matches_bind_slot(uint8_t type, int slot)
{
    switch (slot) {
    case 0:
        return type == 0x28 || type == 0x29 || type == 0x30 || type == 0x31;
    case 1:
        return type == 0x22 || type == 0x23;
    case 2:
        return type == 0x2a || type == 0x2b;
    case 3:
        return type == 0x2e || type == 0x2f;
    case 4:
        return type == 0x24 || type == 0x25;
    case 5:
        return type == 0x26 || type == 0x27;
    default:
        return 0;
    }
}

static int cycle_building_bind(WarControls *controls, WarGameplay *gameplay,
                               int bind_slot)
{
    WarSession *session = gameplay->session;
    uint16_t matches[WAR_SIM_MAX_UNITS];
    int match_count = 0;
    int pick = 0;
    int i;

    for (i = 0; i < session->sim.count; i++) {
        const WarSimUnit *u = &session->sim.units[i];

        if (!u->active || !war_sim_is_building(u) ||
            !war_gameplay_is_controllable(session, u) ||
            !building_matches_bind_slot(u->type, bind_slot)) {
            continue;
        }
        matches[match_count++] = (uint16_t)i;
    }
    if (match_count == 0) {
        return 0;
    }
    if (session->sim.selected_count == 1) {
        uint16_t cur = session->sim.selected[0];

        for (i = 0; i < match_count; i++) {
            if (matches[i] == cur) {
                pick = (i + 1) % match_count;
                break;
            }
        }
    }
    {
        uint16_t target_idx = matches[pick];
        const WarSimUnit *target = &session->sim.units[target_idx];
        int fw = 1;
        int fh = 1;

        gameplay->command_menu = 0;
        war_controls_cancel(controls, gameplay);
        war_sim_select(&session->sim, &target_idx, 1);
        if (session->packets.lockstep_enabled) {
            war_packet_enqueue_selection(&session->packets, &target_idx, 1);
        }
        war_sim_unit_footprint(target->type, &fw, &fh);
        war_session_center_on_tile(session, target->tx + fw / 2,
                                   target->ty + fh / 2);
        gameplay->scroll_x = session->scroll_x;
        gameplay->scroll_y = session->scroll_y;
    }
    return 1;
}

int war_controls_handle_key_ex(WarControls *controls, WarGameplay *gameplay,
                               int key, int ctrl_held, int shift_held)

{
    const WarCommandCard *card;
    const WarSimUnit *unit;
    int slot;

    if (!controls || !gameplay || !gameplay->session) {
        return 0;
    }
    if (key == 27) {
        if (war_controls_target_active(controls)) {
            war_controls_cancel(controls, gameplay);
            return 1;
        }
        if (gameplay->command_menu) {
            gameplay->command_menu = 0;
            return 1;
        }
        return 0;
    }
    if (!ctrl_held && !shift_held &&
        gameplay->gameplay_new == WAR_GAMEPLAY_NEW_EXPERIENCE &&
        (key == '1' || key == '2' || key == '3') &&
        gameplay->command_menu != 0x39 && gameplay->command_menu != 0x3a &&
        gameplay->session->sim.selected_count > 0) {
        if (war_gameplay_exp_trigger_ability(gameplay, key - '1', -1)) {
            return 1;
        }
    }
    if (controls->gameplay_new && controls->rules &&
        controls->rules->allow_control_groups &&
        !(gameplay->command_menu == 0x39 && !ctrl_held && !shift_held &&
          (key == '1' || key == '2' || key == '3'))) {
        int slot = group_index(key);

        if (slot >= 0) {
            if (ctrl_held) {
                if (gameplay->session->sim.selected_count > 0) {
                    assign_group(controls, gameplay, slot);
                }
                return 1;
            }
            if (shift_held) {
                unassign_group(controls, gameplay, slot);
                return 1;
            }
            select_group(controls, gameplay, slot);
            return 1;
        }
    }
    if (!ctrl_held && key >= 32 && key < 127 && gameplay->command_menu == 0) {
        int up_key = (key >= 'a' && key <= 'z') ? (key - 32) : key;
        int b;

        for (b = 0; b < WAR_BUILDING_BIND_COUNT; b++) {
            int bound = controls->building_keys[b];
            int up_bound = (bound >= 'a' && bound <= 'z') ? (bound - 32) : bound;

            if (bound != 0 && up_bound == up_key) {
                if (cycle_building_bind(controls, gameplay, b)) {
                    return 1;
                }
            }
        }
    }
    if (key == '\t' && controls->gameplay_new) {
        if (cycle_idle_worker(controls, gameplay)) {
            return 1;
        }
    }
    if (key == 127 && !war_controls_target_active(controls) &&
        gameplay->session->sim.selected_count > 0) {
        int has_own_bldg = 0;
        int has_last_hall = 0;
        int k;

        for (k = 0; k < gameplay->session->sim.selected_count; k++) {
            const WarSimUnit *su =
                &gameplay->session->sim.units[gameplay->session->sim.selected[k]];

            if (su->active && war_sim_is_building(su) &&
                su->type != WAR_SIM_GOLD_MINE_TYPE &&
                war_gameplay_is_controllable(gameplay->session, su)) {
                if (war_sim_can_demolish_unit(&gameplay->session->sim, su)) {
                    has_own_bldg = 1;
                    break;
                }
                has_last_hall = 1;
            }
        }
        if (has_own_bldg) {
            war_packet_enqueue_order(&gameplay->session->packets, -1, -1, 0,
                                     WAR_ORDER_DEMOLISH);
            return 1;
        }
        if (has_last_hall) {
            war_gameplay_set_status_notice(
                gameplay,
                war_loc_get("hud.error.cannot_demolish_last_hall",
                            "cannot demolish last town hall"),
                -1);
            if (gameplay->session->war) {
                war_audio_play_sfx(gameplay->session->war,
                                   gameplay->session->war_size, 0x1ddu);
            }
            return 1;
        }
    }
    if (!ctrl_held && (key == 'f' || key == 'F') &&
        !war_controls_target_active(controls) &&
        gameplay->session->sim.selected_count > 1) {
        const WarSimUnit *u0 =
            &gameplay->session->sim.units[gameplay->session->sim.selected[0]];

        if (war_gameplay_is_controllable(gameplay->session, u0) &&
            !war_sim_is_building(u0)) {
            if (gameplay->command_menu == 0) {
                gameplay->command_menu = 0x39;
                war_controls_cancel(controls, gameplay);
                return 1;
            } else if (gameplay->command_menu == 0x39) {
                gameplay->command_menu = 0;
                return 1;
            }
        }
    }
    if (!ctrl_held && (key == 'g' || key == 'G') &&
        !war_controls_target_active(controls) &&
        gameplay->gameplay_new == WAR_GAMEPLAY_NEW_EXPERIENCE &&
        gameplay->session->sim.selected_count > 0) {
        const WarSimUnit *u0 =
            &gameplay->session->sim.units[gameplay->session->sim.selected[0]];
        WarExpClass cls = war_exp_class_for_type(u0->type);

        if (war_gameplay_is_controllable(gameplay->session, u0) &&
            !war_sim_is_building(u0) && !u0->exp_is_skeleton &&
            u0->type != 0x1a && war_exp_is_eligible_type(u0->type) &&
            (war_exp_class_has_spec_choice(cls) || u0->exp_xp > 0 ||
             u0->exp_spear_thrown != 0)) {
            if (gameplay->command_menu == 0x3a) {
                gameplay->command_menu = 0;
            } else {
                gameplay->command_menu = 0x3a;
                war_controls_cancel(controls, gameplay);
            }
            return 1;
        }
    }
    if (!ctrl_held && (key == 'q' || key == 'Q') &&
        !war_controls_target_active(controls) &&
        gameplay->gameplay_new == WAR_GAMEPLAY_NEW_EXPERIENCE &&
        gameplay->session->sim.selected_count == 1) {
        const WarSimUnit *u0 =
            &gameplay->session->sim.units[gameplay->session->sim.selected[0]];

        if (war_gameplay_is_controllable(gameplay->session, u0) &&
            !war_sim_is_building(u0) && war_exp_is_eligible_type(u0->type)) {
            if (gameplay->command_menu == 0x3c) {
                gameplay->command_menu = 0;
            } else {
                gameplay->command_menu = 0x3c;
                war_controls_cancel(controls, gameplay);
            }
            return 1;
        }
    }
    if (gameplay->session->sim.selected_count <= 0) {
        return 0;
    }
    unit = &gameplay->session->sim.units[gameplay->session->sim.selected[0]];
    if (!war_gameplay_is_controllable(gameplay->session, unit)) {
        return 0;
    }
    card = war_gameplay_active_card(gameplay);
    slot = war_command_hotkey_slot(card, key);
    if (slot < 0) {
        return 0;
    }
    return war_gameplay_command_slot(gameplay, slot);
}

int war_controls_handle_key(WarControls *controls, WarGameplay *gameplay,
                            int key, int ctrl_held)
{
    return war_controls_handle_key_ex(controls, gameplay, key, ctrl_held, 0);
}

void war_controls_update(WarControls *controls, WarGameplay *gameplay,
                         const WarInput *input, int logical_x, int logical_y)
{
    int target;
    int tile_x;
    int tile_y;

    if (!controls || !gameplay || !gameplay->session) {
        return;
    }
    if (controls->minimap_drag && input && input->mouse_held &&
        input->mouse_moved &&
        war_hud_minimap_tile(logical_x, logical_y, &tile_x, &tile_y)) {
        war_session_center_on_tile(gameplay->session, tile_x, tile_y);
    }
    if (!input || !input->mouse_held) {
        controls->minimap_drag = 0;
    }
    if (controls->shift_build_used && input && !input->shift_held) {
        war_controls_cancel(controls, gameplay);
    }
    if (controls->line_drag_active &&
        (controls->target_kind == WAR_COMMAND_ROAD ||
         controls->target_kind == WAR_COMMAND_WALL)) {
        if (input && input->mouse_held) {
            if (view_tile(gameplay, logical_x, logical_y, &tile_x, &tile_y)) {
                controls->line_end_x = (int16_t)tile_x;
                controls->line_end_y = (int16_t)tile_y;
            }
        } else {
            WarSession *session = gameplay->session;
            int is_wall = controls->target_kind == WAR_COMMAND_WALL;
            uint8_t btype = is_wall ? WAR_SIM_WALL_TYPE : WAR_SIM_ROAD_TYPE;
            int16_t lx[128];
            int16_t ly[128];
            int ntiles = war_sim_road_line_tiles(
                controls->line_start_x, controls->line_start_y,
                controls->line_end_x, controls->line_end_y, lx, ly);
            int valid_n = 0;
            int k;
            uint8_t actor_owner =
                session->sim.selected_count > 0
                    ? session->sim.units[session->sim.selected[0]].owner
                    : session->fog_owner;

            for (k = 0; k < ntiles; k++) {
                int already_built =
                    session->terrain_ready &&
                    (is_wall
                         ? ((session->terrain.flags[ly[k] * WAR_MAP_SIZE +
                                                  lx[k]] &
                             0x000cu) == 0x000cu)
                         : ((session->terrain.flags[ly[k] * WAR_MAP_SIZE +
                                                  lx[k]] &
                             0x0003u) != 0));

                if (!already_built &&
                    war_controls_build_placement_valid(
                        controls, session, btype, lx[k], ly[k])) {
                    valid_n++;
                }
            }
            if (valid_n == 0) {
                war_gameplay_set_status_notice(
                    gameplay,
                    war_loc_get("hud.error.cannot_build_there",
                                "cannot build there"),
                    -1);
                if (session->war) {
                    war_audio_play_sfx(session->war, session->war_size, 0x1ddu);
                }
            } else if (war_sim_player_gold(&session->sim, actor_owner) <
                       war_sim_gold_cost(btype)) {
                war_gameplay_set_status_notice(
                    gameplay,
                    war_loc_get("hud.error.not_enough_gold", "not enough gold"),
                    -1);
                if (session->war) {
                    war_audio_play_sfx(session->war, session->war_size, 0x1ddu);
                }
            } else {
                int16_t px_pair = (int16_t)((controls->line_start_x & 0xff) |
                                            ((controls->line_end_x & 0xff) << 8));
                int16_t py_pair = (int16_t)((controls->line_start_y & 0xff) |
                                            ((controls->line_end_y & 0xff) << 8));

                war_gameplay_set_status_notice(gameplay, NULL, -1);
                war_session_order_tile(
                    session, px_pair, py_pair,
                    (uint16_t)(WAR_SIM_BUILD_TARGET_FLAG | btype),
                    WAR_ORDER_BUILD_LINE);
            }
            controls->line_drag_active = 0;
            if (!input || !input->shift_held) {
                war_controls_cancel(controls, gameplay);
            }
            return;
        }
    }
    if (!war_controls_target_active(controls)) {
        if (gameplay->drag.visible) {
            controls->cursor_shape = WAR_CONTROL_CURSOR_DRAG;
        } else if (controls->rules &&
                   !controls->rules->drag_box_without_modifier &&
                   input && input->ctrl_held &&
                   in_view_for_controls(gameplay, logical_x, logical_y)) {
            controls->cursor_shape = WAR_CONTROL_CURSOR_DRAG;
        } else if (gameplay->mouse_edge_x != 0 || gameplay->mouse_edge_y != 0) {
            static const uint8_t scroll_shapes[9] = {
                15, 8, 9, 14, 0, 10, 13, 12, 11
            };
            int dx = gameplay->mouse_edge_x;
            int dy = gameplay->mouse_edge_y;

            if (dx < -1) {
                dx = -1;
            } else if (dx > 1) {
                dx = 1;
            }
            if (dy < -1) {
                dy = -1;
            } else if (dy > 1) {
                dy = 1;
            }
            controls->cursor_shape = scroll_shapes[(dy + 1) * 3 + (dx + 1)];
        } else {
            controls->cursor_shape = WAR_CONTROL_CURSOR_NORMAL;
        }
        return;
    }
    target = war_gameplay_find_command_target(gameplay, logical_x, logical_y);
    if (controls->target_kind == WAR_COMMAND_EXP_ABILITY) {
        const WarSession *session = gameplay->session;
        int ft = find_friendly_target(gameplay, logical_x, logical_y);

        if (session && session->sim.selected_count > 0) {
            const WarSimUnit *u =
                &session->sim.units[session->sim.selected[0]];
            WarExpAbilityId ab = war_exp_ability_for_unit(
                u->type, u->exp_spec, u->exp_is_skeleton,
                (int)controls->target_arg);
            const WarExpAbilityDef *def = war_exp_ability_def(ab);

            if (def && def->target_mode == WAR_EXP_TGT_FRIENDLY) {
                controls->cursor_shape = ft >= 0
                                             ? WAR_CONTROL_CURSOR_OWN_TARGET
                                             : WAR_CONTROL_CURSOR_TARGET;
                return;
            }
            if (def && def->target_mode == WAR_EXP_TGT_ANY_UNIT) {
                if (ft >= 0) {
                    controls->cursor_shape = WAR_CONTROL_CURSOR_OWN_TARGET;
                } else if (target >= 0) {
                    controls->cursor_shape = WAR_CONTROL_CURSOR_ENEMY_TARGET;
                } else {
                    controls->cursor_shape = WAR_CONTROL_CURSOR_TARGET;
                }
                return;
            }
            if (def && def->target_mode == WAR_EXP_TGT_ENEMY) {
                controls->cursor_shape = target >= 0
                                             ? WAR_CONTROL_CURSOR_ENEMY_TARGET
                                             : WAR_CONTROL_CURSOR_TARGET;
                return;
            }
        }
        controls->cursor_shape = WAR_CONTROL_CURSOR_TARGET;
    } else if (controls->target_kind == WAR_COMMAND_SPELL) {
        if (war_sim_spell_targets_unit(controls->target_arg)) {
            if (find_friendly_target(gameplay, logical_x, logical_y) >= 0) {
                controls->cursor_shape = WAR_CONTROL_CURSOR_OWN_TARGET;
            } else {
                controls->cursor_shape = WAR_CONTROL_CURSOR_TARGET;
            }
        } else if ((controls->target_arg == 0x1a ||
                    controls->target_arg == 0x1b) &&
                   target >= 0) {
            controls->cursor_shape = WAR_CONTROL_CURSOR_ENEMY_TARGET;
        } else {
            controls->cursor_shape = WAR_CONTROL_CURSOR_TARGET;
        }
    } else if (controls->target_kind == WAR_COMMAND_DEMOLISH) {
        if (find_demolish_building(gameplay, logical_x, logical_y) >= 0 ||
            (view_tile(gameplay, logical_x, logical_y, &tile_x, &tile_y) &&
             tile_is_road_or_wall(gameplay->session, tile_x, tile_y))) {
            controls->cursor_shape = WAR_CONTROL_CURSOR_ENEMY_TARGET;
        } else {
            controls->cursor_shape = WAR_CONTROL_CURSOR_NO_TARGET;
        }
    } else if (target >= 0) {
        controls->cursor_shape = WAR_CONTROL_CURSOR_ENEMY_TARGET;
    } else if (controls->target_kind == WAR_COMMAND_ATTACK &&
               view_tile(gameplay, logical_x, logical_y, &tile_x, &tile_y) &&
               gameplay->session && gameplay->session->terrain_ready &&
               war_fog_visible(&gameplay->session->fog, tile_x, tile_y,
                               gameplay->session->fog_owner) &&
               (gameplay->session->terrain.flags[tile_y * WAR_MAP_SIZE +
                                                 tile_x] &
                0x000cu) == 0x000cu) {
        uint8_t wowner =
            gameplay->session->sim.wall_owner[tile_y * WAR_MAP_SIZE + tile_x];
        int is_siege_wall = war_sim_is_wall_tile(&gameplay->session->sim,
                                                 tile_x, tile_y);
        int has_siege = 0;

        if (is_siege_wall) {
            int si;

            for (si = 0; si < gameplay->session->sim.selected_count; si++) {
                uint16_t idx = gameplay->session->sim.selected[si];

                if (idx < (uint16_t)gameplay->session->sim.count) {
                    const WarSimUnit *su = &gameplay->session->sim.units[idx];

                    if (su->active &&
                        war_gameplay_is_controllable(gameplay->session, su) &&
                        war_sim_is_siege(su->type)) {
                        has_siege = 1;
                        break;
                    }
                }
            }
        }
        if (is_siege_wall && !has_siege) {
            controls->cursor_shape = WAR_CONTROL_CURSOR_NO_TARGET;
        } else {
            controls->cursor_shape =
                (wowner == 0 ||
                 !war_sim_are_allies(&gameplay->session->sim,
                                     (uint8_t)((wowner - 1u) & 3u),
                                     gameplay->session->fog_owner))
                    ? WAR_CONTROL_CURSOR_ENEMY_TARGET
                    : WAR_CONTROL_CURSOR_TARGET;
        }
    } else if ((controls->target_kind == WAR_COMMAND_REPAIR ||
                controls->target_kind == WAR_COMMAND_HARVEST ||
                controls->target_kind == WAR_COMMAND_RETURN) &&
               (war_gameplay_find_gold_mine_target(gameplay, logical_x,
                                                  logical_y) >= 0 ||
                (controls->target_kind == WAR_COMMAND_HARVEST &&
                 war_gameplay_find_lumber_tile(gameplay, logical_x, logical_y,
                                               NULL, NULL)) ||
                find_friendly_target(gameplay, logical_x, logical_y) >= 0)) {
        controls->cursor_shape = WAR_CONTROL_CURSOR_OWN_TARGET;
    } else if (controls->target_kind == WAR_COMMAND_BUILD ||
               controls->target_kind == WAR_COMMAND_ROAD ||
               controls->target_kind == WAR_COMMAND_WALL) {
        int tile_x;
        int tile_y;

        controls->cursor_shape =
            view_tile(gameplay, logical_x, logical_y, &tile_x, &tile_y) &&
                    building_placement_valid(controls, gameplay->session,
                                             tile_x, tile_y)
                ? WAR_CONTROL_CURSOR_TARGET
                : WAR_CONTROL_CURSOR_NO_TARGET;
    } else {
        controls->cursor_shape = WAR_CONTROL_CURSOR_TARGET;
    }
}

void war_controls_draw_cursor(SDL_Renderer *renderer,
                              const WarControls *controls, int logical_x,
                              int logical_y, int scale)
{
    int shape;
    int arm;
    Uint8 r;
    Uint8 g;
    Uint8 b;

    if (!renderer || !controls) {
        return;
    }
    shape = controls->cursor_shape;
    if (shape == WAR_CONTROL_CURSOR_NORMAL ||
        shape == WAR_CONTROL_CURSOR_DRAG) {
        return;
    }
    arm = 6 * (scale > 0 ? scale : 1);
    if (shape == WAR_CONTROL_CURSOR_ENEMY_TARGET) {
        r = 255;
        g = 70;
        b = 60;
    } else if (shape == WAR_CONTROL_CURSOR_OWN_TARGET) {
        r = 80;
        g = 220;
        b = 235;
    } else if (shape == WAR_CONTROL_CURSOR_NO_TARGET) {
        r = 150;
        g = 150;
        b = 150;
    } else {
        r = 255;
        g = 235;
        b = 90;
    }
    SDL_SetRenderDrawColor(renderer, r, g, b, 255);
    SDL_RenderDrawLine(renderer, logical_x - arm, logical_y,
                       logical_x + arm, logical_y);
    SDL_RenderDrawLine(renderer, logical_x, logical_y - arm,
                       logical_x, logical_y + arm);
    SDL_RenderDrawLine(renderer, logical_x - arm / 2, logical_y - arm / 2,
                       logical_x + arm / 2, logical_y + arm / 2);
    SDL_RenderDrawLine(renderer, logical_x + arm / 2, logical_y - arm / 2,
                       logical_x - arm / 2, logical_y + arm / 2);
}
