#include "war_experience.h"

#include <stdio.h>
#include <string.h>

#define S(sec) ((uint16_t)((sec) * WAR_EXP_TICKS_PER_SEC))

static const WarExpAbilityDef ability_defs[WAR_EXP_AB_COUNT] = {
    [WAR_EXP_AB_NONE] = {
        WAR_EXP_AB_NONE, "", "", 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        WAR_EXP_TGT_SELF, -1, 0, 0, 0x28, {120, 120, 120}
    },
    /* ======================== WARRIOR ======================== */
    [WAR_EXP_AB_CHARGE] = {
        WAR_EXP_AB_CHARGE, "Charge", "CHG", 'Q', 0, 0, 1, S(10), 5, 0,
        8, 0, S(1), WAR_EXP_TGT_ENEMY, WAR_EXP_EFF_STUN, 0, 0, 0x4d, {220, 72, 48}
    },
    [WAR_EXP_AB_SHIELD_BLOCK] = {
        WAR_EXP_AB_SHIELD_BLOCK, "Shield Block", "BLK", 'W', 1, 15, 1, S(10), 0, 0,
        50, 0, S(5), WAR_EXP_TGT_SELF, WAR_EXP_EFF_SHIELD, 0, 0, 0x50, {96, 168, 224}
    },
    [WAR_EXP_AB_THUNDER_CLAP] = {
        WAR_EXP_AB_THUNDER_CLAP, "Thunder Clap", "THN", 'R', 2, 20, 1, S(12), 0, 3,
        18, 0, S(4), WAR_EXP_TGT_INSTANT_AOE, WAR_EXP_EFF_CHILL, 0, 0, 0x34, {140, 190, 255}
    },
    [WAR_EXP_AB_ENRAGE] = {
        WAR_EXP_AB_ENRAGE, "Enrage", "ENR", 'W', 1, 20, 1, S(14), 0, 0,
        40, 0, S(6), WAR_EXP_TGT_SELF, WAR_EXP_EFF_ENRAGE, 0, 0, 0x42, {240, 64, 48}
    },
    [WAR_EXP_AB_WHIRLWIND] = {
        WAR_EXP_AB_WHIRLWIND, "Whirlwind", "WHR", 'R', 2, 30, 1, S(10), 0, 2,
        26, 0, 0, WAR_EXP_TGT_INSTANT_AOE, -1, 0, 0, 0x40, {235, 140, 56}
    },
    [WAR_EXP_AB_REND] = {
        WAR_EXP_AB_REND, "Rend", "RND", 'W', 1, 15, 1, S(8), 1, 0,
        10, 24, S(6), WAR_EXP_TGT_ENEMY, WAR_EXP_EFF_BLEED, 0, 0, 0x3f, {195, 36, 48}
    },
    [WAR_EXP_AB_BATTLE_SHOUT] = {
        WAR_EXP_AB_BATTLE_SHOUT, "Battle Shout", "SHT", 'R', 2, 20, 1, S(18), 0, 4,
        25, 0, S(12), WAR_EXP_TGT_SELF, WAR_EXP_EFF_SHOUT, 0, 0, 0x43, {235, 196, 72}
    },

    /* ======================== HUNTER: ARCHER (MARKSMAN) ======================== */
    [WAR_EXP_AB_SERPENT_STING] = {
        WAR_EXP_AB_SERPENT_STING, "Serpent Sting", "SRP", 'Q', 0, 15, 0, S(6), 5, 0,
        8, 20, S(6), WAR_EXP_TGT_ENEMY, WAR_EXP_EFF_POISON, 0, 1, 0x5c, {72, 205, 84}
    },
    [WAR_EXP_AB_AIMED_SHOT] = {
        WAR_EXP_AB_AIMED_SHOT, "Aimed Shot", "AIM", 'W', 1, 25, 0, S(6), 6, 0,
        34, 0, 0, WAR_EXP_TGT_ENEMY, -1, 0, 1, 0x48, {225, 180, 64}
    },
    [WAR_EXP_AB_MULTI_SHOT] = {
        WAR_EXP_AB_MULTI_SHOT, "Multi-Shot", "MLT", 'R', 2, 30, 0, S(6), 5, 2,
        18, 0, 0, WAR_EXP_TGT_ENEMY, -1, 0, 1, 0x47, {175, 225, 96}
    },

    /* ======================== HUNTER: SPEARMAN (SURVIVAL) ======================== */
    [WAR_EXP_AB_SPEAR_THROW] = {
        WAR_EXP_AB_SPEAR_THROW, "Spear Throw", "SPR", 'Q', 0, 10, 0, S(1), 5, 0,
        12, 20, S(6), WAR_EXP_TGT_ENEMY, WAR_EXP_EFF_POISON, 0, 0, 0x4b, {110, 210, 72}
    },
    [WAR_EXP_AB_MONGOOSE_BITE] = {
        WAR_EXP_AB_MONGOOSE_BITE, "Mongoose Bite", "MNG", 'W', 1, 15, 0, S(6), 1, 0,
        22, 0, 0, WAR_EXP_TGT_ENEMY, -1, 0, 0, 0x4a, {210, 140, 64}
    },
    [WAR_EXP_AB_LACERATE] = {
        WAR_EXP_AB_LACERATE, "Lacerate", "LAC", 'R', 2, 20, 0, S(10), 1, 0,
        12, 28, S(8), WAR_EXP_TGT_ENEMY, WAR_EXP_EFF_BLEED, 0, 0, 0x43, {205, 48, 56}
    },

    /* ======================== PALADIN ======================== */
    [WAR_EXP_AB_HOLY_LIGHT] = {
        WAR_EXP_AB_HOLY_LIGHT, "Holy Light", "HL", 'Q', 0, 25, 0, S(6), 4, 0,
        40, 0, 0, WAR_EXP_TGT_FRIENDLY, -1, 0, 0, 0x55, {245, 216, 104}
    },
    [WAR_EXP_AB_FLASH_OF_LIGHT] = {
        WAR_EXP_AB_FLASH_OF_LIGHT, "Flash Light", "FL", 'W', 1, 15, 0, S(3), 4, 0,
        24, 0, 0, WAR_EXP_TGT_FRIENDLY, -1, 0, 0, 0x55, {255, 236, 148}
    },
    [WAR_EXP_AB_HOLY_SHOCK] = {
        WAR_EXP_AB_HOLY_SHOCK, "Holy Shock", "HS", 'R', 2, 25, 0, S(8), 4, 0,
        35, 0, 0, WAR_EXP_TGT_ANY_UNIT, -1, 0, 0, 0x3b, {255, 196, 64}
    },
    [WAR_EXP_AB_DEVOTION_AURA] = {
        WAR_EXP_AB_DEVOTION_AURA, "Devotion Aura", "DEV", 'W', 1, 20, 0, S(16), 0, 4,
        4, 0, S(12), WAR_EXP_TGT_SELF, WAR_EXP_EFF_DEVOTION, 0, 0, 0x50, {140, 200, 255}
    },
    [WAR_EXP_AB_DIVINE_SHIELD] = {
        WAR_EXP_AB_DIVINE_SHIELD, "Divine Shield", "DVS", 'R', 2, 35, 0, S(24), 0, 0,
        100, 0, S(5), WAR_EXP_TGT_SELF, WAR_EXP_EFF_SHIELD, 0, 0, 0x57, {255, 240, 128}
    },
    [WAR_EXP_AB_TURN_UNDEAD] = {
        WAR_EXP_AB_TURN_UNDEAD, "Turn Undead", "TRN", 'W', 1, 20, 0, S(10), 4, 0,
        15, 0, S(4), WAR_EXP_TGT_ENEMY, WAR_EXP_EFF_FEAR, 0, 0, 0x59, {224, 188, 255}
    },
    [WAR_EXP_AB_HAMMER_OF_JUSTICE] = {
        WAR_EXP_AB_HAMMER_OF_JUSTICE, "Hammer Justice", "HMJ", 'R', 2, 25, 0, S(12), 3, 0,
        18, 0, S(3), WAR_EXP_TGT_ENEMY, WAR_EXP_EFF_STUN, 0, 0, 0x23, {255, 205, 48}
    },

    /* ======================== PRIEST ======================== */
    [WAR_EXP_AB_LESSER_HEAL] = {
        WAR_EXP_AB_LESSER_HEAL, "Lesser Heal", "LHL", 'Q', 0, 15, 0, S(3), 4, 0,
        22, 0, 0, WAR_EXP_TGT_FRIENDLY, -1, 0, 0, 0x55, {120, 232, 148}
    },
    [WAR_EXP_AB_HEAL] = {
        WAR_EXP_AB_HEAL, "Heal", "HEL", 'W', 1, 28, 0, S(5), 4, 0,
        48, 0, 0, WAR_EXP_TGT_FRIENDLY, -1, 0, 0, 0x55, {84, 240, 128}
    },
    [WAR_EXP_AB_PRAYER_OF_HEALING] = {
        WAR_EXP_AB_PRAYER_OF_HEALING, "Prayer Healing", "PRY", 'R', 2, 45, 0, S(10), 4, 3,
        30, 0, 0, WAR_EXP_TGT_FRIENDLY, -1, 0, 0, 0x3b, {180, 255, 196}
    },
    [WAR_EXP_AB_PW_SHIELD] = {
        WAR_EXP_AB_PW_SHIELD, "PW: Shield", "PWS", 'W', 1, 25, 0, S(8), 4, 0,
        45, 0, S(8), WAR_EXP_TGT_FRIENDLY, WAR_EXP_EFF_SHIELD, 0, 0, 0x5b, {235, 235, 160}
    },
    [WAR_EXP_AB_PW_FORTITUDE] = {
        WAR_EXP_AB_PW_FORTITUDE, "PW: Fortitude", "PWF", 'R', 2, 30, 0, S(14), 4, 0,
        35, 0, S(18), WAR_EXP_TGT_FRIENDLY, WAR_EXP_EFF_FORTITUDE, 0, 0, 0x50, {220, 220, 245}
    },
    [WAR_EXP_AB_SW_PAIN] = {
        WAR_EXP_AB_SW_PAIN, "SW: Pain", "SWP", 'W', 1, 20, 0, S(5), 5, 0,
        8, 32, S(8), WAR_EXP_TGT_ENEMY, WAR_EXP_EFF_SW_PAIN, 0, 0, 0x3d, {172, 72, 224}
    },
    [WAR_EXP_AB_MIND_BLAST] = {
        WAR_EXP_AB_MIND_BLAST, "Mind Blast", "MND", 'R', 2, 28, 0, S(7), 5, 0,
        38, 0, 0, WAR_EXP_TGT_ENEMY, -1, 0, 0, 0x3e, {140, 48, 205}
    },

    /* ======================== MAGE ======================== */
    [WAR_EXP_AB_FROSTBOLT] = {
        WAR_EXP_AB_FROSTBOLT, "Frostbolt", "FRB", 'Q', 0, 18, 0, S(3), 5, 0,
        22, 0, S(3), WAR_EXP_TGT_ENEMY, WAR_EXP_EFF_CHILL, 0, 0, 0x34, {88, 196, 255}
    },
    [WAR_EXP_AB_FROST_NOVA] = {
        WAR_EXP_AB_FROST_NOVA, "Frost Nova", "FNV", 'W', 1, 25, 0, S(10), 0, 3,
        15, 0, S(3), WAR_EXP_TGT_INSTANT_AOE, WAR_EXP_EFF_CHILL, 0, 0, 0x30, {136, 228, 255}
    },
    [WAR_EXP_AB_BLIZZARD] = {
        WAR_EXP_AB_BLIZZARD, "Blizzard", "BLZ", 'R', 2, 50, 0, S(14), 6, 3,
        0, 50, S(5), WAR_EXP_TGT_GROUND_AOE, WAR_EXP_EFF_CHILL, 1, 0, 0x34, {64, 160, 255}
    },
    [WAR_EXP_AB_FIREBALL] = {
        WAR_EXP_AB_FIREBALL, "Fireball", "FIR", 'W', 1, 25, 0, S(6), 5, 0,
        26, 16, S(4), WAR_EXP_TGT_ENEMY, WAR_EXP_EFF_BURN, 0, 0, 0x58, {255, 110, 40}
    },
    [WAR_EXP_AB_FLAMESTRIKE] = {
        WAR_EXP_AB_FLAMESTRIKE, "Flamestrike", "FLM", 'R', 2, 55, 0, S(14), 6, 3,
        22, 32, S(4), WAR_EXP_TGT_GROUND_AOE, WAR_EXP_EFF_BURN, 2, 0, 0x58, {255, 84, 32}
    },
    [WAR_EXP_AB_ARCANE_EXPLOSION] = {
        WAR_EXP_AB_ARCANE_EXPLOSION, "Arcane Expl.", "AEX", 'W', 1, 22, 0, S(4), 0, 3,
        24, 0, 0, WAR_EXP_TGT_INSTANT_AOE, -1, 0, 0, 0x3c, {208, 136, 255}
    },
    [WAR_EXP_AB_ARCANE_BLAST] = {
        WAR_EXP_AB_ARCANE_BLAST, "Arcane Blast", "ABL", 'R', 2, 18, 0, S(3), 5, 0,
        24, 0, S(6), WAR_EXP_TGT_ENEMY, -1, 0, 0, 0x57, {180, 96, 255}
    },

    /* ======================== WARLOCK / NECROMANCER ======================== */
    [WAR_EXP_AB_SHADOW_BOLT] = {
        WAR_EXP_AB_SHADOW_BOLT, "Shadow Bolt", "SHB", 'Q', 0, 18, 0, S(3), 5, 0,
        24, 0, 0, WAR_EXP_TGT_ENEMY, -1, 0, 0, 0x3e, {156, 72, 220}
    },
    [WAR_EXP_AB_CORRUPTION] = {
        WAR_EXP_AB_CORRUPTION, "Corruption", "COR", 'W', 1, 20, 0, S(6), 5, 0,
        0, 32, S(8), WAR_EXP_TGT_ENEMY, WAR_EXP_EFF_CORRUPTION, 0, 0, 0x5c, {128, 48, 180}
    },
    [WAR_EXP_AB_RAISE_DEAD_EXP] = {
        WAR_EXP_AB_RAISE_DEAD_EXP, "Raise Dead", "RAI", 'R', 2, 40, 0, S(12), 5, 3,
        2, 0, 0, WAR_EXP_TGT_GROUND_AOE, -1, 0, 0, 0x59, {172, 200, 160}
    },
    [WAR_EXP_AB_DRAIN_LIFE] = {
        WAR_EXP_AB_DRAIN_LIFE, "Drain Life", "DRN", 'W', 1, 25, 0, S(8), 4, 0,
        0, 24, S(4), WAR_EXP_TGT_ENEMY, WAR_EXP_EFF_DRAIN_LIFE, 0, 0, 0x3d, {84, 196, 84}
    },
    [WAR_EXP_AB_WITHER] = {
        WAR_EXP_AB_WITHER, "Wither", "WTH", 'R', 2, 28, 0, S(10), 5, 0,
        20, 0, S(7), WAR_EXP_TGT_ENEMY, WAR_EXP_EFF_WITHER, 0, 0, 0x5b, {196, 64, 168}
    },
    [WAR_EXP_AB_IGNITE] = {
        WAR_EXP_AB_IGNITE, "Ignite", "IGN", 'W', 1, 25, 0, S(10), 5, 2,
        14, 20, S(5), WAR_EXP_TGT_ENEMY, WAR_EXP_EFF_BURN, 0, 0, 0x58, {255, 136, 32}
    },
    [WAR_EXP_AB_RAIN_OF_FIRE_EXP] = {
        WAR_EXP_AB_RAIN_OF_FIRE_EXP, "Rain of Fire", "ROF", 'R', 2, 55, 0, S(14), 6, 3,
        0, 60, S(5), WAR_EXP_TGT_GROUND_AOE, WAR_EXP_EFF_BURN, 3, 0, 0x33, {245, 72, 24}
    }
};

