#ifndef WAR_EXPERIENCE_H
#define WAR_EXPERIENCE_H

#include <stddef.h>
#include <stdint.h>

#define WAR_GAMEPLAY_CLASSIC 0
#define WAR_GAMEPLAY_NEW 1
#define WAR_GAMEPLAY_NEW_EXPERIENCE 2

/* =========================================================================
 * CENTRAL "NEW EXPERIENCE" TUNING & BALANCE PARAMETERS (Beta / Placeholder)
 * Adjust these constants to rebalance XP, Rage, Mana, and Cooldowns.
 * Note: Simulation runs at ~33.33 ticks/sec at NORMAL speed (30).
 * ========================================================================= */
#define WAR_EXP_TICKS_PER_SEC 33

/* Experience ranks & thresholds (halved in v0.6 prep: 50 / 500) */
#define WAR_EXP_RANK_LOW 0
#define WAR_EXP_RANK_NORMAL 1
#define WAR_EXP_RANK_EXPERT 2
#define WAR_EXP_RANK_COUNT 3

#define WAR_EXP_XP_RANK2 50
#define WAR_EXP_XP_RANK3 500

/* Kill-XP tiers (3 tiers; units gain XP exclusively by killing enemy units) */
#define WAR_EXP_KILL_LOW 10       /* Tier 1: Workers, Skeletons, Summons/Critters */
#define WAR_EXP_KILL_MEDIUM 25    /* Tier 2: All standard units */
#define WAR_EXP_KILL_HIGH 50      /* Tier 3: Special units (currently empty / reserved) */

/* Specialization reset cost */
#define WAR_EXP_RESET_GOLD_COST 200

/* Resource & Regeneration tuning */
#define WAR_EXP_RAGE_MAX 100
#define WAR_EXP_RAGE_START 0
#define WAR_EXP_RAGE_ON_HIT 12
#define WAR_EXP_RAGE_ON_DAMAGED 6
#define WAR_EXP_RAGE_CHARGE_GAIN 15
#define WAR_EXP_RAGE_DECAY_TICKS 60

#define WAR_EXP_MANA_MAX_STANDARD 100
#define WAR_EXP_MANA_MAX_CASTER 120
#define WAR_EXP_MANA_START 60
#define WAR_EXP_COMBAT_TIMEOUT_TICKS 165 /* ~5 sec */
#define WAR_EXP_MANA_REGEN_COMBAT_TICKS 60
#define WAR_EXP_MANA_REGEN_OOC_TICKS 15
#define WAR_EXP_MANA_REGEN_TEMPLE_TICKS 6
#define WAR_EXP_TEMPLE_RADIUS_TILES 6

/* Shared cooldown & special mechanics */
#define WAR_EXP_ARCHER_SHARED_CD_TICKS (6 * WAR_EXP_TICKS_PER_SEC)
#define WAR_EXP_ARCANE_STACK_MAX 4
#define WAR_EXP_ARCANE_STACK_BONUS_PCT 35
#define WAR_EXP_ARCANE_DECAY_TICKS (6 * WAR_EXP_TICKS_PER_SEC)
#define WAR_EXP_IGNITE_MAX_SPREADS 5
#define WAR_EXP_PRIEST_SPIRIT_TAP_CHANCE 20 /* 20% on kill */
#define WAR_EXP_PRIEST_SPIRIT_TAP_TICKS (10 * WAR_EXP_TICKS_PER_SEC)
#define WAR_EXP_WITHER_BONUS_DMG_PCT 30     /* +30% damage from others */

/* WoW-style Church/Temple/Tower research upgrades (rows 3..8) */
#define WAR_EXP_UPG_INTELLECT_PCT 25      /* Row 3: +25% max Mana */
#define WAR_EXP_UPG_SPELL_POWER_PCT 25    /* Row 4: +25% ability power/heal */
#define WAR_EXP_UPG_HASTE_CD_PCT 20       /* Row 5: -20% ability cooldowns */
#define WAR_EXP_UPG_MEDITATION_PCT 35     /* Row 6: +35% regen & +25% rage */
#define WAR_EXP_UPG_WISDOM_XP_PCT 35      /* Row 7: +35% XP gain */
#define WAR_EXP_UPG_KINGS_HP_PCT 15       /* Row 8: +15% max HP & +1 armor */

