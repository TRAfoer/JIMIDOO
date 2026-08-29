#ifndef FIGHTER_CONFIG_H
#define FIGHTER_CONFIG_H

#include "battle.h"
#include "game_config.h"

FighterSpec fighterSpecForCat(CatId cat);
FighterSpec fighterSpecForCatAtCrisis(CatId cat, unsigned int crisis);

#endif
