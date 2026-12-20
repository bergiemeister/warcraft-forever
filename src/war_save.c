#include "war_save.h"

#include "war_fog.h"
#include "war_packet.h"
#include "war_session.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define WAR_SAVE_VERSION 9u
#define WAR_SAVE_VERSION_V8 8u
#define WAR_SAVE_VERSION_V7 7u
#define WAR_SAVE_VERSION_V6 6u
#define WAR_SAVE_VERSION_V5 5u
#define WAR_SAVE_VERSION_V4 4u
#define WAR_SAVE_VERSION_V3 3u
#define WAR_SAVE_HEADER_SIZE 64u
#define WAR_SAVE_MAX_SIZE 98304u
#define WAR_SAVE_ECONOMY_TAG 0x474f4c44u
#define WAR_SAVE_LUMBER_TAG 0x4c554d42u
#define WAR_SAVE_BUILDING_TAG 0x424c4447u
#define WAR_SAVE_SPELL_TAG 0x5350454cu
#define WAR_SAVE_STATS_TAG 0x53544154u
#define WAR_SAVE_RACE_TAG 0x52414345u
#define WAR_SAVE_TEAM_TAG 0x5445414du
#define WAR_SAVE_LANR_TAG 0x4c414e52u
#define WAR_SAVE_TERR_TAG 0x54455252u
#define WAR_SAVE_RALY_TAG 0x52414c59u
#define WAR_SAVE_NAME_TAG 0x4e414d45u
#define WAR_SAVE_PLGL_TAG 0x504c474cu
#define WAR_SAVE_ROLE_TAG 0x524f4c45u
#define WAR_SAVE_FORM_TAG 0x464f524du
#define WAR_SAVE_WALL_TAG 0x57414c4cu
#define WAR_SAVE_CGRP_TAG 0x43475250u
#define WAR_SAVE_NEXP_TAG 0x4e455850u

static const unsigned char save_magic[8] = {
    'W', 'A', 'R', 'N', 'A', 'T', 'S', '2'
};

static uint16_t rd16(const unsigned char *p)
{
    return (uint16_t)(p[0] | ((uint16_t)p[1] << 8));
}

static uint32_t rd32(const unsigned char *p)
{
    return (uint32_t)p[0] |
           ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) |
           ((uint32_t)p[3] << 24);
}

static int32_t rdi32(const unsigned char *p)
{
    return (int32_t)rd32(p);
}

static size_t put16(unsigned char *p, size_t off, uint16_t value)
{
    p[off] = (unsigned char)(value & 0xffu);
    p[off + 1] = (unsigned char)((value >> 8) & 0xffu);
    return off + 2;
}

static size_t put32(unsigned char *p, size_t off, uint32_t value)
{
    p[off] = (unsigned char)(value & 0xffu);
    p[off + 1] = (unsigned char)((value >> 8) & 0xffu);
    p[off + 2] = (unsigned char)((value >> 16) & 0xffu);
    p[off + 3] = (unsigned char)((value >> 24) & 0xffu);
    return off + 4;
}

static uint32_t fnv_update(uint32_t hash, const unsigned char *p, size_t size)
{
    size_t i;

    for (i = 0; i < size; i++) {
        hash ^= p[i];
        hash *= 16777619u;
    }
    return hash;
}

static uint32_t save_checksum(const unsigned char *p, size_t size)
{
    return fnv_update(2166136261u, p, size);
}

