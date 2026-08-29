#include "prebattle_scene.h"

#include <stdio.h>

#include <nds.h>

#include "fighter_config.h"
#include "font_layout.h"
#include "graphics_service.h"
#include "localization.h"

static void drawValue(int x, int y, GameTextId id, int value)
{
    char line[48];
    snprintf(line, sizeof(line), "%s %d", textGet(id), value);
    graphicsTextDrawTop(x, y, FONT_SCALE_HALF, RGB15(31, 29, 23), line);
}

static void drawFighter(int x, int y, CatId cat, const FighterSpec *spec)
{
    char line[48];
    graphicsTextDrawTop(x, y, FONT_SCALE_HALF, RGB15(31, 22, 5),
                        textGet(TEXT_CAT_NAME(cat)));
    drawValue(x, y + 12, TEXT_STATUS_HP, spec->max_hp);
    drawValue(x, y + 23, TEXT_STATUS_ATTACK, spec->attack);
    drawValue(x, y + 34, TEXT_STATUS_RAGE_GAIN, spec->rage_per_tick);
    drawValue(x, y + 45, TEXT_STATUS_HEAL_RATE, spec->heal_per_tick);
    drawValue(x, y + 56, TEXT_STATUS_RAGE_CAP, spec->rage_cap);
    snprintf(line, sizeof(line), "%s %u.%u%s",
             textGet(TEXT_STATUS_COOLDOWN),
             (unsigned int)spec->action_cd_frames / 60u,
             ((unsigned int)spec->action_cd_frames % 60u) / 6u,
             textGet(TEXT_UNIT_SECONDS_SHORT));
    graphicsTextDrawTop(x, y + 67, FONT_SCALE_HALF, RGB15(31, 29, 23), line);
}

static int buffEffect(const PrebattleContext *context, BuffId buff)
{
    FighterSpec base = fighterSpecForCat(context->selection->player_cat);
    switch (buff) {
        case BUFF_STRONG: return context->player_spec.max_hp - base.max_hp;
        case BUFF_FIERCE: return context->player_spec.attack - base.attack;
        case BUFF_AGILE:
            return (int)base.action_cd_frames -
                   (int)context->player_spec.action_cd_frames;
        case BUFF_LOUD_VOICE:
            return context->player_spec.rage_per_tick - base.rage_per_tick;
        case BUFF_GUM_EXPERT:
            return context->player_spec.heal_per_tick - base.heal_per_tick;
        case BUFF_DODGE:
            return context->player_spec.dodge_percent - base.dodge_percent;
        case BUFF_DANGER_SENSE:
            return context->player_spec.warning_percent - base.warning_percent;
        case BUFF_RAGE_CAPACITY:
            return context->player_spec.rage_cap - base.rage_cap;
        default: return 0;
    }
}

static void drawPlayerBuffs(const PrebattleContext *context)
{
    unsigned int i;
    const uint32_t *layers =
        context->progression->layers[context->selection->player_cat];
    graphicsTextDrawTop(76, 8, FONT_SCALE_ONE, RGB15(31, 22, 5),
                        textGet(TEXT_PLAYER_BUFFS));
    for (i = 0u; i < BUFF_COUNT; ++i) {
        char line[64];
        int x = i < 4u ? 6 : 132;
        int y = 44 + (int)(i % 4u) * 32;
        snprintf(line, sizeof(line), "%s %s%lu +%d",
                 textGet(TEXT_BUFF_NAME(i)), textGet(TEXT_BUFF_LEVEL),
                 (unsigned long)layers[i], buffEffect(context, (BuffId)i));
        graphicsTextDrawTop(x, y, FONT_SCALE_HALF, RGB15(31, 29, 23), line);
    }
}

static void drawEnemyGrowth(const PrebattleContext *context)
{
    FighterSpec base = fighterSpecForCat(context->selection->enemy_cat);
    char line[80];
    graphicsTextDrawTop(76, 8, FONT_SCALE_ONE, RGB15(31, 22, 5),
                        textGet(TEXT_ENEMY_GROWTH));
    snprintf(line, sizeof(line), "%s %s %d  %s %d",
             textGet(TEXT_STATUS_HP), textGet(TEXT_STAT_BASE), base.max_hp,
             textGet(TEXT_STAT_FINAL), context->enemy_spec.max_hp);
    graphicsTextDrawTop(12, 52, FONT_SCALE_HALF, RGB15(31, 29, 23), line);
    snprintf(line, sizeof(line), "%s %s %d  %s %d",
             textGet(TEXT_STATUS_ATTACK), textGet(TEXT_STAT_BASE), base.attack,
             textGet(TEXT_STAT_FINAL), context->enemy_spec.attack);
    graphicsTextDrawTop(12, 78, FONT_SCALE_HALF, RGB15(31, 29, 23), line);
    snprintf(line, sizeof(line), "%s %s %u  %s %u",
             textGet(TEXT_STATUS_COOLDOWN), textGet(TEXT_STAT_BASE),
             (unsigned int)base.action_cd_frames,
             textGet(TEXT_STAT_FINAL),
             (unsigned int)context->enemy_spec.action_cd_frames);
    graphicsTextDrawTop(12, 104, FONT_SCALE_HALF, RGB15(31, 29, 23), line);
    graphicsTextDrawTop(12, 142, FONT_SCALE_HALF, RGB15(31, 22, 5),
                        textGet(TEXT_NO_SPECIALIZATION));
}

