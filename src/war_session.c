#include "war_session.h"

#include "war_ai.h"
#include "war_archive.h"
#include "war_audio.h"
#include "war_font.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SCENARIO_MAX_SIZE 0xBB8
#define VIEW_ORIGIN_X 144
#define VIEW_ORIGIN_Y 24
#define VIEW_TILE_SCALE 2
#define VIEW_TILES_X 15
#define VIEW_TILES_Y 11

static uint16_t session_rd16(const unsigned char *p)
{
    return (uint16_t)(p[0] | ((uint16_t)p[1] << 8));
}

static uint32_t session_rd32(const unsigned char *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static void session_play_sound(const WarSession *session, unsigned int human_id,
                               unsigned int orc_id)
{
    unsigned int id;

    if (!session || !session->war) {
        return;
    }
    id = session->player_race ? orc_id : human_id;
    war_audio_play(session->war, session->war_size, id);
}

static int session_in_view(const WarSession *session, int tx, int ty)
{
    int tiles_x;
    int tiles_y;

    if (!session) {
        return 0;
    }
    tiles_x = (war_session_world_view_w(session) + 15) / 16;
    tiles_y = (war_session_world_view_h(session) + 15) / 16;
    return tx >= session->scroll_x - 1 &&
           tx <= session->scroll_x + tiles_x &&
           ty >= session->scroll_y - 1 &&
           ty <= session->scroll_y + tiles_y;
}

static unsigned int unit_attack_sfx(uint8_t type)
{
    static const unsigned int table[32] = {
        0x1ea, 0x1ea, 0x1ea, 0x1ea, 0x1df, 0x1df, 0x1ea, 0x1ea,
        0x1f0, 0x1f0, 0x1ef, 0x1ef, 0x1ef, 0x1ef, 0x1ef, 0x1ea,
        0x1ea, 0x1ea, 0x1ea, 0x1ed, 0x1ed, 0x1ed, 0x1ed, 0x1ef,
        0x1ef, 0x1ea, 0x1ea, 0x1ea, 0x1ed, 0x1ed, 0x1ed, 0x1ea
    };

    return type < 32 ? table[type] : 0x1ea;
}

static void drain_sim_sounds(WarSession *session)
{
    unsigned int played_sfx[8];
    int played_sfx_n = 0;
    int i;

    if (!session || !session->war) {
        if (session) {
            session->sim.sound_event_count = 0;
        }
        return;
    }
    for (i = 0; i < session->sim.sound_event_count; i++) {
        const WarSimSoundEvent *ev = &session->sim.sound_events[i];
        int orc = session->player_race ? 1 : 0;
        int in_sight = !session->fog.cells ||
                       war_fog_in_sight(&session->fog, ev->tx, ev->ty);
        int visible = session_in_view(session, ev->tx, ev->ty) && in_sight;
        unsigned int r = (unsigned int)(session->sim.tick + (uint32_t)i);
        unsigned int sfx_id = 0;

        switch (ev->kind) {
        case WAR_SND_ATTACK:
            if (visible) {
                sfx_id = unit_attack_sfx(ev->unit_type);
            }
            break;
        case WAR_SND_HIT:
            if (visible) {
                sfx_id = (ev->unit_type == 4 || ev->unit_type == 5)
                             ? 0x215u
                             : 0x1eeu;
            }
            break;
        case WAR_SND_UNIT_DIE:
            if (visible) {
                sfx_id = 0x1deu + (r % 5u);
            }
            break;
        case WAR_SND_BLDG_DESTROY:
            if (visible || ev->owner == session->fog_owner) {
                sfx_id = 0x1e3u + (r % 3u);
            }
            break;
        case WAR_SND_BLDG_PLACE:
            if (visible || ev->owner == session->fog_owner) {
                sfx_id = 0x217u;
            }
            break;
        case WAR_SND_CHOP:
            if (visible) {
                sfx_id = 0x1dcu;
            }
            break;
        case WAR_SND_SPELL_CAST:
            if (visible || ev->owner == session->fog_owner) {
                sfx_id =
                    (ev->unit_type == 0x14 || ev->unit_type == 0x15)
                        ? 0x21cu
                        : ((ev->unit_type == 0x16 || ev->unit_type == 0x17 ||
                            ev->unit_type == 0x18 || ev->unit_type == 0x19)
                               ? 0x216u
                               : 0x1efu);
            }
            break;
        case WAR_SND_WORK_COMPLETE:
            if (ev->owner == session->fog_owner) {
                war_audio_play_voice(session->war, session->war_size,
                                     orc ? 0x1f7u : 0x1f8u);
            }
            break;
        case WAR_SND_TRAIN_COMPLETE:
            if (ev->owner == session->fog_owner) {
                war_audio_play_voice(session->war, session->war_size,
                                     orc ? 0x1fdu : 0x1feu);
            }
            break;
        case WAR_SND_RESEARCH_COMPLETE:
            if (ev->owner == session->fog_owner) {
                war_audio_play_voice(session->war, session->war_size,
                                     orc ? 0x1f5u : 0x1f6u);
            }
            break;
        case WAR_SND_UNDER_ATTACK:
            if (ev->owner == session->fog_owner) {
                war_audio_play_voice(session->war, session->war_size,
                                     orc ? (0x1f9u + (r % 2u))
                                         : (0x1fbu + (r % 2u)));
            }
            break;
        default:
            break;
        }
        if (sfx_id != 0) {
            int dup = 0;
            int k;

            for (k = 0; k < played_sfx_n; k++) {
                if (played_sfx[k] == sfx_id) {
                    dup = 1;
                    break;
                }
            }
            if (!dup) {
                if (played_sfx_n < 8) {
                    played_sfx[played_sfx_n++] = sfx_id;
                }
                war_audio_play_sfx(session->war, session->war_size, sfx_id);
            }
        }
    }
    session->sim.sound_event_count = 0;
}

static void force_test_mission(WarSession *session)
{
    const char *force = getenv("WAR_NATIVE_TEST_MISSION");
    int i;

    if (!force || !*force) {
        return;
    }
    for (i = 0; i < session->sim.count; i++) {
        WarSimUnit *unit = &session->sim.units[i];

        if (strcmp(force, "victory") == 0 &&
            (unit->owner >= 1 && unit->owner <= 3)) {
            unit->active = 0;
        } else if (strcmp(force, "defeat") == 0 &&
                   unit->owner == 0) {
            unit->active = 0;
        }
    }
    if (strcmp(force, "victory") == 0) {
        session->mission.result = WAR_MISSION_VICTORY;
    } else if (strcmp(force, "defeat") == 0) {
        session->mission.result = WAR_MISSION_DEFEAT;
    } else {
        session->mission.result = war_mission_check(&session->mission,
                                                   &session->sim);
    }
    session_play_sound(session, 0x224, 0x225);
    fprintf(stderr, "mission result: %u forced=%s\n",
            session->mission.result, force);
}

static void load_session_sprite_index(WarSession *session,
                                      const unsigned char *war,
                                      size_t war_size, unsigned int index)
{
    unsigned int id;
    int j;

    if (!session || index >= WAR_SIDE_GRAPHICS_COUNT) {
        return;
    }
    id = session->side_graphics[index];
    if (id == 0 || session->sprite_count >= WAR_SESSION_MAX_SPRITES) {
        return;
    }
    for (j = 0; j < session->sprite_count; j++) {
        if (session->sprite_ids[j] == id) {
            return;
        }
    }
    if (war_grp_load(&session->sprites[session->sprite_count], war, war_size,
                     id)) {
        session->sprite_ids[session->sprite_count] = id;
        session->sprite_count++;
    }
}

unsigned int war_custom_resolve_scenario(const WarCustomConfig *config,
                                         uint32_t seed)
{
    unsigned int group;
    unsigned int index;

    if (!config) {
        return WAR_CUSTOM_BASE_SP;
    }
    group = config->map_group;
    index = config->map_index;
    if (group >= 3u) {
        uint32_t s = seed ? seed : 0x12345678u;

        switch (index) {
        case 0:
            group = (unsigned int)((s >> 16) & 1u);
            break;
        case 1:
            group = (unsigned int)((s >> 16) % 3u);
            break;
        case 2:
            group = 0u;
            break;
        case 3:
            group = 1u;
            break;
        case 4:
        default:
            group = 2u;
            break;
        }
        s = s * 1664525u + 1013904223u;
        index = (unsigned int)((s >> 16) % 7u);
    } else {
        if (index >= 7u) {
            index %= 7u;
        }
    }
    return WAR_CUSTOM_BASE_SP + group * 7u + index;
}

unsigned int war_lan_resolve_scenario(const WarLanConfig *config,
                                      uint32_t seed)
{
    WarCustomConfig tmp;
    unsigned int sp;
    int active_n = 0;
    int i;

    if (!config) {
        return WAR_CUSTOM_BASE_MP;
    }
    for (i = 0; i < 4; i++) {
        if (config->active[i]) {
            active_n++;
        }
    }
    memset(&tmp, 0, sizeof(tmp));
    tmp.map_group = config->map_group;
    tmp.map_index = config->map_index;
    if (active_n >= 4 && tmp.map_group >= 3u && tmp.map_index == 1u) {
        /* Dungeon MP maps have only 3 starts; pick Forest or Swamp for 4 slots */
        tmp.map_index = 0u;
    }
    sp = war_custom_resolve_scenario(&tmp, seed);
    return WAR_CUSTOM_BASE_MP + (sp - WAR_CUSTOM_BASE_SP);
}

static void apply_custom_starting_army(WarSession *session,
                                       const WarCustomConfig *config)
{
    static const uint8_t row_offsets[7] = {2, 0, 8, 6, 4, 12, 10};
    int anchor_idx = -1;
    int has_town_hall = 0;
    int anchor_tx = 32;
    int anchor_ty = 32;
    int spawned = 0;
    uint32_t disabled_mask = 0;
    int r;
    int i;

    if (!session || !config || !session->custom_game ||
        session->net_play_flag) {
        return;
    }
    for (i = 0; i < session->sim.count; i++) {
        const WarSimUnit *u = &session->sim.units[i];

        if (!u->active || u->owner != 0) {
            continue;
        }
        if (u->type == 0x28 || u->type == 0x29) {
            has_town_hall = 1;
            anchor_idx = i;
            break;
        }
    }
    if (!has_town_hall) {
        for (i = 0; i < session->sim.count; i++) {
            const WarSimUnit *u = &session->sim.units[i];

            if (u->active && u->owner == 0 && (u->type == 2 || u->type == 3)) {
                anchor_idx = i;
                break;
            }
        }
    }
    if (anchor_idx < 0) {
        for (i = 0; i < session->sim.count; i++) {
            const WarSimUnit *u = &session->sim.units[i];

            if (u->active && u->owner == 0) {
                anchor_idx = i;
                break;
            }
        }
    }
    if (anchor_idx >= 0) {
        anchor_tx = session->sim.units[anchor_idx].tx;
        anchor_ty = session->sim.units[anchor_idx].ty;
        if (has_town_hall) {
            anchor_tx += 1;
            anchor_ty += 2;
        }
    }
    for (r = 0; r < 7; r++) {
        uint8_t count = config->army[r];
        uint8_t unit_type = (uint8_t)(row_offsets[r] + session->player_race);

        if (count == 0) {
            disabled_mask |= (1u << row_offsets[r]);
            disabled_mask |= (1u << (row_offsets[r] + 1u));
        } else {
            int n = (int)count - 1;
            int k;

            for (k = 0; k < n; k++) {
                if (war_sim_place_custom_unit(&session->sim, anchor_tx,
                                              anchor_ty, unit_type, 0)) {
                    spawned++;
                }
            }
        }
    }
    session->sim.disabled_train_mask = disabled_mask;
    if (!has_town_hall && anchor_idx >= 0 && spawned > 0) {
        session->sim.units[anchor_idx].active = 0;
    }
    if (!has_town_hall) {
        for (i = 0; i < session->sim.count; i++) {
            const WarSimUnit *u = &session->sim.units[i];

            if (u->active && u->owner == 0) {
                war_session_center_on_tile(session, u->tx, u->ty);
                break;
            }
        }
    }
}

int war_session_init_custom(WarSession *session, const unsigned char *war,
                            size_t war_size, unsigned int scenario_id,
                            int custom_game, int net_play_flag,
                            const WarCustomConfig *config)
{
    size_t size = 0;
    unsigned char *data;
    uint32_t seed = 0x12345678u;
    const char *seed_text;
    uint8_t player_race;
    uint8_t enemy_race;
    int i;

    if (!session || !war) {
        return 0;
    }
    data = war_load_resource(war, war_size, scenario_id, &size);
    if (!data || size > SCENARIO_MAX_SIZE) {
        free(data);
        return 0;
    }
    memset(session, 0, sizeof(*session));
    session->war = war;
    session->war_size = war_size;
    session->data = data;
    session->size = size;
    session->id = scenario_id;
    session->custom_game = custom_game ? 1 : 0;
    session->net_play_flag = net_play_flag ? 1 : 0;
    session->own_campaign = session->net_play_flag ? 0 : 1;
    session->screen_mode = session->net_play_flag ? session->own_campaign : 1;
    session->fog_owner = 0;
    session->tick = 0;
    session->view_w = VIEW_TILES_X * 16 * VIEW_TILE_SCALE;
    session->view_h = VIEW_TILES_Y * 16 * VIEW_TILE_SCALE;
    session->zoom_percent = 100;
    if (config) {
        session->has_custom_config = 1;
        session->custom_config = *config;
        if (config->seed != 0) {
            seed = config->seed;
        }
    }
    seed_text = getenv("WAR_NATIVE_SEED");
    if (seed_text && *seed_text) {
        seed = (uint32_t)strtoul(seed_text, NULL, 0);
    }
    if (config && custom_game) {
        player_race = (uint8_t)(config->player_race & 1u);
        enemy_race = (uint8_t)(config->enemy_race & 1u);
    } else {
        player_race = (uint8_t)(size >= 0x85 ? (data[0x84] & 1u) : 0u);
        enemy_race = (uint8_t)(size >= 0x87 ? (data[0x86] & 1u) : 0u);
    }
    session->player_race = player_race;
    session->enemy_race = enemy_race;
    snprintf(session->player_names[0], sizeof(session->player_names[0]), "P1");
    snprintf(session->player_names[1], sizeof(session->player_names[1]), "P2");
    snprintf(session->player_names[2], sizeof(session->player_names[2]), "AI 1");
    snprintf(session->player_names[3], sizeof(session->player_names[3]), "AI 2");

    session->terrain_ready = war_terrain_load(&session->terrain, war, war_size,
                                              data, size);
    fprintf(stderr, "scenario terrain: %s\n",
            session->terrain_ready ? "loaded" : "failed");
    fprintf(stderr, "scenario units: %d\n",
            war_scenario_units_parse_ex(&session->units, data, size,
                                         session->custom_game, player_race,
                                         enemy_race, seed)
                ? session->units.count
                : 0);
    for (i = 0; i < session->units.count; i++) {
        const WarUnit *unit = &session->units.units[i];
        if (unit->owner == 0 && (unit->type == 0x28 || unit->type == 0x29)) {
            war_session_center_on_tile(session, (int)(unit->px / 16),
                                       (int)(unit->py / 16));
            break;
        }
    }
    if (i == session->units.count) {
        for (i = 0; i < session->units.count; i++) {
            const WarUnit *unit = &session->units.units[i];
            if (unit->owner == 0) {
                war_session_center_on_tile(session, (int)(unit->px / 16),
                                           (int)(unit->py / 16));
                break;
            }
        }
    }
    {
        war_sim_init(&session->sim, seed);
        if (!session->custom_game && !session->net_play_flag) {
            /* Campaign AI owners 1..3 are allied against player owner 0 (WAR.EXE 0x51883). */
            session->sim.team[0] = 0u;
            session->sim.team[1] = 1u;
            session->sim.team[2] = 1u;
            session->sim.team[3] = 1u;
            session->sim.team[4] = 4u;
        }
        war_sim_set_ai_enabled(&session->sim, !session->net_play_flag);
        if (config) {
            war_sim_set_difficulty(&session->sim, config->difficulty);
        }
        if (session->terrain_ready) {
            war_sim_bind_terrain(&session->sim, &session->terrain);
        }
        war_packet_init(&session->packets);
        fprintf(stderr, "sim units: %d sync=%u\n",
                war_sim_load_units(&session->sim, &session->units),
                war_sim_sync_id(&session->sim));
        apply_custom_starting_army(session, config);
        if (size >= 0x42) {
            uint16_t start_lumber = session_rd16(data + 0x3e);
            uint16_t start_gold = session_rd16(data + 0x40);
            int got_gold_p0 = 0;
            int got_gold_p1 = 0;

            session->sim.lumber[0] = start_lumber;
            if (session->net_play_flag || session->custom_game) {
                session->sim.lumber[1] = start_lumber;
            }
            for (i = 0; i < session->sim.count; i++) {
                WarSimUnit *u = &session->sim.units[i];

                if (!u->active) {
                    continue;
                }
                if (u->type == WAR_SIM_TOWN_HALL_TYPE ||
                    u->type == WAR_SIM_TOWN_HALL_TYPE_ALT ||
                    u->type == WAR_SIM_DEPOT_TYPE_A ||
                    u->type == WAR_SIM_DEPOT_TYPE_B) {
                    if (u->owner == 0 && !got_gold_p0) {
                        if (u->gold == 0) {
                            u->gold = start_gold;
                        }
                        got_gold_p0 = 1;
                    } else if (u->owner == 1 &&
                               (session->custom_game ||
                                session->net_play_flag) &&
                               !got_gold_p1) {
                        if (u->gold == 0) {
                            u->gold = start_gold;
                        }
                        got_gold_p1 = 1;
                    }
                }
            }
            if (!got_gold_p0) {
                session->sim.gold[0] = start_gold;
            }
            if ((session->net_play_flag || session->custom_game) &&
                !got_gold_p1) {
                session->sim.gold[1] = start_gold;
            }
            if (size >= 0x80 && !session->custom_game &&
                !session->net_play_flag) {
                uint8_t ai_owner;

                for (ai_owner = 1; ai_owner <= 3; ai_owner++) {
                    int has_unit = 0;
                    int placed_gold = 0;
                    uint32_t sc_lumber =
                        session_rd32(data + 0x5c + (size_t)ai_owner * 4u);
                    uint32_t sc_gold =
                        session_rd32(data + 0x70 + (size_t)ai_owner * 4u);

                    for (i = 0; i < session->sim.count; i++) {
                        const WarSimUnit *u = &session->sim.units[i];

                        if (u->active && u->owner == ai_owner) {
                            has_unit = 1;
                            break;
                        }
                    }
                    if (!has_unit) {
                        continue;
                    }
                    session->sim.lumber[ai_owner] = sc_lumber;
                    for (i = 0; i < session->sim.count; i++) {
                        WarSimUnit *u = &session->sim.units[i];

                        if (!u->active || u->owner != ai_owner) {
                            continue;
                        }
                        if (u->type == WAR_SIM_TOWN_HALL_TYPE ||
                            u->type == WAR_SIM_TOWN_HALL_TYPE_ALT ||
                            u->type == WAR_SIM_DEPOT_TYPE_A ||
                            u->type == WAR_SIM_DEPOT_TYPE_B) {
                            if (u->gold == 0) {
                                u->gold = sc_gold;
                            }
                            placed_gold = 1;
                            break;
                        }
                    }
                    if (!placed_gold) {
                        session->sim.gold[ai_owner] = sc_gold;
                    }
                }
            }
        }
    }
    if (size >= 0x98) {
        war_mission_init(&session->mission, session_rd16(data + 0x8e),
                         session_rd16(data + 0x92), session_rd16(data + 0x40));
    } else {
        war_mission_init(&session->mission, 0, 0, 0);
    }
    war_sim_set_mission_objectives(&session->sim, session->mission.objectives);
    fprintf(stderr, "mission objectives: %04x count=%u gold=%u\n",
            session->mission.objectives, session->mission.objective_count,
            session->mission.gold);
    war_score_init(&session->score, scenario_id);
    force_test_mission(session);
    fprintf(stderr, "fog map: %s\n",
            war_fog_init(&session->fog, war, war_size, data, size) ? "loaded" : "failed");
    war_fog_rebuild(&session->fog, &session->sim, session->fog_owner,
                    session->sim.lan_mode
                        ? 1
                        : (session->sim.coop_mode ? 0 : session->net_play_flag));
    if (config) {
        war_session_prepare_ai_economy(session);
    }
    fprintf(stderr, "hud panels: %s\n",
            war_hud_init_race(&session->hud, war, war_size, data, size,
                              player_race)
                ? "loaded"
                : "failed");
    session->palette = war_scenario_palette_load_race(war, war_size, data, size,
                                                      player_race);
    war_grp_load(&session->command_icons, war, war_size, 0x16b);
    war_grp_load(&session->portrait_frames, war, war_size,
                 0x169u + session->player_race);
    war_grp_load(&session->arrow_sprite, war, war_size, 0x15f);
    war_grp_load(&session->magic_sprite, war, war_size, 0x167);
    war_bitmap_load(&session->button_normal, war, war_size, 0x16e);
    war_bitmap_load(&session->button_pressed, war, war_size, 0x16f);
    war_build_side_graphics(session->side_graphics,
                            (unsigned int)player_race,
                            (unsigned int)enemy_race);
    if (getenv("WAR_NATIVE_DEBUG_GAMEPLAY")) {
        fprintf(stderr, "side graphics races: player=%u enemy=%u custom=%d\n",
                (unsigned int)player_race, (unsigned int)enemy_race,
                session->custom_game);
    }
    for (unsigned int idx = 0; idx < WAR_SIDE_GRAPHICS_COUNT; idx++) {
        load_session_sprite_index(session, war, war_size, idx);
    }
    fprintf(stderr, "sprites: palette=%s groups=%d\n",
            session->palette ? "loaded" : "failed", session->sprite_count);
    war_audio_play_music(war, war_size, 0x11u + (scenario_id % 6u), 1);
    return 1;
}

int war_session_prepare_ai_economy(WarSession *session)
{
    int placed;

    if (!session) {
        return 0;
    }
    if (!session->custom_game && !session->net_play_flag &&
        !session->sim.lan_mode && session->data && session->size >= 0x42) {
        uint32_t start_lumber = (uint32_t)session_rd16(session->data + 0x3e);
        uint32_t start_gold = (uint32_t)session_rd16(session->data + 0x40);
        uint8_t ai_owner;

        for (ai_owner = 1; ai_owner <= 3; ai_owner++) {
            int has_base = 0;
            int depot_idx = -1;
            int i;

            if ((session->sim.ai_player_mask & (uint8_t)(1u << ai_owner)) == 0 ||
                war_sim_ai_difficulty(&session->sim, ai_owner) ==
                    WAR_AI_CLASSIC) {
                continue;
            }
            for (i = 0; i < session->sim.count; i++) {
                const WarSimUnit *u = &session->sim.units[i];

                if (!u->active || u->owner != ai_owner) {
                    continue;
                }
                if (u->type >= 0x22u && u->type <= 0x31u) {
                    has_base = 1;
                }
                if (depot_idx < 0 &&
                    (u->type == WAR_SIM_TOWN_HALL_TYPE ||
                     u->type == WAR_SIM_TOWN_HALL_TYPE_ALT ||
                     u->type == WAR_SIM_DEPOT_TYPE_A ||
                     u->type == WAR_SIM_DEPOT_TYPE_B)) {
                    depot_idx = i;
                }
            }
            if (!has_base) {
                continue;
            }
            if (war_sim_player_gold(&session->sim, ai_owner) < 400u &&
                start_gold >= 400u) {
                int has_worker = 0;

                for (i = 0; i < session->sim.count; i++) {
                    const WarSimUnit *u = &session->sim.units[i];

                    if (u->active && u->owner == ai_owner &&
                        (u->type == 2 || u->type == 3)) {
                        has_worker = 1;
                        break;
                    }
                }
                if (!has_worker) {
                    if (depot_idx >= 0) {
                        session->sim.units[depot_idx].gold = start_gold;
                    } else {
                        session->sim.gold[ai_owner] = start_gold;
                    }
                }
            }
            if (session->sim.lumber[ai_owner] > start_lumber) {
                session->sim.lumber[ai_owner] = start_lumber;
            }
            if (war_sim_player_gold(&session->sim, ai_owner) > start_gold) {
                for (i = 0; i < session->sim.count; i++) {
                    WarSimUnit *u = &session->sim.units[i];

                    if (u->active && u->owner == ai_owner &&
                        (u->type == WAR_SIM_TOWN_HALL_TYPE ||
                         u->type == WAR_SIM_TOWN_HALL_TYPE_ALT ||
                         u->type == WAR_SIM_DEPOT_TYPE_A ||
                         u->type == WAR_SIM_DEPOT_TYPE_B)) {
                        u->gold = 0;
                    }
                }
                session->sim.gold[ai_owner] = 0;
                if (depot_idx >= 0) {
                    session->sim.units[depot_idx].gold = start_gold;
                } else {
                    session->sim.gold[ai_owner] = start_gold;
                }
            }
        }
    }
    placed = war_ai_prepare_economy(&session->sim);
    if (placed > 0 && session->fog.cells) {
        war_fog_rebuild(&session->fog, &session->sim, session->fog_owner,
                        session->sim.lan_mode
                            ? 1
                            : (session->sim.coop_mode ? 0
                                                      : session->net_play_flag));
    }
    return placed;
}

int war_session_init(WarSession *session, const unsigned char *war,
                     size_t war_size, unsigned int scenario_id,
                     int custom_game, int net_play_flag)
{
    return war_session_init_custom(session, war, war_size, scenario_id,
                                   custom_game, net_play_flag, NULL);
}

int war_session_init_coop(WarSession *session, const unsigned char *war,
                          size_t war_size, unsigned int scenario_id,
                          uint8_t local_seat, uint32_t seed,
                          uint8_t difficulty, int networked)
{
    if (!war_session_init_custom(session, war, war_size, scenario_id,
                                 0, 0, NULL)) {
        return 0;
    }
    session->sim.coop_mode = 1;
    session->sim.local_seat = local_seat & 3u;
    for (int i = 0; i < session->sim.count; i++) {
        WarSimUnit *u = &session->sim.units[i];

        if (u->active && u->type == WAR_SIM_GOLD_MINE_TYPE) {
            uint32_t g = u->gold * 2u;

            if (g < 10000u) {
                g = 10000u;
            }
            g -= g % 100u;
            u->gold = g;
        }
    }
    if (seed != 0) {
        session->sim.rng_state = seed;
    }
    war_sim_set_difficulty(&session->sim, difficulty);
    war_session_prepare_ai_economy(session);
    if (networked) {
        war_packet_enable_lockstep(&session->packets, session->sim.local_seat);
    }
    session->packets.current_tick = session->sim.tick;
    return 1;
}

static void apply_lan_starting_army_owner(WarSession *session, uint8_t owner,
                                          uint8_t race, const uint8_t army[7])
{
    static const uint8_t row_offsets[7] = {2, 0, 8, 6, 4, 12, 10};
    int anchor_idx = -1;
    int has_town_hall = 0;
    int anchor_tx = 32;
    int anchor_ty = 32;
    int spawned = 0;
    int r;
    int i;

    for (i = 0; i < session->sim.count; i++) {
        const WarSimUnit *u = &session->sim.units[i];

        if (!u->active || u->owner != owner) {
            continue;
        }
        if (u->type == 0x28 || u->type == 0x29) {
            has_town_hall = 1;
            anchor_idx = i;
            break;
        }
    }
    if (!has_town_hall) {
        for (i = 0; i < session->sim.count; i++) {
            const WarSimUnit *u = &session->sim.units[i];

            if (u->active && u->owner == owner &&
                (u->type == 2 || u->type == 3)) {
                anchor_idx = i;
                break;
            }
        }
    }
    if (anchor_idx < 0) {
        return;
    }
    anchor_tx = session->sim.units[anchor_idx].tx;
    anchor_ty = session->sim.units[anchor_idx].ty;
    if (has_town_hall) {
        anchor_tx += 1;
        anchor_ty += 2;
    }
    for (r = 0; r < 7; r++) {
        uint8_t count = army[r];
        uint8_t unit_type = (uint8_t)(row_offsets[r] + (race & 1u));

        if (count > 1u) {
            int n = (int)count - 1;
            int k;

            for (k = 0; k < n; k++) {
                if (war_sim_place_custom_unit(&session->sim, anchor_tx,
                                              anchor_ty, unit_type, owner)) {
                    spawned++;
                }
            }
        }
    }
    if (!has_town_hall && spawned > 0) {
        session->sim.units[anchor_idx].active = 0;
    }
}

int war_session_init_lan(WarSession *session, const unsigned char *war,
                         size_t war_size, unsigned int scenario_id,
                         uint8_t local_seat, const WarLanConfig *config,
                         int networked)
{
    size_t size = 0;
    unsigned char *data;
    uint32_t seed = 0x12345678u;
    const char *seed_text;
    uint8_t player_race;
    uint8_t enemy_race;
    uint8_t ai_mask = 0;
    uint32_t disabled_mask = 0;
    static const uint8_t row_offsets[7] = {2, 0, 8, 6, 4, 12, 10};
    int mixed_races = 0;
    int i;
    int slot;

    if (!session || !war || !config) {
        return 0;
    }
    local_seat &= 3u;
    data = war_load_resource(war, war_size, scenario_id, &size);
    if (!data || size > SCENARIO_MAX_SIZE) {
        free(data);
        return 0;
    }
    memset(session, 0, sizeof(*session));
    session->war = war;
    session->war_size = war_size;
    session->data = data;
    session->size = size;
    session->id = scenario_id;
    session->custom_game = 1;
    session->net_play_flag = 0;
    session->own_campaign = 1;
    session->screen_mode = 1;
    session->fog_owner = local_seat;
    session->tick = 0;
    session->view_w = VIEW_TILES_X * 16 * VIEW_TILE_SCALE;
    session->view_h = VIEW_TILES_Y * 16 * VIEW_TILE_SCALE;
    session->zoom_percent = 100;
    if (config->seed != 0) {
        seed = config->seed;
    }
    seed_text = getenv("WAR_NATIVE_SEED");
    if (seed_text && *seed_text) {
        seed = (uint32_t)strtoul(seed_text, NULL, 0);
    }
    player_race = (uint8_t)(config->race[local_seat] & 1u);
    for (slot = 0; slot < 4; slot++) {
        if (config->active[slot] && (config->race[slot] & 1u) != player_race) {
            mixed_races = 1;
            break;
        }
    }
    enemy_race = mixed_races ? (uint8_t)(player_race ^ 1u) : player_race;
    session->player_race = player_race;
    session->enemy_race = enemy_race;
    snprintf(session->player_names[0], sizeof(session->player_names[0]), "P1");
    snprintf(session->player_names[1], sizeof(session->player_names[1]), "P2");
    snprintf(session->player_names[2], sizeof(session->player_names[2]), "AI 1");
    snprintf(session->player_names[3], sizeof(session->player_names[3]), "AI 2");

    session->terrain_ready = war_terrain_load(&session->terrain, war, war_size,
                                              data, size);
    fprintf(stderr, "scenario terrain: %s\n",
            session->terrain_ready ? "loaded" : "failed");
    fprintf(stderr, "scenario units: %d\n",
            war_scenario_units_parse_lan(&session->units, data, size,
                                         config->active, config->race, seed)
                ? session->units.count
                : 0);

    war_sim_init(&session->sim, seed);
    session->sim.lan_mode = 1;
    session->sim.local_seat = local_seat;
    for (slot = 0; slot < 4; slot++) {
        session->lan_races[slot] = config->race[slot] & 1u;
        session->lan_active[slot] = config->active[slot] ? 1u : 0u;
        session->sim.team[slot] = config->team[slot];
        if (config->active[slot] && config->is_ai[slot]) {
            ai_mask |= (uint8_t)(1u << slot);
        }
    }
    session->sim.ai_player_mask = ai_mask;
    war_sim_set_ai_enabled(&session->sim, ai_mask != 0);
    war_sim_set_difficulty(&session->sim, config->difficulty);
    for (slot = 0; slot < 4; slot++) {
        war_sim_set_owner_difficulty(&session->sim, (uint8_t)slot,
                                     config->slot_diff[slot]);
    }
    if (session->terrain_ready) {
        war_sim_bind_terrain(&session->sim, &session->terrain);
    }
    war_packet_init(&session->packets);
    if (networked) {
        war_packet_enable_lockstep(&session->packets, local_seat);
    }
    fprintf(stderr, "sim units: %d sync=%u\n",
            war_sim_load_units(&session->sim, &session->units),
            war_sim_sync_id(&session->sim));

    for (slot = 0; slot < 4; slot++) {
        if (config->active[slot]) {
            apply_lan_starting_army_owner(session, (uint8_t)slot,
                                          config->race[slot], config->army);
        }
    }
    for (int r = 0; r < 7; r++) {
        if (config->army[r] == 0) {
            disabled_mask |= (1u << row_offsets[r]);
            disabled_mask |= (1u << (row_offsets[r] + 1u));
        }
    }
    session->sim.disabled_train_mask = disabled_mask;

    if (size >= 0x42) {
        uint16_t start_lumber = session_rd16(data + 0x3e);
        uint16_t start_gold = session_rd16(data + 0x40);
        int got_gold[4] = {0, 0, 0, 0};

        for (slot = 0; slot < 4; slot++) {
            if (config->active[slot]) {
                session->sim.lumber[slot] = start_lumber;
            }
        }
        for (i = 0; i < session->sim.count; i++) {
            WarSimUnit *u = &session->sim.units[i];

            if (!u->active || u->owner >= 4 || got_gold[u->owner]) {
                continue;
            }
            if (u->type == WAR_SIM_TOWN_HALL_TYPE ||
                u->type == WAR_SIM_TOWN_HALL_TYPE_ALT ||
                u->type == WAR_SIM_DEPOT_TYPE_A ||
                u->type == WAR_SIM_DEPOT_TYPE_B) {
                if (u->gold == 0) {
                    u->gold = start_gold;
                }
                got_gold[u->owner] = 1;
            }
        }
        for (slot = 0; slot < 4; slot++) {
            if (config->active[slot] && !got_gold[slot]) {
                session->sim.gold[slot] = start_gold;
            }
        }
    }
    for (i = 0; i < session->sim.count; i++) {
        const WarSimUnit *u = &session->sim.units[i];

        if (u->active && u->owner == local_seat &&
            (u->type == 0x28 || u->type == 0x29)) {
            war_session_center_on_tile(session, u->tx, u->ty);
            break;
        }
    }
    if (i == session->sim.count) {
        for (i = 0; i < session->sim.count; i++) {
            const WarSimUnit *u = &session->sim.units[i];

            if (u->active && u->owner == local_seat) {
                war_session_center_on_tile(session, u->tx, u->ty);
                break;
            }
        }
    }

    if (size >= 0x98) {
        war_mission_init(&session->mission, session_rd16(data + 0x8e),
                         session_rd16(data + 0x92), session_rd16(data + 0x40));
    } else {
        war_mission_init(&session->mission, 0, 0, 0);
    }
    session->mission.local_owner = local_seat;
    war_sim_set_mission_objectives(&session->sim, session->mission.objectives);
    war_score_init(&session->score, scenario_id);
    force_test_mission(session);
    war_fog_init(&session->fog, war, war_size, data, size);
    war_fog_rebuild(&session->fog, &session->sim, session->fog_owner, 1);
    war_session_prepare_ai_economy(session);
    war_hud_init_race(&session->hud, war, war_size, data, size, player_race);
    session->palette = war_scenario_palette_load_race(war, war_size, data, size,
                                                      player_race);
    war_grp_load(&session->command_icons, war, war_size, 0x16b);
    war_grp_load(&session->portrait_frames, war, war_size,
                 0x169u + session->player_race);
    war_grp_load(&session->arrow_sprite, war, war_size, 0x15f);
    war_grp_load(&session->magic_sprite, war, war_size, 0x167);
    war_bitmap_load(&session->button_normal, war, war_size, 0x16e);
    war_bitmap_load(&session->button_pressed, war, war_size, 0x16f);
    war_build_side_graphics(session->side_graphics,
                            (unsigned int)player_race,
                            (unsigned int)enemy_race);
    for (unsigned int idx = 0; idx < WAR_SIDE_GRAPHICS_COUNT; idx++) {
        load_session_sprite_index(session, war, war_size, idx);
    }
    session->packets.current_tick = session->sim.tick;
    war_audio_play_music(war, war_size, 0x11u + (scenario_id % 6u), 1);
    return 1;
}

void war_session_apply_races(WarSession *session, uint8_t player_race,
                             uint8_t enemy_race)
{
    int i;

    if (!session || !session->war || !session->data) {
        return;
    }
    player_race &= 1u;
    enemy_race &= 1u;
    if (session->player_race == player_race &&
        session->enemy_race == enemy_race) {
        return;
    }
    session->player_race = player_race;
    session->enemy_race = enemy_race;
    snprintf(session->player_names[0], sizeof(session->player_names[0]), "P1");
    snprintf(session->player_names[1], sizeof(session->player_names[1]), "P2");
    snprintf(session->player_names[2], sizeof(session->player_names[2]), "AI 1");
    snprintf(session->player_names[3], sizeof(session->player_names[3]), "AI 2");
    free(session->palette);
    session->palette = war_scenario_palette_load_race(
        session->war, session->war_size, session->data, session->size,
        player_race);
    war_hud_free(&session->hud);
    war_hud_init_race(&session->hud, session->war, session->war_size,
                      session->data, session->size, player_race);
    war_grp_free(&session->portrait_frames);
    war_grp_load(&session->portrait_frames, session->war, session->war_size,
                 0x169u + player_race);
    for (i = 0; i < session->sprite_count; i++) {
        war_grp_free(&session->sprites[i]);
    }
    session->sprite_count = 0;
    memset(session->sprite_ids, 0, sizeof(session->sprite_ids));
    war_build_side_graphics(session->side_graphics,
                            (unsigned int)player_race,
                            (unsigned int)enemy_race);
    for (unsigned int idx = 0; idx < WAR_SIDE_GRAPHICS_COUNT; idx++) {
        load_session_sprite_index(session, session->war, session->war_size,
                                  idx);
    }
}

void war_session_shutdown(WarSession *session)
{
    if (!session) {
        return;
    }
    war_audio_stop_voices();
    for (int i = 0; i < session->sprite_count; i++) {
        war_grp_free(&session->sprites[i]);
    }
    free(session->palette);
    war_grp_free(&session->command_icons);
    war_grp_free(&session->portrait_frames);
    war_grp_free(&session->arrow_sprite);
    war_grp_free(&session->magic_sprite);
    war_bitmap_free(&session->button_normal);
    war_bitmap_free(&session->button_pressed);
    war_hud_free(&session->hud);
    war_fog_free(&session->fog);
    war_terrain_free(&session->terrain);
    free(session->data);
    memset(session, 0, sizeof(*session));
}

int war_session_view_w(const WarSession *session)
{
    if (session && session->view_w > 0) {
        return session->view_w;
    }
    return VIEW_TILES_X * 16 * VIEW_TILE_SCALE;
}

int war_session_view_h(const WarSession *session)
{
    if (session && session->view_h > 0) {
        return session->view_h;
    }
    return VIEW_TILES_Y * 16 * VIEW_TILE_SCALE;
}

int war_session_zoom_percent(const WarSession *session)
{
    if (session && session->zoom_percent >= 100 &&
        session->zoom_percent <= 200) {
        return session->zoom_percent;
    }
    return 100;
}

int war_session_world_view_w(const WarSession *session)
{
    int vw = war_session_view_w(session);
    int z = war_session_zoom_percent(session);
    int ww = vw * z / 200;

    if (ww > 64 * 16) {
        ww = 64 * 16;
    }
    return ww;
}

int war_session_world_view_h(const WarSession *session)
{
    int vh = war_session_view_h(session);
    int z = war_session_zoom_percent(session);
    int wh = vh * z / 200;

    if (wh > 64 * 16) {
        wh = 64 * 16;
    }
    return wh;
}

void war_session_screen_to_world_px(const WarSession *session, int sx, int sy,
                                    int *wx, int *wy)
{
    int z = war_session_zoom_percent(session);
    int vpx = war_session_view_px_x(session);
    int vpy = war_session_view_px_y(session);

    if (wx) {
        *wx = vpx + (sx - VIEW_ORIGIN_X) * z / 200;
    }
    if (wy) {
        *wy = vpy + (sy - VIEW_ORIGIN_Y) * z / 200;
    }
}

void war_session_set_zoom(WarSession *session, int zoom_percent)
{
    if (!session) {
        return;
    }
    if (zoom_percent < 100) {
        zoom_percent = 100;
    } else if (zoom_percent > 200) {
        zoom_percent = 200;
    }
    session->zoom_percent = zoom_percent;
    war_session_scroll_px(session, 0, 0);
}

void war_session_zoom_at(WarSession *session, int delta_steps, int screen_x,
                         int screen_y)
{
    int old_zoom;
    int new_zoom;
    int vw;
    int vh;
    int anchor_wx;
    int anchor_wy;
    int off_x;
    int off_y;
    int old_vpx;
    int old_vpy;
    int new_vpx;
    int new_vpy;

    if (!session || delta_steps == 0) {
        return;
    }
    old_zoom = war_session_zoom_percent(session);
    new_zoom = old_zoom + delta_steps * 25;
    if (new_zoom < 100) {
        new_zoom = 100;
    } else if (new_zoom > 200) {
        new_zoom = 200;
    }
    if (new_zoom == old_zoom) {
        return;
    }
    vw = war_session_view_w(session);
    vh = war_session_view_h(session);
    old_vpx = war_session_view_px_x(session);
    old_vpy = war_session_view_px_y(session);
    if (screen_x >= VIEW_ORIGIN_X && screen_x < VIEW_ORIGIN_X + vw &&
        screen_y >= VIEW_ORIGIN_Y && screen_y < VIEW_ORIGIN_Y + vh) {
        off_x = screen_x - VIEW_ORIGIN_X;
        off_y = screen_y - VIEW_ORIGIN_Y;
    } else {
        off_x = vw / 2;
        off_y = vh / 2;
    }
    anchor_wx = old_vpx + off_x * old_zoom / 200;
    anchor_wy = old_vpy + off_y * old_zoom / 200;
    session->zoom_percent = new_zoom;
    new_vpx = anchor_wx - off_x * new_zoom / 200;
    new_vpy = anchor_wy - off_y * new_zoom / 200;
    war_session_scroll_px(session, new_vpx - old_vpx, new_vpy - old_vpy);
}

void war_session_set_view_size(WarSession *session, int view_w, int view_h)
{
    if (!session) {
        return;
    }
    if (view_w < VIEW_TILES_X * 16 * VIEW_TILE_SCALE) {
        view_w = VIEW_TILES_X * 16 * VIEW_TILE_SCALE;
    } else if (view_w > 64 * 16 * VIEW_TILE_SCALE) {
        view_w = 64 * 16 * VIEW_TILE_SCALE;
    }
    if (view_h < VIEW_TILES_Y * 16 * VIEW_TILE_SCALE) {
        view_h = VIEW_TILES_Y * 16 * VIEW_TILE_SCALE;
    } else if (view_h > 64 * 16 * VIEW_TILE_SCALE) {
        view_h = 64 * 16 * VIEW_TILE_SCALE;
    }
    session->view_w = view_w;
    session->view_h = view_h;
    war_session_scroll_px(session, 0, 0);
}

int war_session_view_px_x(const WarSession *session)
{
    if (!session) {
        return 0;
    }
    return (session->scroll_px / 16 == session->scroll_x) ? session->scroll_px
                                                          : session->scroll_x * 16;
}

int war_session_view_px_y(const WarSession *session)
{
    if (!session) {
        return 0;
    }
    return (session->scroll_py / 16 == session->scroll_y) ? session->scroll_py
                                                          : session->scroll_y * 16;
}

void war_session_scroll_px(WarSession *session, int dpx, int dpy)
{
    int world_w;
    int world_h;
    int max_px;
    int max_py;
    int px;
    int py;

    if (!session) {
        return;
    }
    world_w = war_session_world_view_w(session);
    world_h = war_session_world_view_h(session);
    max_px = 64 * 16 - world_w;
    max_py = 64 * 16 - world_h;
    if (max_px < 0) {
        max_px = 0;
    }
    if (max_py < 0) {
        max_py = 0;
    }
    px = war_session_view_px_x(session) + dpx;
    py = war_session_view_px_y(session) + dpy;
    if (px < 0) {
        px = 0;
    } else if (px > max_px) {
        px = max_px;
    }
    if (py < 0) {
        py = 0;
    } else if (py > max_py) {
        py = max_py;
    }
    session->scroll_px = px;
    session->scroll_py = py;
    session->scroll_x = px / 16;
    session->scroll_y = py / 16;
}

void war_session_scroll(WarSession *session, int dx, int dy)
{
    int world_w;
    int world_h;
    int max_tx;
    int max_ty;
    int sx;
    int sy;

    if (!session) {
        return;
    }
    world_w = war_session_world_view_w(session);
    world_h = war_session_world_view_h(session);
    max_tx = (64 * 16 - world_w) / 16;
    max_ty = (64 * 16 - world_h) / 16;
    if (max_tx < 0) {
        max_tx = 0;
    }
    if (max_ty < 0) {
        max_ty = 0;
    }
    sx = session->scroll_x + dx;
    sy = session->scroll_y + dy;
    if (sx < 0) {
        sx = 0;
    } else if (sx > max_tx) {
        sx = max_tx;
    }
    if (sy < 0) {
        sy = 0;
    } else if (sy > max_ty) {
        sy = max_ty;
    }
    session->scroll_x = sx;
    session->scroll_y = sy;
    session->scroll_px = sx * 16;
    session->scroll_py = sy * 16;
}

void war_session_center_on_tile(WarSession *session, int tile_x, int tile_y)
{
    int tiles_x;
    int tiles_y;

    if (!session) {
        return;
    }
    tiles_x = war_session_world_view_w(session) / 16;
    tiles_y = war_session_world_view_h(session) / 16;
    war_session_scroll(session, tile_x - tiles_x / 2 - session->scroll_x,
                       tile_y - tiles_y / 2 - session->scroll_y);
}

void war_session_frame(WarSession *session)
{
    if (!session) {
        return;
    }
    session->tick++;
    session->packets.current_tick = session->sim.tick;
    war_score_tick(&session->score);
    war_packet_tick(&session->packets, &session->sim, session->net_play_flag);
    {
        uint8_t was_active[WAR_SIM_MAX_UNITS];
        uint8_t victim_owner[WAR_SIM_MAX_UNITS];
        uint8_t victim_type[WAR_SIM_MAX_UNITS];
        uint8_t killer_owner[WAR_SIM_MAX_UNITS];
        int i;

        for (i = 0; i < session->sim.count; i++) {
            const WarSimUnit *unit = &session->sim.units[i];

            was_active[i] = unit->active;
            victim_owner[i] = unit->owner;
            victim_type[i] = unit->type;
            killer_owner[i] = unit->last_attacker;
        }
        war_sim_tick(&session->sim);
        session->packets.current_tick = session->sim.tick;
        drain_sim_sounds(session);
        for (i = 0; i < session->sim.count; i++) {
            const WarSimUnit *unit = &session->sim.units[i];

            if (was_active[i] && !unit->active) {
                int killer = killer_owner[i] <= 3 ? killer_owner[i] : victim_owner[i];
                int mine = 0;
                int total = 0;
                int j;

                for (j = 0; j < session->sim.count; j++) {
                    const WarSimUnit *other = &session->sim.units[j];

                    if (other->active && other->type < 32) {
                        total++;
                        if (other->owner == killer) {
                            mine++;
                        }
                    }
                }
                war_score_on_kill(&session->score, killer, victim_owner[i],
                                  victim_type[i], mine, total);
            }
        }
    }
    session->hud.gold = (int)war_sim_player_gold(&session->sim,
                                                 session->fog_owner);
    session->hud.lumber = (int)war_sim_player_lumber(&session->sim,
                                                     session->fog_owner);
    {
        uint8_t previous = session->mission.result;

        if (war_mission_tick(&session->mission, &session->sim) &&
            session->mission.result != previous) {
            fprintf(stderr, "mission result: %u tick=%u\n",
                    session->mission.result, session->tick);
            session_play_sound(session,
                               session->mission.result == WAR_MISSION_VICTORY
                                   ? 0x224 : 0x225,
                               session->mission.result == WAR_MISSION_VICTORY
                                   ? 0x226 : 0x227);
            if (session->war) {
                unsigned int m_id =
                    session->mission.result == WAR_MISSION_VICTORY
                        ? (session->player_race ? 0x1au : 0x19u)
                        : (session->player_race ? 0x18u : 0x17u);

                war_audio_play_music(session->war, session->war_size, m_id, 0);
            }
        }
        if (session->sim.debug_win_flag) {
            session->sim.debug_win_flag = 0;
            session->mission.result = WAR_MISSION_VICTORY;
        }
    }
    war_fog_rebuild(&session->fog, &session->sim, session->fog_owner,
                    session->sim.lan_mode
                        ? 1
                        : (session->sim.coop_mode ? 0 : session->net_play_flag));
    if (getenv("WAR_NATIVE_DEBUG_GAMEPLAY")) {
        int visible = 0;
        int explored = 0;

        for (int i = 0; i < WAR_FOG_MAP_SIZE; i++) {
            if (session->fog.visible[i]) {
                visible++;
            }
            if ((session->fog.map[i] & 0x1fu) == 0) {
                explored++;
            }
        }
        fprintf(stderr, "fog owner=%u visible=%d explored=%d tick=%u\n",
                (unsigned int)session->fog_owner, visible, explored, session->tick);
    }
}

static int find_unit_at_tile(const WarSession *session, int tile_x, int tile_y)
{
    int i;

    for (i = session->sim.count - 1; i >= 0; i--) {
        const WarSimUnit *unit = &session->sim.units[i];
        if (unit->active && unit->tx == tile_x && unit->ty == tile_y) {
            return i;
        }
    }
    return -1;
}

void war_session_order_tile(WarSession *session, int tile_x, int tile_y,
                            uint16_t target_ref, uint8_t forced_order)
{
    uint8_t order;
    int all_buildings;
    int i;

    if (!session || session->sim.selected_count <= 0) {
        return;
    }
    if (tile_x < 0 || tile_y < 0 ||
        ((forced_order & (uint8_t)~WAR_ORDER_QUEUE_FLAG) !=
             WAR_ORDER_BUILD_LINE &&
         (tile_x >= 64 || tile_y >= 64))) {
        return;
    }
    all_buildings = 1;
    if (target_ref == 0 &&
        (forced_order & (uint8_t)~WAR_ORDER_QUEUE_FLAG) != WAR_ORDER_RALLY &&
        (forced_order & (uint8_t)~WAR_ORDER_QUEUE_FLAG) != WAR_ORDER_DEMOLISH) {
        for (i = 0; i < session->sim.selected_count; i++) {
            const WarSimUnit *unit =
                &session->sim.units[session->sim.selected[i]];

            if (!war_sim_is_building(unit)) {
                all_buildings = 0;
                break;
            }
        }
        if (all_buildings) {
            fprintf(stderr, "order ignored: selected buildings cannot move\n");
            return;
        }
    }
    order = forced_order ? forced_order
                         : (target_ref ? WAR_ORDER_ATTACK : WAR_ORDER_MOVE);
    if (!war_packet_enqueue_order(&session->packets, (int16_t)tile_x,
                                  (int16_t)tile_y, target_ref, order)) {
        return;
    }
    if (session->sim.selected_count > 0 &&
        war_sim_is_building(&session->sim.units[session->sim.selected[0]])) {
        session_play_sound(session, 0x1e7u, 0x1e7u);
    } else {
        unsigned int r = (unsigned int)session->tick;

        session_play_sound(session, 0x203u + (r % 2u), 0x1ffu + (r % 4u));
    }
    fprintf(stderr, "order packet: order=%d tile=%d,%d target=%u selected=%d\n",
            (int)order, tile_x, tile_y, target_ref,
            session->sim.selected_count);
}

void war_session_order_click(WarSession *session, int x, int y,
                             uint16_t target_ref, uint8_t forced_order)
{
    int wx;
    int wy;
    int tile_x;
    int tile_y;

    if (!session) {
        return;
    }
    if (x < VIEW_ORIGIN_X ||
        x >= VIEW_ORIGIN_X + war_session_view_w(session) ||
        y < VIEW_ORIGIN_Y ||
        y >= VIEW_ORIGIN_Y + war_session_view_h(session)) {
        return;
    }
    war_session_screen_to_world_px(session, x, y, &wx, &wy);
    tile_x = wx / 16;
    tile_y = wy / 16;
    war_session_order_tile(session, tile_x, tile_y, target_ref, forced_order);
}

void war_session_click(WarSession *session, int x, int y, int right_button)
{
    int tile_x;
    int tile_y;
    int wx;
    int wy;
    int index;

    if (!session) {
        return;
    }
    if (war_hud_minimap_tile(x, y, &tile_x, &tile_y)) {
        if (right_button && session->sim.selected_count > 0) {
            war_packet_enqueue_order(&session->packets, (int16_t)tile_x,
                                     (int16_t)tile_y, 0, WAR_ORDER_MOVE);
            fprintf(stderr, "minimap order: move=%d,%d\n", tile_x, tile_y);
            return;
        }
        war_session_scroll(session, tile_x - 7, tile_y - 5);
        return;
    }
    war_session_screen_to_world_px(session, x, y, &wx, &wy);
    tile_x = wx / 16;
    tile_y = wy / 16;
    if (tile_x < 0 || tile_x >= 64 || tile_y < 0 || tile_y >= 64) {
        return;
    }
    index = find_unit_at_tile(session, tile_x, tile_y);
    if (!right_button && index >= 0) {
        uint16_t selection[1];
        selection[0] = (uint16_t)index;
        war_packet_enqueue_selection(&session->packets, selection, 1);
        session_play_sound(session, 0x20a, 0x205);
        fprintf(stderr, "selection packet: unit=%d\n", index);
        return;
    }
    if (right_button && session->sim.selected_count > 0) {
        uint16_t target_ref = 0;

        if (index >= 0 &&
            session->sim.units[index].owner !=
            session->sim.units[session->sim.selected[0]].owner) {
            target_ref = (uint16_t)(index + 1);
        }
        war_session_order_click(session, x, y, target_ref, 0);
    }
}

void war_session_render_world(SDL_Renderer *renderer, const WarSession *session)
{
    SDL_Rect view;
    int vw;
    int vh;

    SDL_SetRenderDrawColor(renderer, 16, 24, 16, 255);
    SDL_RenderClear(renderer);
    if (!session || !session->terrain_ready) {
        return;
    }
    vw = war_session_view_w(session);
    vh = war_session_view_h(session);
    view.x = VIEW_ORIGIN_X;
    view.y = VIEW_ORIGIN_Y;
    view.w = vw;
    view.h = vh;
    SDL_RenderSetClipRect(renderer, &view);
    war_terrain_render_px_ex(renderer, &session->terrain,
                             war_session_view_px_x(session),
                             war_session_view_px_y(session), vw, vh);
}

void war_session_render_fog(SDL_Renderer *renderer, const WarSession *session)
{
    if (!renderer || !session || !session->terrain_ready) {
        return;
    }
    war_fog_render_px_ex(renderer, &session->fog, &session->terrain,
                         session->palette, war_session_view_px_x(session),
                         war_session_view_px_y(session), VIEW_ORIGIN_X,
                         VIEW_ORIGIN_Y, war_session_view_w(session),
                         war_session_view_h(session));
    SDL_RenderSetClipRect(renderer, NULL);
}

void war_session_render_hud(SDL_Renderer *renderer, const WarSession *session)
{
    if (!renderer || !session || !session->terrain_ready) {
        return;
    }
    war_hud_render_ex(renderer, &session->hud, &session->terrain, &session->fog,
                      &session->sim, &session->score, session->palette,
                      session->scroll_x, session->scroll_y,
                      war_session_view_w(session), war_session_view_h(session),
                      war_session_world_view_w(session),
                      war_session_world_view_h(session),
                      war_session_zoom_percent(session));
}

void war_session_render(SDL_Renderer *renderer, const WarSession *session)
{
    war_session_render_world(renderer, session);
    war_session_render_fog(renderer, session);
    war_session_render_hud(renderer, session);
}
