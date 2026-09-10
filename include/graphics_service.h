#ifndef GRAPHICS_SERVICE_H
#define GRAPHICS_SERVICE_H

#include <stdbool.h>
#include <stdint.h>

#include "font_cache.h"
#include "font_layout.h"
#include "game_config.h"
#include "generated/jimidou_font_profiles.h"

typedef void (*FontLoadProgressCallback)(unsigned int loaded,
                                         unsigned int total,
                                         void *context);

typedef enum GraphicsFontPreloadStatus {
    GRAPHICS_FONT_PRELOAD_OK,
    GRAPHICS_FONT_PRELOAD_WORKING_SET_TOO_LARGE,
    GRAPHICS_FONT_PRELOAD_CATALOG_ERROR,
    GRAPHICS_FONT_PRELOAD_UPLOAD_ERROR,
    GRAPHICS_FONT_PRELOAD_INVALID_REQUEST
} GraphicsFontPreloadStatus;

typedef enum CatAction {
    CAT_ACTION_YOWL,
    CAT_ACTION_HISS,
    CAT_ACTION_SCRATCH,
    CAT_ACTION_HIT,
    CAT_ACTION_HEAL,
    CAT_ACTION_DEAD,
    CAT_ACTION_IDLE,
    CAT_ACTION_COUNT
} CatAction;

typedef enum BattleBackgroundId {
    BATTLE_BACKGROUND_ALLEY_DAY,
    BATTLE_BACKGROUND_ALLEY_DUSK,
    BATTLE_BACKGROUND_ALLEY_RAIN,
    BATTLE_BACKGROUND_COUNT
} BattleBackgroundId;

#define CAT_TEXTURE_COUNT (CAT_COUNT * CAT_ACTION_COUNT)
#define CAT_TEXTURE_IMAGE_BYTES (128U * 128U)
#define CAT_TEXTURE_CACHE_CAT_LIMIT 2U
#define GRAPHICS_FONT_TEXTURE_MAX_BYTES (128U * 1024U)
#define BATTLE_BACKGROUND_TEXTURE_BYTES (128U * 128U)
#define GRAPHICS_TEXTURE_VRAM_BYTES (3U * 128U * 1024U)
#define GRAPHICS_TEXTURE_MAX_RESIDENT_BYTES \
    (GRAPHICS_FONT_TEXTURE_MAX_BYTES + \
     CAT_TEXTURE_CACHE_CAT_LIMIT * CAT_ACTION_COUNT * CAT_TEXTURE_IMAGE_BYTES + \
     BATTLE_BACKGROUND_TEXTURE_BYTES)

static inline int catTextureIndex(CatId cat, CatAction action)
{
    if ((unsigned int)cat >= CAT_COUNT ||
        (unsigned int)action >= CAT_ACTION_COUNT) {
        return CAT_TEXTURE_COUNT;
    }

    return cat * CAT_ACTION_COUNT + action;
}

bool graphicsInit(void);
GraphicsFontPreloadStatus graphicsFontPreload(
    const FontPreloadRequest *request, FontLoadProgressCallback callback,
    void *context);
GraphicsFontPreloadStatus graphicsFontActivateProfile(
    FontProfileId profile, FontLoadProgressCallback callback, void *context);
bool graphicsFontProfileActive(FontProfileId profile);
void graphicsFontCatalogReset(void);
bool graphicsFontContains(uint32_t codepoint);
void graphicsFrameBegin(void);
void graphicsFrameEnd(void);
/* 60 translucent draw calls per frame (one text string is one call).
 * Opaque rectangles/cats do not consume IDs; excess translucent draws skip.
 * Alpha text APIs and generic sprites consume IDs even with opacity 31.
 * Legacy graphicsTextDrawTop retains ID 1 and does not consume this budget. */
unsigned int graphicsTopAlphaDrawsRemaining(void);
bool graphicsPreviousFrameAvailable(void);
void graphicsTopDim(void);
void graphicsSubDim(void);
void graphicsTopFillGradient(uint16_t top_left, uint16_t bottom_left,
                             uint16_t bottom_right, uint16_t top_right);
void graphicsTopFillRect(int x, int y, int width, int height, uint16_t color);
void graphicsSubClear(uint16_t color);
void graphicsSubFillRect(int x, int y, int width, int height, uint16_t color);
void graphicsTextDrawTop(int x, int y, unsigned int scale, uint16_t color,
                         const char *text);
void graphicsTextDrawSub(int x, int y, unsigned int scale, uint16_t color,
                         const char *text);
/* Alpha variants: 0 skips drawing, 31 is opaque; values above 31 clamp.
 * Scale is 256 = 1x. Sub drawing requires background repaint each frame. */
void graphicsTopFillRectAlpha(int x, int y, int width, int height,
                              uint16_t color, unsigned int opacity);
void graphicsSubFillRectAlpha(int x, int y, int width, int height,
                              uint16_t color, unsigned int opacity);
void graphicsTextDrawTopAlpha(int x, int y, unsigned int scale, uint16_t color,
                              const char *text, unsigned int opacity);
void graphicsTextDrawSubAlpha(int x, int y, unsigned int scale, uint16_t color,
                              const char *text, unsigned int opacity);
void graphicsBootstrapTextDrawSub(int x, int y, unsigned int scale,
                                  uint16_t color, const char *text);

BattleBackgroundId battleBackgroundSelect(uint32_t entropy);
BattleBackgroundId battleBackgroundNext(uint32_t *state, uint32_t entropy);
bool battleBackgroundLoad(BattleBackgroundId background);
void battleBackgroundDraw(void);
void battleBackgroundReset(void);

bool catTextureLoad(CatId cat, CatAction action);
bool catTexturesLoad(CatId cat);
void catTexturesReset(void);
void catTextureDraw(CatId cat, CatAction action, int x, int y,
                    bool horizontal_flip);
void catTextureDrawScaled(CatId cat, CatAction action, int x, int y,
                          bool horizontal_flip, unsigned int scale);
void catTextureDrawScaledAlpha(CatId cat, CatAction action, int x, int y,
                               bool horizontal_flip, unsigned int scale,
                               unsigned int opacity);

#endif
