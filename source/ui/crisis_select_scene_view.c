#include "crisis_select_scene.h"

#include <stdio.h>

#include <nds.h>

#include "font_layout.h"
#include "graphics_service.h"
#include "localization.h"

static int centered(const char *text, unsigned int scale)
{
    return (256 - fontTextWidth(text, scale)) / 2;
}

bool crisisSelectScenePrepare(CatId player_cat)
{
    catTexturesReset();
    return catTextureLoad(player_cat, CAT_ACTION_IDLE);
}

void crisisSelectSceneDraw(const CatSelectionSession *session, uint8_t status,
                           const CrisisSelectState *state,
                           bool redraw_subscreen, bool save_warning)
{
    char status_line[48];
    char crisis_line[48];
    char range_line[48];
    char back[48];
    char confirm[48];
    uint16_t cream = RGB15(31, 29, 23);
    uint16_t gold = RGB15(31, 22, 5);
    if (session == NULL || state == NULL) {
        return;
    }
    snprintf(status_line, sizeof(status_line), "%s %u",
             textGet(TEXT_STATUS_GLOBAL_STATUS), (unsigned int)status);
    snprintf(crisis_line, sizeof(crisis_line), "%s %u",
             textGet(TEXT_PREBATTLE_CRISIS), (unsigned int)state->value);
    snprintf(range_line, sizeof(range_line), "%s %u - %u",
             textGet(TEXT_CHALLENGE_RANGE),
             (unsigned int)state->minimum, (unsigned int)state->maximum);
    snprintf(back, sizeof(back), "B %s", textGet(TEXT_MENU_BACK));
    snprintf(confirm, sizeof(confirm), "A %s", textGet(TEXT_MENU_CONFIRM));

    if (redraw_subscreen) {
        graphicsSubClear(RGB15(3, 4, 6));
        graphicsTextDrawSub(centered(textGet(TEXT_SELECT_CRISIS_TITLE),
                                     FONT_SCALE_HALF),
                            16, FONT_SCALE_HALF, gold,
                            textGet(TEXT_SELECT_CRISIS_TITLE));
        graphicsSubFillRect(8, 72, 240, 64, RGB15(7, 9, 13));
        graphicsTextDrawSub(20, 94, FONT_SCALE_ONE, gold, "<");
        graphicsTextDrawSub(centered(crisis_line, FONT_SCALE_ONE), 90,
                            FONT_SCALE_ONE, cream, crisis_line);
        graphicsTextDrawSub(228, 94, FONT_SCALE_ONE, gold, ">");
        graphicsSubFillRect(0, 144, 128, 48, RGB15(7, 9, 13));
        graphicsSubFillRect(128, 144, 128, 48, RGB15(6, 22, 22));
        graphicsTextDrawSub(16, 164, FONT_SCALE_HALF, cream, back);
        graphicsTextDrawSub(144, 164, FONT_SCALE_HALF, cream, confirm);
        if (save_warning) {
            graphicsTextDrawSub(8, 136, FONT_SCALE_HALF, gold,
                                textGet(TEXT_ERROR_SAVE_FAILED));
        }
    }

    graphicsFrameBegin();
    graphicsTopFillGradient(RGB15(6, 8, 11), RGB15(2, 3, 5),
                            RGB15(8, 7, 6), RGB15(13, 10, 7));
    catTextureDraw(session->player_cat, CAT_ACTION_IDLE, 0, 36, false);
    graphicsTextDrawTop(132, 28, FONT_SCALE_HALF, cream, status_line);
    graphicsTextDrawTop(132, 62, FONT_SCALE_ONE, gold, crisis_line);
    graphicsTextDrawTop(132, 104, FONT_SCALE_HALF, cream, range_line);
    graphicsFrameEnd();
}