size_t war_save_serialize(const WarSession *session, unsigned char *buf,
                          size_t cap)
{
    size_t off = 0;
    int unit_count;
    int selected_count;
    int packet_count;
    int i;

    if (!session || !session->terrain_ready || !session->data || !buf) {
        return 0;
    }
    unit_count = session->sim.count;
    if (unit_count > WAR_SIM_MAX_UNITS) {
        unit_count = WAR_SIM_MAX_UNITS;
    }
    selected_count = session->sim.selected_count;
    if (selected_count > WAR_SIM_MAX_SELECTED) {
        selected_count = WAR_SIM_MAX_SELECTED;
    }
    packet_count = session->packets.count;
    if (packet_count > WAR_PACKET_QUEUE_SIZE) {
        packet_count = WAR_PACKET_QUEUE_SIZE;
    }
    if (cap < 16) {
        return 0;
    }
    off = put32(buf, off, session->id);
    off = put32(buf, off, (uint32_t)session->custom_game);
    off = put32(buf, off, (uint32_t)session->net_play_flag);
    off = put32(buf, off, (uint32_t)session->tick);
    off = put32(buf, off, session->sim.rng_state);
    off = put32(buf, off, session->sim.tick);
    off = put32(buf, off, (uint32_t)unit_count);
    off = put32(buf, off, (uint32_t)selected_count);
    for (i = 0; i < selected_count; i++) {
        if (off + 2 > cap) {
            return 0;
        }
        off = put16(buf, off, session->sim.selected[i]);
    }
    for (i = 0; i < unit_count; i++) {
        const WarSimUnit *unit = &session->sim.units[i];

        if (off + 34 > cap) {
            return 0;
        }
        off = put32(buf, off, (uint32_t)unit->px);
        off = put32(buf, off, (uint32_t)unit->py);
        off = put16(buf, off, (uint16_t)unit->tx);
        off = put16(buf, off, (uint16_t)unit->ty);
        off = put16(buf, off, (uint16_t)unit->dest_x);
        off = put16(buf, off, (uint16_t)unit->dest_y);
        off = put16(buf, off, unit->hp);
        off = put16(buf, off, unit->anim_ip);
        buf[off++] = unit->type;
        buf[off++] = unit->owner;
        buf[off++] = unit->order;
        buf[off++] = unit->facing;
        buf[off++] = unit->frame;
        buf[off++] = unit->selected;
        buf[off++] = unit->active;
        off = put16(buf, off, unit->target_ref);
        buf[off++] = unit->attack_cooldown;
        buf[off++] = unit->last_attacker;
        buf[off++] = unit->train_type;
        buf[off++] = unit->train_ticks;
        buf[off++] = unit->train_queued;
    }
    if (off + 9 + 8 + 8 + 8 + 9 + 4 + 4 > cap) {
        return 0;
    }
    off = put16(buf, off, session->mission.objectives);
    off = put16(buf, off, session->mission.objective_count);
    off = put16(buf, off, session->mission.gold);
    off = put16(buf, off, session->mission.timer);
    buf[off++] = session->mission.result;
    off = put32(buf, off, (uint32_t)session->scroll_x);
    off = put32(buf, off, (uint32_t)session->scroll_y);
    off = put32(buf, off, (uint32_t)session->hud.gold);
    off = put32(buf, off, (uint32_t)session->hud.lumber);
    for (i = 0; i < 4; i++) {
        off = put16(buf, off, session->score.player[i]);
    }
    off = put16(buf, off, session->score.pool);
    off = put16(buf, off, session->score.cap);
    off = put16(buf, off, session->score.rate);
    buf[off++] = session->score.page;
    off = put16(buf, off, session->packets.sync_id);
    off = put16(buf, off, session->packets.last_seen_id);
    off = put32(buf, off, (uint32_t)session->packets.sync_error);
    off = put32(buf, off, (uint32_t)packet_count);
    for (i = 0; i < packet_count; i++) {
        const WarPacket *packet =
            &session->packets.packets[(session->packets.head + i) %
                                      WAR_PACKET_QUEUE_SIZE];
        size_t size = packet->size;

        if (size > WAR_PACKET_MAX_SIZE) {
            size = WAR_PACKET_MAX_SIZE;
        }
        if (off + 1 + size > cap) {
            return 0;
        }
        buf[off++] = (unsigned char)size;
        memcpy(buf + off, packet->data, size);
        off += size;
    }
    if (off + 4 + (size_t)unit_count * 8 + 4 + 20 + (size_t)unit_count * 5 +
            4 + 50 + (size_t)unit_count * 5 >
        cap) {
        return 0;
    }
    off = put32(buf, off, WAR_SAVE_ECONOMY_TAG);
    for (i = 0; i < unit_count; i++) {
        const WarSimUnit *unit = &session->sim.units[i];

        off = put32(buf, off, unit->gold);
        off = put16(buf, off, unit->carry);
        buf[off++] = unit->work_ticks;
        buf[off++] = unit->harvest_flags;
    }
    off = put32(buf, off, WAR_SAVE_LUMBER_TAG);
    for (i = 0; i < 5; i++) {
        off = put32(buf, off, session->sim.lumber[i]);
    }
    for (i = 0; i < unit_count; i++) {
        const WarSimUnit *unit = &session->sim.units[i];

        buf[off++] = unit->carry_kind;
        off = put16(buf, off, (uint16_t)unit->harvest_x);
        off = put16(buf, off, (uint16_t)unit->harvest_y);
    }
    off = put32(buf, off, WAR_SAVE_BUILDING_TAG);
    for (i = 0; i < 5; i++) {
        int r;

        for (r = 0; r < 10; r++) {
            buf[off++] = session->sim.upgrades[i][r];
        }
    }
    for (i = 0; i < unit_count; i++) {
        const WarSimUnit *unit = &session->sim.units[i];

        buf[off++] = unit->under_construction;
        buf[off++] = unit->train_total;
        buf[off++] = unit->research_queued;
        buf[off++] = unit->research_row;
        buf[off++] = unit->research_ticks;
    }
    if (off + 8 + (size_t)unit_count * 9 > cap) {
        return 0;
    }
    off = put32(buf, off, WAR_SAVE_SPELL_TAG);
    buf[off++] = session->sim.ai_enabled;
    buf[off++] = session->sim.ai_difficulty;
    buf[off++] = session->sim.ai_player_mask;
    buf[off++] = session->sim.spawn_corpses;
    for (i = 0; i < unit_count; i++) {
        const WarSimUnit *unit = &session->sim.units[i];

        buf[off++] = unit->mana;
        buf[off++] = unit->spell_id;
        off = put16(buf, off, unit->invis_ticks);
        off = put16(buf, off, unit->unholy_ticks);
        off = put16(buf, off, unit->corpse_ticks);
        buf[off++] = unit->ai_flags;
    }
    if (off + 64u > cap) {
        return 0;
    }
    off = put32(buf, off, WAR_SAVE_STATS_TAG);
    for (i = 0; i < 5; i++) {
        off = put16(buf, off, session->sim.dead_men[i]);
    }
    for (i = 0; i < 5; i++) {
        off = put16(buf, off, session->sim.dead_buildings[i]);
    }
    for (i = 0; i < 5; i++) {
        off = put32(buf, off, session->sim.harvested_gold[i]);
    }
    for (i = 0; i < 5; i++) {
        off = put32(buf, off, session->sim.harvested_lumber[i]);
    }
    if (off + 12u > cap) {
        return 0;
    }
    off = put32(buf, off, WAR_SAVE_RACE_TAG);
    buf[off++] = session->player_race;
    buf[off++] = session->enemy_race;
    buf[off++] = (uint8_t)(session->has_custom_config ? 1u : 0u);
    buf[off++] = 0;
    off = put32(buf, off, session->sim.disabled_train_mask);
    if (session->sim.lan_mode || session->sim.coop_mode) {
        if (off + 12u > cap) {
            return 0;
        }
        off = put32(buf, off, WAR_SAVE_TEAM_TAG);
        buf[off++] = session->sim.lan_mode;
        buf[off++] = session->sim.coop_mode;
        buf[off++] = session->sim.local_seat;
        buf[off++] = session->fog_owner;
        for (i = 0; i < 4; i++) {
            buf[off++] = session->sim.team[i];
        }
        if (session->sim.lan_mode && off + 12u <= cap) {
            off = put32(buf, off, WAR_SAVE_LANR_TAG);
            for (i = 0; i < 4; i++) {
                buf[off++] = session->lan_races[i];
            }
            for (i = 0; i < 4; i++) {
                buf[off++] = session->lan_active[i];
            }
        }
    }
    if (session->terrain_ready &&
        off + 4u + (size_t)WAR_MAP_TILES * 6u <= cap) {
        off = put32(buf, off, WAR_SAVE_TERR_TAG);
        for (i = 0; i < WAR_MAP_TILES; i++) {
            off = put16(buf, off, session->terrain.tiles[i]);
        }
        for (i = 0; i < WAR_MAP_TILES; i++) {
            off = put16(buf, off, session->terrain.flags[i]);
        }
        for (i = 0; i < WAR_MAP_TILES; i++) {
            off = put16(buf, off, session->fog.map[i]);
        }
    }
    if (off + 4u + (size_t)unit_count * 8u <= cap) {
        int any_rally = 0;

        for (i = 0; i < unit_count; i++) {
            if (session->sim.units[i].rally_set) {
                any_rally = 1;
                break;
            }
        }
        if (any_rally) {
            off = put32(buf, off, WAR_SAVE_RALY_TAG);
            for (i = 0; i < unit_count; i++) {
                const WarSimUnit *unit = &session->sim.units[i];

                buf[off++] = unit->rally_set;
                buf[off++] = unit->rally_kind;
                off = put16(buf, off, (uint16_t)unit->rally_x);
                off = put16(buf, off, (uint16_t)unit->rally_y);
                off = put16(buf, off, unit->rally_target_ref);
            }
        }
    }
    if ((session->sim.lan_mode || session->sim.coop_mode) &&
        off + 72u <= cap) {
        off = put32(buf, off, WAR_SAVE_NAME_TAG);
        for (i = 0; i < 4; i++) {
            buf[off++] = session->sim.ai_difficulties[i];
        }
        for (i = 0; i < 4; i++) {
            memcpy(buf + off, session->player_names[i], 16u);
            buf[off + 15u] = '\0';
            off += 16u;
        }
    }
    if (off + 26u <= cap) {
        off = put32(buf, off, WAR_SAVE_PLGL_TAG);
        for (i = 0; i < 5; i++) {
            off = put32(buf, off, session->sim.gold[i]);
        }
        off = put16(buf, off, session->sim.mission_objectives);
    }
    if (session->sim.coop_mode && off + 4u + WAR_COOP_ROLE_COUNT <= cap) {
        off = put32(buf, off, WAR_SAVE_ROLE_TAG);
        for (i = 0; i < WAR_COOP_ROLE_COUNT; i++) {
            buf[off++] = session->sim.coop_unit_roles[i];
        }
    }
    {
        int any_form = 0;

        for (i = 0; i < 4; i++) {
            if (session->sim.formations[i] != 0) {
                any_form = 1;
                break;
            }
        }
        if (any_form && off + 8u <= cap) {
            off = put32(buf, off, WAR_SAVE_FORM_TAG);
            for (i = 0; i < 4; i++) {
                buf[off++] = session->sim.formations[i];
            }
        }
    }
    {
        int any_wall = 0;

        for (i = 0; i < WAR_MAP_TILES; i++) {
            if (session->sim.wall_owner[i] != 0) {
                any_wall = 1;
                break;
            }
        }
        if (any_wall && off + 4u + (size_t)WAR_MAP_TILES <= cap) {
            off = put32(buf, off, WAR_SAVE_WALL_TAG);
            memcpy(buf + off, session->sim.wall_owner, WAR_MAP_TILES);
            off += WAR_MAP_TILES;
        }
    }
    if (session->sim.coop_mode) {
        int any_cgrp = 0;

        for (i = 0; i < unit_count; i++) {
            if (session->sim.units[i].coop_group_owner != 0) {
                any_cgrp = 1;
                break;
            }
        }
        if (any_cgrp && off + 4u + (size_t)unit_count <= cap) {
            off = put32(buf, off, WAR_SAVE_CGRP_TAG);
            for (i = 0; i < unit_count; i++) {
                buf[off++] = session->sim.units[i].coop_group_owner;
            }
        }
    }
    if (session->sim.gameplay_new != WAR_GAMEPLAY_NEW && off + 8u <= cap) {
        off = put32(buf, off, WAR_SAVE_NEXP_TAG);
        buf[off++] = session->sim.gameplay_new;
        if (session->sim.gameplay_new == WAR_GAMEPLAY_NEW_EXPERIENCE) {
            size_t count_off = off;
            uint16_t nexp_units = 0;

            off += 2;
            for (i = 0; i < unit_count; i++) {
                const WarSimUnit *u = &session->sim.units[i];
                uint8_t eff_cnt = 0;
                int e;

                if (!u->active || war_sim_is_building(u) ||
                    u->type == WAR_SIM_CORPSE_TYPE) {
                    continue;
                }
                for (e = 0; e < WAR_EXP_EFF_COUNT; e++) {
                    if (u->exp_eff_ticks[e] > 0) {
                        eff_cnt++;
                    }
                }
                if (off + 24u + (size_t)eff_cnt * 6u > cap) {
                    break;
                }
                off = put16(buf, off, (uint16_t)i);
                off = put16(buf, off, u->exp_xp);
                buf[off++] = u->exp_rank;
                buf[off++] = u->exp_spec;
                buf[off++] = (uint8_t)((u->exp_is_skeleton ? 1u : 0u) |
                                       (u->exp_spear_thrown ? 2u : 0u) |
                                       ((u->exp_arcane_stacks & 7u) << 2) |
                                       ((u->exp_cast_ab & 3u) << 5));
                buf[off++] = u->exp_autocast;
                off = put16(buf, off, u->exp_cd[0]);
                off = put16(buf, off, u->exp_cd[1]);
                off = put16(buf, off, u->exp_cd[2]);
                off = put16(buf, off, u->exp_shared_cd);
                off = put16(buf, off, u->exp_combat_ticks);
                off = put16(buf, off, u->exp_passive_xp_ticks);
                off = put16(buf, off, u->exp_shield_hp);
                buf[off++] = u->exp_burn_spread_left;
                buf[off++] = eff_cnt;
                for (e = 0; e < WAR_EXP_EFF_COUNT; e++) {
                    if (u->exp_eff_ticks[e] > 0) {
                        buf[off++] = (uint8_t)e;
                        off = put16(buf, off, u->exp_eff_ticks[e]);
                        off = put16(buf, off, u->exp_eff_source[e]);
                        buf[off++] = u->exp_eff_dot_rem[e];
                    }
                }
                nexp_units++;
            }
            put16(buf, count_off, nexp_units);
        }
    }
    return off;
}

