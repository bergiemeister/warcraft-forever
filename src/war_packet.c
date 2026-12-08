#include "war_packet.h"

#include <string.h>

static uint16_t rd16(const uint8_t *p)
{
    return (uint16_t)(p[0] | ((uint16_t)p[1] << 8));
}

static uint32_t rd32(const uint8_t *p)
{
    return (uint32_t)p[0] |
           ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) |
           ((uint32_t)p[3] << 24);
}

static void wr16(uint8_t *p, uint16_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
}

static void wr32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v & 0xffu);
    p[1] = (uint8_t)((v >> 8) & 0xffu);
    p[2] = (uint8_t)((v >> 16) & 0xffu);
    p[3] = (uint8_t)((v >> 24) & 0xffu);
}

static WarPacket *push_packet(WarPacketState *state, size_t size)
{
    WarPacket *packet;

    if (!state || size < 3 || size > WAR_PACKET_MAX_SIZE ||
        state->count >= WAR_PACKET_QUEUE_SIZE) {
        return NULL;
    }
    packet = &state->packets[(state->head + state->count) % WAR_PACKET_QUEUE_SIZE];
    memset(packet->data, 0, sizeof(packet->data));
    packet->size = size;
    state->count++;
    return packet;
}

static void record_out_history(WarPacketState *state, const WarPacket *pkt,
                               uint32_t seq)
{
    int slot = (int)((seq - 1u) % WAR_PACKET_HISTORY_SIZE);

    state->out_history[slot] = *pkt;
    state->out_seq[slot] = seq;
}

static int push_scheduled_packet(WarPacketState *state, const WarPacket *pkt,
                                 uint32_t exec_tick, uint32_t seq, uint8_t seat)
{
    int i;

    for (i = 0; i < WAR_PACKET_SCHEDULE_CAP; i++) {
        if (!state->scheduled[i].active) {
            state->scheduled[i].packet = *pkt;
            state->scheduled[i].exec_tick = exec_tick;
            state->scheduled[i].seq = seq;
            state->scheduled[i].seat = seat;
            state->scheduled[i].active = 1;
            return 1;
        }
    }
    return 0;
}

void war_packet_init(WarPacketState *state)
{
    if (!state) {
        return;
    }
    memset(state, 0, sizeof(*state));
    state->sync_id = 1;
}

void war_packet_enable_lockstep(WarPacketState *state, uint8_t local_seat)
{
    if (!state) {
        return;
    }
    state->lockstep_enabled = 1;
    state->local_seat = local_seat;
}

void war_packet_set_epoch(WarPacketState *state, uint8_t epoch)
{
    if (!state) {
        return;
    }
    state->match_epoch = (uint8_t)(epoch & 0x3fu);
}

int war_packet_lockstep_can_advance(const WarPacketState *state,
                                    uint32_t sim_tick)
{
    if (!state || !state->lockstep_enabled) {
        return 1;
    }
    if (state->peer_seen_count == 0) {
        return 0;
    }
    if (state->peer_last_seq < state->peer_remote_seq) {
        return 0;
    }
    return sim_tick < state->peer_tick + WAR_NET_LOCKSTEP_LEAD;
}

int war_packet_build_tick_sync(const WarPacketState *state, uint32_t sim_tick,
                               uint32_t sim_hash, WarPacket *out)
{
    if (!state || !out) {
        return 0;
    }
    memset(out, 0, sizeof(*out));
    out->size = 18;
    out->data[0] = WAR_PACKET_TICK_SYNC;
    out->data[1] = (uint8_t)((state->local_seat & 3u) |
                             ((state->match_epoch & 0x3fu) << 2));
    wr32(out->data + 2, sim_tick);
    wr32(out->data + 6, state->peer_last_seq);
    wr32(out->data + 10, state->local_seq);
    wr32(out->data + 14, sim_hash);
    return 1;
}

