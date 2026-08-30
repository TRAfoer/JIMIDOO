#include "buff_select_scene.h"

#include <stdio.h>
#include <nds.h>

#include "font_layout.h"
#include "graphics_service.h"
#include "localization.h"

static int centered(const char *text, unsigned int scale)
{
    return (256 - fontTextWidth(text, scale)) / 2;
}

void buffSelectSceneDraw(const BuffSelectState *state,
                         const BuffRewardState *reward,
                         bool redraw_subscreen, bool save_warning)
{
    char remaining[64];
    unsigned int i;
    uint16_t cream = RGB15(31, 29, 23);
    uint16_t gold = RGB15(31, 22, 5);
    if (state == NULL || reward == NULL || !reward->choices_valid) return;
    snprintf(remaining, sizeof(remaining), "%s %u",
             textGet(TEXT_REWARD_COUNT), (unsigned int)reward->remaining);
    if (redraw_subscreen) {
        graphicsSubClear(RGB15(3, 4, 6));
        for (i = 0u; i < BUFF_REWARD_CHOICE_COUNT; ++i) {
            int y = 28 + (int)i * 38;
            bool selected = state->selected == i;
            graphicsSubFillRect(8, y, 240, 36,
                                selected ? RGB15(20, 14, 3) : RGB15(7, 9, 13));
            graphicsTextDrawSub(20, y + 11, FONT_SCALE_HALF,
                                selected ? gold : cream,
                                textGet(TEXT_BUFF_NAME(reward->choice[i])));
        }
        graphicsSubFillRect(0, 144, 256, 48, RGB15(6, 22, 22));
        graphicsTextDrawSub(centered(textGet(TEXT_MENU_CONFIRM),
                                     FONT_SCALE_HALF),
                            164, FONT_SCALE_HALF, cream,
                            textGet(TEXT_MENU_CONFIRM));
        if (save_warning) {
            graphicsTextDrawSub(8, 136, FONT_SCALE_HALF, gold,
                                textGet(TEXT_ERROR_SAVE_FAILED));
        }
    }
    graphicsFrameBegin();
    graphicsTopFillGradient(RGB15(6, 8, 11), RGB15(2, 3, 5),
                            RGB15(8, 7, 6), RGB15(13, 10, 7));
    graphicsTextDrawTop(centered(textGet(TEXT_BUFF_CHOOSE_TITLE),
                                 FONT_SCALE_ONE),
                        36, FONT_SCALE_ONE, gold,
                        textGet(TEXT_BUFF_CHOOSE_TITLE));
    graphicsTextDrawTop(centered(remaining, FONT_SCALE_HALF), 86,
                        FONT_SCALE_HALF, cream, remaining);
    graphicsTextDrawTop(centered(textGet(TEXT_BUFF_NAME(
                                 reward->choice[state->selected])),
                                 FONT_SCALE_ONE),
                        120, FONT_SCALE_ONE, cream,
                        textGet(TEXT_BUFF_NAME(reward->choice[state->selected])));
    graphicsFrameEnd();
}

void buffSelectSceneDrawSaving(void)
{
    const char *saving = textGet(TEXT_STATUS_SAVING);
    uint16_t cream = RGB15(31, 29, 23);
    uint16_t gold = RGB15(31, 22, 5);
    graphicsSubFillRect(30, 66, 196, 60, gold);
    graphicsSubFillRect(32, 68, 192, 56, RGB15(3, 4, 6));
    graphicsTextDrawSub(centered(saving, FONT_SCALE_HALF), 91,
                        FONT_SCALE_HALF, cream, saving);
}
