#ifndef WAR_COMMANDS_H
#define WAR_COMMANDS_H

#include <SDL.h>

#include <stddef.h>
#include <stdint.h>

#include "war_sim.h"

#define WAR_COMMAND_SLOT_COUNT 6
#define WAR_COMMAND_ICON_W 32
#define WAR_COMMAND_ICON_H 23
#define WAR_COMMAND_SCALE 2

typedef enum {
    WAR_COMMAND_NONE = 0,
    WAR_COMMAND_STOP = 2,
    WAR_COMMAND_MOVE = 3,
    WAR_COMMAND_ATTACK = 4,
    WAR_COMMAND_HARVEST = 10,
    WAR_COMMAND_RETURN = 11,
    WAR_COMMAND_REPAIR = 14,
    WAR_COMMAND_BUILD = 20,
    WAR_COMMAND_ADVANCED = 21,
    WAR_COMMAND_TRAIN = 22,
    WAR_COMMAND_RESEARCH = 23,
    WAR_COMMAND_SPELL = 24,
    WAR_COMMAND_CANCEL = 25,
    WAR_COMMAND_ROAD = 26,
    WAR_COMMAND_WALL = 27,
    WAR_COMMAND_RALLY = 28,
    WAR_COMMAND_EXPLORE = 29,
    WAR_COMMAND_DEMOLISH = 30,
    WAR_COMMAND_FORM_MENU = 31,
    WAR_COMMAND_FORMATION = 32,
    WAR_COMMAND_EXP_ABILITY = 33,
    WAR_COMMAND_EXP_SPEC = 34,
    WAR_COMMAND_EXP_SPEC_PICK = 35,
    WAR_COMMAND_EXP_RESET = 36,
    WAR_COMMAND_EXP_SKILLS_MENU = 37,
    WAR_COMMAND_EXP_AUTOCAST = 38
} WarCommandKind;

typedef struct {
    uint8_t icon;
    uint8_t key;
    uint8_t kind;
    uint8_t arg;
} WarCommandButton;

typedef struct {
    uint8_t count;
    WarCommandButton buttons[WAR_COMMAND_SLOT_COUNT];
} WarCommandCard;

const WarCommandCard *war_command_card(uint8_t type, uint8_t owner,
                                        int building, int race);
const WarCommandCard *war_command_card_ex(uint8_t type, uint8_t owner,
                                           int building, int race,
                                           int gameplay_new);
const WarCommandCard *war_command_worker_carrying_card(int race);
const char *war_command_label(uint8_t kind);
const char *war_command_label_text(uint8_t kind);
const char *war_command_button_help_text(const WarCommandButton *button);
const char *war_command_button_help_text_for(const WarCommandButton *button,
                                             int orc);
const char *war_command_button_help_text_ex(const WarCommandButton *button,
                                            int orc, int gameplay_new);
int war_command_button_available(const WarSim *sim, const WarSimUnit *unit,
                                 int command_menu,
                                 const WarCommandButton *button);
SDL_Rect war_command_slot_rect(int slot);
int war_command_slot_at(int x, int y);
int war_command_hotkey_slot(const WarCommandCard *card, int key);

#endif