int war_save_deserialize(WarSession *session, const unsigned char *war,
                         size_t war_size, const unsigned char *buf, size_t size)
{
    size_t off = 0;
    uint32_t scenario_id;
    uint32_t custom_game;
    uint32_t net_play_flag;
    uint32_t unit_count;
    uint32_t selected_count;
    uint32_t packet_count;
    int i;

    if (!session || !war || !buf || size < 32) {
        return 0;
    }
    scenario_id = rd32(buf);
    off += 4;
    custom_game = rd32(buf + off);
    off += 4;
    net_play_flag = rd32(buf + off);
    off += 4;
    if (!war_session_init(session, war, war_size, scenario_id,
                          custom_game ? 1 : 0, net_play_flag ? 1 : 0)) {
        return 0;
    }
    memset(session->sim.gold, 0, sizeof(session->sim.gold));
    session->tick = rd32(buf + off);
    off += 4;
    session->sim.rng_state = rd32(buf + off);
    off += 4;
    session->sim.tick = rd32(buf + off);
    off += 4;
    unit_count = rd32(buf + off);
    off += 4;
    selected_count = rd32(buf + off);
    off += 4;
    if (unit_count > WAR_SIM_MAX_UNITS || selected_count > WAR_SIM_MAX_SELECTED ||
        off + selected_count * 2 > size) {
        war_session_shutdown(session);
        return 0;
    }
    session->sim.count = (int)unit_count;
    session->sim.selected_count = (int)selected_count;
    for (i = 0; i < (int)selected_count; i++) {
        session->sim.selected[i] = rd16(buf + off);
        off += 2;
    }
    if (off + (size_t)unit_count * 34 > size) {
        war_session_shutdown(session);
        return 0;
    }
    for (i = 0; i < (int)unit_count; i++) {
        WarSimUnit *unit = &session->sim.units[i];

        unit->px = rdi32(buf + off);
        off += 4;
        unit->py = rdi32(buf + off);
        off += 4;
        unit->tx = (int16_t)rd16(buf + off);
        off += 2;
        unit->ty = (int16_t)rd16(buf + off);
        off += 2;
        unit->dest_x = (int16_t)rd16(buf + off);
        off += 2;
        unit->dest_y = (int16_t)rd16(buf + off);
        off += 2;
        unit->hp = rd16(buf + off);
        off += 2;
        unit->anim_ip = rd16(buf + off);
        off += 2;
        unit->type = buf[off++];
        unit->owner = buf[off++];
        unit->order = buf[off++];
        unit->facing = buf[off++];
        unit->frame = buf[off++];
        unit->selected = buf[off++];
        unit->active = buf[off++];
        unit->target_ref = rd16(buf + off);
        off += 2;
        unit->attack_cooldown = buf[off++];
        unit->last_attacker = buf[off++];
        unit->train_type = buf[off++];
        unit->train_ticks = buf[off++];
        unit->train_queued = buf[off++];
    }
    if (off + 9 + 8 + 8 + 8 + 9 > size) {
        war_session_shutdown(session);
        return 0;
    }
    session->mission.objectives = rd16(buf + off);
    off += 2;
    session->mission.objective_count = rd16(buf + off);
    off += 2;
    session->mission.gold = rd16(buf + off);
    off += 2;
    session->mission.timer = rd16(buf + off);
    off += 2;
    session->mission.result = buf[off++];
    session->scroll_x = rdi32(buf + off);
    off += 4;
    session->scroll_y = rdi32(buf + off);
    off += 4;
    session->scroll_px = session->scroll_x * 16;
    session->scroll_py = session->scroll_y * 16;
    session->hud.gold = rdi32(buf + off);
    off += 4;
    session->hud.lumber = rdi32(buf + off);
    off += 4;
    for (i = 0; i < 4; i++) {
        session->score.player[i] = rd16(buf + off);
        off += 2;
    }
    session->score.pool = rd16(buf + off);
    off += 2;
    session->score.cap = rd16(buf + off);
    off += 2;
    session->score.rate = rd16(buf + off);
    off += 2;
    session->score.page = buf[off++];
    if (off + 12 > size) {
        war_session_shutdown(session);
        return 0;
    }
    war_packet_init(&session->packets);
    session->packets.sync_id = rd16(buf + off);
    off += 2;
    session->packets.last_seen_id = rd16(buf + off);
    off += 2;
    session->packets.sync_error = (int)rd32(buf + off);
    off += 4;
    packet_count = rd32(buf + off);
    off += 4;
    if (packet_count > WAR_PACKET_QUEUE_SIZE) {
        war_session_shutdown(session);
        return 0;
    }
    for (i = 0; i < (int)packet_count; i++) {
        size_t packet_size;

        if (off >= size) {
            war_session_shutdown(session);
            return 0;
        }
        packet_size = buf[off++];
        if (packet_size > WAR_PACKET_MAX_SIZE || off + packet_size > size) {
            war_session_shutdown(session);
            return 0;
        }
        session->packets.packets[i].size = packet_size;
        memcpy(session->packets.packets[i].data, buf + off, packet_size);
        off += packet_size;
    }
    session->packets.count = (int)packet_count;
    session->packets.head = 0;
    if (off < size) {
        if (off + 4 > size || rd32(buf + off) != WAR_SAVE_ECONOMY_TAG ||
            off + 4 + (size_t)unit_count * 8 > size) {
            war_session_shutdown(session);
            return 0;
        }
        off += 4;
        for (i = 0; i < (int)unit_count; i++) {
            WarSimUnit *unit = &session->sim.units[i];

            unit->gold = rd32(buf + off);
            off += 4;
            unit->carry = rd16(buf + off);
            off += 2;
            unit->work_ticks = buf[off++];
            unit->harvest_flags = buf[off++];
        }
    }
    if (off < size) {
        if (off + 24 + (size_t)unit_count * 5 > size ||
            rd32(buf + off) != WAR_SAVE_LUMBER_TAG) {
            war_session_shutdown(session);
            return 0;
        }
        off += 4;
        for (i = 0; i < 5; i++) {
            session->sim.lumber[i] = rd32(buf + off);
            off += 4;
        }
        for (i = 0; i < (int)unit_count; i++) {
            WarSimUnit *unit = &session->sim.units[i];

            unit->carry_kind = buf[off++];
            unit->harvest_x = (int16_t)rd16(buf + off);
            off += 2;
            unit->harvest_y = (int16_t)rd16(buf + off);
            off += 2;
        }
    } else if (session->fog_owner < 5 && session->hud.lumber >= 0) {
        session->sim.lumber[session->fog_owner] = (uint32_t)session->hud.lumber;
    }
    if (off < size) {
        if (off + 54 + (size_t)unit_count * 5 > size ||
            rd32(buf + off) != WAR_SAVE_BUILDING_TAG) {
            war_session_shutdown(session);
            return 0;
        }
        off += 4;
        for (i = 0; i < 5; i++) {
            int r;

            for (r = 0; r < 10; r++) {
                session->sim.upgrades[i][r] = buf[off++];
            }
        }
        for (i = 0; i < (int)unit_count; i++) {
            WarSimUnit *unit = &session->sim.units[i];

            unit->under_construction = buf[off++];
            unit->train_total = buf[off++];
            unit->research_queued = buf[off++];
            unit->research_row = buf[off++];
            unit->research_ticks = buf[off++];
        }
    }
    if (off < size) {
        if (off + 8 + (size_t)unit_count * 9 > size ||
            rd32(buf + off) != WAR_SAVE_SPELL_TAG) {
            war_session_shutdown(session);
            return 0;
        }
        off += 4;
        session->sim.ai_enabled = buf[off++];
        session->sim.ai_difficulty = buf[off++];
        war_sim_set_difficulty(&session->sim, session->sim.ai_difficulty);
        session->sim.ai_player_mask = buf[off++];
        session->sim.spawn_corpses = buf[off++];
        for (i = 0; i < (int)unit_count; i++) {
            WarSimUnit *unit = &session->sim.units[i];

            unit->mana = buf[off++];
            unit->spell_id = buf[off++];
            unit->invis_ticks = rd16(buf + off);
            off += 2;
            unit->unholy_ticks = rd16(buf + off);
            off += 2;
            unit->corpse_ticks = rd16(buf + off);
            off += 2;
            unit->ai_flags = buf[off++];
        }
    }
    if (off < size) {
        if (off + 64u > size || rd32(buf + off) != WAR_SAVE_STATS_TAG) {
            war_session_shutdown(session);
            return 0;
        }
        off += 4;
        for (i = 0; i < 5; i++) {
            session->sim.dead_men[i] = rd16(buf + off);
            off += 2;
        }
        for (i = 0; i < 5; i++) {
            session->sim.dead_buildings[i] = rd16(buf + off);
            off += 2;
        }
        for (i = 0; i < 5; i++) {
            session->sim.harvested_gold[i] = rd32(buf + off);
            off += 4;
        }
        for (i = 0; i < 5; i++) {
            session->sim.harvested_lumber[i] = rd32(buf + off);
            off += 4;
        }
    }
    if (off < size) {
        uint8_t saved_player_race;
        uint8_t saved_enemy_race;

        if (off + 12u > size || rd32(buf + off) != WAR_SAVE_RACE_TAG) {
            war_session_shutdown(session);
            return 0;
        }
        off += 4;
        saved_player_race = buf[off++];
        saved_enemy_race = buf[off++];
        session->has_custom_config = buf[off++] ? 1 : 0;
        off++;
        session->sim.disabled_train_mask = rd32(buf + off);
        off += 4;
        war_session_apply_races(session, saved_player_race, saved_enemy_race);
    }
    if (off < size && rd32(buf + off) == WAR_SAVE_TEAM_TAG) {
        if (off + 12u > size) {
            war_session_shutdown(session);
            return 0;
        }
        off += 4;
        session->sim.lan_mode = buf[off++];
        session->sim.coop_mode = buf[off++];
        session->sim.local_seat = buf[off++];
        session->fog_owner = buf[off++];
        session->mission.local_owner = session->fog_owner;
        for (i = 0; i < 4; i++) {
            session->sim.team[i] = buf[off++];
        }
        if (!session->sim.lan_mode && !session->custom_game &&
            !session->net_play_flag) {
            session->sim.team[0] = 0u;
            session->sim.team[1] = 1u;
            session->sim.team[2] = 1u;
            session->sim.team[3] = 1u;
            session->sim.team[4] = 4u;
        }
        if (off < size && rd32(buf + off) == WAR_SAVE_LANR_TAG) {
            if (off + 12u > size) {
                war_session_shutdown(session);
                return 0;
            }
            off += 4;
            for (i = 0; i < 4; i++) {
                session->lan_races[i] = buf[off++];
            }
            for (i = 0; i < 4; i++) {
                session->lan_active[i] = buf[off++];
            }
        }
    }
    war_fog_free(&session->fog);
    if (!war_fog_init(&session->fog, war, war_size, session->data, session->size)) {
        war_session_shutdown(session);
        return 0;
    }
    if (off < size && rd32(buf + off) == WAR_SAVE_TERR_TAG) {
        if (off + 4u + (size_t)WAR_MAP_TILES * 6u > size) {
            war_session_shutdown(session);
            return 0;
        }
        off += 4;
        if (session->terrain_ready) {
            for (i = 0; i < WAR_MAP_TILES; i++) {
                session->terrain.tiles[i] = rd16(buf + off);
                off += 2;
            }
            for (i = 0; i < WAR_MAP_TILES; i++) {
                session->terrain.flags[i] = rd16(buf + off);
                off += 2;
            }
        } else {
            off += (size_t)WAR_MAP_TILES * 4u;
        }
        for (i = 0; i < WAR_MAP_TILES; i++) {
            session->fog.map[i] = rd16(buf + off);
            off += 2;
        }
    }
    if (off < size && rd32(buf + off) == WAR_SAVE_RALY_TAG) {
        if (off + 4u + (size_t)unit_count * 8u > size) {
            war_session_shutdown(session);
            return 0;
        }
        off += 4;
        for (i = 0; i < (int)unit_count; i++) {
            WarSimUnit *unit = &session->sim.units[i];

            unit->rally_set = buf[off++];
            unit->rally_kind = buf[off++];
            unit->rally_x = (int16_t)rd16(buf + off);
            off += 2;
            unit->rally_y = (int16_t)rd16(buf + off);
            off += 2;
            unit->rally_target_ref = rd16(buf + off);
            off += 2;
        }
    }
    if (off < size && rd32(buf + off) == WAR_SAVE_NAME_TAG) {
        if (off + 72u > size) {
            war_session_shutdown(session);
            return 0;
        }
        off += 4;
        for (i = 0; i < 4; i++) {
            session->sim.ai_difficulties[i] = buf[off++];
        }
        for (i = 0; i < 4; i++) {
            memcpy(session->player_names[i], buf + off, 16u);
            session->player_names[i][15] = '\0';
            off += 16u;
        }
    }
    if (off < size && rd32(buf + off) == WAR_SAVE_PLGL_TAG) {
        if (off + 26u > size) {
            war_session_shutdown(session);
            return 0;
        }
        off += 4;
        for (i = 0; i < 5; i++) {
            session->sim.gold[i] = rd32(buf + off);
            off += 4;
        }
        session->sim.mission_objectives = rd16(buf + off);
        off += 2;
    } else {
        session->sim.mission_objectives = session->mission.objectives;
    }
    if (off < size && rd32(buf + off) == WAR_SAVE_ROLE_TAG) {
        uint8_t roles[WAR_COOP_ROLE_COUNT];

        if (off + 4u + WAR_COOP_ROLE_COUNT > size) {
            war_session_shutdown(session);
            return 0;
        }
        off += 4;
        for (i = 0; i < WAR_COOP_ROLE_COUNT; i++) {
            roles[i] = buf[off++];
        }
        war_sim_set_coop_roles(&session->sim, roles);
    }
    if (off < size && rd32(buf + off) == WAR_SAVE_FORM_TAG) {
        if (off + 8u > size) {
            war_session_shutdown(session);
            return 0;
        }
        off += 4;
        for (i = 0; i < 4; i++) {
            uint8_t f = buf[off++];

            session->sim.formations[i] = f < WAR_FORMATION_COUNT ? f : 0u;
        }
    }
    if (off < size && rd32(buf + off) == WAR_SAVE_WALL_TAG) {
        if (off + 4u + (size_t)WAR_MAP_TILES > size) {
            war_session_shutdown(session);
            return 0;
        }
        off += 4;
        memcpy(session->sim.wall_owner, buf + off, WAR_MAP_TILES);
        off += WAR_MAP_TILES;
    }
    if (off < size && rd32(buf + off) == WAR_SAVE_CGRP_TAG) {
        if (off + 4u + (size_t)unit_count > size) {
            war_session_shutdown(session);
            return 0;
        }
        off += 4;
        for (i = 0; i < (int)unit_count; i++) {
            session->sim.units[i].coop_group_owner = buf[off++];
        }
    }
    if (off + 5u <= size && rd32(buf + off) == WAR_SAVE_NEXP_TAG) {
        uint8_t gmode;

        off += 4;
        gmode = buf[off++];
        if (gmode > WAR_GAMEPLAY_NEW_EXPERIENCE) {
            gmode = WAR_GAMEPLAY_NEW;
        }
        session->sim.gameplay_new = gmode;
        if (gmode == WAR_GAMEPLAY_NEW_EXPERIENCE && off + 2u <= size) {
            uint16_t nexp_units = rd16(buf + off);
            uint16_t k;

            session->sim.spawn_corpses = 1;
            off += 2;
            for (k = 0; k < nexp_units; k++) {
                uint16_t uidx;
                uint8_t flags;
                uint8_t eff_cnt;
                uint8_t e;

                if (off + 24u > size) {
                    war_session_shutdown(session);
                    return 0;
                }
                uidx = rd16(buf + off);
                off += 2;
                if (uidx < (uint16_t)unit_count) {
                    WarSimUnit *u = &session->sim.units[uidx];

                    u->exp_xp = rd16(buf + off);
                    off += 2;
                    u->exp_rank = buf[off++];
                    u->exp_spec = buf[off++];
                    flags = buf[off++];
                    u->exp_is_skeleton = (flags & 1u) ? 1u : 0u;
                    u->exp_spear_thrown = (flags & 2u) ? 1u : 0u;
                    u->exp_arcane_stacks = (uint8_t)((flags >> 2) & 7u);
                    u->exp_cast_ab = (uint8_t)((flags >> 5) & 3u);
                    u->exp_autocast = buf[off++];
                    u->exp_cd[0] = rd16(buf + off);
                    off += 2;
                    u->exp_cd[1] = rd16(buf + off);
                    off += 2;
                    u->exp_cd[2] = rd16(buf + off);
                    off += 2;
                    u->exp_shared_cd = rd16(buf + off);
                    off += 2;
                    u->exp_combat_ticks = rd16(buf + off);
                    off += 2;
                    u->exp_passive_xp_ticks = rd16(buf + off);
                    off += 2;
                    u->exp_shield_hp = rd16(buf + off);
                    off += 2;
                    u->exp_burn_spread_left = buf[off++];
                    eff_cnt = buf[off++];
                    if (off + (size_t)eff_cnt * 6u > size) {
                        war_session_shutdown(session);
                        return 0;
                    }
                    for (e = 0; e < eff_cnt; e++) {
                        uint8_t eid = buf[off++];
                        uint16_t eticks = rd16(buf + off);
                        uint16_t esrc = rd16(buf + off + 2);
                        uint8_t edot = buf[off + 4];

                        off += 5;
                        if (eid < WAR_EXP_EFF_COUNT) {
                            u->exp_eff_ticks[eid] = eticks;
                            u->exp_eff_source[eid] = esrc;
                            u->exp_eff_dot_rem[eid] = edot;
                        }
                    }
                } else {
                    off += 21u;
                    eff_cnt = buf[off++];
                    if (off + (size_t)eff_cnt * 6u > size) {
                        war_session_shutdown(session);
                        return 0;
                    }
                    off += (size_t)eff_cnt * 6u;
                }
            }
        }
    }
    if (off != size) {
        war_session_shutdown(session);
        return 0;
    }
    session->packets.current_tick = session->sim.tick;
    war_fog_rebuild(&session->fog, &session->sim, session->fog_owner,
                    session->sim.lan_mode
                        ? 1
                        : (session->sim.coop_mode ? 0 : session->net_play_flag));
    return 1;
}

