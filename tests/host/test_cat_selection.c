#include <assert.h>
#include <stdbool.h>
#include <stdint.h>

#include "cat_selection.h"
#include "cat_selector.h"

int main(void)
{
    CatSelectionSession session;
    ChoiceSelector player;
    ChoiceSelector debug;
    BattleRng rng;
    CatId first;
    CatId random_a;
    CatId random_b;

    catSelectionInit(&session, CAT_MAODIE, UINT32_C(0x12345678));
    assert(session.player_cat == CAT_MAODIE);
    assert(!session.crisis_valid);
    assert(!session.enemy_valid);
    catSelectionSetCrisis(&session, 3u);
    assert(session.crisis_valid && session.crisis == 3u);
    first = catSelectionEnsureEnemy(&session);
    assert((unsigned int)first < CAT_COUNT);
    assert(catSelectionEnsureEnemy(&session) == first);
    catSelectionSetPlayer(&session, CAT_MAODIE);
    assert(session.enemy_valid);
    catSelectionSetCrisis(&session, 3u);
    assert(session.enemy_valid);
    catSelectionSetCrisis(&session, 4u);
    assert(!session.enemy_valid);
    first = catSelectionEnsureEnemy(&session);
    assert(catSelectionEnsureEnemy(&session) == first);
    catSelectionSetPlayer(&session, CAT_CHOUJU);
    assert(!session.enemy_valid);
    (void)catSelectionEnsureEnemy(&session);
    catSelectionFinishBattle(&session);
    assert(!session.enemy_valid);
    assert(session.player_cat == CAT_CHOUJU);
    assert(session.crisis_valid && session.crisis == 4u);

    assert(catSelectorInit(&player, false, CAT_CHOICE_ORANGE));
    assert(catSelectorCount(&player) == CAT_COUNT);
    assert(catSelectorInit(&debug, true, CAT_CHOICE_RANDOM));
    assert(catSelectorCount(&debug) == CAT_COUNT + 1u);
    assert(catSelectorChoice(&debug) == CAT_CHOICE_RANDOM);

    battleRngSeed(&rng, UINT32_C(0xCAFEBABE));
    random_a = catChoiceResolve(CAT_CHOICE_RANDOM, &rng);
    random_b = catChoiceResolve(CAT_CHOICE_RANDOM, &rng);
    assert((unsigned int)random_a < CAT_COUNT);
    assert((unsigned int)random_b < CAT_COUNT);
    assert(catChoiceResolve((CatChoice)99, &rng) == CAT_ORANGE);
    return 0;
}