int war_exp_is_eligible_type(uint8_t unit_type)
{
    return war_exp_class_for_type(unit_type) != WAR_EXP_CLASS_NONE;
}

WarExpClass war_exp_class_for_type(uint8_t unit_type)
{
    switch (unit_type) {
    case 0x00: /* Footman */
    case 0x01: /* Grunt */
    case 0x1a: /* Skeleton (mechanically Rank-1 Warrior) */
        return WAR_EXP_CLASS_WARRIOR;
    case 0x08: /* Archer */
        return WAR_EXP_CLASS_HUNTER_MARKSMAN;
    case 0x09: /* Spearman */
        return WAR_EXP_CLASS_HUNTER_SURVIVAL;
    case 0x06: /* Knight */
    case 0x07: /* Raider */
        return WAR_EXP_CLASS_PALADIN;
    case 0x0c: /* Cleric */
    case 0x0d: /* Necrolyte */
        return WAR_EXP_CLASS_PRIEST;
    case 0x0a: /* Conjurer */
        return WAR_EXP_CLASS_MAGE;
    case 0x0b: /* Warlock */
        return WAR_EXP_CLASS_WARLOCK;
    default:
        return WAR_EXP_CLASS_NONE;
    }
}

const char *war_exp_class_name(WarExpClass cls)
{
    switch (cls) {
    case WAR_EXP_CLASS_WARRIOR:
        return "WARRIOR";
    case WAR_EXP_CLASS_HUNTER_MARKSMAN:
        return "HUNTER";
    case WAR_EXP_CLASS_HUNTER_SURVIVAL:
        return "HUNTER";
    case WAR_EXP_CLASS_PALADIN:
        return "PALADIN";
    case WAR_EXP_CLASS_PRIEST:
        return "PRIEST";
    case WAR_EXP_CLASS_MAGE:
        return "MAGE";
    case WAR_EXP_CLASS_WARLOCK:
        return "WARLOCK";
    default:
        return "";
    }
}