int war_save_write(const WarSession *session, const char *path)
{
    unsigned char *buf;
    FILE *fp;
    size_t payload;
    uint32_t checksum;

    if (!path) {
        return 0;
    }
    buf = (unsigned char *)calloc(1, WAR_SAVE_MAX_SIZE);
    if (!buf) {
        return 0;
    }
    payload = war_save_serialize(session, buf + WAR_SAVE_HEADER_SIZE,
                                 WAR_SAVE_MAX_SIZE - WAR_SAVE_HEADER_SIZE);
    if (!payload) {
        free(buf);
        return 0;
    }
    memcpy(buf, save_magic, sizeof(save_magic));
    put32(buf, 8, WAR_SAVE_VERSION);
    put32(buf, 12, session->id);
    put32(buf, 16, (uint32_t)session->custom_game);
    put32(buf, 20, (uint32_t)session->net_play_flag);
    put32(buf, 24, (uint32_t)payload);
    put32(buf, 28, 0);
    put32(buf, 32, (uint32_t)session->own_campaign);
    put32(buf, 36, (uint32_t)session->screen_mode);
    checksum = save_checksum(buf, WAR_SAVE_HEADER_SIZE + payload);
    put32(buf, 28, checksum);
    fp = fopen(path, "wb");
    if (!fp) {
        free(buf);
        return 0;
    }
    if (fwrite(buf, 1, WAR_SAVE_HEADER_SIZE + payload, fp) !=
        WAR_SAVE_HEADER_SIZE + payload) {
        fclose(fp);
        remove(path);
        free(buf);
        return 0;
    }
    fclose(fp);
    free(buf);
    return 1;
}

