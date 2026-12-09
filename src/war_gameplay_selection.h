#ifndef WAR_GAMEPLAY_SELECTION_H
#define WAR_GAMEPLAY_SELECTION_H

#include "war_commands.h"
#include "war_gameplay.h"

const WarCommandCard *war_gameplay_active_card(const WarGameplay *gameplay);
void war_gameplay_selection_begin(WarGameplay *gameplay, int x, int y);
void war_gameplay_selection_begin_ex(WarGameplay *gameplay, int x, int y,
                                     int additive);
void war_gameplay_selection_add_unit(WarGameplay *gameplay, int index);
int war_gameplay_find_unit_at_point(const WarGameplay *gameplay, int x, int y);
void war_gameplay_selection_move(WarGameplay *gameplay, int x, int y);
void war_gameplay_selection_finish(WarGameplay *gameplay);
void war_gameplay_selection_test(WarGameplay *gameplay, const char *mode);
int war_gameplay_find_command_target(const WarGameplay *gameplay, int x, int y);
int war_gameplay_find_gold_mine_target(const WarGameplay *gameplay, int x, int y);
int war_gameplay_find_lumber_tile(const WarGameplay *gameplay, int x, int y,
                                  int *tile_x, int *tile_y);
void war_gameplay_issue_order(WarGameplay *gameplay, int x, int y);
void war_gameplay_issue_order_ex(WarGameplay *gameplay, int x, int y,
                                 int queued);
void war_gameplay_issue_order_forced(WarGameplay *gameplay, int x, int y,
                                     uint8_t order);
void war_gameplay_issue_order_forced_ex(WarGameplay *gameplay, int x, int y,
                                        uint8_t order, int queued);
int war_gameplay_exp_trigger_ability(WarGameplay *gameplay, int ab_slot,
                                     int slot);

#endif
