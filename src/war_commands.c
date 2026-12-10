#include "war_commands.h"

#include "war_loc.h"

#include <string.h>

#define BTN(icon_, key_, kind_, arg_) { (icon_), (key_), (kind_), (arg_) }

static const WarCommandCard human_combat = {
    3,
    {BTN(0x21, 'M', WAR_COMMAND_MOVE, 0),
     BTN(0x4f, 'S', WAR_COMMAND_STOP, 0),
     BTN(0x3f, 'A', WAR_COMMAND_ATTACK, 0)}
};

static const WarCommandCard orc_combat = {
    3,
    {BTN(0x22, 'M', WAR_COMMAND_MOVE, 0),
     BTN(0x52, 'S', WAR_COMMAND_STOP, 0),
     BTN(0x42, 'A', WAR_COMMAND_ATTACK, 0)}
};

static const WarCommandCard human_worker = {
    6,
    {BTN(0x21, 'M', WAR_COMMAND_MOVE, 0),
     BTN(0x4f, 'S', WAR_COMMAND_STOP, 0),
     BTN(0x23, 'R', WAR_COMMAND_REPAIR, 0),
     BTN(0x24, 'H', WAR_COMMAND_HARVEST, 0),
     BTN(0x25, 'B', WAR_COMMAND_BUILD, 0x35),
     BTN(0x26, 'A', WAR_COMMAND_BUILD, 0x36)}
};

static const WarCommandCard orc_worker = {
    6,
    {BTN(0x22, 'M', WAR_COMMAND_MOVE, 0),
     BTN(0x52, 'S', WAR_COMMAND_STOP, 0),
     BTN(0x23, 'R', WAR_COMMAND_REPAIR, 0),
     BTN(0x24, 'H', WAR_COMMAND_HARVEST, 0),
     BTN(0x25, 'B', WAR_COMMAND_BUILD, 0x37),
     BTN(0x26, 'A', WAR_COMMAND_BUILD, 0x38)}
};

static const WarCommandCard human_worker_carrying = {
    6,
    {BTN(0x21, 'M', WAR_COMMAND_MOVE, 0),
     BTN(0x4f, 'S', WAR_COMMAND_STOP, 0),
     BTN(0x23, 'R', WAR_COMMAND_REPAIR, 0),
     BTN(0x27, 'T', WAR_COMMAND_RETURN, 0),
     BTN(0x25, 'B', WAR_COMMAND_BUILD, 0x35),
     BTN(0x26, 'A', WAR_COMMAND_BUILD, 0x36)}
};

static const WarCommandCard orc_worker_carrying = {
    6,
    {BTN(0x22, 'M', WAR_COMMAND_MOVE, 0),
     BTN(0x52, 'S', WAR_COMMAND_STOP, 0),
     BTN(0x23, 'R', WAR_COMMAND_REPAIR, 0),
     BTN(0x27, 'T', WAR_COMMAND_RETURN, 0),
     BTN(0x25, 'B', WAR_COMMAND_BUILD, 0x37),
     BTN(0x26, 'A', WAR_COMMAND_BUILD, 0x38)}
};

static const WarCommandCard human_build_basic = {
    6,
    {BTN(0x0e, 'F', WAR_COMMAND_BUILD, 0x20),
     BTN(0x16, 'L', WAR_COMMAND_BUILD, 0x2a),
     BTN(0x10, 'B', WAR_COMMAND_BUILD, 0x22),
     BTN(0x28, 'D', WAR_COMMAND_DEMOLISH, 0),
     BTN(0, 0, WAR_COMMAND_NONE, 0),
     BTN(0x28, 'X', WAR_COMMAND_CANCEL, 0)}
};

static const WarCommandCard orc_build_basic = {
    6,
    {BTN(0x0f, 'F', WAR_COMMAND_BUILD, 0x21),
     BTN(0x17, 'L', WAR_COMMAND_BUILD, 0x2b),
     BTN(0x11, 'B', WAR_COMMAND_BUILD, 0x23),
     BTN(0x28, 'D', WAR_COMMAND_DEMOLISH, 0),
     BTN(0, 0, WAR_COMMAND_NONE, 0),
     BTN(0x28, 'X', WAR_COMMAND_CANCEL, 0)}
};

static const WarCommandCard human_build_advanced = {
    6,
    {BTN(0x1a, 'B', WAR_COMMAND_BUILD, 0x2e),
     BTN(0x1c, 'C', WAR_COMMAND_BUILD, 0x24),
     BTN(0x18, 'S', WAR_COMMAND_BUILD, 0x2c),
     BTN(0x14, 'H', WAR_COMMAND_BUILD, 0x28),
     BTN(0x12, 'T', WAR_COMMAND_BUILD, 0x26),
     BTN(0x28, 'X', WAR_COMMAND_CANCEL, 0)}
};

static const WarCommandCard orc_build_advanced = {
    6,
    {BTN(0x1b, 'B', WAR_COMMAND_BUILD, 0x2f),
     BTN(0x1d, 'C', WAR_COMMAND_BUILD, 0x25),
     BTN(0x19, 'K', WAR_COMMAND_BUILD, 0x2d),
     BTN(0x15, 'H', WAR_COMMAND_BUILD, 0x29),
     BTN(0x13, 'T', WAR_COMMAND_BUILD, 0x27),
     BTN(0x28, 'X', WAR_COMMAND_CANCEL, 0)}
};

static const WarCommandCard human_archer = {
    3,
    {BTN(0x21, 'M', WAR_COMMAND_MOVE, 0),
     BTN(0x4f, 'S', WAR_COMMAND_STOP, 0),
     BTN(0x47, 'A', WAR_COMMAND_ATTACK, 0)}
};

static const WarCommandCard orc_spearman = {
    3,
    {BTN(0x22, 'M', WAR_COMMAND_MOVE, 0),
     BTN(0x52, 'S', WAR_COMMAND_STOP, 0),
     BTN(0x4a, 'A', WAR_COMMAND_ATTACK, 0)}
};

static const WarCommandCard conjurer = {
    6,
    {BTN(0x21, 'M', WAR_COMMAND_MOVE, 0),
     BTN(0x4f, 'S', WAR_COMMAND_STOP, 0),
     BTN(0x3c, 'A', WAR_COMMAND_ATTACK, 0),
     BTN(0x30, 'T', WAR_COMMAND_SPELL, 0x19),
     BTN(0x58, 'R', WAR_COMMAND_SPELL, 0x1a),
     BTN(0x34, 'F', WAR_COMMAND_SPELL, 0x16)}
};

static const WarCommandCard warlock = {
    6,
    {BTN(0x22, 'M', WAR_COMMAND_MOVE, 0),
     BTN(0x52, 'S', WAR_COMMAND_STOP, 0),
     BTN(0x3e, 'A', WAR_COMMAND_ATTACK, 0),
     BTN(0x2d, 'R', WAR_COMMAND_SPELL, 0x18),
     BTN(0x5c, 'C', WAR_COMMAND_SPELL, 0x1b),
     BTN(0x33, 'D', WAR_COMMAND_SPELL, 0x17)}
};

static const WarCommandCard cleric = {
    6,
    {BTN(0x21, 'M', WAR_COMMAND_MOVE, 0),
     BTN(0x4f, 'S', WAR_COMMAND_STOP, 0),
     BTN(0x3b, 'A', WAR_COMMAND_ATTACK, 0),
     BTN(0x55, 'H', WAR_COMMAND_SPELL, 0x11),
     BTN(0x56, 'F', WAR_COMMAND_SPELL, 0x12),
     BTN(0x57, 'I', WAR_COMMAND_SPELL, 0x13)}
};

