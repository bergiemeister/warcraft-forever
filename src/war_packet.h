#ifndef WAR_PACKET_H
#define WAR_PACKET_H

#include <stddef.h>
#include <stdint.h>

#include "war_sim.h"

#define WAR_PACKET_MAX_SIZE 128
#define WAR_PACKET_QUEUE_SIZE 16
#define WAR_PACKET_HISTORY_SIZE 32
#define WAR_PACKET_SCHEDULE_CAP 64
#define WAR_NET_INPUT_DELAY 5u
#define WAR_NET_LOCKSTEP_LEAD 4u

#define WAR_PACKET_IDLE 1
#define WAR_PACKET_SELECTION 3
#define WAR_PACKET_ORDER 9
#define WAR_PACKET_SAVE_READY 5
#define WAR_PACKET_SAVE_ACK 6
#define WAR_PACKET_COOP_SEL 10
#define WAR_PACKET_COOP_ORD 11
#define WAR_PACKET_TICK_SYNC 12

typedef struct {
    uint8_t data[WAR_PACKET_MAX_SIZE];
    size_t size;
} WarPacket;

typedef struct {
    WarPacket packet;
    uint32_t exec_tick;
    uint32_t seq;
    uint8_t seat;
    uint8_t active;
} WarScheduledPacket;

typedef struct {
    WarPacket packets[WAR_PACKET_QUEUE_SIZE];
    int head;
    int count;
    uint16_t sync_id;
    uint16_t last_seen_id;
    int sync_error;
    uint32_t save_ready_checksum;
    uint32_t save_ack_checksum;
    int save_ready_count;
    int save_ack_count;
    uint8_t lockstep_enabled;
    uint8_t local_seat;
    uint8_t match_epoch;
    uint32_t current_tick;
    uint32_t local_seq;
    uint32_t peer_ack_seq;
    uint32_t peer_last_seq;
    uint32_t peer_remote_seq;
    uint32_t peer_tick;
    uint32_t peer_hash;
    uint32_t peer_hash_tick;
    uint32_t peer_seen_count;
    WarScheduledPacket scheduled[WAR_PACKET_SCHEDULE_CAP];
    WarPacket out_history[WAR_PACKET_HISTORY_SIZE];
    uint32_t out_seq[WAR_PACKET_HISTORY_SIZE];
} WarPacketState;

void war_packet_init(WarPacketState *state);
void war_packet_enable_lockstep(WarPacketState *state, uint8_t local_seat);
void war_packet_set_epoch(WarPacketState *state, uint8_t epoch);
int war_packet_lockstep_can_advance(const WarPacketState *state,
                                    uint32_t sim_tick);
int war_packet_build_tick_sync(const WarPacketState *state, uint32_t sim_tick,
                               uint32_t sim_hash, WarPacket *out);
int war_packet_ingest_net(WarPacketState *state, const uint8_t *data,
                          size_t size);
int war_packet_unacked_collect(const WarPacketState *state, WarPacket *out,
                               int cap);
int war_packet_enqueue_selection(WarPacketState *state,
                                 const uint16_t *indices, int count);
int war_packet_enqueue_order(WarPacketState *state, int16_t x, int16_t y,
                             uint16_t target_ref, uint8_t order);
int war_packet_enqueue_idle(WarPacketState *state, uint16_t sync_id);
int war_packet_enqueue_save_ready(WarPacketState *state, uint32_t checksum);
int war_packet_enqueue_save_ack(WarPacketState *state, uint32_t checksum);
int war_packet_enqueue_raw(WarPacketState *state, const uint8_t *data,
                           size_t size);
int war_packet_take(WarPacketState *state, WarPacket *out);
int war_packet_tick(WarPacketState *state, WarSim *sim, int net_play);

#endif
