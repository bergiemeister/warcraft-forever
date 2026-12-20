#ifndef WAR_SIM_H
#define WAR_SIM_H

#include <stddef.h>
#include <stdint.h>

#include "war_experience.h"
#include "war_map.h"

#define WAR_SIM_MAX_UNITS 512
#define WAR_SIM_MAX_SELECTED 40
#define WAR_ORDER_IDLE 0
#define WAR_ORDER_STOP 2
#define WAR_ORDER_MOVE 3
#define WAR_ORDER_ATTACK 4
#define WAR_ORDER_TRAIN 5
#define WAR_ORDER_HARVEST 6
#define WAR_ORDER_RETURN 7
#define WAR_ORDER_REPAIR 8
#define WAR_ORDER_BUILD 9
#define WAR_ORDER_SPELL 10
#define WAR_ORDER_RESEARCH 11
#define WAR_ORDER_CANCEL 12
#define WAR_ORDER_RALLY 13
#define WAR_ORDER_PAUSE 14
#define WAR_ORDER_DEBUG_RES 15
#define WAR_ORDER_DEBUG_WIN 16
#define WAR_ORDER_EXPLORE 17
#define WAR_ORDER_BUILD_LINE 18
#define WAR_ORDER_DEMOLISH 19
#define WAR_ORDER_COOP_ROLES 20
#define WAR_ORDER_FORMATION 21
#define WAR_ORDER_COOP_GROUP 22
#define WAR_ORDER_EXP_CAST 23
#define WAR_ORDER_EXP_SPEC 24
#define WAR_ORDER_EXP_AUTOCAST 25
#define WAR_ORDER_EXP_RESET 26
#define WAR_ORDER_QUEUE_FLAG 0x80u

#define WAR_FORMATION_LINE 0
#define WAR_FORMATION_BOX 1
#define WAR_FORMATION_SPREAD 2
#define WAR_FORMATION_COUNT 3

#define WAR_COOP_ROLE_WORKERS 0
#define WAR_COOP_ROLE_MELEE 1
#define WAR_COOP_ROLE_RANGED 2
#define WAR_COOP_ROLE_CASTERS 3
#define WAR_COOP_ROLE_BUILDINGS 4
#define WAR_COOP_ROLE_COUNT 5

#define WAR_COOP_PERM_BOTH 0
#define WAR_COOP_PERM_P1 1
#define WAR_COOP_PERM_P2 2
#define WAR_SIM_ORDER_QUEUE_CAP 8
#define WAR_SIM_TRAIN_QUEUE_CAP 15
#define WAR_SIM_INCOME_BUCKETS 60
#define WAR_TRAIN_WORKER_TICKS 50
#define WAR_SIM_BUILD_TICKS 256
#define WAR_SIM_HARVEST_TICKS 32
#define WAR_SIM_CHOP_TICKS 64
#define WAR_SIM_GOLD_LOAD 100
#define WAR_SIM_LUMBER_LOAD 100
#define WAR_HARVEST_NONE 0
#define WAR_HARVEST_RESUME 0x08u
#define WAR_HARVEST_CARRY 0x20u
#define WAR_HARVEST_LUMBER 0x40u
#define WAR_HARVEST_GOLD 0x80u
#define WAR_SIM_TRAIN_GOLD_COST 400
#define WAR_SIM_BUILD_TARGET_FLAG 0x0100u
#define WAR_SIM_WORKER_TYPE 2
#define WAR_SIM_WORKER_TYPE_ALT 3
#define WAR_SIM_TOWN_HALL_TYPE 0x28
#define WAR_SIM_TOWN_HALL_TYPE_ALT 0x29
#define WAR_SIM_DEPOT_TYPE_A 0x30
#define WAR_SIM_DEPOT_TYPE_B 0x31
#define WAR_SIM_GOLD_MINE_TYPE 0x32
#define WAR_SIM_CORPSE_TYPE 0x33
#define WAR_SIM_ROAD_TYPE 0x34
#define WAR_SIM_WALL_TYPE 0x35

#define WAR_AI_CLASSIC 0
#define WAR_AI_EASY 1
#define WAR_AI_MEDIUM 2
#define WAR_AI_HARD 3

