#include "prebattle_scene.h"

#include <stdio.h>

#include "fighter_config.h"
#include "localization.h"

static int buffEffect(const PrebattleContext *context, BuffId buff)
{
    FighterSpec base = fighterSpecForCat(context->selection->player_cat);
    switch (buff) {
        case BUFF_STRONG: return context->player_spec.max_hp - base.max_hp;
        case BUFF_FIERCE: return context->player_spec.attack - base.attack;
        case BUFF_AGILE:
            return (int)base.action_cd_frames -
                   (int)context->player_spec.action_cd_frames;
        case BUFF_LOUD_VOICE:
            return context->player_spec.rage_per_tick - base.rage_per_tick;
        case BUFF_GUM_EXPERT:
            return context->player_spec.heal_per_tick - base.heal_per_tick;
        case BUFF_DODGE:
            return context->player_spec.dodge_percent - base.dodge_percent;
        case BUFF_DANGER_SENSE:
            return context->player_spec.warning_percent - base.warning_percent;
        case BUFF_RAGE_CAPACITY:
            return context->player_spec.rage_cap - base.rage_cap;
        default: return 0;
    }
}

bool prebattleFormatBuffLine(char *line, size_t capacity,
                             const PrebattleContext *context, BuffId buff)
{
    const uint32_t *layers;
    int written;
    if (line == NULL || capacity == 0u || context == NULL ||
        context->selection == NULL || context->progression == NULL ||
        (unsigned int)context->selection->player_cat >= CAT_COUNT ||
        (unsigned int)buff >= BUFF_COUNT) {
        return false;
    }
    layers = context->progression->layers[context->selection->player_cat];
    written = snprintf(line, capacity, "%s %s%lu +%d",
                       textGet(TEXT_BUFF_NAME(buff)),
                       textGet(TEXT_BUFF_LEVEL),
                       (unsigned long)layers[buff],
                       buffEffect(context, buff));
    return written >= 0 && (size_t)written < capacity;
}