static const WarCommandCard necrolyte = {
    6,
    {BTN(0x22, 'M', WAR_COMMAND_MOVE, 0),
     BTN(0x52, 'S', WAR_COMMAND_STOP, 0),
     BTN(0x3d, 'A', WAR_COMMAND_ATTACK, 0),
     BTN(0x59, 'R', WAR_COMMAND_SPELL, 0x14),
     BTN(0x5a, 'D', WAR_COMMAND_SPELL, 0x12),
     BTN(0x5b, 'U', WAR_COMMAND_SPELL, 0x15)}
};

static const WarCommandCard noble = {
    2,
    {BTN(0x21, 'M', WAR_COMMAND_MOVE, 0),
     BTN(0x4f, 'S', WAR_COMMAND_STOP, 0)}
};

static const WarCommandCard cancel_only = {
    6,
    {BTN(0, 0, WAR_COMMAND_NONE, 0),
     BTN(0, 0, WAR_COMMAND_NONE, 0),
     BTN(0, 0, WAR_COMMAND_NONE, 0),
     BTN(0, 0, WAR_COMMAND_NONE, 0),
     BTN(0, 0, WAR_COMMAND_NONE, 0),
     BTN(0x28, 'X', WAR_COMMAND_CANCEL, 0)}
};

static const WarCommandCard human_barracks = {
    6,
    {BTN(0x00, 'F', WAR_COMMAND_TRAIN, 0),
     BTN(0x0a, 'A', WAR_COMMAND_TRAIN, 8),
     BTN(0x06, 'T', WAR_COMMAND_TRAIN, 4),
     BTN(0x08, 'K', WAR_COMMAND_TRAIN, 6),
     BTN(0, 0, WAR_COMMAND_NONE, 0),
     BTN(0x28, 'X', WAR_COMMAND_CANCEL, 0)}
};

static const WarCommandCard orc_barracks = {
    6,
    {BTN(0x01, 'U', WAR_COMMAND_TRAIN, 1),
     BTN(0x0b, 'S', WAR_COMMAND_TRAIN, 9),
     BTN(0x07, 'T', WAR_COMMAND_TRAIN, 5),
     BTN(0x09, 'R', WAR_COMMAND_TRAIN, 7),
     BTN(0, 0, WAR_COMMAND_NONE, 0),
     BTN(0x28, 'X', WAR_COMMAND_CANCEL, 0)}
};

static const WarCommandCard human_town_hall = {
    4,
        {BTN(0x04, 'T', WAR_COMMAND_TRAIN, 2),
         BTN(0x2a, 'R', WAR_COMMAND_ROAD, 0x34),
         BTN(0x29, 'W', WAR_COMMAND_WALL, 0x35),
         BTN(0x28, 'X', WAR_COMMAND_CANCEL, 0)}
};

static const WarCommandCard orc_town_hall = {
    4,
        {BTN(0x05, 'T', WAR_COMMAND_TRAIN, 3),
         BTN(0x2a, 'R', WAR_COMMAND_ROAD, 0x34),
         BTN(0x29, 'W', WAR_COMMAND_WALL, 0x35),
         BTN(0x28, 'X', WAR_COMMAND_CANCEL, 0)}
};

static const WarCommandCard human_church = {
    6,
    {BTN(0x0c, 'T', WAR_COMMAND_TRAIN, 0x0c),
     BTN(0x55, 'H', WAR_COMMAND_RESEARCH, 6),
     BTN(0x56, 'F', WAR_COMMAND_RESEARCH, 7),
     BTN(0x57, 'I', WAR_COMMAND_RESEARCH, 8),
     BTN(0, 0, WAR_COMMAND_NONE, 0),
     BTN(0x28, 'X', WAR_COMMAND_CANCEL, 0)}
};

static const WarCommandCard orc_temple = {
    6,
    {BTN(0x0d, 'T', WAR_COMMAND_TRAIN, 0x0d),
     BTN(0x59, 'R', WAR_COMMAND_RESEARCH, 6),
     BTN(0x5a, 'D', WAR_COMMAND_RESEARCH, 7),
     BTN(0x5b, 'U', WAR_COMMAND_RESEARCH, 8),
     BTN(0, 0, WAR_COMMAND_NONE, 0),
     BTN(0x28, 'X', WAR_COMMAND_CANCEL, 0)}
};

static const WarCommandCard human_tower = {
    6,
    {BTN(0x02, 'T', WAR_COMMAND_TRAIN, 0x0a),
     BTN(0x30, 'M', WAR_COMMAND_RESEARCH, 3),
     BTN(0x58, 'R', WAR_COMMAND_RESEARCH, 4),
     BTN(0x34, 'A', WAR_COMMAND_RESEARCH, 5),
     BTN(0, 0, WAR_COMMAND_NONE, 0),
     BTN(0x28, 'X', WAR_COMMAND_CANCEL, 0)}
};

static const WarCommandCard orc_tower = {
    6,
    {BTN(0x03, 'T', WAR_COMMAND_TRAIN, 0x0b),
     BTN(0x2d, 'M', WAR_COMMAND_RESEARCH, 3),
     BTN(0x5c, 'P', WAR_COMMAND_RESEARCH, 4),
     BTN(0x33, 'A', WAR_COMMAND_RESEARCH, 5),
     BTN(0, 0, WAR_COMMAND_NONE, 0),
     BTN(0x28, 'X', WAR_COMMAND_CANCEL, 0)}
};

static const WarCommandCard human_lumber_mill = {
    6,
    {BTN(0x48, 'U', WAR_COMMAND_RESEARCH, 0),
     BTN(0, 0, WAR_COMMAND_NONE, 0),
     BTN(0, 0, WAR_COMMAND_NONE, 0),
     BTN(0, 0, WAR_COMMAND_NONE, 0),
     BTN(0, 0, WAR_COMMAND_NONE, 0),
     BTN(0x28, 'X', WAR_COMMAND_CANCEL, 0)}
};

static const WarCommandCard orc_lumber_mill = {
    6,
    {BTN(0x4b, 'U', WAR_COMMAND_RESEARCH, 0),
     BTN(0, 0, WAR_COMMAND_NONE, 0),
     BTN(0, 0, WAR_COMMAND_NONE, 0),
     BTN(0, 0, WAR_COMMAND_NONE, 0),
     BTN(0, 0, WAR_COMMAND_NONE, 0),
     BTN(0x28, 'X', WAR_COMMAND_CANCEL, 0)}
};

static const WarCommandCard human_stable = {
    6,
    {BTN(0x4d, 'B', WAR_COMMAND_RESEARCH, 2),
     BTN(0, 0, WAR_COMMAND_NONE, 0),
     BTN(0, 0, WAR_COMMAND_NONE, 0),
     BTN(0, 0, WAR_COMMAND_NONE, 0),
     BTN(0, 0, WAR_COMMAND_NONE, 0),
     BTN(0x28, 'X', WAR_COMMAND_CANCEL, 0)}
};

static const WarCommandCard orc_kennel = {
    6,
    {BTN(0x45, 'B', WAR_COMMAND_RESEARCH, 2),
     BTN(0, 0, WAR_COMMAND_NONE, 0),
     BTN(0, 0, WAR_COMMAND_NONE, 0),
     BTN(0, 0, WAR_COMMAND_NONE, 0),
     BTN(0, 0, WAR_COMMAND_NONE, 0),
     BTN(0x28, 'X', WAR_COMMAND_CANCEL, 0)}
};