#define WAR_SIM_SPEED_MIN 1
#define WAR_SIM_SPEED_DEFAULT 30
#define WAR_SIM_SPEED_MAX 100
#define WAR_SIM_TICK_HZ_CLASSIC (100.0 / 3.0)

#define WAR_SIM_MAX_EFFECTS 32
#define WAR_SIM_MAX_HAZARDS 16
#define WAR_SIM_MAX_VISION 8
#define WAR_SIM_MAX_SOUND_EVENTS 16

#define WAR_SND_NONE 0
#define WAR_SND_ATTACK 1
#define WAR_SND_HIT 2
#define WAR_SND_UNIT_DIE 3
#define WAR_SND_BLDG_DESTROY 4
#define WAR_SND_BLDG_PLACE 5
#define WAR_SND_WORK_COMPLETE 6
#define WAR_SND_TRAIN_COMPLETE 7
#define WAR_SND_RESEARCH_COMPLETE 8
#define WAR_SND_SPELL_CAST 9
#define WAR_SND_CHOP 10
#define WAR_SND_UNDER_ATTACK 11

typedef struct {
    uint8_t kind;
    uint8_t unit_type;
    uint8_t owner;
    int16_t tx;
    int16_t ty;
} WarSimSoundEvent;

#define WAR_FX_NONE 0
#define WAR_FX_PROJECTILE_ARROW 1
#define WAR_FX_PROJECTILE_MAGIC 2
#define WAR_FX_PROJECTILE_BOULDER 3
#define WAR_FX_HEAL 4
#define WAR_FX_VISION 5
#define WAR_FX_INVIS 6
#define WAR_FX_UNHOLY 7
#define WAR_FX_RAISE 8
#define WAR_FX_SUMMON 9
#define WAR_FX_FIRE 10
#define WAR_FX_POISON 11
#define WAR_FX_PROJECTILE_SPEAR 12
#define WAR_FX_BLIZZARD 13
#define WAR_FX_FROST 14
#define WAR_FX_ARCANE 15
#define WAR_FX_SHADOW 16
#define WAR_FX_HOLY 17
#define WAR_FX_CHARGE 18

#define WAR_HAZARD_NONE 0
#define WAR_HAZARD_RAIN_FIRE 1
#define WAR_HAZARD_POISON_CLOUD 2
#define WAR_HAZARD_BLIZZARD 3
#define WAR_HAZARD_FLAMESTRIKE 4
#define WAR_HAZARD_RAIN_OF_FIRE_EXP 5

typedef struct {
    uint8_t active;
    uint8_t kind;
    int32_t x;
    int32_t y;
    int32_t tx;
    int32_t ty;
    uint8_t ticks;
    uint8_t total_ticks;
} WarSimEffect;

typedef struct {
    uint8_t active;
    uint8_t kind;
    uint8_t owner;
    int16_t tx;
    int16_t ty;
    uint16_t ticks;
    uint8_t tick_mod;
    uint16_t caster_ref;
} WarSimHazard;

typedef struct {
    uint8_t active;
    uint8_t owner;
    int16_t tx;
    int16_t ty;
    uint16_t ticks;
} WarSimVision;

