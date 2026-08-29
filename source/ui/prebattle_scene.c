#include "prebattle_scene.h"

#include <nds.h>

PrebattleCommand prebattleCommandForKeys(uint32_t keys_down)
{
    if ((keys_down & KEY_A) != 0u) return PREBATTLE_START;
    if ((keys_down & KEY_B) != 0u) return PREBATTLE_BACK;
    return PREBATTLE_NONE;
}

PrebattleCommand prebattleTouchCommandAt(int x, int y)
{
    if (x < 0 || x >= 256 || y < 144 || y >= 192) return PREBATTLE_NONE;
    return x < 128 ? PREBATTLE_BACK : PREBATTLE_START;
}

#ifdef __NDS__
#include <stdio.h>
#include "audio_service.h"
#include "fighter_config.h"
#include "font_layout.h"
#include "graphics_service.h"
#include "localization.h"

static void drawFighter(int x, int y, CatId cat, const FighterSpec *spec)
{
    char line[64];
    graphicsTextDrawTop(x, y, FONT_SCALE_HALF, RGB15(31, 22, 5),
                        textGet(TEXT_CAT_NAME(cat)));
    snprintf(line, sizeof(line), "%s %d  %s %d", textGet(TEXT_STATUS_HP),
             spec->max_hp, textGet(TEXT_STATUS_ATTACK), spec->attack);
    graphicsTextDrawTop(x, y + 18, FONT_SCALE_HALF, RGB15(31, 29, 23), line);
    snprintf(line, sizeof(line), "%s %u.%us", textGet(TEXT_STATUS_COOLDOWN),
             (unsigned int)spec->action_cd_frames / 60u,
             ((unsigned int)spec->action_cd_frames % 60u) / 6u);
    graphicsTextDrawTop(x, y + 36, FONT_SCALE_HALF, RGB15(31, 29, 23), line);
}

static bool prepare(const CatSelectionSession *session)
{
    catTexturesReset();
    if (!catTextureLoad(session->player_cat, CAT_ACTION_IDLE)) return false;
    if (session->enemy_cat != session->player_cat &&
        !catTextureLoad(session->enemy_cat, CAT_ACTION_IDLE)) return false;
    return true;
}

static void draw(const CatSelectionSession *session, uint8_t crisis,
                 bool lower_dirty)
{
    FighterSpec player = fighterSpecForCat(session->player_cat);
    FighterSpec enemy = fighterSpecForCatAtCrisis(session->enemy_cat, crisis);
    char crisis_text[48];
    if (lower_dirty) {
        graphicsSubClear(RGB15(3, 4, 6));
        graphicsTextDrawSub(54, 28, FONT_SCALE_ONE, RGB15(31, 22, 5),
                            textGet(TEXT_PREBATTLE_TITLE));
        graphicsSubFillRect(0, 144, 128, 48, RGB15(7, 9, 13));
        graphicsSubFillRect(128, 144, 128, 48, RGB15(6, 22, 22));
        graphicsTextDrawSub(24, 164, FONT_SCALE_HALF, RGB15(31, 29, 23),
                            textGet(TEXT_MENU_BACK));
        graphicsTextDrawSub(148, 164, FONT_SCALE_HALF, RGB15(31, 29, 23),
                            textGet(TEXT_PREBATTLE_START));
    }
    graphicsFrameBegin();
    graphicsTopFillGradient(RGB15(6, 8, 11), RGB15(2, 3, 5),
                            RGB15(8, 7, 6), RGB15(13, 10, 7));
    snprintf(crisis_text, sizeof(crisis_text), "%s %u",
             textGet(TEXT_PREBATTLE_CRISIS), (unsigned int)crisis);
    graphicsTextDrawTop(72, 4, FONT_SCALE_HALF, RGB15(31, 22, 5), crisis_text);
    catTextureDraw(session->player_cat, CAT_ACTION_IDLE, 0, 20, false);
    catTextureDraw(session->enemy_cat, CAT_ACTION_IDLE, 128, 20, true);
    drawFighter(6, 146, session->player_cat, &player);
    drawFighter(132, 146, session->enemy_cat, &enemy);
    graphicsFrameEnd();
}

PrebattleSceneResult prebattleSceneRun(const CatSelectionSession *session,
                                       uint8_t crisis)
{
    bool dirty = true;
    if (session == NULL || !session->enemy_valid || !prepare(session))
        return PREBATTLE_SCENE_UNAVAILABLE;
    while (1) {
        PrebattleCommand command;
        swiWaitForVBlank(); scanKeys();
        command = prebattleCommandForKeys(keysDown());
        if (command == PREBATTLE_NONE && (keysDown() & KEY_TOUCH) != 0u) {
            touchPosition touch; touchRead(&touch);
            command = prebattleTouchCommandAt(touch.px, touch.py);
        }
        if (command == PREBATTLE_BACK) return PREBATTLE_SCENE_BACK;
        if (command == PREBATTLE_START) return PREBATTLE_SCENE_START;
        audioUpdate(); draw(session, crisis, dirty); dirty = false;
    }
}
#else
PrebattleSceneResult prebattleSceneRun(const CatSelectionSession *session,
                                       uint8_t crisis)
{ (void)session; (void)crisis; return PREBATTLE_SCENE_UNAVAILABLE; }
#endif
