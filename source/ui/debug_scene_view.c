#include "debug_scene.h"

#include <stdio.h>
#include <nds.h>

#include "ai.h"
#include "audio_service.h"
#include "choice_selector_view.h"
#include "fighter_config.h"
#include "font_layout.h"
#include "graphics_service.h"
#include "localization.h"

static const char *choiceLabel(CatChoice choice)
{
    return choice == CAT_CHOICE_RANDOM ? textGet(TEXT_CHOICE_RANDOM) :
           textGet(TEXT_CAT_NAME((CatId)choice));
}

static void drawStats(int x, CatId cat, uint8_t crisis, bool enemy)
{
    FighterSpec spec = enemy ? fighterSpecForCatAtCrisis(cat, crisis) :
                               fighterSpecForCat(cat);
    char line[96];
    snprintf(line, sizeof(line), "%s %d %s %d", textGet(TEXT_STATUS_HP),
             spec.max_hp, textGet(TEXT_STATUS_ATTACK), spec.attack);
    graphicsTextDrawTop(x, 140, FONT_SCALE_HALF, RGB15(31,29,23), line);
    snprintf(line, sizeof(line), "%s %d %s %d",
             textGet(TEXT_STATUS_RAGE_GAIN), spec.rage_per_tick,
             textGet(TEXT_STATUS_HEAL_RATE), spec.heal_per_tick);
    graphicsTextDrawTop(x, 156, FONT_SCALE_HALF, RGB15(31,29,23), line);
    snprintf(line, sizeof(line), "%s %d %s %u.%u%s",
             textGet(TEXT_STATUS_RAGE_CAP), spec.rage_cap,
             textGet(TEXT_STATUS_COOLDOWN),
             (unsigned int)spec.action_cd_frames / 60u,
             ((unsigned int)spec.action_cd_frames % 60u) / 6u,
             textGet(TEXT_UNIT_SECONDS_SHORT));
    graphicsTextDrawTop(x, 172, FONT_SCALE_HALF, RGB15(31,29,23), line);
}

bool debugScenePrepare(const DebugSceneState *state)
{
    CatChoice player;
    CatChoice enemy;
    if (state == NULL) return false;
    player = catSelectorChoice(&state->player_selector);
    enemy = catSelectorChoice(&state->enemy_selector);
    catTexturesReset();
    if (player != CAT_CHOICE_RANDOM &&
        !catTextureLoad((CatId)player, CAT_ACTION_IDLE)) return false;
    if (enemy != CAT_CHOICE_RANDOM && enemy != player &&
        !catTextureLoad((CatId)enemy, CAT_ACTION_IDLE)) return false;
    return true;
}

static void drawLower(const DebugSceneState *state)
{
    char crisis[24];
    ChoiceSelectorView player = {8, 44, 240, 40};
    ChoiceSelectorView enemy = {8, 88, 240, 40};
    snprintf(crisis, sizeof(crisis), "<  %u  >", (unsigned int)state->crisis);
    graphicsSubClear(RGB15(3, 4, 6));
    graphicsSubFillRect(8, 4, 240, 36,
                        state->row == DEBUG_ROW_CRISIS ? RGB15(7,20,20) : RGB15(7,9,13));
    graphicsTextDrawSub(16, 16, FONT_SCALE_HALF, RGB15(31,29,23), textGet(TEXT_PREBATTLE_CRISIS));
    graphicsTextDrawSub(170, 16, FONT_SCALE_HALF, RGB15(31,22,5), crisis);
    choiceSelectorViewDraw(&player, choiceLabel(catSelectorChoice(&state->player_selector)),
                           state->row == DEBUG_ROW_PLAYER);
    choiceSelectorViewDraw(&enemy, choiceLabel(catSelectorChoice(&state->enemy_selector)),
                           state->row == DEBUG_ROW_ENEMY);
    graphicsSubFillRect(0,144,128,48,RGB15(7,9,13));
    graphicsSubFillRect(128,144,128,48,RGB15(6,22,22));
    graphicsTextDrawSub(24,164,FONT_SCALE_HALF,RGB15(31,29,23),textGet(TEXT_MENU_BACK));
    graphicsTextDrawSub(148,164,FONT_SCALE_HALF,RGB15(31,29,23),textGet(TEXT_PREBATTLE_START));
}

void debugSceneDraw(const DebugSceneState *state, bool redraw_subscreen)
{
    CatChoice player;
    CatChoice enemy;
    char cap[16];
    if (state == NULL) return;
    player = catSelectorChoice(&state->player_selector);
    enemy = catSelectorChoice(&state->enemy_selector);
    if (redraw_subscreen) drawLower(state);
    graphicsFrameBegin();
    graphicsTopFillGradient(RGB15(6,8,11),RGB15(2,3,5),RGB15(7,8,9),RGB15(11,12,13));
    graphicsTextDrawTop(78,5,FONT_SCALE_HALF,RGB15(31,22,5),textGet(TEXT_DEBUG_TITLE));
    if (player != CAT_CHOICE_RANDOM) {
        catTextureDraw((CatId)player,CAT_ACTION_IDLE,0,18,false);
        drawStats(2, (CatId)player, state->crisis, false);
    }
    else graphicsTextDrawTop(56,90,FONT_SCALE_ONE,RGB15(31,22,5),"?");
    if (enemy != CAT_CHOICE_RANDOM) {
        catTextureDraw((CatId)enemy,CAT_ACTION_IDLE,128,18,true);
        drawStats(130, (CatId)enemy, state->crisis, true);
    }
    else graphicsTextDrawTop(184,90,FONT_SCALE_ONE,RGB15(31,22,5),"?");
    snprintf(cap,sizeof(cap),"%u%%",(unsigned int)aiActionProbabilityCap(state->crisis));
    graphicsTextDrawTop(94,184,FONT_SCALE_HALF,RGB15(31,29,23),cap);
    graphicsFrameEnd();
}

#ifdef __NDS__
DebugSceneResult debugSceneRun(DebugSceneState *state, BattleRng *rng,
                               DebugBattleSelection *selection)
{
    bool dirty = true;
    if (state == NULL || rng == NULL || selection == NULL || !debugScenePrepare(state))
        return DEBUG_SCENE_UNAVAILABLE;
    while (1) {
        DebugSceneCommand command;
        swiWaitForVBlank(); scanKeys(); command = debugSceneKeyCommand(keysDown());
        if ((keysDown() & KEY_TOUCH) != 0u) {
            touchPosition touch; touchRead(&touch);
            if (touch.py >= 144) command = touch.px < 128 ? DEBUG_COMMAND_BACK : DEBUG_COMMAND_START;
            else { debugSceneApplyTouch(state,touch.px,touch.py); dirty = true; command = DEBUG_COMMAND_NONE; }
        }
        if (command == DEBUG_COMMAND_BACK) return DEBUG_SCENE_BACK;
        if (command == DEBUG_COMMAND_START) return debugSceneResolve(state,rng,selection) ? DEBUG_SCENE_START : DEBUG_SCENE_UNAVAILABLE;
        if (command != DEBUG_COMMAND_NONE) { debugSceneApplyCommand(state,command); if (!debugScenePrepare(state)) return DEBUG_SCENE_UNAVAILABLE; dirty = true; }
        audioUpdate(); debugSceneDraw(state,dirty); dirty = false;
    }
}
#else
DebugSceneResult debugSceneRun(DebugSceneState *state, BattleRng *rng,
                               DebugBattleSelection *selection)
{ (void)state; (void)rng; (void)selection; return DEBUG_SCENE_UNAVAILABLE; }
#endif