typedef struct {
    int32_t px;
    int32_t py;
    int16_t tx;
    int16_t ty;
    int16_t dest_x;
    int16_t dest_y;
    int8_t dest_ox;
    int8_t dest_oy;
    uint8_t stuck_ticks;
    int16_t prev_tile_x;
    int16_t prev_tile_y;
    uint16_t hp;
    uint16_t anim_ip;
    uint32_t gold;
    uint16_t carry;
    uint8_t work_ticks;
    uint8_t harvest_flags;
    uint8_t carry_kind;
    int16_t harvest_x;
    int16_t harvest_y;
    uint8_t type;
    uint8_t owner;
    uint8_t order;
    uint8_t facing;
    uint8_t frame;
    uint8_t selected;
    uint8_t coop_selected_mask;
    uint8_t active;
    uint8_t under_construction;
    uint16_t target_ref;
    uint8_t attack_cooldown;
    uint8_t last_attacker;
    uint8_t train_type;
    uint8_t train_ticks;
    uint8_t train_total;
    uint8_t train_queued;
    uint8_t train_seat;
    uint8_t research_row;
    uint8_t research_ticks;
    uint8_t research_total;
    uint8_t research_queued;
    uint8_t research_seat;
    uint8_t builder_seat;
    uint8_t move_sub;
    uint8_t mana;
    uint8_t spell_id;
    uint16_t invis_ticks;
    uint16_t unholy_ticks;
    uint16_t corpse_ticks;
    uint16_t reveal_ticks;
    uint8_t reveal_owner_mask;
    uint8_t inside_mine;
    uint16_t active_miner_ref;
    uint8_t ai_flags;
    uint8_t order_queue_count;
    struct {
        uint8_t order;
        int16_t x;
        int16_t y;
        uint16_t target_ref;
    } order_queue[WAR_SIM_ORDER_QUEUE_CAP];
    uint8_t train_queue_count;
    struct {
        uint8_t kind;
        uint8_t arg;
        uint8_t seat;
    } train_queue[WAR_SIM_TRAIN_QUEUE_CAP];
    int16_t rally_x;
    int16_t rally_y;
    uint16_t rally_target_ref;
    uint8_t rally_set;
    uint8_t rally_kind;
    int16_t path_goal_x;
    int16_t path_goal_y;
    int16_t path_next_x;
    int16_t path_next_y;
    int16_t path_cur_x;
    int16_t path_cur_y;
    uint8_t path_ttl;
    uint8_t path_wp_len;
    uint8_t path_wp_idx;
    int8_t path_wp_x[8];
    int8_t path_wp_y[8];
    uint8_t yield_active;
    uint8_t yield_ticks;
    uint8_t group_speed_q10;
    uint8_t coop_group_owner;
    int32_t yield_home_px;
    int32_t yield_home_py;
    int32_t yield_wait_px;
    int32_t yield_wait_py;
    /* New Experience mode per-unit state */
    uint16_t exp_xp;
    uint8_t exp_rank;
    uint8_t exp_spec;
    uint8_t exp_is_skeleton;
    uint8_t exp_autocast;
    uint8_t exp_spear_thrown;
    uint8_t exp_arcane_stacks;
    uint16_t exp_arcane_decay_ticks;
    uint16_t exp_cd[3];
    uint16_t exp_shared_cd;
    uint16_t exp_combat_ticks;
    uint16_t exp_passive_xp_ticks;
    uint16_t exp_mana_regen_ticks;
    uint16_t exp_rage_decay_ticks;
    uint16_t exp_shield_hp;
    uint8_t exp_burn_spread_left;
    uint16_t exp_eff_ticks[WAR_EXP_EFF_COUNT];
    uint16_t exp_eff_source[WAR_EXP_EFF_COUNT];
    uint8_t exp_eff_dot_rem[WAR_EXP_EFF_COUNT];
    uint16_t exp_charge_ticks;
    uint8_t exp_cast_ab;
    uint8_t exp_pending_slot;
} WarSimUnit;

typedef struct {
    uint32_t rng_state;
    uint32_t tick;
    WarTerrain *terrain;
    const uint16_t *terrain_flags;
    uint32_t gold[5];
    uint32_t lumber[5];
    uint16_t mission_objectives;
    uint8_t upgrades[5][10];
    uint8_t ai_enabled;
    uint8_t ai_difficulty;
    uint8_t ai_difficulties[4];
    uint16_t ai_wave_timers[4];
    uint16_t ai_macro_timers[4];
    uint8_t ai_player_mask;
    uint8_t spawn_corpses;
    uint32_t disabled_train_mask;
    uint8_t team[5];
    uint8_t lan_mode;
    uint8_t gameplay_new;
    uint16_t pop_limit;
    uint32_t income_gold_per_min[5];
    uint32_t income_lumber_per_min[5];
    uint8_t income_refresh_ticks;
    uint16_t ai_retarget_timer;
    uint16_t ai_wave_timer;
    uint16_t ai_macro_timer;
    int16_t ai_attack_x;
    int16_t ai_attack_y;
    int16_t ai_home_x[5];
    int16_t ai_home_y[5];
    WarSimEffect effects[WAR_SIM_MAX_EFFECTS];
    WarSimHazard hazards[WAR_SIM_MAX_HAZARDS];
    WarSimVision visions[WAR_SIM_MAX_VISION];
    WarSimSoundEvent sound_events[WAR_SIM_MAX_SOUND_EVENTS];
    int sound_event_count;
    uint16_t under_attack_cooldown[5];
    uint16_t dead_men[5];
    uint16_t dead_buildings[5];
    uint32_t harvested_gold[5];
    uint32_t harvested_lumber[5];
    int count;
    WarSimUnit units[WAR_SIM_MAX_UNITS];
    uint16_t selected[WAR_SIM_MAX_SELECTED];
    int selected_count;
    uint8_t coop_mode;
    uint8_t local_seat;
    uint8_t paused;
    uint8_t pause_by;
    uint8_t debug_win_flag;
    uint16_t coop_selected[4][WAR_SIM_MAX_SELECTED];
    int coop_selected_count[4];
    uint8_t coop_unit_roles[WAR_COOP_ROLE_COUNT];
    uint8_t formations[4];
    uint8_t tick_cache_ready;
    int tick_mobile_count;
    int tick_mobile_idx[WAR_SIM_MAX_UNITS];
    uint8_t tick_penalty[WAR_MAP_SIZE][WAR_MAP_SIZE];
    uint8_t tick_unit_blk_stat[WAR_MAP_SIZE][WAR_MAP_SIZE];
    uint8_t tick_unit_blk_all[WAR_MAP_SIZE][WAR_MAP_SIZE];
    uint8_t explored[WAR_MAP_TILES];
    uint8_t wall_owner[WAR_MAP_TILES];
} WarSim;