int war_packet_unacked_collect(const WarPacketState *state, WarPacket *out,
                               int cap)
{
    int found = 0;
    uint32_t s;

    if (!state || !out || cap <= 0 || !state->lockstep_enabled) {
        return 0;
    }
    for (s = state->peer_ack_seq + 1u; s <= state->local_seq && found < cap; s++) {
        int slot = (int)((s - 1u) % WAR_PACKET_HISTORY_SIZE);

        if (state->out_seq[slot] == s) {
            out[found++] = state->out_history[slot];
        }
    }
    return found;
}

int war_packet_ingest_net(WarPacketState *state, const uint8_t *data,
                          size_t size)
{
    uint8_t type;

    if (!state || !data || size < 3 || size > WAR_PACKET_MAX_SIZE) {
        return 0;
    }
    type = data[0];
    if (type == WAR_PACKET_TICK_SYNC && size >= 18) {
        uint8_t seat = data[1] & 3u;
        uint8_t pkt_epoch = (uint8_t)((data[1] >> 2) & 0x3fu);
        uint32_t pt;
        uint32_t ack;
        uint32_t rseq;
        uint32_t phash;

        if (state->lockstep_enabled &&
            (seat == (state->local_seat & 3u) ||
             pkt_epoch != (state->match_epoch & 0x3fu))) {
            return 1;
        }
        pt = rd32(data + 2);
        ack = rd32(data + 6);
        rseq = rd32(data + 10);
        phash = rd32(data + 14);
        if (state->peer_seen_count == 0 || pt > state->peer_tick) {
            state->peer_tick = pt;
            state->peer_hash = phash;
            state->peer_hash_tick = pt;
        }
        if (ack > state->peer_ack_seq) {
            state->peer_ack_seq = ack;
        }
        if (rseq > state->peer_remote_seq) {
            state->peer_remote_seq = rseq;
        }
        state->peer_seen_count++;
        return 1;
    }
    if ((type == WAR_PACKET_COOP_SEL || type == WAR_PACKET_COOP_ORD) &&
        size >= 11) {
        uint8_t seat = data[1] & 3u;
        uint8_t pkt_epoch = (uint8_t)((data[1] >> 2) & 0x3fu);
        uint32_t exec_tick = rd32(data + 3);
        uint32_t seq = rd32(data + 7);
        WarPacket pkt;

        if (state->lockstep_enabled &&
            (seat == (state->local_seat & 3u) ||
             pkt_epoch != (state->match_epoch & 0x3fu))) {
            return 1;
        }
        if (seq <= state->peer_last_seq) {
            return 1;
        }
        if (seq != state->peer_last_seq + 1u) {
            return 0;
        }
        memset(&pkt, 0, sizeof(pkt));
        memcpy(pkt.data, data, size);
        pkt.size = size;
        if (!push_scheduled_packet(state, &pkt, exec_tick, seq, seat)) {
            return 0;
        }
        state->peer_last_seq = seq;
        if (seq > state->peer_remote_seq) {
            state->peer_remote_seq = seq;
        }
        return 1;
    }
    return war_packet_enqueue_raw(state, data, size);
}

int war_packet_enqueue_selection(WarPacketState *state,
                                 const uint16_t *indices, int count)
{
    WarPacket *packet;
    int i;

    if (!state || !indices || count < 0 || count > WAR_SIM_MAX_SELECTED) {
        return 0;
    }
    if (state->lockstep_enabled) {
        WarPacket pkt;
        uint32_t exec_tick = state->current_tick + WAR_NET_INPUT_DELAY;
        uint32_t seq = state->local_seq + 1u;

        memset(&pkt, 0, sizeof(pkt));
        pkt.size = 11 + (size_t)count * 2u;
        pkt.data[0] = WAR_PACKET_COOP_SEL;
        pkt.data[1] = (uint8_t)((state->local_seat & 3u) |
                                ((state->match_epoch & 0x3fu) << 2));
        pkt.data[2] = (uint8_t)count;
        wr32(pkt.data + 3, exec_tick);
        wr32(pkt.data + 7, seq);
        for (i = 0; i < count; i++) {
            wr16(pkt.data + 11 + i * 2, indices[i]);
        }
        if (!push_scheduled_packet(state, &pkt, exec_tick, seq,
                                   state->local_seat)) {
            return 0;
        }
        state->local_seq = seq;
        record_out_history(state, &pkt, seq);
        return 1;
    }
    packet = push_packet(state, 5 + (size_t)count * 2);
    if (!packet) {
        return 0;
    }
    packet->data[0] = WAR_PACKET_SELECTION;
    wr16(packet->data + 1, state->sync_id);
    wr16(packet->data + 3, (uint16_t)count);
    for (i = 0; i < count; i++) {
        wr16(packet->data + 5 + i * 2, indices[i]);
    }
    return 1;
}