int war_exp_class_has_spec_choice(WarExpClass cls)
{
    switch (cls) {
    case WAR_EXP_CLASS_WARRIOR:
    case WAR_EXP_CLASS_PALADIN:
    case WAR_EXP_CLASS_PRIEST:
    case WAR_EXP_CLASS_MAGE:
    case WAR_EXP_CLASS_WARLOCK:
        return 1;
    default:
        return 0;
    }
}

const char *war_exp_spec_name(WarExpClass cls, uint8_t spec)
{
    if (cls == WAR_EXP_CLASS_HUNTER_MARKSMAN) {
        return "MARKSMAN";
    }
    if (cls == WAR_EXP_CLASS_HUNTER_SURVIVAL) {
        return "SURVIVAL";
    }
    if (spec == 0 || spec > 3) {
        return "UNSPECCED";
    }
    switch (cls) {
    case WAR_EXP_CLASS_WARRIOR:
        return spec == 1 ? "PROTECTION" : (spec == 2 ? "FURY" : "ARMS");
    case WAR_EXP_CLASS_PALADIN:
        return spec == 1 ? "HOLY" : (spec == 2 ? "PROTECTION" : "RETRIBUTION");
    case WAR_EXP_CLASS_PRIEST:
        return spec == 1 ? "HOLY" : (spec == 2 ? "DISCIPLINE" : "SHADOW");
    case WAR_EXP_CLASS_MAGE:
        return spec == 1 ? "FROST" : (spec == 2 ? "FIRE" : "ARCANE");
    case WAR_EXP_CLASS_WARLOCK:
        return spec == 1 ? "NECROMANCER"
                         : (spec == 2 ? "AFFLICTION" : "DESTRUCTION");
    default:
        return "";
    }
}

