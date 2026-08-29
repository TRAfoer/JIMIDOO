#include "fighter_config.h"

#include <assert.h>

static void test_base_fighter_keeps_cat_stats(void)
{
    FighterSpec fighter = fighterSpecForCat(CAT_TABBY);

    assert(fighter.max_hp == 65);
    assert(fighter.attack == 16);
    assert(fighter.rage_per_tick == 5);
    assert(fighter.heal_per_tick == 12);
    assert(fighter.rage_cap == 100);
    assert(fighter.action_cd_frames == 120u);
    assert(fighter.dodge_percent == BATTLE_DEFAULT_DODGE_PERCENT);
    assert(fighter.warning_percent == BATTLE_DEFAULT_WARNING_PERCENT);
    assert(fighter.counter_percent == BATTLE_DEFAULT_COUNTER_PERCENT);
}

static void test_crisis_scaling_uses_floor_and_five_level_cd_steps(void)
{
    FighterSpec crisis_one = fighterSpecForCatAtCrisis(CAT_TABBY, 1u);
    FighterSpec crisis_four = fighterSpecForCatAtCrisis(CAT_TABBY, 4u);
    FighterSpec crisis_five = fighterSpecForCatAtCrisis(CAT_TABBY, 5u);

    assert(crisis_one.max_hp == 66);
    assert(crisis_one.attack == 16);
    assert(crisis_one.action_cd_frames == 120u);

    assert(crisis_four.max_hp == 70);
    assert(crisis_four.attack == 16);
    assert(crisis_four.action_cd_frames == 120u);

    assert(crisis_five.max_hp == 71);
    assert(crisis_five.attack == 16);
    assert(crisis_five.action_cd_frames == 118u);
}

static void test_crisis_scaling_clamps_level_and_cd(void)
{
    FighterSpec zero = fighterSpecForCatAtCrisis(CAT_TABBY, 0u);
    FighterSpec one = fighterSpecForCatAtCrisis(CAT_TABBY, 1u);
    FighterSpec orange = fighterSpecForCatAtCrisis(CAT_ORANGE, 255u);
    FighterSpec high = fighterSpecForCatAtCrisis(CAT_ORANGE, 999u);
    FighterSpec banana = fighterSpecForCatAtCrisis(CAT_BANANA, 255u);

    assert(zero.max_hp == one.max_hp);
    assert(zero.attack == one.attack);
    assert(zero.action_cd_frames == one.action_cd_frames);

    assert(orange.max_hp == 366);
    assert(orange.attack == 53);
    assert(orange.action_cd_frames == 42u);
    assert(orange.rage_cap == 100);
    assert(orange.dodge_percent == BATTLE_DEFAULT_DODGE_PERCENT);
    assert(orange.warning_percent == BATTLE_DEFAULT_WARNING_PERCENT);
    assert(orange.counter_percent == BATTLE_DEFAULT_COUNTER_PERCENT);

    assert(high.max_hp == orange.max_hp);
    assert(high.attack == orange.attack);
    assert(high.action_cd_frames == orange.action_cd_frames);

    assert(banana.max_hp == 366);
    assert(banana.attack == 53);
    assert(banana.action_cd_frames == 42u);
    assert(banana.rage_per_tick == 5);
    assert(banana.heal_per_tick == 15);
}

int main(void)
{
    test_base_fighter_keeps_cat_stats();
    test_crisis_scaling_uses_floor_and_five_level_cd_steps();
    test_crisis_scaling_clamps_level_and_cd();
    return 0;
}