int war_packet_enqueue_order(WarPacketState *state, int16_t x, int16_t y,
                             uint16_t target_ref, uint8_t order)
{
    WarPacket *packet;

    if (!state) {
        return 0;
    }
    if (state->lockstep_enabled) {
        WarPacket pkt;
        uint32_t exec_tick = state->current_tick + WAR_NET_INPUT_DELAY;
        uint32_t seq = state->local_seq + 1u;

        memset(&pkt, 0, sizeof(pkt));
        pkt.size = 17;
        pkt.data[0] = WAR_PACKET_COOP_ORD;
        pkt.data[1] = (uint8_t)((state->local_seat & 3u) |
                                ((state->match_epoch & 0x3fu) << 2));
        pkt.data[2] = order;
        wr32(pkt.data + 3, exec_tick);
        wr32(pkt.data + 7, seq);
        wr16(pkt.data + 11, (uint16_t)x);
        wr16(pkt.data + 13, (uint16_t)y);
        wr16(pkt.data + 15, target_ref);
        if (!push_scheduled_packet(state, &pkt, exec_tick, seq,
                                   state->local_seat)) {
            return 0;
        }
        state->local_seq = seq;
        record_out_history(state, &pkt, seq);
        return 1;
    }
    packet = push_packet(state, 10);
    if (!packet) {
        return 0;
    }
    packet->data[0] = WAR_PACKET_ORDER;
    wr16(packet->data + 1, state->sync_id);
    wr16(packet->data + 3, (uint16_t)x);
    wr16(packet->data + 5, (uint16_t)y);
    wr16(packet->data + 7, target_ref);
    packet->data[9] = order;
    return 1;
}

int war_packet_enqueue_idle(WarPacketState *state, uint16_t sync_id)
{
    WarPacket *packet = push_packet(state, 3);

    if (!packet) {
        return 0;
    }
    packet->data[0] = WAR_PACKET_IDLE;
    wr16(packet->data + 1, sync_id);
    state->sync_id = sync_id;
    return 1;
}

int war_packet_enqueue_save_ready(WarPacketState *state, uint32_t checksum)
{
    WarPacket *packet = push_packet(state, 7);

    if (!packet) {
        return 0;
    }
    packet->data[0] = WAR_PACKET_SAVE_READY;
    wr16(packet->data + 1, state->sync_id);
    wr32(packet->data + 3, checksum);
    return 1;
}

int war_packet_enqueue_save_ack(WarPacketState *state, uint32_t checksum)
{
    WarPacket *packet = push_packet(state, 7);

    if (!packet) {
        return 0;
    }
    packet->data[0] = WAR_PACKET_SAVE_ACK;
    wr16(packet->data + 1, state->sync_id);
    wr32(packet->data + 3, checksum);
    return 1;
}

int war_packet_enqueue_raw(WarPacketState *state, const uint8_t *data,
                            size_t size)
{
    WarPacket *packet = push_packet(state, size);

    if (!packet || !data) {
        return 0;
    }
    memcpy(packet->data, data, size);
    return 1;
}

int war_packet_take(WarPacketState *state, WarPacket *out)
{
    if (!state || !out || state->count == 0) {
        return 0;
    }
    *out = state->packets[state->head];
    state->head = (state->head + 1) % WAR_PACKET_QUEUE_SIZE;
    state->count--;
    return 1;
}