uint8_t war_exp_spec_icon(WarExpClass cls, uint8_t spec, int orc)
{
    if (cls == WAR_EXP_CLASS_HUNTER_MARKSMAN) {
        return 0x48;
    }
    if (cls == WAR_EXP_CLASS_HUNTER_SURVIVAL) {
        return 0x4b;
    }
    switch (cls) {
    case WAR_EXP_CLASS_WARRIOR:
        if (spec == 1) {
            return orc ? 0x53 : 0x50; /* Protection: Shield */
        }
        if (spec == 2) {
            return orc ? 0x42 : 0x3f; /* Fury: Weapon */
        }
        return orc ? 0x43 : 0x40;     /* Arms: Sword/Axe */
    case WAR_EXP_CLASS_PALADIN:
        if (spec == 1) {
            return 0x55; /* Holy: Heal */
        }
        if (spec == 2) {
            return orc ? 0x53 : 0x50; /* Protection: Shield */
        }
        return 0x3b;     /* Retribution: Hammer/Mace */
    case WAR_EXP_CLASS_PRIEST:
        if (spec == 1) {
            return 0x55; /* Holy: Heal */
        }
        if (spec == 2) {
            return 0x5b; /* Discipline: Shield/Armor */
        }
        return 0x3d;     /* Shadow: Skull */
    case WAR_EXP_CLASS_MAGE:
        if (spec == 1) {
            return 0x34; /* Frost: Water/Ice */
        }
        if (spec == 2) {
            return 0x58; /* Fire: Rain of Fire */
        }
        return 0x3c;     /* Arcane: Arcane Staff */
    case WAR_EXP_CLASS_WARLOCK:
        if (spec == 1) {
            return 0x59; /* Necromancer: Raise Dead */
        }
        if (spec == 2) {
            return 0x5c; /* Affliction: Poison/Curse */
        }
        return 0x58;     /* Destruction: Fire */
    default:
        return 0x23;
    }
}