typedef enum {
    WAR_EXP_CLASS_NONE = 0,
    WAR_EXP_CLASS_WARRIOR,
    WAR_EXP_CLASS_HUNTER_MARKSMAN,
    WAR_EXP_CLASS_HUNTER_SURVIVAL,
    WAR_EXP_CLASS_PALADIN,
    WAR_EXP_CLASS_PRIEST,
    WAR_EXP_CLASS_MAGE,
    WAR_EXP_CLASS_WARLOCK,
    WAR_EXP_CLASS_WARLOCK_DEMO
} WarExpClass;

typedef enum {
    WAR_EXP_EFF_BURN = 0,
    WAR_EXP_EFF_BLEED,
    WAR_EXP_EFF_POISON,
    WAR_EXP_EFF_CORRUPTION,
    WAR_EXP_EFF_SW_PAIN,
    WAR_EXP_EFF_CHILL,
    WAR_EXP_EFF_SHIELD,
    WAR_EXP_EFF_STUN,
    WAR_EXP_EFF_FORTITUDE,
    WAR_EXP_EFF_SHOUT,
    WAR_EXP_EFF_ENRAGE,
    WAR_EXP_EFF_DEVOTION,
    WAR_EXP_EFF_WITHER,
    WAR_EXP_EFF_FEAR,
    WAR_EXP_EFF_SPIRIT_TAP,
    WAR_EXP_EFF_DRAIN_LIFE,
    WAR_EXP_EFF_COUNT
} WarExpEffectId;

typedef enum {
    WAR_EXP_AB_NONE = 0,
    /* Warrior */
    WAR_EXP_AB_CHARGE,
    WAR_EXP_AB_SHIELD_BLOCK,
    WAR_EXP_AB_THUNDER_CLAP,
    WAR_EXP_AB_ENRAGE,
    WAR_EXP_AB_WHIRLWIND,
    WAR_EXP_AB_REND,
    WAR_EXP_AB_BATTLE_SHOUT,
    /* Hunter (Archer - Marksman) */
    WAR_EXP_AB_SERPENT_STING,
    WAR_EXP_AB_AIMED_SHOT,
    WAR_EXP_AB_MULTI_SHOT,
    /* Hunter (Spearman - Survival) */
    WAR_EXP_AB_SPEAR_THROW,
    WAR_EXP_AB_MONGOOSE_BITE,
    WAR_EXP_AB_LACERATE,
    /* Paladin */
    WAR_EXP_AB_HOLY_LIGHT,
    WAR_EXP_AB_FLASH_OF_LIGHT,
    WAR_EXP_AB_HOLY_SHOCK,
    WAR_EXP_AB_DEVOTION_AURA,
    WAR_EXP_AB_DIVINE_SHIELD,
    WAR_EXP_AB_TURN_UNDEAD,
    WAR_EXP_AB_HAMMER_OF_JUSTICE,
    /* Priest */
    WAR_EXP_AB_LESSER_HEAL,
    WAR_EXP_AB_HEAL,
    WAR_EXP_AB_PRAYER_OF_HEALING,
    WAR_EXP_AB_PW_SHIELD,
    WAR_EXP_AB_PW_FORTITUDE,
    WAR_EXP_AB_SW_PAIN,
    WAR_EXP_AB_MIND_BLAST,
    /* Mage */
    WAR_EXP_AB_FROSTBOLT,
    WAR_EXP_AB_FROST_NOVA,
    WAR_EXP_AB_BLIZZARD,
    WAR_EXP_AB_FIREBALL,
    WAR_EXP_AB_FLAMESTRIKE,
    WAR_EXP_AB_ARCANE_EXPLOSION,
    WAR_EXP_AB_ARCANE_BLAST,
    /* Warlock / Necromancer */
    WAR_EXP_AB_SHADOW_BOLT,
    WAR_EXP_AB_CORRUPTION,
    WAR_EXP_AB_RAISE_DEAD_EXP,
    WAR_EXP_AB_DRAIN_LIFE,
    WAR_EXP_AB_WITHER,
    WAR_EXP_AB_IGNITE,
    WAR_EXP_AB_RAIN_OF_FIRE_EXP,
    WAR_EXP_AB_COUNT
} WarExpAbilityId;

