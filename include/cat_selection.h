#ifndef CAT_SELECTION_H
#define CAT_SELECTION_H

#include <stdbool.h>
#include <stdint.h>

#include "battle_rng.h"
#include "game_config.h"

typedef struct CatSelectionSession {
    CatId player_cat;
    CatId enemy_cat;
    uint8_t crisis;
    bool crisis_valid;
    bool enemy_valid;
    BattleRng selection_rng;
} CatSelectionSession;

void catSelectionInit(CatSelectionSession *session, CatId player,
                      uint32_t seed);
void catSelectionSetPlayer(CatSelectionSession *session, CatId player);
void catSelectionSetCrisis(CatSelectionSession *session, uint8_t crisis);
CatId catSelectionEnsureEnemy(CatSelectionSession *session);
void catSelectionFinishBattle(CatSelectionSession *session);

#endif