void war_exp_format_spec_tooltip(WarExpClass cls, uint8_t spec, uint8_t hotkey,
                                 char *out, size_t size)
{
    uint8_t dummy_type = 0;
    const WarExpAbilityDef *d1;
    const WarExpAbilityDef *d2;

    if (!out || size == 0) {
        return;
    }
    switch (cls) {
    case WAR_EXP_CLASS_WARRIOR:
        dummy_type = 0x00;
        break;
    case WAR_EXP_CLASS_PALADIN:
        dummy_type = 0x06;
        break;
    case WAR_EXP_CLASS_PRIEST:
        dummy_type = 0x0c;
        break;
    case WAR_EXP_CLASS_MAGE:
        dummy_type = 0x0a;
        break;
    case WAR_EXP_CLASS_WARLOCK:
        dummy_type = 0x0b;
        break;
    default:
        snprintf(out, size, "SPEC: %s", war_exp_spec_name(cls, spec));
        return;
    }
    d1 = war_exp_ability_def(war_exp_ability_for_unit(dummy_type, spec, 0, 1));
    d2 = war_exp_ability_def(war_exp_ability_for_unit(dummy_type, spec, 0, 2));
    snprintf(out, size, "%s [%c]: %s (R2), %s (R3)",
             war_exp_spec_name(cls, spec), hotkey ? (char)hotkey : '?',
             d1 ? d1->name : "-", d2 ? d2->name : "-");
}

const char *war_exp_rank_name(uint8_t rank)
{
    if (rank >= WAR_EXP_RANK_EXPERT) {
        return "EXP EXPERT";
    }
    if (rank == WAR_EXP_RANK_NORMAL) {
        return "EXP NORMAL";
    }
    return "EXP LOW";
}

const char *war_exp_rank_short(uint8_t rank)
{
    if (rank >= WAR_EXP_RANK_EXPERT) {
        return "R3";
    }
    if (rank == WAR_EXP_RANK_NORMAL) {
        return "R2";
    }
    return "R1";
}

uint8_t war_exp_rank_for_xp(uint16_t xp)
{
    if (xp >= WAR_EXP_XP_RANK3) {
        return WAR_EXP_RANK_EXPERT;
    }
    if (xp >= WAR_EXP_XP_RANK2) {
        return WAR_EXP_RANK_NORMAL;
    }
    return WAR_EXP_RANK_LOW;
}

uint16_t war_exp_xp_for_next_rank(uint8_t rank)
{
    if (rank == WAR_EXP_RANK_LOW) {
        return WAR_EXP_XP_RANK2;
    }
    if (rank == WAR_EXP_RANK_NORMAL) {
        return WAR_EXP_XP_RANK3;
    }
    return WAR_EXP_XP_RANK3;
}

uint8_t war_exp_unit_uses_rage(uint8_t unit_type)
{
    return war_exp_class_for_type(unit_type) == WAR_EXP_CLASS_WARRIOR ? 1u : 0u;
}

uint8_t war_exp_unit_max_resource(uint8_t unit_type)
{
    WarExpClass cls = war_exp_class_for_type(unit_type);

    switch (cls) {
    case WAR_EXP_CLASS_WARRIOR:
        return WAR_EXP_RAGE_MAX;
    case WAR_EXP_CLASS_PRIEST:
    case WAR_EXP_CLASS_MAGE:
    case WAR_EXP_CLASS_WARLOCK:
        return WAR_EXP_MANA_MAX_CASTER;
    case WAR_EXP_CLASS_HUNTER_MARKSMAN:
    case WAR_EXP_CLASS_HUNTER_SURVIVAL:
    case WAR_EXP_CLASS_PALADIN:
        return WAR_EXP_MANA_MAX_STANDARD;
    default:
        return 0;
    }
}

uint16_t war_exp_kill_xp_for_type(uint8_t victim_type)
{
    switch (victim_type) {
    /* Tier 1: Workers & Summoned/Raised units */
    case 0x02: /* Peasant */
    case 0x03: /* Peon */
    case 0x14: /* Spider */
    case 0x15: /* Scorpions */
    case 0x18: /* Water Elem */
    case 0x19: /* Daemon */
    case 0x1a: /* Skeleton */
    case 0x1c: /* Spider */
        return WAR_EXP_KILL_MINIMAL;
    /* Tier 2: Basic structure units */
    case 0x00: /* Footman */
    case 0x01: /* Grunt */
    case 0x08: /* Archer */
    case 0x09: /* Spearman */
    case 0x1b: /* Brigand */
        return WAR_EXP_KILL_BASIC;
    /* Tier 3: Advanced structure units */
    case 0x04: /* Catapult */
    case 0x05: /* Catapult */
    case 0x06: /* Knight */
    case 0x07: /* Raider */
    case 0x0a: /* Conjurer */
    case 0x0b: /* Warlock */
    case 0x0c: /* Cleric */
    case 0x0d: /* Necrolyte */
    case 0x13: /* Ogre */
    case 0x16: /* Slime */
    case 0x17: /* Fire Elem */
    case 0x1d: /* Ogre */
    case 0x1e: /* Slime */
    case 0x1f: /* Daemon */
        return WAR_EXP_KILL_ADVANCED;
    /* Tier 4: Hero units (prepared for future heroes) */
    case 0x0e: /* Medivh */
    case 0x0f: /* Lothar */
    case 0x11: /* Griselda */
    case 0x12: /* Garona */
        return WAR_EXP_KILL_HERO;
    default:
        return WAR_EXP_KILL_MINIMAL;
    }
}