static const WarCommandCard human_blacksmith = {
    6,
    {BTN(0x40, 'W', WAR_COMMAND_RESEARCH, 1),
     BTN(0x50, 'H', WAR_COMMAND_RESEARCH, 9),
     BTN(0, 0, WAR_COMMAND_NONE, 0),
     BTN(0, 0, WAR_COMMAND_NONE, 0),
     BTN(0, 0, WAR_COMMAND_NONE, 0),
     BTN(0x28, 'X', WAR_COMMAND_CANCEL, 0)}
};

static const WarCommandCard orc_blacksmith = {
    6,
    {BTN(0x43, 'A', WAR_COMMAND_RESEARCH, 1),
     BTN(0x53, 'S', WAR_COMMAND_RESEARCH, 9),
     BTN(0, 0, WAR_COMMAND_NONE, 0),
     BTN(0, 0, WAR_COMMAND_NONE, 0),
     BTN(0, 0, WAR_COMMAND_NONE, 0),
     BTN(0x28, 'X', WAR_COMMAND_CANCEL, 0)}
};

static const WarCommandCard human_barracks_new = {
    6,
    {BTN(0x00, 'F', WAR_COMMAND_TRAIN, 0),
     BTN(0x0a, 'A', WAR_COMMAND_TRAIN, 8),
     BTN(0x06, 'T', WAR_COMMAND_TRAIN, 4),
     BTN(0x08, 'K', WAR_COMMAND_TRAIN, 6),
     BTN(0x21, 'Y', WAR_COMMAND_RALLY, 0),
     BTN(0x28, 'X', WAR_COMMAND_CANCEL, 0)}
};

static const WarCommandCard orc_barracks_new = {
    6,
    {BTN(0x01, 'U', WAR_COMMAND_TRAIN, 1),
     BTN(0x0b, 'S', WAR_COMMAND_TRAIN, 9),
     BTN(0x07, 'T', WAR_COMMAND_TRAIN, 5),
     BTN(0x09, 'R', WAR_COMMAND_TRAIN, 7),
     BTN(0x22, 'Y', WAR_COMMAND_RALLY, 0),
     BTN(0x28, 'X', WAR_COMMAND_CANCEL, 0)}
};

static const WarCommandCard human_town_hall_new = {
    6,
    {BTN(0x04, 'T', WAR_COMMAND_TRAIN, 2),
     BTN(0x2a, 'R', WAR_COMMAND_ROAD, 0x34),
     BTN(0x29, 'W', WAR_COMMAND_WALL, 0x35),
     BTN(0x28, 'X', WAR_COMMAND_CANCEL, 0),
     BTN(0x21, 'Y', WAR_COMMAND_RALLY, 0),
     BTN(0x28, 'D', WAR_COMMAND_DEMOLISH, 0)}
};

static const WarCommandCard orc_town_hall_new = {
    6,
    {BTN(0x05, 'T', WAR_COMMAND_TRAIN, 3),
     BTN(0x2a, 'R', WAR_COMMAND_ROAD, 0x34),
     BTN(0x29, 'W', WAR_COMMAND_WALL, 0x35),
     BTN(0x28, 'X', WAR_COMMAND_CANCEL, 0),
     BTN(0x22, 'Y', WAR_COMMAND_RALLY, 0),
     BTN(0x28, 'D', WAR_COMMAND_DEMOLISH, 0)}
};

static const WarCommandCard human_combat_new = {
    5,
    {BTN(0x21, 'M', WAR_COMMAND_MOVE, 0),
     BTN(0x4f, 'S', WAR_COMMAND_STOP, 0),
     BTN(0x3f, 'A', WAR_COMMAND_ATTACK, 0),
     BTN(0x56, 'E', WAR_COMMAND_EXPLORE, 0),
     BTN(0x21, 'F', WAR_COMMAND_FORM_MENU, 0x39)}
};

static const WarCommandCard orc_combat_new = {
    5,
    {BTN(0x22, 'M', WAR_COMMAND_MOVE, 0),
     BTN(0x52, 'S', WAR_COMMAND_STOP, 0),
     BTN(0x42, 'A', WAR_COMMAND_ATTACK, 0),
     BTN(0x5a, 'E', WAR_COMMAND_EXPLORE, 0),
     BTN(0x22, 'F', WAR_COMMAND_FORM_MENU, 0x39)}
};

static const WarCommandCard human_archer_new = {
    5,
    {BTN(0x21, 'M', WAR_COMMAND_MOVE, 0),
     BTN(0x4f, 'S', WAR_COMMAND_STOP, 0),
     BTN(0x47, 'A', WAR_COMMAND_ATTACK, 0),
     BTN(0x56, 'E', WAR_COMMAND_EXPLORE, 0),
     BTN(0x21, 'F', WAR_COMMAND_FORM_MENU, 0x39)}
};

static const WarCommandCard orc_spearman_new = {
    5,
    {BTN(0x22, 'M', WAR_COMMAND_MOVE, 0),
     BTN(0x52, 'S', WAR_COMMAND_STOP, 0),
     BTN(0x4a, 'A', WAR_COMMAND_ATTACK, 0),
     BTN(0x5a, 'E', WAR_COMMAND_EXPLORE, 0),
     BTN(0x22, 'F', WAR_COMMAND_FORM_MENU, 0x39)}
};

static const WarCommandCard noble_new = {
    5,
    {BTN(0x21, 'M', WAR_COMMAND_MOVE, 0),
     BTN(0x4f, 'S', WAR_COMMAND_STOP, 0),
     BTN(0x56, 'E', WAR_COMMAND_EXPLORE, 0),
     BTN(0, 0, WAR_COMMAND_NONE, 0),
     BTN(0x21, 'F', WAR_COMMAND_FORM_MENU, 0x39)}
};

static const WarCommandCard formation_submenu = {
    6,
    {BTN(0x21, '1', WAR_COMMAND_FORMATION, WAR_FORMATION_LINE),
     BTN(0x21, '2', WAR_COMMAND_FORMATION, WAR_FORMATION_BOX),
     BTN(0x21, '3', WAR_COMMAND_FORMATION, WAR_FORMATION_SPREAD),
     BTN(0, 0, WAR_COMMAND_NONE, 0),
     BTN(0, 0, WAR_COMMAND_NONE, 0),
     BTN(0x28, 'X', WAR_COMMAND_CANCEL, 0)}
};

static const WarCommandCard cancel_only_new = {
    6,
    {BTN(0, 0, WAR_COMMAND_NONE, 0),
     BTN(0, 0, WAR_COMMAND_NONE, 0),
     BTN(0, 0, WAR_COMMAND_NONE, 0),
     BTN(0, 0, WAR_COMMAND_NONE, 0),
     BTN(0x28, 'D', WAR_COMMAND_DEMOLISH, 0),
     BTN(0x28, 'X', WAR_COMMAND_CANCEL, 0)}
};

static const WarCommandCard human_lumber_mill_new = {
    6,
    {BTN(0x48, 'U', WAR_COMMAND_RESEARCH, 0),
     BTN(0, 0, WAR_COMMAND_NONE, 0),
     BTN(0, 0, WAR_COMMAND_NONE, 0),
     BTN(0, 0, WAR_COMMAND_NONE, 0),
     BTN(0x28, 'D', WAR_COMMAND_DEMOLISH, 0),
     BTN(0x28, 'X', WAR_COMMAND_CANCEL, 0)}
};