int war_sim_is_building(const WarSimUnit *unit);
int war_sim_is_caster(uint8_t type);
int war_sim_is_siege(uint8_t type);
int war_sim_is_wall_tile(const WarSim *sim, int tx, int ty);
void war_sim_unit_footprint(uint8_t type, int *width, int *height);
uint16_t war_sim_unit_max_hp(uint8_t type);
uint16_t war_sim_unit_damage(const WarSim *sim, const WarSimUnit *unit);
uint8_t war_sim_unit_range(uint8_t type);
uint8_t war_sim_spell_mana_cost(uint8_t spell_id);
uint8_t war_sim_spell_research_row(uint8_t spell_id);
int war_sim_spell_is_targeted(uint8_t spell_id);
int war_sim_spell_targets_unit(uint8_t spell_id);
int war_sim_can_cast_spell(const WarSim *sim, const WarSimUnit *unit,
                           uint8_t spell_id);
void war_sim_init(WarSim *sim, uint32_t seed);
int war_sim_are_allies(const WarSim *sim, uint8_t owner_a, uint8_t owner_b);
void war_sim_set_ai_enabled(WarSim *sim, int enabled);
void war_sim_set_difficulty(WarSim *sim, uint8_t difficulty);
void war_sim_set_owner_difficulty(WarSim *sim, uint8_t owner, uint8_t difficulty);
uint8_t war_sim_ai_difficulty(const WarSim *sim, uint8_t owner);
void war_sim_set_pop_limit(WarSim *sim, uint16_t pop_limit);
void war_sim_set_gameplay_new(WarSim *sim, int gameplay_new);
int war_sim_is_new(const WarSim *sim);
int war_sim_is_new_experience(const WarSim *sim);
uint16_t war_sim_unit_max_hp_for(const WarSim *sim, const WarSimUnit *unit);
uint8_t war_sim_unit_max_resource_for(const WarSim *sim,
                                      const WarSimUnit *unit);
uint16_t war_sim_unit_max_shield_for(const WarSim *sim, const WarSimUnit *unit);
int war_sim_unit_shield_info(const WarSim *sim, const WarSimUnit *unit,
                             uint16_t *out_cur, uint16_t *out_max,
                             int *out_kind);
uint8_t war_sim_unit_range_for(const WarSim *sim, const WarSimUnit *unit);
int war_sim_has_active_aoe(const WarSim *sim, uint8_t owner, uint8_t aoe_limit_id);
int war_sim_can_cast_exp_ability(const WarSim *sim, const WarSimUnit *unit,
                                 int slot, int *out_reason);
void war_sim_init_exp_unit(const WarSim *sim, WarSimUnit *unit,
                           uint8_t is_skeleton);
void war_sim_award_xp(WarSim *sim, WarSimUnit *unit, uint16_t xp);
void war_sim_set_mission_objectives(WarSim *sim, uint16_t objectives);
void war_sim_player_income_per_min(const WarSim *sim, uint8_t owner,
                                   uint32_t *out_gold, uint32_t *out_lumber);