WarExpAbilityId war_exp_ability_for_unit(uint8_t unit_type, uint8_t spec,
                                         uint8_t is_skeleton, int slot)
{
    WarExpClass cls = war_exp_class_for_type(unit_type);

    if (slot < 0 || slot >= 3 || cls == WAR_EXP_CLASS_NONE) {
        return WAR_EXP_AB_NONE;
    }
    if (is_skeleton || unit_type == 0x1a) {
        return slot == 0 ? WAR_EXP_AB_CHARGE : WAR_EXP_AB_NONE;
    }
    switch (cls) {
    case WAR_EXP_CLASS_WARRIOR:
        if (slot == 0) {
            return WAR_EXP_AB_CHARGE;
        }
        if (spec == 1) {
            return slot == 1 ? WAR_EXP_AB_SHIELD_BLOCK : WAR_EXP_AB_THUNDER_CLAP;
        }
        if (spec == 2) {
            return slot == 1 ? WAR_EXP_AB_ENRAGE : WAR_EXP_AB_WHIRLWIND;
        }
        if (spec == 3) {
            return slot == 1 ? WAR_EXP_AB_REND : WAR_EXP_AB_BATTLE_SHOUT;
        }
        return WAR_EXP_AB_NONE;
    case WAR_EXP_CLASS_HUNTER_MARKSMAN:
        if (slot == 0) {
            return WAR_EXP_AB_SERPENT_STING;
        }
        return slot == 1 ? WAR_EXP_AB_AIMED_SHOT : WAR_EXP_AB_MULTI_SHOT;
    case WAR_EXP_CLASS_HUNTER_SURVIVAL:
        if (slot == 0) {
            return WAR_EXP_AB_SPEAR_THROW;
        }
        return slot == 1 ? WAR_EXP_AB_MONGOOSE_BITE : WAR_EXP_AB_LACERATE;
    case WAR_EXP_CLASS_PALADIN:
        if (slot == 0) {
            return WAR_EXP_AB_HOLY_LIGHT;
        }
        if (spec == 1) {
            return slot == 1 ? WAR_EXP_AB_FLASH_OF_LIGHT : WAR_EXP_AB_HOLY_SHOCK;
        }
        if (spec == 2) {
            return slot == 1 ? WAR_EXP_AB_DEVOTION_AURA : WAR_EXP_AB_DIVINE_SHIELD;
        }
        if (spec == 3) {
            return slot == 1 ? WAR_EXP_AB_TURN_UNDEAD : WAR_EXP_AB_HAMMER_OF_JUSTICE;
        }
        return WAR_EXP_AB_NONE;
    case WAR_EXP_CLASS_PRIEST:
        if (slot == 0) {
            return WAR_EXP_AB_LESSER_HEAL;
        }
        if (spec == 1) {
            return slot == 1 ? WAR_EXP_AB_HEAL : WAR_EXP_AB_PRAYER_OF_HEALING;
        }
        if (spec == 2) {
            return slot == 1 ? WAR_EXP_AB_PW_SHIELD : WAR_EXP_AB_PW_FORTITUDE;
        }
        if (spec == 3) {
            return slot == 1 ? WAR_EXP_AB_SW_PAIN : WAR_EXP_AB_MIND_BLAST;
        }
        return WAR_EXP_AB_NONE;
    case WAR_EXP_CLASS_MAGE:
        if (slot == 0) {
            return WAR_EXP_AB_FROSTBOLT;
        }
        if (spec == 1) {
            return slot == 1 ? WAR_EXP_AB_FROST_NOVA : WAR_EXP_AB_BLIZZARD;
        }
        if (spec == 2) {
            return slot == 1 ? WAR_EXP_AB_FIREBALL : WAR_EXP_AB_FLAMESTRIKE;
        }
        if (spec == 3) {
            return slot == 1 ? WAR_EXP_AB_ARCANE_EXPLOSION : WAR_EXP_AB_ARCANE_BLAST;
        }
        return WAR_EXP_AB_NONE;
    case WAR_EXP_CLASS_WARLOCK:
        if (slot == 0) {
            return WAR_EXP_AB_SHADOW_BOLT;
        }
        if (spec == 1) {
            return slot == 1 ? WAR_EXP_AB_CORRUPTION : WAR_EXP_AB_RAISE_DEAD_EXP;
        }
        if (spec == 2) {
            return slot == 1 ? WAR_EXP_AB_DRAIN_LIFE : WAR_EXP_AB_WITHER;
        }
        if (spec == 3) {
            return slot == 1 ? WAR_EXP_AB_IGNITE : WAR_EXP_AB_RAIN_OF_FIRE_EXP;
        }
        return WAR_EXP_AB_NONE;
    default:
        return WAR_EXP_AB_NONE;
    }
}

const WarExpAbilityDef *war_exp_ability_def(WarExpAbilityId id)
{
    if ((int)id <= 0 || id >= WAR_EXP_AB_COUNT) {
        return NULL;
    }
    return &ability_defs[id];
}

