#include "fighter_config.h"

enum {
    CRISIS_MIN = 1,
    CRISIS_MAX = 255,
    CRISIS_CD_LEVEL_STEP = 5,
    CRISIS_CD_FRAME_STEP = 2,
    CRISIS_CD_MIN_FRAMES = 42
};

static unsigned int clampCrisis(unsigned int crisis)
{
    if (crisis < CRISIS_MIN) {
        return CRISIS_MIN;
    }
    if (crisis > CRISIS_MAX) {
        return CRISIS_MAX;
    }
    return crisis;
}

FighterSpec fighterSpecForCat(CatId cat)
{
    const CatBaseStats *base = configCatBase(cat);
    FighterSpec fighter = {
        base->max_hp,
        base->attack,
        base->rage_per_tick,
        base->heal_per_tick,
        base->rage_cap,
        (uint32_t)base->action_cd_frames,
        BATTLE_DEFAULT_DODGE_PERCENT,
        BATTLE_DEFAULT_WARNING_PERCENT,
        BATTLE_DEFAULT_COUNTER_PERCENT
    };

    return fighter;
}

FighterSpec fighterSpecForCatAtCrisis(CatId cat, unsigned int crisis)
{
    const CatBaseStats *base = configCatBase(cat);
    FighterSpec fighter = fighterSpecForCat(cat);
    unsigned int level = clampCrisis(crisis);
    int cooldown = base->action_cd_frames -
                   (int)(level / CRISIS_CD_LEVEL_STEP) *
                   CRISIS_CD_FRAME_STEP;

    fighter.max_hp = base->max_hp * (100 + (int)level * 2) / 100;
    fighter.attack = base->attack * (100 + (int)level) / 100;
    if (cooldown < CRISIS_CD_MIN_FRAMES) {
        cooldown = CRISIS_CD_MIN_FRAMES;
    }
    fighter.action_cd_frames = (uint32_t)cooldown;
    return fighter;
}
