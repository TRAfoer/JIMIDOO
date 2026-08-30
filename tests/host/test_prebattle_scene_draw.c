#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "prebattle_scene.h"
#include "graphics_service.h"
#include "localization.h"

static unsigned int loads;
static unsigned int draws;
static unsigned int flips;
static unsigned int top_lines;
static bool checking_buff_rows;

int fontTextWidth(const char *text, unsigned int scale)
{ (void)scale; return (int)strlen(text) * 4; }
const char *textGet(GameTextId id)
{ if (id >= TEXT_CAT_ORANGE && id <= TEXT_CAT_BANANA) return "Cat"; return "Label"; }
bool catTextureLoad(CatId cat, CatAction action)
{ (void)cat; assert(action == CAT_ACTION_IDLE); ++loads; return true; }
void catTexturesReset(void) {}
void catTextureDraw(CatId cat, CatAction action, int x, int y, bool flip)
{ (void)cat; (void)action; (void)x; (void)y; ++draws; if (flip) ++flips; }
void graphicsFrameBegin(void) {}
void graphicsFrameEnd(void) {}
void graphicsTopFillGradient(uint16_t a, uint16_t b, uint16_t c, uint16_t d)
{ (void)a; (void)b; (void)c; (void)d; }
void graphicsTopFillRect(int x, int y, int w, int h, uint16_t color)
{ assert(x >= 0 && y >= 0 && x + w <= 256 && y + h <= 192); (void)color; }
void graphicsSubClear(uint16_t color) { (void)color; }
void graphicsSubFillRect(int x, int y, int w, int h, uint16_t color)
{ assert(x >= 0 && y >= 0 && x + w <= 256 && y + h <= 192); (void)color; }
void graphicsTextDrawSub(int x, int y, unsigned int scale, uint16_t color,
                         const char *text)
{ assert(x >= 0 && x < 256 && y >= 0 && y < 192); (void)scale; (void)color; (void)text; }
void graphicsTextDrawTop(int x, int y, unsigned int scale, uint16_t color,
                         const char *text)
{
    assert(x >= 0 && x < 256 && y >= 0 && y < 192);
    if (checking_buff_rows && y >= 30) assert(x == 6);
    (void)scale; (void)color; (void)text; ++top_lines;
}

int main(void)
{
    CatSelectionSession session;
    ProgressionState progression;
    PrebattleContext context;
    unsigned int overview_lines;

    catSelectionInit(&session, CAT_ORANGE, 1u);
    catSelectionSetCrisis(&session, 25u);
    session.enemy_cat = CAT_TABBY;
    session.enemy_valid = true;
    progressionInit(&progression);
    progression.layers[CAT_ORANGE][BUFF_STRONG] = 2u;
    context.selection = &session;
    context.progression = &progression;
    context.player_spec = progressionPlayerSpec(&progression, CAT_ORANGE);
    context.enemy_spec = fighterSpecForCatAtCrisis(CAT_TABBY, 25u);
    context.player_status = 20u;
    context.debug_mode = false;

    assert(prebattleScenePrepare(&context));
    prebattleSceneDraw(&context, PREBATTLE_VIEW_OVERVIEW, true, false);
    overview_lines = top_lines;
    assert(loads == 2u && draws == 2u && flips == 1u);
    assert(overview_lines >= 12u);
    checking_buff_rows = true;
    prebattleSceneDraw(&context, PREBATTLE_VIEW_PLAYER_BUFFS, true, false);
    checking_buff_rows = false;
    assert(top_lines >= overview_lines + 8u);
    prebattleSceneDraw(&context, PREBATTLE_VIEW_ENEMY_GROWTH, true, true);
    assert(top_lines > overview_lines + 8u);
    return 0;
}