static const WarCommandCard orc_lumber_mill_new = {
    6,
    {BTN(0x4b, 'U', WAR_COMMAND_RESEARCH, 0),
     BTN(0, 0, WAR_COMMAND_NONE, 0),
     BTN(0, 0, WAR_COMMAND_NONE, 0),
     BTN(0, 0, WAR_COMMAND_NONE, 0),
     BTN(0x28, 'D', WAR_COMMAND_DEMOLISH, 0),
     BTN(0x28, 'X', WAR_COMMAND_CANCEL, 0)}
};

static const WarCommandCard human_stable_new = {
    6,
    {BTN(0x4d, 'B', WAR_COMMAND_RESEARCH, 2),
     BTN(0, 0, WAR_COMMAND_NONE, 0),
     BTN(0, 0, WAR_COMMAND_NONE, 0),
     BTN(0, 0, WAR_COMMAND_NONE, 0),
     BTN(0x28, 'D', WAR_COMMAND_DEMOLISH, 0),
     BTN(0x28, 'X', WAR_COMMAND_CANCEL, 0)}
};

static const WarCommandCard orc_kennel_new = {
    6,
    {BTN(0x45, 'B', WAR_COMMAND_RESEARCH, 2),
     BTN(0, 0, WAR_COMMAND_NONE, 0),
     BTN(0, 0, WAR_COMMAND_NONE, 0),
     BTN(0, 0, WAR_COMMAND_NONE, 0),
     BTN(0x28, 'D', WAR_COMMAND_DEMOLISH, 0),
     BTN(0x28, 'X', WAR_COMMAND_CANCEL, 0)}
};

static const WarCommandCard human_blacksmith_new = {
    6,
    {BTN(0x40, 'W', WAR_COMMAND_RESEARCH, 1),
     BTN(0x50, 'H', WAR_COMMAND_RESEARCH, 9),
     BTN(0, 0, WAR_COMMAND_NONE, 0),
     BTN(0, 0, WAR_COMMAND_NONE, 0),
     BTN(0x28, 'D', WAR_COMMAND_DEMOLISH, 0),
     BTN(0x28, 'X', WAR_COMMAND_CANCEL, 0)}
};

static const WarCommandCard orc_blacksmith_new = {
    6,
    {BTN(0x43, 'A', WAR_COMMAND_RESEARCH, 1),
     BTN(0x53, 'S', WAR_COMMAND_RESEARCH, 9),
     BTN(0, 0, WAR_COMMAND_NONE, 0),
     BTN(0, 0, WAR_COMMAND_NONE, 0),
     BTN(0x28, 'D', WAR_COMMAND_DEMOLISH, 0),
     BTN(0x28, 'X', WAR_COMMAND_CANCEL, 0)}
};

static const WarCommandCard human_church_new = {
    6,
    {BTN(0x0c, 'T', WAR_COMMAND_TRAIN, 0x0c),
     BTN(0x55, 'H', WAR_COMMAND_RESEARCH, 6),
     BTN(0x56, 'F', WAR_COMMAND_RESEARCH, 7),
     BTN(0x57, 'I', WAR_COMMAND_RESEARCH, 8),
     BTN(0x21, 'Y', WAR_COMMAND_RALLY, 0),
     BTN(0x28, 'X', WAR_COMMAND_CANCEL, 0)}
};

static const WarCommandCard orc_temple_new = {
    6,
    {BTN(0x0d, 'T', WAR_COMMAND_TRAIN, 0x0d),
     BTN(0x59, 'R', WAR_COMMAND_RESEARCH, 6),
     BTN(0x5a, 'D', WAR_COMMAND_RESEARCH, 7),
     BTN(0x5b, 'U', WAR_COMMAND_RESEARCH, 8),
     BTN(0x22, 'Y', WAR_COMMAND_RALLY, 0),
     BTN(0x28, 'X', WAR_COMMAND_CANCEL, 0)}
};

static const WarCommandCard human_tower_new = {
    6,
    {BTN(0x02, 'T', WAR_COMMAND_TRAIN, 0x0a),
     BTN(0x30, 'M', WAR_COMMAND_RESEARCH, 3),
     BTN(0x58, 'R', WAR_COMMAND_RESEARCH, 4),
     BTN(0x34, 'A', WAR_COMMAND_RESEARCH, 5),
     BTN(0x21, 'Y', WAR_COMMAND_RALLY, 0),
     BTN(0x28, 'X', WAR_COMMAND_CANCEL, 0)}
};

static const WarCommandCard orc_tower_new = {
    6,
    {BTN(0x03, 'T', WAR_COMMAND_TRAIN, 0x0b),
     BTN(0x2d, 'M', WAR_COMMAND_RESEARCH, 3),
     BTN(0x5c, 'P', WAR_COMMAND_RESEARCH, 4),
     BTN(0x33, 'A', WAR_COMMAND_RESEARCH, 5),
     BTN(0x22, 'Y', WAR_COMMAND_RALLY, 0),
     BTN(0x28, 'X', WAR_COMMAND_CANCEL, 0)}
};

static const WarCommandCard human_exp_unit = {
    6,
    {BTN(0x21, 'M', WAR_COMMAND_MOVE, 0),
     BTN(0x4f, 'S', WAR_COMMAND_STOP, 0),
     BTN(0x3f, 'A', WAR_COMMAND_ATTACK, 0),
     BTN(0x56, 'E', WAR_COMMAND_EXPLORE, 0),
     BTN(0x23, 'G', WAR_COMMAND_EXP_SPEC, 0),
     BTN(0x34, 'Q', WAR_COMMAND_EXP_SKILLS_MENU, 0x3c)}
};

static const WarCommandCard orc_exp_unit = {
    6,
    {BTN(0x22, 'M', WAR_COMMAND_MOVE, 0),
     BTN(0x52, 'S', WAR_COMMAND_STOP, 0),
     BTN(0x42, 'A', WAR_COMMAND_ATTACK, 0),
     BTN(0x5a, 'E', WAR_COMMAND_EXPLORE, 0),
     BTN(0x23, 'G', WAR_COMMAND_EXP_SPEC, 0),
     BTN(0x33, 'Q', WAR_COMMAND_EXP_SKILLS_MENU, 0x3c)}
};

static const WarCommandCard human_exp_group = {
    6,
    {BTN(0x21, 'M', WAR_COMMAND_MOVE, 0),
     BTN(0x4f, 'S', WAR_COMMAND_STOP, 0),
     BTN(0x3f, 'A', WAR_COMMAND_ATTACK, 0),
     BTN(0x56, 'E', WAR_COMMAND_EXPLORE, 0),
     BTN(0x21, 'F', WAR_COMMAND_FORM_MENU, 0x39),
     BTN(0, 0, WAR_COMMAND_NONE, 0)}
};

static const WarCommandCard orc_exp_group = {
    6,
    {BTN(0x22, 'M', WAR_COMMAND_MOVE, 0),
     BTN(0x52, 'S', WAR_COMMAND_STOP, 0),
     BTN(0x42, 'A', WAR_COMMAND_ATTACK, 0),
     BTN(0x5a, 'E', WAR_COMMAND_EXPLORE, 0),
     BTN(0x22, 'F', WAR_COMMAND_FORM_MENU, 0x39),
     BTN(0, 0, WAR_COMMAND_NONE, 0)}
};

static const WarCommandCard exp_spec_submenu = {
    6,
    {BTN(0x21, '1', WAR_COMMAND_EXP_SPEC_PICK, 1),
     BTN(0x21, '2', WAR_COMMAND_EXP_SPEC_PICK, 2),
     BTN(0x21, '3', WAR_COMMAND_EXP_SPEC_PICK, 3),
     BTN(0, 0, WAR_COMMAND_NONE, 0),
     BTN(0x28, 'T', WAR_COMMAND_EXP_RESET, 0),
     BTN(0x28, 'X', WAR_COMMAND_CANCEL, 0)}
};