double war_sim_speed_hz(int speed);
void war_sim_bind_terrain(WarSim *sim, WarTerrain *terrain);
int war_sim_load_units(WarSim *sim, const WarScenarioUnits *scenario);
int war_sim_place_custom_unit(WarSim *sim, int anchor_tx, int anchor_ty,
                              uint8_t type, uint8_t owner);
int32_t war_sim_random(WarSim *sim, int id);
uint16_t war_sim_sync_id(const WarSim *sim);
uint32_t war_sim_player_gold(const WarSim *sim, uint8_t owner);
int war_sim_add_player_gold(WarSim *sim, uint8_t owner, uint32_t amount);
uint32_t war_sim_player_lumber(const WarSim *sim, uint8_t owner);
uint32_t war_sim_gold_cost(uint8_t type);
uint32_t war_sim_lumber_cost(uint8_t type);
uint32_t war_sim_research_gold_cost(const WarSim *sim, uint8_t owner,
                                    uint8_t row);
int war_sim_player_raw_food(const WarSim *sim, uint8_t owner);
int war_sim_player_food(const WarSim *sim, uint8_t owner);
int war_sim_mine_worker_stats(const WarSim *sim, int mine_index, uint8_t owner,
                              int *out_assigned, int *out_optimal);
int war_sim_player_used_food(const WarSim *sim, uint8_t owner);
int war_sim_has_building(const WarSim *sim, uint8_t owner, uint8_t type_a,
                         uint8_t type_b);
int war_sim_can_train_type(const WarSim *sim, uint8_t owner, uint8_t type);
int war_sim_can_build_type(const WarSim *sim, uint8_t owner, uint8_t type);
int war_sim_can_place_building(const WarSim *sim, uint8_t type, int x, int y);
int war_sim_can_place_building_for(const WarSim *sim, uint8_t type, int x,
                                   int y, const WarSimUnit *ignore_unit);
int war_sim_can_place_building_for_set(const WarSim *sim, uint8_t type, int x,
                                       int y, const uint16_t *ignore_indices,
                                       int ignore_count);
#define WAR_WALL_TOWN_HALL_RADIUS 14

int war_sim_can_place_road(const WarSim *sim, int x, int y);
int war_sim_can_place_wall(const WarSim *sim, uint8_t owner, int x, int y);
int war_sim_can_place_building_displacing(const WarSim *sim, uint8_t type,
                                          uint8_t owner, int x, int y);
int war_sim_can_demolish_unit(const WarSim *sim, const WarSimUnit *unit);
int war_sim_coop_unit_role(const WarSimUnit *unit);
int war_sim_coop_seat_can_control(const WarSim *sim, uint8_t seat,
                                  const WarSimUnit *unit);
void war_sim_set_coop_roles(WarSim *sim,
                            const uint8_t roles[WAR_COOP_ROLE_COUNT]);
void war_sim_select(WarSim *sim, const uint16_t *indices, int count);
void war_sim_select_for(WarSim *sim, uint8_t seat, const uint16_t *indices,
                        int count);
void war_sim_order(WarSim *sim, int16_t x, int16_t y, uint16_t target_ref,
                   uint8_t order);
void war_sim_order_for(WarSim *sim, uint8_t seat, int16_t x, int16_t y,
                       uint16_t target_ref, uint8_t order);
uint32_t war_sim_checksum(const WarSim *sim);
int war_sim_unit_train(WarSim *sim, WarSimUnit *building, uint8_t train_type);
int war_sim_unit_research(WarSim *sim, WarSimUnit *building, uint8_t row);
int war_sim_unit_build(WarSim *sim, WarSimUnit *worker, uint8_t building_type,
                       int16_t x, int16_t y);
int war_sim_unit_cast(WarSim *sim, WarSimUnit *caster, uint8_t spell_id,
                      int16_t x, int16_t y, uint16_t unit_ref);
int war_sim_unit_exp_pick_spec(WarSim *sim, WarSimUnit *unit, uint8_t spec);
int war_sim_unit_exp_cast(WarSim *sim, WarSimUnit *caster, int slot,
                          int16_t x, int16_t y, uint16_t unit_ref);
int war_sim_road_line_tiles(int x0, int y0, int x1, int y1,
                            int16_t out_x[128], int16_t out_y[128]);
void war_sim_tick(WarSim *sim);

#endif
