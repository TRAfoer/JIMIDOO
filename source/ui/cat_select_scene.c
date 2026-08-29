#include "cat_select_scene.h"

#include <nds.h>

CatSelectCommand catSelectCommandForKeys(uint32_t keys_down)
{
    if ((keys_down & KEY_A) != 0u) return CAT_SELECT_CONFIRM;
    if ((keys_down & KEY_B) != 0u) return CAT_SELECT_BACK;
    if ((keys_down & KEY_LEFT) != 0u) return CAT_SELECT_PREVIOUS;
    if ((keys_down & KEY_RIGHT) != 0u) return CAT_SELECT_NEXT;
    return CAT_SELECT_NONE;
}

CatSelectCommand catSelectTouchCommandAt(int x, int y)
{
    if (x < 0 || x >= 256 || y < 0 || y >= 192) return CAT_SELECT_NONE;
    if (y >= 72 && y < 136) {
        if (x < 64) return CAT_SELECT_PREVIOUS;
        if (x >= 192) return CAT_SELECT_NEXT;
    }
    if (y >= 144) return x < 128 ? CAT_SELECT_BACK : CAT_SELECT_CONFIRM;
    return CAT_SELECT_NONE;
}

#ifdef __NDS__

#include <stdio.h>

#include "audio_service.h"
#include "cat_selector.h"
#include "choice_selector_view.h"
#include "fighter_config.h"
#include "font_layout.h"
#include "graphics_service.h"
#include "localization.h"

static int centered(const char *text, unsigned int scale)
{ return (256 - fontTextWidth(text, scale)) / 2; }

static void drawStat(int x, int y, GameTextId id, int value)
{
    char line[48];
    snprintf(line, sizeof(line), "%s %d", textGet(id), value);
    graphicsTextDrawTop(x, y, FONT_SCALE_HALF, RGB15(31, 29, 23), line);
}

static bool prepareCat(CatId cat)
{
    catTexturesReset();
    return catTextureLoad(cat, CAT_ACTION_IDLE);
}

static void drawScene(CatId cat, bool lower_dirty)
{
    const CatBaseStats *stats = configCatBase(cat);
    const char *name = textGet(TEXT_CAT_NAME(cat));
    char cd[48];
    ChoiceSelectorView view = {8, 72, 240, 64};

    if (lower_dirty) {
        char back[48];
        char confirm[48];
        snprintf(back, sizeof(back), "B %s", textGet(TEXT_MENU_BACK));
        snprintf(confirm, sizeof(confirm), "A %s", textGet(TEXT_MENU_CONFIRM));
        graphicsSubClear(RGB15(3, 4, 6));
        graphicsTextDrawSub(centered(textGet(TEXT_SELECT_CAT_TITLE), FONT_SCALE_HALF),
                            16, FONT_SCALE_HALF, RGB15(31, 22, 5),
                            textGet(TEXT_SELECT_CAT_TITLE));
        choiceSelectorViewDraw(&view, name, true);
        graphicsSubFillRect(0, 144, 128, 48, RGB15(7, 9, 13));
        graphicsSubFillRect(128, 144, 128, 48, RGB15(6, 22, 22));
        graphicsTextDrawSub(16, 164, FONT_SCALE_HALF, RGB15(31, 29, 23), back);
        graphicsTextDrawSub(144, 164, FONT_SCALE_HALF, RGB15(31, 29, 23), confirm);
    }
    graphicsFrameBegin();
    graphicsTopFillGradient(RGB15(6, 8, 11), RGB15(2, 3, 5),
                            RGB15(8, 7, 6), RGB15(13, 10, 7));
    catTextureDraw(cat, CAT_ACTION_IDLE, 0, 36, false);
    graphicsTextDrawTop(136, 12, FONT_SCALE_ONE, RGB15(31, 22, 5), name);
    drawStat(136, 48, TEXT_STATUS_HP, stats->max_hp);
    drawStat(136, 66, TEXT_STATUS_ATTACK, stats->attack);
    drawStat(136, 84, TEXT_STATUS_RAGE_GAIN, stats->rage_per_tick);
    drawStat(136, 102, TEXT_STATUS_HEAL_RATE, stats->heal_per_tick);
    drawStat(136, 120, TEXT_STATUS_RAGE_CAP, stats->rage_cap);
    snprintf(cd, sizeof(cd), "%s %u.%us", textGet(TEXT_STATUS_COOLDOWN),
             (unsigned int)stats->action_cd_frames / 60u,
             ((unsigned int)stats->action_cd_frames % 60u) / 6u);
    graphicsTextDrawTop(136, 138, FONT_SCALE_HALF, RGB15(31, 29, 23), cd);
    graphicsFrameEnd();
}

CatSelectSceneResult catSelectSceneRun(CatSelectionSession *session)
{
    ChoiceSelector selector;
    bool dirty = true;

    if (session == NULL ||
        !catSelectorInit(&selector, false, (CatChoice)session->player_cat) ||
        !prepareCat(session->player_cat)) return CAT_SELECT_SCENE_UNAVAILABLE;
    while (1) {
        CatSelectCommand command;
        swiWaitForVBlank();
        scanKeys();
        command = catSelectCommandForKeys(keysDown());
        if (command == CAT_SELECT_NONE && (keysDown() & KEY_TOUCH) != 0u) {
            touchPosition touch; touchRead(&touch);
            command = catSelectTouchCommandAt(touch.px, touch.py);
        }
        if (command == CAT_SELECT_BACK) return CAT_SELECT_SCENE_BACK;
        if (command == CAT_SELECT_CONFIRM) return CAT_SELECT_SCENE_CONFIRM;
        if (command == CAT_SELECT_PREVIOUS || command == CAT_SELECT_NEXT) {
            CatId next;
            choiceSelectorMove(&selector, command == CAT_SELECT_NEXT ? 1 : -1);
            next = (CatId)choiceSelectorValue(&selector, CAT_ORANGE);
            catSelectionSetPlayer(session, next);
            if (!prepareCat(next)) return CAT_SELECT_SCENE_UNAVAILABLE;
            dirty = true;
        }
        audioUpdate();
        drawScene(session->player_cat, dirty);
        dirty = false;
    }
}

#else
CatSelectSceneResult catSelectSceneRun(CatSelectionSession *session)
{ (void)session; return CAT_SELECT_SCENE_UNAVAILABLE; }
#endif