static const WarCommandCard exp_skills_submenu = {
    6,
    {BTN(0x34, '1', WAR_COMMAND_EXP_ABILITY, 0),
     BTN(0, 0, WAR_COMMAND_NONE, 0),
     BTN(0x58, '2', WAR_COMMAND_EXP_ABILITY, 1),
     BTN(0, 0, WAR_COMMAND_NONE, 0),
     BTN(0x30, '3', WAR_COMMAND_EXP_ABILITY, 2),
     BTN(0x28, 'X', WAR_COMMAND_CANCEL, 0)}
};

static const WarCommandCard no_commands = {0, {BTN(0, 0, 0, 0)}};

const WarCommandCard *war_command_card_ex(uint8_t type, uint8_t owner,
                                           int building, int race,
                                           int gameplay_new)
{
    const WarCommandCard *combat =
        gameplay_new ? (race ? &orc_combat_new : &human_combat_new)
                     : (race ? &orc_combat : &human_combat);

    (void)owner;
    (void)building;
    switch (type) {
        case 0x35:
            return &human_build_basic;
        case 0x36:
            return &human_build_advanced;
        case 0x37:
            return &orc_build_basic;
        case 0x38:
            return &orc_build_advanced;
        case 0x39:
            return &formation_submenu;
        case 0x3a:
            return &exp_spec_submenu;
        case 0x3b:
            return race ? &orc_exp_group : &human_exp_group;
        case 0x3c:
            return &exp_skills_submenu;
        default:
            break;
    }
    if (!building) {
        if (gameplay_new == WAR_GAMEPLAY_NEW_EXPERIENCE &&
            war_exp_is_eligible_type(type)) {
            return race ? &orc_exp_unit : &human_exp_unit;
        }
        switch (type) {
            case 0x02:
            case 0x03:
                return race ? &orc_worker : &human_worker;
            case 0x08:
                return gameplay_new ? &human_archer_new : &human_archer;
            case 0x09:
                return gameplay_new ? &orc_spearman_new : &orc_spearman;
            case 0x0a:
                return &conjurer;
            case 0x0b:
                return &warlock;
            case 0x0c:
                return &cleric;
            case 0x0d:
                return &necrolyte;
            case 0x0e:
            case 0x10:
            case 0x32:
            case 0x33:
            case 0x34:
                return &no_commands;
            case 0x11:
            case 0x12:
                return gameplay_new ? &noble_new : &noble;
            default:
                return combat;
        }
    }
    switch (type) {
        case 0x20:
        case 0x21:
            return gameplay_new ? &cancel_only_new : &cancel_only;
        case 0x22:
            return gameplay_new ? &human_barracks_new : &human_barracks;
        case 0x23:
            return gameplay_new ? &orc_barracks_new : &orc_barracks;
        case 0x24:
            return gameplay_new ? &human_church_new : &human_church;
        case 0x25:
            return gameplay_new ? &orc_temple_new : &orc_temple;
        case 0x26:
            return gameplay_new ? &human_tower_new : &human_tower;
        case 0x27:
            return gameplay_new ? &orc_tower_new : &orc_tower;
        case 0x28:
        case 0x30:
            return gameplay_new ? &human_town_hall_new : &human_town_hall;
        case 0x29:
        case 0x31:
            return gameplay_new ? &orc_town_hall_new : &orc_town_hall;
        case 0x2a:
            return gameplay_new ? &human_lumber_mill_new : &human_lumber_mill;
        case 0x2b:
            return gameplay_new ? &orc_lumber_mill_new : &orc_lumber_mill;
        case 0x2c:
            return gameplay_new ? &human_stable_new : &human_stable;
        case 0x2d:
            return gameplay_new ? &orc_kennel_new : &orc_kennel;
        case 0x2e:
            return gameplay_new ? &human_blacksmith_new : &human_blacksmith;
        case 0x2f:
            return gameplay_new ? &orc_blacksmith_new : &orc_blacksmith;
        default:
            return &no_commands;
    }
}

const WarCommandCard *war_command_card(uint8_t type, uint8_t owner,
                                        int building, int race)
{
    return war_command_card_ex(type, owner, building, race, 0);
}

const WarCommandCard *war_command_worker_carrying_card(int race)
{
    return race ? &orc_worker_carrying : &human_worker_carrying;
}

const char *war_command_label(uint8_t kind)
{
    switch (kind) {
        case WAR_COMMAND_MOVE:
            return war_loc_get("cmd.short.move", "MOVE");
        case WAR_COMMAND_STOP:
            return war_loc_get("cmd.short.stop", "STOP");
        case WAR_COMMAND_ATTACK:
            return war_loc_get("cmd.short.attack", "ATK");
        case WAR_COMMAND_HARVEST:
            return war_loc_get("cmd.short.harvest", "HARV");
        case WAR_COMMAND_RETURN:
            return war_loc_get("cmd.short.return", "RET");
        case WAR_COMMAND_REPAIR:
            return war_loc_get("cmd.short.repair", "RPR");
        case WAR_COMMAND_BUILD:
            return war_loc_get("cmd.short.build", "BUILD");
        case WAR_COMMAND_ADVANCED:
            return war_loc_get("cmd.short.advanced", "ADV");
        case WAR_COMMAND_TRAIN:
            return war_loc_get("cmd.short.train", "TRAIN");
        case WAR_COMMAND_RESEARCH:
            return war_loc_get("cmd.short.research", "RSCH");
        case WAR_COMMAND_SPELL:
            return war_loc_get("cmd.short.spell", "SPELL");
        case WAR_COMMAND_CANCEL:
            return war_loc_get("cmd.short.cancel", "CANC");
        case WAR_COMMAND_ROAD:
            return war_loc_get("cmd.short.road", "ROAD");
        case WAR_COMMAND_WALL:
            return war_loc_get("cmd.short.wall", "WALL");
        case WAR_COMMAND_RALLY:
            return war_loc_get("cmd.short.rally", "RALLY");
        case WAR_COMMAND_EXPLORE:
            return war_loc_get("cmd.short.explore", "EXPL");
        case WAR_COMMAND_DEMOLISH:
            return war_loc_get("cmd.short.demolish", "DEMO");
        case WAR_COMMAND_FORM_MENU:
            return war_loc_get("cmd.short.form_menu", "FORM");
        case WAR_COMMAND_FORMATION:
            return war_loc_get("cmd.short.formation", "FORM");
        case WAR_COMMAND_EXP_ABILITY:
            return "ABIL";
        case WAR_COMMAND_EXP_SPEC:
        case WAR_COMMAND_EXP_SPEC_PICK:
            return "SPEC";
        case WAR_COMMAND_EXP_RESET:
            return "RSET";
        case WAR_COMMAND_EXP_SKILLS_MENU:
            return "CASTS";
        case WAR_COMMAND_EXP_AUTOCAST:
            return "AUTO";
        default:
            return "NONE";
    }
}

