#include "progression.h"

#include <limits.h>
#include <stddef.h>
#include <string.h>

enum {
    PROGRESSION_STATUS_STEP = 5,
    PROGRESSION_STATUS_MAX = 255,
    PROGRESSION_DEFEAT_LOSS = 5,
    BUFF_HP_PER_LAYER = 5,
    BUFF_ATTACK_PER_LAYER = 1,
    BUFF_CD_FRAMES_PER_LAYER = 3,
    BUFF_CD_MIN_FRAMES = 30,
    BUFF_RAGE_PER_LAYER = 1,
    BUFF_HEAL_PER_LAYER = 2,
    BUFF_DODGE_PER_LAYER = 2,
    BUFF_DODGE_MAX_PERCENT = 80,
    BUFF_WARNING_PER_LAYER = 5,
    BUFF_WARNING_MAX_PERCENT = 100,
    BUFF_RAGE_CAP_PER_LAYER = 5
};

static bool validCat(CatId cat)
{
    return (unsigned int)cat < CAT_COUNT;
}

static bool validBuff(BuffId buff)
{
    return (unsigned int)buff < BUFF_COUNT;
}

static int saturatedAddScaled(int base, uint32_t layers,
                              unsigned int per_layer)
{
    uint64_t value = (uint64_t)(unsigned int)base +
                     (uint64_t)layers * per_layer;
    return value > (uint64_t)INT_MAX ? INT_MAX : (int)value;
}

static int cappedAddScaled(int base, uint32_t layers,
                           unsigned int per_layer, int maximum)
{
    int value = saturatedAddScaled(base, layers, per_layer);
    return value > maximum ? maximum : value;
}

void progressionInit(ProgressionState *state)
{
    if (state != NULL) {
        memset(state, 0, sizeof(*state));
    }
}

uint8_t progressionChallengeMin(uint8_t status)
{
    if (status == PROGRESSION_STATUS_MAX) {
        return PROGRESSION_STATUS_MAX;
    }
    return (uint8_t)(status + 1u);
}

uint8_t progressionChallengeMax(uint8_t status)
{
    unsigned int maximum;
    if (status == PROGRESSION_STATUS_MAX) {
        return PROGRESSION_STATUS_MAX;
    }
    maximum = ((unsigned int)status / PROGRESSION_STATUS_STEP + 1u) *
              PROGRESSION_STATUS_STEP;
    if (maximum > PROGRESSION_STATUS_MAX) {
        maximum = PROGRESSION_STATUS_MAX;
    }
    return (uint8_t)maximum;
}

uint16_t progressionRewardCount(uint8_t status_before, uint8_t crisis)
{
    if (crisis <= status_before) {
        return 1u;
    }
    return (uint16_t)((unsigned int)crisis - status_before + 1u);
}

void progressionRecordVictory(ProgressionState *state, uint8_t crisis)
{
    if (state != NULL) {
        state->status = crisis;
    }
}

void progressionRecordDefeat(ProgressionState *state)
{
    if (state == NULL) {
        return;
    }
    if (state->status <= PROGRESSION_DEFEAT_LOSS) {
        state->status = 0u;
    } else {
        state->status = (uint8_t)(state->status - PROGRESSION_DEFEAT_LOSS);
    }
}

FighterSpec progressionPlayerSpec(const ProgressionState *state, CatId cat)
{
    FighterSpec spec = fighterSpecForCat(cat);
    const uint32_t *layers;

    if (state == NULL || !validCat(cat)) {
        return spec;
    }
    layers = state->layers[cat];
    spec.max_hp = saturatedAddScaled(spec.max_hp, layers[BUFF_STRONG],
                                     BUFF_HP_PER_LAYER);
    spec.attack = saturatedAddScaled(spec.attack, layers[BUFF_FIERCE],
                                     BUFF_ATTACK_PER_LAYER);
    if (layers[BUFF_AGILE] >=
        (spec.action_cd_frames - BUFF_CD_MIN_FRAMES +
         BUFF_CD_FRAMES_PER_LAYER - 1u) / BUFF_CD_FRAMES_PER_LAYER) {
        spec.action_cd_frames = BUFF_CD_MIN_FRAMES;
    } else {
        spec.action_cd_frames -=
            layers[BUFF_AGILE] * BUFF_CD_FRAMES_PER_LAYER;
    }
    spec.rage_per_tick = saturatedAddScaled(
        spec.rage_per_tick, layers[BUFF_LOUD_VOICE], BUFF_RAGE_PER_LAYER);
    spec.heal_per_tick = saturatedAddScaled(
        spec.heal_per_tick, layers[BUFF_GUM_EXPERT], BUFF_HEAL_PER_LAYER);
    spec.dodge_percent = cappedAddScaled(
        spec.dodge_percent, layers[BUFF_DODGE], BUFF_DODGE_PER_LAYER,
        BUFF_DODGE_MAX_PERCENT);
    spec.warning_percent = cappedAddScaled(
        spec.warning_percent, layers[BUFF_DANGER_SENSE],
        BUFF_WARNING_PER_LAYER, BUFF_WARNING_MAX_PERCENT);
    spec.rage_cap = saturatedAddScaled(
        spec.rage_cap, layers[BUFF_RAGE_CAPACITY], BUFF_RAGE_CAP_PER_LAYER);
    return spec;
}

bool progressionBuffEligible(const ProgressionState *state, CatId cat,
                             BuffId buff)
{
    FighterSpec spec;
    if (state == NULL || !validCat(cat) || !validBuff(buff)) {
        return false;
    }
    if (buff != BUFF_AGILE && buff != BUFF_DODGE &&
        buff != BUFF_DANGER_SENSE) {
        return true;
    }
    spec = progressionPlayerSpec(state, cat);
    if (buff == BUFF_AGILE) {
        return spec.action_cd_frames > BUFF_CD_MIN_FRAMES;
    }
    if (buff == BUFF_DODGE) {
        return spec.dodge_percent < BUFF_DODGE_MAX_PERCENT;
    }
    return spec.warning_percent < BUFF_WARNING_MAX_PERCENT;
}

bool progressionApplyBuff(ProgressionState *state, CatId cat, BuffId buff)
{
    uint32_t *layer;
    if (!progressionBuffEligible(state, cat, buff)) {
        return false;
    }
    layer = &state->layers[cat][buff];
    if (*layer != UINT32_MAX) {
        ++*layer;
    }
    return true;
}