uint8_t war_exp_effective_mana_cost(const WarExpAbilityDef *def,
                                    uint8_t arcane_stacks)
{
    uint32_t c;

    if (!def) {
        return 0;
    }
    c = def->cost;
    if (def->id == WAR_EXP_AB_ARCANE_BLAST && arcane_stacks > 0) {
        uint8_t s = arcane_stacks > WAR_EXP_ARCANE_STACK_MAX
                        ? WAR_EXP_ARCANE_STACK_MAX
                        : arcane_stacks;
        c = (c * (100u + (uint32_t)s * WAR_EXP_ARCANE_STACK_BONUS_PCT) + 50u) /
            100u;
    }
    if (c > 250u) {
        c = 250u;
    }
    return (uint8_t)c;
}

uint16_t war_exp_effective_power(const WarExpAbilityDef *def,
                                 uint8_t arcane_stacks)
{
    uint32_t p;

    if (!def) {
        return 0;
    }
    p = def->power;
    if (def->id == WAR_EXP_AB_ARCANE_BLAST && arcane_stacks > 0) {
        uint8_t s = arcane_stacks > WAR_EXP_ARCANE_STACK_MAX
                        ? WAR_EXP_ARCANE_STACK_MAX
                        : arcane_stacks;
        p = (p * (100u + (uint32_t)s * WAR_EXP_ARCANE_STACK_BONUS_PCT) + 50u) /
            100u;
    }
    return (uint16_t)p;
}

void war_exp_format_ability_tooltip(const WarExpAbilityDef *def,
                                    uint8_t arcane_stacks, int autocast_on,
                                    int locked_rank, int need_spec,
                                    int aoe_busy, int spear_done,
                                    char *out, size_t size)
{
    char eff_buf[40];
    char dur_buf[24];
    char extra_buf[24];
    uint8_t cost;
    uint16_t pwr;
    int cd_s;
    int dur_s;

    if (!out || size == 0) {
        return;
    }
    out[0] = '\0';
    if (!def) {
        return;
    }
    if (need_spec) {
        snprintf(out, size, "CHOOSE SPEC FIRST ([G])");
        return;
    }
    if (locked_rank) {
        snprintf(out, size, "%s - NEED %s", def->name,
                 war_exp_rank_name(def->rank_req));
        return;
    }
    if (spear_done) {
        snprintf(out, size, "%s - MELEE MODE (USED)", def->name);
        return;
    }
    if (aoe_busy) {
        snprintf(out, size, "%s - 1 CASTER LIMIT", def->name);
        return;
    }
    cost = war_exp_effective_mana_cost(def, arcane_stacks);
    pwr = war_exp_effective_power(def, arcane_stacks);
    cd_s = (def->cd_ticks + WAR_EXP_TICKS_PER_SEC / 2) / WAR_EXP_TICKS_PER_SEC;
    dur_s = (def->dur_ticks + WAR_EXP_TICKS_PER_SEC / 2) / WAR_EXP_TICKS_PER_SEC;

    if (def->id == WAR_EXP_AB_RAISE_DEAD_EXP) {
        snprintf(eff_buf, sizeof(eff_buf), "RAISE %u", (unsigned)pwr);
    } else if (def->id == WAR_EXP_AB_SHIELD_BLOCK) {
        snprintf(eff_buf, sizeof(eff_buf), "-%u%% DMG", (unsigned)pwr);
    } else if (def->id == WAR_EXP_AB_ENRAGE) {
        snprintf(eff_buf, sizeof(eff_buf), "+%u%% DMG", (unsigned)pwr);
    } else if (def->id == WAR_EXP_AB_BATTLE_SHOUT) {
        snprintf(eff_buf, sizeof(eff_buf), "+%u%% ALLY", (unsigned)pwr);
    } else if (def->id == WAR_EXP_AB_DEVOTION_AURA) {
        snprintf(eff_buf, sizeof(eff_buf), "+%u ARM", (unsigned)pwr);
    } else if (def->id == WAR_EXP_AB_DIVINE_SHIELD) {
        snprintf(eff_buf, sizeof(eff_buf), "IMMUNE");
    } else if (def->id == WAR_EXP_AB_PW_SHIELD) {
        snprintf(eff_buf, sizeof(eff_buf), "ABS:%u", (unsigned)pwr);
    } else if (def->id == WAR_EXP_AB_PW_FORTITUDE) {
        snprintf(eff_buf, sizeof(eff_buf), "+%u%% HP", (unsigned)pwr);
    } else if (def->id == WAR_EXP_AB_HOLY_LIGHT ||
               def->id == WAR_EXP_AB_FLASH_OF_LIGHT ||
               def->id == WAR_EXP_AB_LESSER_HEAL ||
               def->id == WAR_EXP_AB_HEAL ||
               def->id == WAR_EXP_AB_PRAYER_OF_HEALING) {
        snprintf(eff_buf, sizeof(eff_buf), "HEAL:%u", (unsigned)pwr);
    } else if (def->id == WAR_EXP_AB_HOLY_SHOCK) {
        snprintf(eff_buf, sizeof(eff_buf), "H:%u/D:28", (unsigned)pwr);
    } else if (def->id == WAR_EXP_AB_DRAIN_LIFE) {
        snprintf(eff_buf, sizeof(eff_buf), "DRN:%u", (unsigned)def->dot_power);
    } else if (def->dot_power > 0 && pwr > 0) {
        snprintf(eff_buf, sizeof(eff_buf), "DMG:%u+%u", (unsigned)pwr,
                 (unsigned)def->dot_power);
    } else if (def->dot_power > 0) {
        snprintf(eff_buf, sizeof(eff_buf), "DOT:%u", (unsigned)def->dot_power);
    } else {
        snprintf(eff_buf, sizeof(eff_buf), "DMG:%u", (unsigned)pwr);
    }

    if (dur_s > 0) {
        snprintf(dur_buf, sizeof(dur_buf), " %dS", dur_s);
    } else {
        dur_buf[0] = '\0';
    }
    if (def->id == WAR_EXP_AB_CHARGE) {
        snprintf(extra_buf, sizeof(extra_buf), "+%dR", WAR_EXP_RAGE_CHARGE_GAIN);
    } else {
        snprintf(extra_buf, sizeof(extra_buf), "%c%u",
                 def->is_rage ? 'R' : 'M', (unsigned)cost);
    }

    snprintf(out, size, "%s [%c] %s %s%s CD:%dS %s",
             def->name, def->hotkey ? (char)def->hotkey : '?',
             extra_buf, eff_buf, dur_buf, cd_s,
             autocast_on ? "A:ON" : "A:OFF");
}

