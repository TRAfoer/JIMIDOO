#ifndef PROGRESSION_FLOW_H
#define PROGRESSION_FLOW_H

#include <stdbool.h>
#include <stdint.h>

#include "battle_scene.h"
#include "progression.h"

typedef enum FormalRoute {
    FORMAL_ROUTE_CAT_SELECT,
    FORMAL_ROUTE_CRISIS_SELECT,
    FORMAL_ROUTE_REWARDS
} FormalRoute;

typedef struct FormalTransition {
    FormalRoute route;
    uint16_t reward_count;
    bool save_required;
} FormalTransition;

FormalTransition progressionFlowApplyBattleResult(
    ProgressionState *progression, BattleResult result, uint8_t crisis);

#endif