const char *war_command_label_text(uint8_t kind)
{
    switch (kind) {
        case WAR_COMMAND_MOVE:
            return war_loc_get("cmd.label.move", "@1m@2ove");
        case WAR_COMMAND_STOP:
            return war_loc_get("cmd.label.stop", "@1s@2top");
        case WAR_COMMAND_ATTACK:
            return war_loc_get("cmd.label.attack", "@1a@2ttack");
        case WAR_COMMAND_HARVEST:
            return war_loc_get("cmd.label.harvest", "@1h@2arvest");
        case WAR_COMMAND_RETURN:
            return war_loc_get("cmd.label.return", "@1r@2eturn");
        case WAR_COMMAND_REPAIR:
            return war_loc_get("cmd.label.repair", "@1r@2epair");
        case WAR_COMMAND_BUILD:
            return war_loc_get("cmd.label.build", "@1b@2uild");
        case WAR_COMMAND_ADVANCED:
            return war_loc_get("cmd.label.advanced", "@1a@2dvanced");
        case WAR_COMMAND_TRAIN:
            return war_loc_get("cmd.label.train", "@1t@2rain");
        case WAR_COMMAND_RESEARCH:
            return war_loc_get("cmd.label.research", "@1r@2esearch");
        case WAR_COMMAND_SPELL:
            return war_loc_get("cmd.label.spell", "@1s@2pell");
        case WAR_COMMAND_CANCEL:
            return war_loc_get("cmd.label.cancel", "@1c@2ancel");
        case WAR_COMMAND_ROAD:
            return war_loc_get("cmd.label.road", "@1r@2oad");
        case WAR_COMMAND_WALL:
            return war_loc_get("cmd.label.wall", "@1w@2all");
        case WAR_COMMAND_RALLY:
            return war_loc_get("cmd.label.rally", "rall@1y@2");
        case WAR_COMMAND_EXPLORE:
            return war_loc_get("cmd.label.explore", "@1e@2xplore");
        case WAR_COMMAND_DEMOLISH:
            return war_loc_get("cmd.label.demolish", "@1d@2emolish");
        case WAR_COMMAND_FORM_MENU:
            return war_loc_get("cmd.label.form_menu", "@1f@2ormations");
        case WAR_COMMAND_FORMATION:
            return war_loc_get("cmd.label.formation", "@1f@2ormation");
        case WAR_COMMAND_EXP_ABILITY:
            return "ability";
        case WAR_COMMAND_EXP_SPEC:
        case WAR_COMMAND_EXP_SPEC_PICK:
            return "choose @1s@2pec";
        case WAR_COMMAND_EXP_RESET:
            return "@1r@2eset spec & xp (200g)";
        case WAR_COMMAND_EXP_SKILLS_MENU:
            return "casts / @1a@2bilities";
        case WAR_COMMAND_EXP_AUTOCAST:
            return "toggle auto-cast";
        default:
            return "";
    }
}

const char *war_command_button_help_text_ex(const WarCommandButton *button,
                                            int orc, int gameplay_new)
{
    if (!button) {
        return "";
    }
    if (gameplay_new == WAR_GAMEPLAY_NEW_EXPERIENCE &&
        button->kind == WAR_COMMAND_RESEARCH &&
        button->arg >= 3 && button->arg <= 8) {
        switch (button->arg) {
        case 3:
            return orc ? war_loc_get("cmd.help.nexp.intellect_orc",
                                     "research fel @1m@2astery (+25% mana)")
                       : war_loc_get("cmd.help.nexp.intellect_hum",
                                     "research arcane @1m@2ana (+25% mana)");
        case 4:
            return orc ? war_loc_get("cmd.help.nexp.spellpwr_orc",
                                     "research fel @1p@2ower (+25% power)")
                       : war_loc_get("cmd.help.nexp.spellpwr_hum",
                                     "research spell powe@1r@2 (+25% power)");
        case 5:
            return orc ? war_loc_get("cmd.help.nexp.haste_orc",
                                     "research demonic h@1a@2ste (-20% cd)")
                       : war_loc_get("cmd.help.nexp.haste_hum",
                                     "research @1a@2rcane haste (-20% cd)");
        case 6:
            return orc ? war_loc_get("cmd.help.nexp.meditation_orc",
                                     "research da@1r@2k spirit (+regen/rage)")
                       : war_loc_get("cmd.help.nexp.meditation_hum",
                                     "research @1h@2oly spirit (+regen/rage)");
        case 7:
            return orc ? war_loc_get("cmd.help.nexp.wisdom_orc",
                                     "research bloo@1d@2 wisdom (+35% xp)")
                       : war_loc_get("cmd.help.nexp.wisdom_hum",
                                     "research @1f@2ocus wisdom (+35% xp)");
        case 8:
            return orc ? war_loc_get("cmd.help.nexp.kings_orc",
                                     "research f@1u@2ry command (+15% hp)")
                       : war_loc_get("cmd.help.nexp.kings_hum",
                                     "research k@1i@2ngs blessing (+15% hp)");
        default:
            break;
        }
    }
    if (gameplay_new == WAR_GAMEPLAY_NEW_EXPERIENCE &&
        button->kind == WAR_COMMAND_TRAIN) {
        switch (button->arg) {
        case 0:
            return war_loc_get("cmd.help.nexp.train.warrior_f",
                               "train Warrior [@1F@2]");
        case 1:
            return war_loc_get("cmd.help.nexp.train.warrior_u",
                               "train Warrior [@1U@2]");
        case 6:
            return war_loc_get("cmd.help.nexp.train.paladin_k",
                               "train Paladin [@1K@2]");
        case 7:
            return war_loc_get("cmd.help.nexp.train.paladin_r",
                               "train Paladin [@1R@2]");
        case 8:
            return war_loc_get("cmd.help.nexp.train.hunter_mm",
                               "train Hunter(Marksmanship) [@1A@2]");
        case 9:
            return war_loc_get("cmd.help.nexp.train.hunter_sv",
                               "train Hunter(Survival) [@1S@2]");
        case 0x0a:
            return war_loc_get("cmd.help.nexp.train.mage", "@1t@2rain Mage");
        case 0x0b:
            return war_loc_get("cmd.help.nexp.train.warlock",
                               "@1t@2rain Warlock");
        case 0x0c:
            return war_loc_get("cmd.help.nexp.train.priest",
                               "@1t@2rain Priest");
        case 0x0d:
            return war_loc_get("cmd.help.nexp.train.warlock_demo",
                               "@1t@2rain Warlock(Demonology)");
        default:
            break;
        }
    }
    return war_command_button_help_text_for(button, orc);
}

const char *war_command_button_help_text_for(const WarCommandButton *button,
                                             int orc)
{
    if (!button) {
        return "";
    }
    if (orc && button->kind == WAR_COMMAND_RESEARCH) {
        switch (button->arg) {
            case 3:
                return war_loc_get("cmd.help.research.minor_summoning_orc",
                                   "research @1m@2inor summoning (scorpions)");
            case 4:
                return war_loc_get("cmd.help.research.cloud_of_poison",
                                   "research cloud of @1p@2oison (aoe dot)");
            case 5:
                return war_loc_get("cmd.help.research.major_summoning_orc",
                                   "research m@1a@2jor summoning (daemon)");
            case 6:
                return war_loc_get("cmd.help.research.raise_dead",
                                   "research @1r@2aise dead (skeletons)");
            case 7:
                return war_loc_get("cmd.help.research.dark_vision",
                                   "research @1d@2ark vision (reveal map)");
            case 8:
                return war_loc_get("cmd.help.research.unholy_armor",
                                   "research @1u@2nholy armor (shield)");
            default:
                break;
        }
    }
    return war_command_button_help_text(button);
}

