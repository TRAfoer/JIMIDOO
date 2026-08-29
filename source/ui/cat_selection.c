#include "cat_selection.h"

#include <stddef.h>

#include "cat_selector.h"

void catSelectionInit(CatSelectionSession *session, CatId player,
                      uint32_t seed)
{
    if (session == NULL) {
        return;
    }
    session->player_cat = (unsigned int)player < CAT_COUNT ? player : CAT_ORANGE;
    session->enemy_cat = CAT_ORANGE;
    session->crisis = 1u;
    session->crisis_valid = false;
    session->enemy_valid = false;
    battleRngSeed(&session->selection_rng, seed);
}

void catSelectionSetCrisis(CatSelectionSession *session, uint8_t crisis)
{
    if (session == NULL) {
        return;
    }
    if (!session->crisis_valid || session->crisis != crisis) {
        session->crisis = crisis;
        session->crisis_valid = true;
        session->enemy_valid = false;
    }
}

void catSelectionSetPlayer(CatSelectionSession *session, CatId player)
{
    if (session == NULL) {
        return;
    }
    if ((unsigned int)player >= CAT_COUNT) {
        player = CAT_ORANGE;
    }
    if (session->player_cat != player) {
        session->player_cat = player;
        session->enemy_valid = false;
    }
}

CatId catSelectionEnsureEnemy(CatSelectionSession *session)
{
    if (session == NULL) {
        return CAT_ORANGE;
    }
    if (!session->enemy_valid) {
        session->enemy_cat = catChoiceResolve(CAT_CHOICE_RANDOM,
                                              &session->selection_rng);
        session->enemy_valid = true;
    }
    return session->enemy_cat;
}

void catSelectionFinishBattle(CatSelectionSession *session)
{
    if (session != NULL) {
        session->enemy_valid = false;
    }
}