bool prebattleScenePrepare(const PrebattleContext *context)
{
    const CatSelectionSession *selection;
    if (context == NULL || context->selection == NULL ||
        context->progression == NULL) return false;
    selection = context->selection;
    if (!selection->enemy_valid || !selection->crisis_valid) return false;
    catTexturesReset();
    if (!catTextureLoad(selection->player_cat, CAT_ACTION_IDLE)) return false;
    if (selection->enemy_cat != selection->player_cat &&
        !catTextureLoad(selection->enemy_cat, CAT_ACTION_IDLE)) return false;
    return true;
}

void prebattleSceneDraw(const PrebattleContext *context,
                        PrebattleViewMode mode, bool redraw_subscreen,
                        bool save_warning)
{
    const CatSelectionSession *selection;
    char crisis[48];
    if (context == NULL || context->selection == NULL) return;
    selection = context->selection;
    if (redraw_subscreen) {
        graphicsSubClear(RGB15(3, 4, 6));
        graphicsSubFillRect(0, 8, 128, 40,
                            mode == PREBATTLE_VIEW_PLAYER_BUFFS
                                ? RGB15(20, 14, 3) : RGB15(7, 9, 13));
        graphicsSubFillRect(128, 8, 128, 40,
                            mode == PREBATTLE_VIEW_ENEMY_GROWTH
                                ? RGB15(20, 14, 3) : RGB15(7, 9, 13));
        graphicsTextDrawSub(12, 22, FONT_SCALE_HALF, RGB15(31, 29, 23),
                            textGet(TEXT_PLAYER_BUFFS));
        graphicsTextDrawSub(144, 22, FONT_SCALE_HALF, RGB15(31, 29, 23),
                            textGet(TEXT_ENEMY_GROWTH));
        graphicsTextDrawSub(76, 72, FONT_SCALE_ONE, RGB15(31, 22, 5),
                            textGet(TEXT_PREBATTLE_TITLE));
        graphicsSubFillRect(0, 144, 128, 48, RGB15(7, 9, 13));
        graphicsSubFillRect(128, 144, 128, 48, RGB15(6, 22, 22));
        graphicsTextDrawSub(24, 164, FONT_SCALE_HALF, RGB15(31, 29, 23),
                            textGet(TEXT_MENU_BACK));
        graphicsTextDrawSub(148, 164, FONT_SCALE_HALF, RGB15(31, 29, 23),
                            textGet(TEXT_PREBATTLE_START));
        if (save_warning) {
            graphicsTextDrawSub(8, 136, FONT_SCALE_HALF, RGB15(31, 22, 5),
                                textGet(TEXT_ERROR_SAVE_FAILED));
        }
    }
    graphicsFrameBegin();
    graphicsTopFillGradient(RGB15(6, 8, 11), RGB15(2, 3, 5),
                            RGB15(8, 7, 6), RGB15(13, 10, 7));
    snprintf(crisis, sizeof(crisis), "%s %u",
             textGet(TEXT_PREBATTLE_CRISIS), (unsigned int)selection->crisis);
    if (mode == PREBATTLE_VIEW_PLAYER_BUFFS) {
        drawPlayerBuffs(context);
    } else if (mode == PREBATTLE_VIEW_ENEMY_GROWTH) {
        drawEnemyGrowth(context);
    } else {
        graphicsTextDrawTop(72, 4, FONT_SCALE_HALF, RGB15(31, 22, 5), crisis);
        catTextureDraw(selection->player_cat, CAT_ACTION_IDLE, 0, -16, false);
        catTextureDraw(selection->enemy_cat, CAT_ACTION_IDLE, 128, -16, true);
        drawFighter(6, 112, selection->player_cat, &context->player_spec);
        drawFighter(132, 112, selection->enemy_cat, &context->enemy_spec);
    }
    graphicsFrameEnd();
}