const char *war_command_button_help_text(const WarCommandButton *button)
{
    if (!button) {
        return "";
    }
    switch (button->kind) {
        case WAR_COMMAND_HARVEST:
            return war_loc_get("cmd.help.harvest",
                               "@1h@2arvest lumber/mine gold");
        case WAR_COMMAND_RETURN:
            return war_loc_get("cmd.help.return",
                               "return goods to @1t@2own hall");
        case WAR_COMMAND_BUILD:
            switch (button->arg) {
                case 0x35:
                case 0x37:
                    return war_loc_get("cmd.help.build.basic",
                                       "build @1b@2asic structure");
                case 0x36:
                case 0x38:
                    return war_loc_get("cmd.help.build.advanced",
                                       "build @1a@2dvanced structure");
                case 0x20:
                case 0x21:
                    return war_loc_get("cmd.help.build.farm", "build @1f@2arm");
                case 0x22:
                case 0x23:
                    return war_loc_get("cmd.help.build.barracks",
                                       "build @1b@2arracks");
                case 0x24:
                    return war_loc_get("cmd.help.build.church",
                                       "build ch@1u@2rch");
                case 0x25:
                    return war_loc_get("cmd.help.build.temple",
                                       "build t@1e@2mple");
                case 0x26:
                case 0x27:
                    return war_loc_get("cmd.help.build.tower",
                                       "build @1t@2ower");
                case 0x28:
                case 0x29:
                    return war_loc_get("cmd.help.build.town_hall",
                                       "rebuild the town @1h@2all");
                case 0x2a:
                case 0x2b:
                    return war_loc_get("cmd.help.build.lumber_mill",
                                       "build @1l@2umber mill");
                case 0x2c:
                    return war_loc_get("cmd.help.build.stable",
                                       "build @1s@2table");
                case 0x2d:
                    return war_loc_get("cmd.help.build.kennel",
                                       "build @1k@2ennel");
                case 0x2e:
                case 0x2f:
                    return war_loc_get("cmd.help.build.blacksmith",
                                       "build @1b@2lacksmith");
                default:
                    return war_loc_get("cmd.help.build.default", "@1b@2uild");
            }
        case WAR_COMMAND_TRAIN:
            switch (button->arg) {
                case 0:
                    return war_loc_get("cmd.help.train.footman",
                                       "train @1f@2ootman");
                case 1:
                    return war_loc_get("cmd.help.train.grunt", "train gr@1u@2nt");
                case 2:
                    return war_loc_get("cmd.help.train.peasant",
                                       "train @1p@2easant");
                case 3:
                    return war_loc_get("cmd.help.train.peon", "train @1p@2eon");
                case 4:
                case 5:
                    return war_loc_get("cmd.help.train.catapult",
                                       "build ca@1t@2apult");
                case 6:
                    return war_loc_get("cmd.help.train.knight",
                                       "train @1k@2night");
                case 7:
                    return war_loc_get("cmd.help.train.raider",
                                       "train @1r@2aider");
                case 8:
                    return war_loc_get("cmd.help.train.archer",
                                       "train @1a@2rcher");
                case 9:
                    return war_loc_get("cmd.help.train.spearman",
                                       "train @1s@2pearman");
                case 0x0a:
                    return war_loc_get("cmd.help.train.conjurer",
                                       "@1t@2rain conjurer");
                case 0x0b:
                    return war_loc_get("cmd.help.train.warlock",
                                       "@1t@2rain warlock");
                case 0x0c:
                    return war_loc_get("cmd.help.train.cleric",
                                       "@1t@2rain cleric");
                case 0x0d:
                    return war_loc_get("cmd.help.train.necrolyte",
                                       "@1t@2rain necrolyte");
                default:
                    return war_loc_get("cmd.help.train.default", "@1t@2rain");
            }
        case WAR_COMMAND_ROAD:
            return war_loc_get("cmd.help.road", "build @1r@2oad (+15% speed)");
        case WAR_COMMAND_WALL:
            return war_loc_get("cmd.help.wall", "build @1w@2all");
        case WAR_COMMAND_RALLY:
            return war_loc_get("cmd.help.rally", "set rall@1y@2 point");
        case WAR_COMMAND_EXPLORE:
            return war_loc_get("cmd.help.explore", "@1e@2xplore map");
        case WAR_COMMAND_DEMOLISH:
            return war_loc_get("cmd.help.demolish",
                               "@1d@2emolish structure/road/wall");
        case WAR_COMMAND_FORM_MENU:
            return war_loc_get("cmd.help.form_menu", "@1f@2ormations");
        case WAR_COMMAND_FORMATION:
            if (button->arg == WAR_FORMATION_BOX) {
                return war_loc_get("hud.status.form_box",
                                   "formation: box (@12@2)");
            }
            if (button->arg == WAR_FORMATION_SPREAD) {
                return war_loc_get("hud.status.form_spread",
                                   "formation: spread (@13@2)");
            }
            return war_loc_get("hud.status.form_line",
                               "formation: line (@11@2)");
        case WAR_COMMAND_CANCEL:
            return war_loc_get("cmd.help.cancel", "@1ESC@2 - cancel");
        case WAR_COMMAND_SPELL:
            switch (button->arg) {
                case 0x11:
                    return war_loc_get("cmd.help.spell.healing", "@1h@2ealing");
                case 0x12:
                    return war_loc_get("cmd.help.spell.far_seeing",
                                       "@1f@2ar seeing");
                case 0x13:
                    return war_loc_get("cmd.help.spell.invisibility",
                                       "@1i@2nvisibility");
                case 0x14:
                    return war_loc_get("cmd.help.spell.raise_dead",
                                       "@1r@2aise dead");
                case 0x15:
                    return war_loc_get("cmd.help.spell.unholy_armor",
                                       "@1u@2nholy armor");
                case 0x16:
                    return war_loc_get("cmd.help.spell.summon_scorpions",
                                       "summon sc@1o@2rpions");
                case 0x17:
                    return war_loc_get("cmd.help.spell.dark_vision",
                                       "@1d@2ark vision");
                case 0x18:
                    return war_loc_get("cmd.help.spell.summon_spiders",
                                       "summon spide@1r@2s");
                case 0x19:
                    return war_loc_get("cmd.help.spell.summon_water_elem",
                                       "summon @1w@2ater elemental");
                case 0x1a:
                    return war_loc_get("cmd.help.spell.rain_of_fire",
                                       "@1r@2ain of fire");
                case 0x1b:
                    return war_loc_get("cmd.help.spell.cloud_of_poison",
                                       "cloud of @1p@2oison");
                default:
                    return war_loc_get("cmd.help.spell.default", "@1s@2pell");
            }
        case WAR_COMMAND_RESEARCH:
            switch (button->arg) {
                case 0:
                    return war_loc_get("cmd.help.research.ranged",
                                       "@1u@2pgrade ranged (+2 dmg)");
                case 1:
                    return war_loc_get("cmd.help.research.melee",
                                       "upgrade melee (+2 dmg)");
                case 2:
                    return war_loc_get("cmd.help.research.mounts",
                                       "@1b@2reed mounts (+speed)");
                case 3:
                    return war_loc_get("cmd.help.research.minor_summoning",
                                       "research @1m@2inor summoning (spiders)");
                case 4:
                    return war_loc_get("cmd.help.research.rain_of_fire",
                                       "research @1r@2ain of fire (aoe dmg)");
                case 5:
                    return war_loc_get("cmd.help.research.major_summoning",
                                       "research m@1a@2jor summoning (elem.)");
                case 6:
                    return war_loc_get("cmd.help.research.healing",
                                       "research @1h@2ealing (restore hp)");
                case 7:
                    return war_loc_get("cmd.help.research.far_seeing",
                                       "research @1f@2ar seeing (reveal map)");
                case 8:
                    return war_loc_get("cmd.help.research.invisibility",
                                       "research @1i@2nvisibility (cloak unit)");
                case 9:
                    return war_loc_get("cmd.help.research.shield",
                                       "upgrade @1s@2hield (+2 armor)");
                default:
                    return war_loc_get("cmd.help.research.default",
                                       "@1r@2esearch");
            }
        default:
            return war_command_label_text(button->kind);
    }
}

