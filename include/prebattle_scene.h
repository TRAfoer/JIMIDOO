#ifndef PREBATTLE_SCENE_H
#define PREBATTLE_SCENE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "cat_selection.h"
#include "progression.h"

typedef enum PrebattleCommand {
    PREBATTLE_NONE,
    PREBATTLE_BACK,
    PREBATTLE_START
} PrebattleCommand;

typedef enum PrebattleViewMode {
    PREBATTLE_VIEW_OVERVIEW,
    PREBATTLE_VIEW_PLAYER_BUFFS,
    PREBATTLE_VIEW_ENEMY_GROWTH
} PrebattleViewMode;

typedef struct PrebattleContext {
    const CatSelectionSession *selection;
    const ProgressionState *progression;
    FighterSpec player_spec;
    FighterSpec enemy_spec;
    uint8_t player_status;
    bool debug_mode;
} PrebattleContext;

typedef enum PrebattleSceneResult {
    PREBATTLE_SCENE_UNAVAILABLE,
    PREBATTLE_SCENE_BACK,
    PREBATTLE_SCENE_START
} PrebattleSceneResult;

typedef bool (*PrebattleScenePagePreloader)(const PrebattleContext *context,
                                            PrebattleViewMode mode);

PrebattleCommand prebattleCommandForKeys(uint32_t keys_down);
PrebattleCommand prebattleTouchCommandAt(int x, int y);
PrebattleViewMode prebattleViewModeForInput(uint32_t keys_held,
                                            bool touch_held, int x, int y);
void prebattleSceneSetPagePreloader(PrebattleScenePagePreloader preloader);
bool prebattleScenePreloadView(const PrebattleContext *context,
                               PrebattleViewMode mode);
bool prebattleFormatBuffLine(char *line, size_t capacity,
                             const PrebattleContext *context, BuffId buff);
bool prebattleScenePrepare(const PrebattleContext *context);
void prebattleSceneDraw(const PrebattleContext *context,
                        PrebattleViewMode mode, bool redraw_subscreen,
                        bool save_warning);
PrebattleSceneResult prebattleSceneRun(const PrebattleContext *context,
                                       bool save_warning);

#endif