static void dispatch(WarPacketState *state, WarSim *sim, const WarPacket *packet)
{
    int i;
    uint16_t id;

    switch (packet->data[0]) {
    case WAR_PACKET_IDLE:
        id = rd16(packet->data + 1);
        if (id) {
            if (state->last_seen_id && state->last_seen_id != id) {
                state->sync_error = 1;
            }
            state->last_seen_id = id;
        }
        break;
    case WAR_PACKET_SELECTION:
        if (packet->size >= 5 && sim) {
            uint16_t indices[WAR_SIM_MAX_SELECTED];
            uint16_t count = rd16(packet->data + 3);

            if (count > WAR_SIM_MAX_SELECTED) {
                count = WAR_SIM_MAX_SELECTED;
            }
            for (i = 0; i < count; i++) {
                indices[i] = rd16(packet->data + 5 + i * 2);
            }
            war_sim_select(sim, indices, count);
        }
        break;
    case WAR_PACKET_ORDER:
        if (packet->size >= 10 && sim) {
            int16_t x = (int16_t)rd16(packet->data + 3);
            int16_t y = (int16_t)rd16(packet->data + 5);
            uint16_t target = rd16(packet->data + 7);
            uint8_t order = packet->data[9];

            war_sim_order(sim, x, y, target, order);
        }
        break;
    case WAR_PACKET_SAVE_READY:
        if (packet->size >= 7) {
            state->save_ready_checksum = rd32(packet->data + 3);
            state->save_ready_count++;
        }
        break;
    case WAR_PACKET_SAVE_ACK:
        if (packet->size >= 7) {
            state->save_ack_checksum = rd32(packet->data + 3);
            state->save_ack_count++;
        }
        break;
    case WAR_PACKET_COOP_SEL:
        if (packet->size >= 11 && sim) {
            uint8_t seat = packet->data[1] & 3u;
            uint8_t count = packet->data[2];
            uint16_t indices[WAR_SIM_MAX_SELECTED];

            if (count > WAR_SIM_MAX_SELECTED) {
                count = WAR_SIM_MAX_SELECTED;
            }
            if (packet->size >= (size_t)(11 + count * 2)) {
                for (i = 0; i < count; i++) {
                    indices[i] = rd16(packet->data + 11 + i * 2);
                }
                war_sim_select_for(sim, seat, indices, count);
            }
        }
        break;
    case WAR_PACKET_COOP_ORD:
        if (packet->size >= 17 && sim) {
            uint8_t seat = packet->data[1] & 3u;
            uint8_t order = packet->data[2];
            int16_t x = (int16_t)rd16(packet->data + 11);
            int16_t y = (int16_t)rd16(packet->data + 13);
            uint16_t target = rd16(packet->data + 15);

            war_sim_order_for(sim, seat, x, y, target, order);
        }
        break;
    default:
        break;
    }
}

int war_packet_tick(WarPacketState *state, WarSim *sim, int net_play)
{
    int processed = 0;

    if (!state) {
        return 0;
    }
    (void)net_play;
    while (state->count > 0) {
        const WarPacket *packet = &state->packets[state->head];

        dispatch(state, sim, packet);
        state->head = (state->head + 1) % WAR_PACKET_QUEUE_SIZE;
        state->count--;
        processed++;
    }
    if (state->lockstep_enabled && sim) {
        uint32_t cur_tick = sim->tick;

        for (;;) {
            int best = -1;
            int i;

            for (i = 0; i < WAR_PACKET_SCHEDULE_CAP; i++) {
                const WarScheduledPacket *sp = &state->scheduled[i];

                if (!sp->active || sp->exec_tick > cur_tick) {
                    continue;
                }
                if (best < 0) {
                    best = i;
                } else {
                    const WarScheduledPacket *bp = &state->scheduled[best];

                    if (sp->exec_tick < bp->exec_tick ||
                        (sp->exec_tick == bp->exec_tick &&
                         (sp->seat < bp->seat ||
                          (sp->seat == bp->seat && sp->seq < bp->seq)))) {
                        best = i;
                    }
                }
            }
            if (best < 0) {
                break;
            }
            dispatch(state, sim, &state->scheduled[best].packet);
            state->scheduled[best].active = 0;
            processed++;
        }
    }
    return processed;
}