int war_command_button_available(const WarSim *sim, const WarSimUnit *unit,
                                 int command_menu,
                                 const WarCommandButton *button)
{
    if (!button || button->kind == WAR_COMMAND_NONE) {
        return 0;
    }
    if (!unit) {
        return 1;
    }
    if (command_menu != 0) {
        if (button->kind == WAR_COMMAND_CANCEL) {
            return 1;
        }
        if (button->kind == WAR_COMMAND_FORMATION) {
            return sim && sim->selected_count > 1;
        }
        if (button->kind == WAR_COMMAND_BUILD) {
            return war_sim_can_build_type(sim, unit->owner, button->arg);
        }
        if (button->kind == WAR_COMMAND_EXP_SPEC_PICK) {
            WarExpClass cls = war_exp_class_for_type(unit->type);

            return war_sim_is_new_experience(sim) &&
                   war_exp_class_has_spec_choice(cls) &&
                   !unit->exp_is_skeleton && unit->type != 0x1a &&
                   unit->exp_spec == 0 && button->arg >= 1 &&
                   (int)button->arg <= war_exp_class_spec_count(cls);
        }
        if (button->kind == WAR_COMMAND_EXP_RESET) {
            WarExpClass cls = war_exp_class_for_type(unit->type);

            return war_sim_is_new_experience(sim) &&
                   !unit->exp_is_skeleton && unit->type != 0x1a &&
                   ((war_exp_class_has_spec_choice(cls) && unit->exp_spec != 0) ||
                    unit->exp_xp > 0 || unit->exp_spear_thrown != 0);
        }
        return 1;
    }
    if (war_sim_is_building(unit)) {
        if (unit->under_construction) {
            return button->kind == WAR_COMMAND_CANCEL;
        }
        if (button->kind == WAR_COMMAND_RALLY) {
            return sim && sim->gameplay_new;
        }
        if (button->kind == WAR_COMMAND_DEMOLISH) {
            return war_sim_can_demolish_unit(sim, unit);
        }
        if (unit->train_queued || unit->research_queued) {
            if (sim && sim->gameplay_new) {
                if (button->kind == WAR_COMMAND_CANCEL) {
                    return 1;
                }
            } else {
                return button->kind == WAR_COMMAND_CANCEL;
            }
        }
        if (button->kind == WAR_COMMAND_CANCEL) {
            return 0;
        }
        if (button->kind == WAR_COMMAND_TRAIN) {
            return war_sim_can_train_type(sim, unit->owner, button->arg);
        }
        if (button->kind == WAR_COMMAND_RESEARCH) {
            uint8_t cap = (button->arg >= 3 && button->arg <= 8) ? 1 : 2;
            int eff;
            int q;

            if (!sim || unit->owner >= 5 || button->arg >= 10) {
                return 0;
            }
            eff = (int)sim->upgrades[unit->owner][button->arg];
            if (unit->research_queued && unit->research_row == button->arg) {
                eff++;
            }
            for (q = 0; q < (int)unit->train_queue_count; q++) {
                if (unit->train_queue[q].kind == 1 &&
                    unit->train_queue[q].arg == button->arg) {
                    eff++;
                }
            }
            return eff < (int)cap;
        }
        return 1;
    }
    if (button->kind == WAR_COMMAND_BUILD &&
        (button->arg == 0x36 || button->arg == 0x38)) {
        return war_sim_can_build_type(sim, unit->owner, 0x24) ||
               war_sim_can_build_type(sim, unit->owner, 0x26) ||
               war_sim_can_build_type(sim, unit->owner, 0x28) ||
               war_sim_can_build_type(sim, unit->owner, 0x2c) ||
               war_sim_can_build_type(sim, unit->owner, 0x2e);
    }
    if (button->kind == WAR_COMMAND_EXP_SPEC) {
        WarExpClass cls = war_exp_class_for_type(unit->type);

        return sim && sim->gameplay_new == WAR_GAMEPLAY_NEW_EXPERIENCE &&
               !unit->exp_is_skeleton && unit->type != 0x1a &&
               war_exp_is_eligible_type(unit->type) &&
               (war_exp_class_has_spec_choice(cls) || unit->exp_xp > 0 ||
                unit->exp_spear_thrown != 0);
    }
    if (button->kind == WAR_COMMAND_EXP_SKILLS_MENU) {
        return sim && sim->gameplay_new == WAR_GAMEPLAY_NEW_EXPERIENCE &&
               sim->selected_count == 1 &&
               war_exp_is_eligible_type(unit->type);
    }
    if (button->kind == WAR_COMMAND_EXP_ABILITY ||
        button->kind == WAR_COMMAND_EXP_AUTOCAST) {
        if (!war_sim_is_new_experience(sim) ||
            !war_exp_is_eligible_type(unit->type)) {
            return 0;
        }
        if (button->arg > 0 && (unit->exp_is_skeleton || unit->type == 0x1a)) {
            return 0;
        }
        return 1;
    }
    if (button->kind == WAR_COMMAND_SPELL) {
        return war_sim_can_cast_spell(sim, unit, button->arg);
    }
    if (button->kind == WAR_COMMAND_FORM_MENU) {
        return sim && sim->selected_count > 1 && !war_sim_is_building(unit);
    }
    if (button->kind == WAR_COMMAND_CANCEL) {
        return 0;
    }
    return 1;
}

SDL_Rect war_command_slot_rect(int slot)
{
    static const int slot_x[WAR_COMMAND_SLOT_COUNT] = {2, 36, 2, 36, 2, 36};
    static const int slot_y[WAR_COMMAND_SLOT_COUNT] = {
        116, 116, 139, 139, 162, 162
    };
    SDL_Rect rect = {0, 0, 0, 0};

    if (slot < 0 || slot >= WAR_COMMAND_SLOT_COUNT) {
        return rect;
    }
    rect.x = slot_x[slot] * WAR_COMMAND_SCALE;
    rect.y = slot_y[slot] * WAR_COMMAND_SCALE;
    rect.w = WAR_COMMAND_ICON_W * WAR_COMMAND_SCALE;
    rect.h = WAR_COMMAND_ICON_H * WAR_COMMAND_SCALE;
    return rect;
}

int war_command_slot_at(int x, int y)
{
    for (int slot = 0; slot < WAR_COMMAND_SLOT_COUNT; slot++) {
        SDL_Rect rect = war_command_slot_rect(slot);

        if (x >= rect.x && x < rect.x + rect.w &&
            y >= rect.y && y < rect.y + rect.h) {
            return slot;
        }
    }
    return -1;
}

int war_command_hotkey_slot(const WarCommandCard *card, int key)
{
    if (!card || key == 0) {
        return -1;
    }
    for (int slot = 0; slot < card->count; slot++) {
        int expected = card->buttons[slot].key;

        if (expected >= 'a' && expected <= 'z') {
            expected -= 'a' - 'A';
        }
        if (key >= 'a' && key <= 'z') {
            key -= 'a' - 'A';
        }
        if (expected == key) {
            return slot;
        }
    }
    return -1;
}