int war_save_load(WarSession *session, const unsigned char *war, size_t war_size,
                  const char *path)
{
    unsigned char *buf;
    FILE *fp;
    long file_size;
    size_t size;
    uint32_t stored;
    uint32_t checksum;
    uint32_t payload;

    if (!session || !war || !path) {
        return 0;
    }
    fp = fopen(path, "rb");
    if (!fp) {
        return 0;
    }
    if (fseek(fp, 0, SEEK_END) != 0) {
        fclose(fp);
        return 0;
    }
    file_size = ftell(fp);
    if (file_size < (long)(WAR_SAVE_HEADER_SIZE + 32) ||
        file_size > (long)WAR_SAVE_MAX_SIZE || fseek(fp, 0, SEEK_SET) != 0) {
        fclose(fp);
        return 0;
    }
    size = (size_t)file_size;
    buf = (unsigned char *)malloc(size);
    if (!buf) {
        fclose(fp);
        return 0;
    }
    if (fread(buf, 1, size, fp) != size) {
        fclose(fp);
        free(buf);
        return 0;
    }
    fclose(fp);
    if (memcmp(buf, save_magic, sizeof(save_magic)) != 0 ||
        (rd32(buf + 8) != WAR_SAVE_VERSION &&
         rd32(buf + 8) != WAR_SAVE_VERSION_V8 &&
         rd32(buf + 8) != WAR_SAVE_VERSION_V7 &&
         rd32(buf + 8) != WAR_SAVE_VERSION_V6 &&
         rd32(buf + 8) != WAR_SAVE_VERSION_V5 &&
         rd32(buf + 8) != WAR_SAVE_VERSION_V4 &&
         rd32(buf + 8) != WAR_SAVE_VERSION_V3)) {
        free(buf);
        return 0;
    }
    payload = rd32(buf + 24);
    if ((size_t)WAR_SAVE_HEADER_SIZE + payload != size) {
        free(buf);
        return 0;
    }
    stored = rd32(buf + 28);
    put32(buf, 28, 0);
    checksum = save_checksum(buf, size);
    put32(buf, 28, stored);
    if (checksum != stored) {
        free(buf);
        return 0;
    }
    if (!war_save_deserialize(session, war, war_size,
                              buf + WAR_SAVE_HEADER_SIZE, payload)) {
        free(buf);
        return 0;
    }
    session->own_campaign = (int)rd32(buf + 32);
    session->screen_mode = (int)rd32(buf + 36);
    free(buf);
    return 1;
}

uint32_t war_save_file_checksum(const char *path)
{
    unsigned char buffer[4096];
    uint32_t hash = 2166136261u;
    FILE *fp;
    size_t read_bytes;

    if (!path) {
        return 0;
    }
    fp = fopen(path, "rb");
    if (!fp) {
        return 0;
    }
    while ((read_bytes = fread(buffer, 1, sizeof(buffer), fp)) > 0) {
        hash = fnv_update(hash, buffer, read_bytes);
    }
    fclose(fp);
    return hash;
}