typedef enum {
    WAR_EXP_TGT_SELF = 0,
    WAR_EXP_TGT_ENEMY,
    WAR_EXP_TGT_FRIENDLY,
    WAR_EXP_TGT_ANY_UNIT,
    WAR_EXP_TGT_GROUND_AOE,
    WAR_EXP_TGT_INSTANT_AOE
} WarExpTargetMode;

typedef struct {
    uint8_t id;
    const char *name;
    const char *short_code;
    uint8_t hotkey;
    uint8_t rank_req;     /* 0, 1, 2 */
    uint8_t cost;         /* Rage or Mana */
    uint8_t is_rage;      /* 1 = Rage, 0 = Mana */
    uint16_t cd_ticks;
    uint8_t range;        /* tiles */
    uint8_t aoe_radius;   /* tiles (0 if single) */
    uint16_t power;       /* instant damage / heal / shield / bonus% */
    uint16_t dot_power;   /* total DoT damage over duration */
    uint16_t dur_ticks;   /* effect duration in ticks */
    uint8_t target_mode;  /* WarExpTargetMode */
    int8_t effect_id;     /* WarExpEffectId or -1 */
    uint8_t aoe_limit_id; /* 1=Blizzard, 2=Flamestrike, 3=RainOfFire */
    uint8_t shared_cd_group; /* 1 = Archer shots */
    uint8_t icon_frame;   /* DATA.WAR 0x16b GRP frame index */
    uint8_t icon_rgb[3];  /* Fallback tint color */
} WarExpAbilityDef;

int war_exp_is_eligible_type(uint8_t unit_type);
WarExpClass war_exp_class_for_type(uint8_t unit_type);
const char *war_exp_class_name(WarExpClass cls);
int war_exp_class_spec_count(WarExpClass cls);
int war_exp_class_has_spec_choice(WarExpClass cls);
const char *war_exp_spec_name(WarExpClass cls, uint8_t spec);
uint8_t war_exp_spec_icon(WarExpClass cls, uint8_t spec, int orc);
int war_exp_spec_custom_icon(WarExpClass cls, uint8_t spec);
int war_exp_ability_custom_icon(WarExpAbilityId id);
void war_exp_format_unit_name(uint8_t unit_type, uint8_t spec,
                              uint8_t is_skeleton, char *out, size_t size);
void war_exp_format_spec_tooltip(WarExpClass cls, uint8_t spec, uint8_t hotkey,
                                 char *out, size_t size);
const char *war_exp_rank_name(uint8_t rank);
const char *war_exp_rank_short(uint8_t rank);
uint8_t war_exp_rank_for_xp(uint16_t xp);
uint16_t war_exp_xp_for_next_rank(uint8_t rank);

uint8_t war_exp_unit_uses_rage(uint8_t unit_type);
uint8_t war_exp_unit_max_resource(uint8_t unit_type);
uint16_t war_exp_kill_xp_for_type(uint8_t victim_type);

WarExpAbilityId war_exp_ability_for_unit(uint8_t unit_type, uint8_t spec,
                                         uint8_t is_skeleton, int slot);
const WarExpAbilityDef *war_exp_ability_def(WarExpAbilityId id);
uint8_t war_exp_effective_mana_cost(const WarExpAbilityDef *def,
                                    uint8_t arcane_stacks);
uint16_t war_exp_effective_power(const WarExpAbilityDef *def,
                                 uint8_t arcane_stacks);

void war_exp_format_ability_tooltip(const WarExpAbilityDef *def,
                                    uint8_t arcane_stacks, int autocast_on,
                                    int locked_rank, int need_spec,
                                    int aoe_busy, int spear_done,
                                    char *out, size_t size);

const char *war_exp_effect_short(WarExpEffectId eff);
void war_exp_effect_color(WarExpEffectId eff, uint8_t *r, uint8_t *g,
                          uint8_t *b);
int war_exp_effect_is_debuff(WarExpEffectId eff);
int war_exp_is_undead_type(uint8_t unit_type);

#endif