const char *war_exp_effect_short(WarExpEffectId eff)
{
    switch (eff) {
    case WAR_EXP_EFF_BURN:
        return "BRN";
    case WAR_EXP_EFF_BLEED:
        return "BLD";
    case WAR_EXP_EFF_POISON:
        return "PSN";
    case WAR_EXP_EFF_CORRUPTION:
        return "COR";
    case WAR_EXP_EFF_SW_PAIN:
        return "SWP";
    case WAR_EXP_EFF_CHILL:
        return "CHL";
    case WAR_EXP_EFF_SHIELD:
        return "SHD";
    case WAR_EXP_EFF_STUN:
        return "STN";
    case WAR_EXP_EFF_FORTITUDE:
        return "FRT";
    case WAR_EXP_EFF_SHOUT:
        return "SHT";
    case WAR_EXP_EFF_ENRAGE:
        return "ENR";
    case WAR_EXP_EFF_DEVOTION:
        return "DEV";
    case WAR_EXP_EFF_WITHER:
        return "WTH";
    case WAR_EXP_EFF_FEAR:
        return "FER";
    case WAR_EXP_EFF_SPIRIT_TAP:
        return "SPT";
    case WAR_EXP_EFF_DRAIN_LIFE:
        return "DRN";
    default:
        return "";
    }
}

void war_exp_effect_color(WarExpEffectId eff, uint8_t *r, uint8_t *g,
                          uint8_t *b)
{
    uint8_t cr = 200;
    uint8_t cg = 200;
    uint8_t cb = 200;

    switch (eff) {
    case WAR_EXP_EFF_BURN:
        cr = 255; cg = 110; cb = 32; break;
    case WAR_EXP_EFF_BLEED:
        cr = 220; cg = 32; cb = 48; break;
    case WAR_EXP_EFF_POISON:
        cr = 64; cg = 224; cb = 72; break;
    case WAR_EXP_EFF_CORRUPTION:
        cr = 148; cg = 64; cb = 216; break;
    case WAR_EXP_EFF_SW_PAIN:
        cr = 188; cg = 88; cb = 240; break;
    case WAR_EXP_EFF_CHILL:
        cr = 88; cg = 204; cb = 255; break;
    case WAR_EXP_EFF_SHIELD:
        cr = 255; cg = 232; cb = 96; break;
    case WAR_EXP_EFF_STUN:
        cr = 255; cg = 208; cb = 40; break;
    case WAR_EXP_EFF_FORTITUDE:
        cr = 236; cg = 236; cb = 255; break;
    case WAR_EXP_EFF_SHOUT:
        cr = 245; cg = 184; cb = 56; break;
    case WAR_EXP_EFF_ENRAGE:
        cr = 255; cg = 56; cb = 48; break;
    case WAR_EXP_EFF_DEVOTION:
        cr = 136; cg = 204; cb = 255; break;
    case WAR_EXP_EFF_WITHER:
        cr = 224; cg = 64; cb = 176; break;
    case WAR_EXP_EFF_FEAR:
        cr = 216; cg = 152; cb = 255; break;
    case WAR_EXP_EFF_SPIRIT_TAP:
        cr = 96; cg = 245; cb = 224; break;
    case WAR_EXP_EFF_DRAIN_LIFE:
        cr = 84; cg = 220; cb = 112; break;
    default:
        break;
    }
    if (r) {
        *r = cr;
    }
    if (g) {
        *g = cg;
    }
    if (b) {
        *b = cb;
    }
}

int war_exp_effect_is_debuff(WarExpEffectId eff)
{
    switch (eff) {
    case WAR_EXP_EFF_BURN:
    case WAR_EXP_EFF_BLEED:
    case WAR_EXP_EFF_POISON:
    case WAR_EXP_EFF_CORRUPTION:
    case WAR_EXP_EFF_SW_PAIN:
    case WAR_EXP_EFF_CHILL:
    case WAR_EXP_EFF_STUN:
    case WAR_EXP_EFF_WITHER:
    case WAR_EXP_EFF_FEAR:
    case WAR_EXP_EFF_DRAIN_LIFE:
        return 1;
    default:
        return 0;
    }
}

int war_exp_is_undead_type(uint8_t unit_type)
{
    return unit_type == 0x07 || /* Orc Raider (with Undead rider) */
           unit_type == 0x0b || /* Warlock */
           unit_type == 0x0d || /* Necrolyte */
           unit_type == 0x1a || /* Skeleton */
           unit_type == 0x19 || /* Daemon */
           unit_type == 0x1f;
}
