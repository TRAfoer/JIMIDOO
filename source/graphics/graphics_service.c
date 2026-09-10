#include "graphics_service.h"
#include "graphics_opacity.h"

#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include <filesystem.h>
#include <gl2d.h>
#include <nds.h>

#include "font_cache.h"
#include "font_catalog.h"
#include "font_profile.h"
#include "generated/jimidou_bootstrap_font.h"
#include "transition_profile.h"

#define SCREEN_WIDTH 256
#define SCREEN_HEIGHT 192
#define FONT_TEXTURE_SIZE GRAPHICS_FONT_TEXTURE_MAX_BYTES
#define FONT_RUNTIME_TEXTURE_WIDTH 1024U
#define FONT_RUNTIME_TEXTURE_HEIGHT 128U
#define FONT_PALETTE_ENTRIES 8
#define FONT_CATALOG_INDEX_PATH \
    "nitro:/fonts/jimidou_glyph_catalog.index.bin"
#define FONT_CATALOG_DATA_PATH \
    "nitro:/fonts/jimidou_glyph_catalog.data.bin"
#define FONT_BOOTSTRAP_IMAGE_PATH \
    "nitro:/fonts/jimidou_bootstrap_font.a5i3.bin"
#define FONT_GLYPH_SCRATCH_BYTES (UINT8_MAX * UINT8_MAX)
#define FONT_BOOTSTRAP_IMAGE_SIZE \
    (JIMIDOO_BOOTSTRAP_FONT_WIDTH * JIMIDOO_BOOTSTRAP_FONT_HEIGHT)

#ifdef GRAPHICS_TEST_FOPEN
FILE *GRAPHICS_TEST_FOPEN(const char *path, const char *mode);
#define graphicsFopen GRAPHICS_TEST_FOPEN
#else
#define graphicsFopen fopen
#endif

_Static_assert(FONT_TEXTURE_SIZE == FONT_CACHE_MAX_IMAGE_BYTES,
               "runtime font buffers must match the cache budget");
_Static_assert(GRAPHICS_TEXTURE_MAX_RESIDENT_BYTES <=
                   GRAPHICS_TEXTURE_VRAM_BYTES,
               "font and two-cat cache exceed texture VRAM");

static uint8_t font_texture_pixels[FONT_TEXTURE_SIZE]
    __attribute__((aligned(4)));
static uint8_t bootstrap_font_pixels[FONT_BOOTSTRAP_IMAGE_SIZE]
    __attribute__((aligned(4)));
static uint8_t staged_font_texture_pixels[GRAPHICS_FONT_TEXTURE_MAX_BYTES]
    __attribute__((aligned(4)));
static uint8_t glyph_scratch[FONT_GLYPH_SCRATCH_BYTES]
    __attribute__((aligned(4)));
static JimiDooGlyphRecord staged_font_records[FONT_PRELOAD_CAPACITY];
static FontCache active_font_cache;
static FontCache staged_font_cache;
static FontCatalog font_catalog;
static FontProfileId active_font_profile = FONT_PROFILE_INVALID;
static bool runtime_font_cache_active;
static int font_texture_id = -1;
static unsigned int font_texture_width = JIMIDOO_BOOTSTRAP_FONT_WIDTH;
static uint16_t *sub_pixels;
static bool previous_frame_available;

static uint16_t readU16(const uint8_t *bytes)
{
    return (uint16_t)((uint16_t)bytes[0] |
                      (uint16_t)((uint16_t)bytes[1] << 8));
}

static uint32_t readU32(const uint8_t *bytes)
{
    return (uint32_t)bytes[0] |
        ((uint32_t)bytes[1] << 8) |
        ((uint32_t)bytes[2] << 16) |
        ((uint32_t)bytes[3] << 24);
}

static uint32_t crc32(const uint8_t *bytes, size_t size)
{
    uint32_t crc = UINT32_C(0xFFFFFFFF);
    size_t index;

    for (index = 0U; index < size; ++index) {
        unsigned int bit;

        crc ^= bytes[index];
        for (bit = 0U; bit < 8U; ++bit) {
            uint32_t mask = (uint32_t)-(int32_t)(crc & 1U);
            crc = (crc >> 1) ^ (UINT32_C(0xEDB88320) & mask);
        }
    }
    return ~crc;
}

static bool readBootstrapFont(void)
{
    uint8_t header[JIMIDOO_BOOTSTRAP_HEADER_SIZE];
    FILE *file = graphicsFopen(FONT_BOOTSTRAP_IMAGE_PATH, "rb");
    bool valid;

    if (file == NULL) {
        return false;
    }
    valid = fread(header, 1U, sizeof(header), file) == sizeof(header) &&
        readU32(&header[0]) == JIMIDOO_BOOTSTRAP_MAGIC &&
        readU16(&header[4]) == JIMIDOO_BOOTSTRAP_VERSION &&
        readU16(&header[6]) == JIMIDOO_BOOTSTRAP_HEADER_SIZE &&
        readU32(&header[8]) == FONT_BOOTSTRAP_IMAGE_SIZE &&
        readU16(&header[12]) == JIMIDOO_BOOTSTRAP_FONT_WIDTH &&
        readU16(&header[14]) == JIMIDOO_BOOTSTRAP_FONT_HEIGHT &&
        readU16(&header[16]) == JIMIDOO_BOOTSTRAP_PIXEL_SIZE &&
        readU16(&header[18]) == JIMIDOO_BOOTSTRAP_PALETTE_INDEX &&
        readU32(&header[20]) == JIMIDOO_BOOTSTRAP_FONT_GLYPH_COUNT &&
        fread(bootstrap_font_pixels, 1U, FONT_BOOTSTRAP_IMAGE_SIZE, file) ==
            FONT_BOOTSTRAP_IMAGE_SIZE &&
        fgetc(file) == EOF &&
        readU32(&header[24]) ==
            crc32(bootstrap_font_pixels, FONT_BOOTSTRAP_IMAGE_SIZE);
    fclose(file);
    return valid;
}

static void initializeBootstrapCache(void)
{
    unsigned int index;

    memset(&active_font_cache, 0, sizeof(active_font_cache));
    active_font_cache.atlas_width = JIMIDOO_BOOTSTRAP_FONT_WIDTH;
    active_font_cache.atlas_height = JIMIDOO_BOOTSTRAP_FONT_HEIGHT;
    active_font_cache.image_bytes = FONT_BOOTSTRAP_IMAGE_SIZE;
    for (index = 0U; index < JIMIDOO_BOOTSTRAP_FONT_GLYPH_COUNT; ++index) {
        const JimiDooBootstrapGlyphMetric *source =
            &jimidou_bootstrap_font_glyphs[index];
        FontCachedGlyph *destination = &active_font_cache.glyphs[index];

        destination->metric.codepoint = source->codepoint;
        destination->metric.x = source->x;
        destination->metric.y = source->y;
        destination->metric.width = source->width;
        destination->metric.height = source->height;
        destination->metric.advance_x = source->advance_x;
        destination->metric.bearing_x = source->bearing_x;
        destination->metric.bearing_y = source->bearing_y;
        destination->source.codepoint = source->codepoint;
    }
    active_font_cache.glyph_count = JIMIDOO_BOOTSTRAP_FONT_GLYPH_COUNT;
}

static bool loadBootstrapFont(void)
{
    static const uint16_t bootstrap_palette[FONT_PALETTE_ENTRIES] = {
        0U, 0U, 0U, 0U, 0U, 0U, 0U,
        JIMIDOO_BOOTSTRAP_FONT_PALETTE_COLOR
    };

    if (!readBootstrapFont()) {
        return false;
    }
    memcpy(font_texture_pixels, bootstrap_font_pixels,
           FONT_BOOTSTRAP_IMAGE_SIZE);

    glGenTextures(1, &font_texture_id);
    glBindTexture(0, font_texture_id);
    if (!glTexImageNtr2D(GL_RGB8_A5, JIMIDOO_BOOTSTRAP_FONT_WIDTH,
                         JIMIDOO_BOOTSTRAP_FONT_HEIGHT, TEXGEN_TEXCOORD,
                         bootstrap_font_pixels, NULL) ||
        !glColorTableNtr(FONT_PALETTE_ENTRIES, bootstrap_palette)) {
        glDeleteTextures(1, &font_texture_id);
        font_texture_id = -1;
        return false;
    }
    initializeBootstrapCache();
    font_texture_width = JIMIDOO_BOOTSTRAP_FONT_WIDTH;
    fontCacheSetActive(&active_font_cache);
    runtime_font_cache_active = true;
    active_font_profile = FONT_PROFILE_INVALID;
    return true;
}

static bool openFontCatalog(void)
{
    return font_catalog.is_open ||
        fontCatalogOpen(&font_catalog, FONT_CATALOG_INDEX_PATH,
                        FONT_CATALOG_DATA_PATH);
}

static bool resolveCatalogRecord(uint32_t codepoint,
                                 JimiDooGlyphRecord *record)
{
    FontCatalogLookupStatus status =
        fontCatalogLookup(&font_catalog, codepoint, record, NULL, 0U);

    if (status == FONT_CATALOG_NOT_FOUND) {
        status = fontCatalogLookup(&font_catalog, UINT32_C(0xFFFD), record,
                                   NULL, 0U);
    }
    return status == FONT_CATALOG_FOUND;
}

static bool stageFontPixels(const FontPreloadRequest *request,
                            FontLoadProgressCallback callback, void *context,
                            unsigned int completed_before,
                            unsigned int total)
{
    unsigned int index;

    memset(staged_font_texture_pixels, 0, sizeof(staged_font_texture_pixels));
    for (index = 0U; index < request->count; ++index) {
        JimiDooGlyphRecord record;
        FontCatalogLookupStatus status;
        const FontCachedGlyph *cached;
        unsigned int row;

        record = staged_font_records[index];
        status = fontCatalogLookup(&font_catalog, record.codepoint, &record,
                                   glyph_scratch, sizeof(glyph_scratch));
        if (status != FONT_CATALOG_FOUND) {
            return false;
        }
        cached = fontCacheFind(&staged_font_cache, record.codepoint);
        if (cached == NULL) {
            return false;
        }
        for (row = 0U; row < record.height; ++row) {
            unsigned int destination =
                (cached->metric.y + row) * staged_font_cache.atlas_width +
                cached->metric.x;
            unsigned int source = row * record.width;
            memcpy(&staged_font_texture_pixels[destination],
                   &glyph_scratch[source], record.width);
        }
        if (callback != NULL) {
            callback(completed_before + index + 1U, total, context);
        }
    }
    return true;
}

static bool uploadStagedFont(void)
{
    static const uint16_t catalog_palette[FONT_PALETTE_ENTRIES] = {
        0U, 0U, 0U, 0U, 0U, 0U, 0U, UINT16_C(0x7FFF)
    };
    int staged_texture_id;
    int previous_texture_id;

    glGenTextures(1, &staged_texture_id);
    glBindTexture(0, staged_texture_id);
    if (!glTexImageNtr2D(GL_RGB8_A5, FONT_RUNTIME_TEXTURE_WIDTH,
                         FONT_RUNTIME_TEXTURE_HEIGHT, TEXGEN_TEXCOORD,
                         staged_font_texture_pixels, NULL) ||
        !glColorTableNtr(FONT_PALETTE_ENTRIES, catalog_palette)) {
        glDeleteTextures(1, &staged_texture_id);
        return false;
    }

    memcpy(font_texture_pixels, staged_font_texture_pixels,
           sizeof(font_texture_pixels));
    active_font_cache = staged_font_cache;
    previous_texture_id = font_texture_id;
    font_texture_id = staged_texture_id;
    font_texture_width = staged_font_cache.atlas_width;
    fontCacheSetActive(&active_font_cache);
    runtime_font_cache_active = true;
    if (previous_texture_id >= 0) {
        glDeleteTextures(1, &previous_texture_id);
    }
    return true;
}

GraphicsFontPreloadStatus graphicsFontPreload(
    const FontPreloadRequest *request, FontLoadProgressCallback callback,
    void *context)
{
    unsigned int index;
    unsigned int total;

    if (request == NULL) {
        return GRAPHICS_FONT_PRELOAD_INVALID_REQUEST;
    }
    if (request->count > FONT_PRELOAD_CAPACITY) {
        return GRAPHICS_FONT_PRELOAD_WORKING_SET_TOO_LARGE;
    }
    total = request->count * 2U + 1U;
    if (!openFontCatalog()) {
        fontCatalogClose(&font_catalog);
        return GRAPHICS_FONT_PRELOAD_CATALOG_ERROR;
    }
    transitionProfileMark("catalog-open-and-verify");
    for (index = 0U; index < request->count; ++index) {
        if (!resolveCatalogRecord(request->codepoints[index],
                                  &staged_font_records[index])) {
            graphicsFontCatalogReset();
            return GRAPHICS_FONT_PRELOAD_CATALOG_ERROR;
        }
        if (callback != NULL) {
            callback(index + 1U, total, context);
        }
    }
    transitionProfileMark("record-lookups");
    if (!fontCacheLayout(&staged_font_cache, staged_font_records,
                         request->count, FONT_RUNTIME_TEXTURE_WIDTH,
                         FONT_RUNTIME_TEXTURE_HEIGHT)) {
        return GRAPHICS_FONT_PRELOAD_WORKING_SET_TOO_LARGE;
    }
    if (!stageFontPixels(request, callback, context, request->count, total)) {
        graphicsFontCatalogReset();
        return GRAPHICS_FONT_PRELOAD_CATALOG_ERROR;
    }
    transitionProfileMark("pixel-reads-and-layout");
    if (!uploadStagedFont()) {
        return GRAPHICS_FONT_PRELOAD_UPLOAD_ERROR;
    }
    active_font_profile = FONT_PROFILE_INVALID;
    transitionProfileMark("texture-upload");
    if (callback != NULL) {
        callback(total, total, context);
    }
    return GRAPHICS_FONT_PRELOAD_OK;
}

GraphicsFontPreloadStatus graphicsFontActivateProfile(
    FontProfileId profile, FontLoadProgressCallback callback, void *context)
{
    FontProfileLoadStatus load_status;

    if ((unsigned int)profile >= FONT_PROFILE_COUNT) {
        return GRAPHICS_FONT_PRELOAD_INVALID_REQUEST;
    }
    if (profile == active_font_profile) {
        return GRAPHICS_FONT_PRELOAD_OK;
    }
    load_status = fontProfileLoad(
        &jimidou_font_profiles[profile], &staged_font_cache,
        staged_font_texture_pixels, sizeof(staged_font_texture_pixels),
        callback, context);
    if (load_status != FONT_PROFILE_LOAD_OK) {
        if (load_status == FONT_PROFILE_LOAD_CAPACITY_ERROR) {
            return GRAPHICS_FONT_PRELOAD_WORKING_SET_TOO_LARGE;
        }
        if (load_status == FONT_PROFILE_LOAD_INVALID_ARGUMENT) {
            return GRAPHICS_FONT_PRELOAD_INVALID_REQUEST;
        }
        return GRAPHICS_FONT_PRELOAD_CATALOG_ERROR;
    }
    transitionProfileMark("profile-sequential-read");
    if (!uploadStagedFont()) {
        return GRAPHICS_FONT_PRELOAD_UPLOAD_ERROR;
    }
    active_font_profile = profile;
    transitionProfileMark("texture-upload");
    return GRAPHICS_FONT_PRELOAD_OK;
}

bool graphicsFontProfileActive(FontProfileId profile)
{
    return (unsigned int)profile < FONT_PROFILE_COUNT &&
        profile == active_font_profile;
}

void graphicsFontCatalogReset(void)
{
    fontCatalogClose(&font_catalog);
}

bool graphicsFontContains(uint32_t codepoint)
{
    return runtime_font_cache_active &&
        fontCacheFind(&active_font_cache, codepoint) != NULL;
}

bool graphicsInit(void)
{
    powerOn(POWER_ALL_2D | POWER_3D_CORE | POWER_MATRIX);
    lcdMainOnTop();

    glScreen2D();
    videoSetMode(MODE_0_3D);
    videoSetModeSub(MODE_5_2D | DISPLAY_BG2_ACTIVE);

    vramSetBankA(VRAM_A_TEXTURE_SLOT0);
    vramSetBankB(VRAM_B_TEXTURE_SLOT1);
    vramSetBankC(VRAM_C_SUB_BG_0x06200000);
    vramSetBankD(VRAM_D_TEXTURE_SLOT3);
    vramSetBankE(VRAM_E_TEX_PALETTE);

    int sub_background = bgInitSub(2, BgType_Bmp16, BgSize_B16_256x256, 0, 0);
    sub_pixels = (uint16_t *)bgGetGfxPtr(sub_background);
    graphicsSubClear(RGB15(0, 0, 0));
    previous_frame_available = false;

    if (!nitroFSInit(NULL)) {
        return false;
    }
    return loadBootstrapFont();
}

void graphicsFrameBegin(void)
{
    glBegin2D();
    graphicsOpacityFrameBegin();
}

void graphicsFrameEnd(void)
{
    glEnd2D();
    /* Preserve submission order for overlapping translucent UI elements. */
    glFlush(GL_TRANS_MANUALSORT);
    previous_frame_available = true;
}

bool graphicsPreviousFrameAvailable(void)
{
    return previous_frame_available;
}

void graphicsTopDim(void)
{
    glPolyFmt(POLY_ALPHA(16) | POLY_CULL_NONE | POLY_ID(62));
    glBoxFilled(0, 0, SCREEN_WIDTH - 1, SCREEN_HEIGHT - 1,
                RGB15(0, 0, 0));
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1));
}

void graphicsSubDim(void)
{
    int index;

    if (sub_pixels == NULL) {
        return;
    }
    for (index = 0; index < SCREEN_WIDTH * SCREEN_HEIGHT; ++index) {
        uint16_t pixel = sub_pixels[index];
        unsigned int red = (pixel & 31U) >> 1;
        unsigned int green = ((pixel >> 5) & 31U) >> 1;
        unsigned int blue = ((pixel >> 10) & 31U) >> 1;
        sub_pixels[index] = (uint16_t)(red | (green << 5) | (blue << 10) |
                                       BIT(15));
    }
}

void graphicsTopFillGradient(uint16_t top_left, uint16_t bottom_left,
                             uint16_t bottom_right, uint16_t top_right)
{
    glBoxFilledGradient(0, 0, SCREEN_WIDTH - 1, SCREEN_HEIGHT - 1,
                        top_left, bottom_left, bottom_right, top_right);
}

void graphicsTopFillRect(int x, int y, int width, int height, uint16_t color)
{
    graphicsTopFillRectAlpha(x, y, width, height, color, 31);
}

void graphicsTopFillRectAlpha(int x, int y, int width, int height,
                              uint16_t color, unsigned int opacity)
{
    if (width <= 0 || height <= 0 || opacity == 0) return;
    /* Clip before coordinate addition, including extreme caller inputs. */
    if (x >= SCREEN_WIDTH || y >= SCREEN_HEIGHT) return;
    if (x < 0) { if (x <= -width) return; width += x; x = 0; }
    if (y < 0) { if (y <= -height) return; height += y; y = 0; }
    if (width > SCREEN_WIDTH - x) width = SCREEN_WIDTH - x;
    if (height > SCREEN_HEIGHT - y) height = SCREEN_HEIGHT - y;
    if (!graphicsOpacityBegin(opacity, false)) return;
    glBoxFilled(x, y, x + width - 1, y + height - 1, color);
    graphicsOpacityEnd();
}

void graphicsSubClear(uint16_t color)
{
    if (sub_pixels == NULL) {
        return;
    }
    uint16_t opaque = color | BIT(15);
    for (int index = 0; index < SCREEN_WIDTH * SCREEN_HEIGHT; ++index) {
        sub_pixels[index] = opaque;
    }
}

static uint16_t alphaBlend(uint16_t destination, uint16_t source,
                           unsigned int alpha);

void graphicsSubFillRect(int x, int y, int width, int height, uint16_t color)
{
    graphicsSubFillRectAlpha(x, y, width, height, color, 31);
}

void graphicsSubFillRectAlpha(int x, int y, int width, int height,
                              uint16_t color, unsigned int opacity)
{
    if (sub_pixels == NULL || width <= 0 || height <= 0 || opacity == 0) return;
    if (x >= SCREEN_WIDTH || y >= SCREEN_HEIGHT) return;
    if (x < 0) { if (x <= -width) return; width += x; x = 0; }
    if (y < 0) { if (y <= -height) return; height += y; y = 0; }
    if (width > SCREEN_WIDTH - x) width = SCREEN_WIDTH - x;
    if (height > SCREEN_HEIGHT - y) height = SCREEN_HEIGHT - y;
    if (opacity > 31U) opacity = 31U;
    for (int row = y; row < y + height; ++row) {
        for (int column = x; column < x + width; ++column) {
            uint16_t *pixel = &sub_pixels[row * SCREEN_WIDTH + column];
            *pixel = opacity == 31U ? (color | BIT(15)) : alphaBlend(*pixel, color, opacity);
        }
    }
}

static void drawTextTop(int x, int y, unsigned int scale, uint16_t color,
                         const char *text, unsigned int opacity, bool allocate_id)
{
    if (font_texture_id < 0 || text == NULL || scale == 0 || opacity == 0) {
        return;
    }

    if (allocate_id) {
        if (!graphicsOpacityBegin(opacity, true)) return;
    } else {
        /* Preserve the legacy text path without imposing the animation budget. */
        glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1));
    }
    glColor(color);

    int cursor = x;
    uint32_t codepoint;
    while (fontUtf8Next(&text, &codepoint)) {
        const JimiDooGlyphMetric *glyph = fontGlyphFind(codepoint);
        if (glyph == NULL) {
            continue;
        }
        if (glyph->width > 0 && glyph->height > 0) {
            glImage image = {
                .width = glyph->width,
                .height = glyph->height,
                .u_off = glyph->x,
                .v_off = glyph->y,
                .textureID = font_texture_id
            };
            glSpriteScaleXY(cursor + fontScaleMetric(glyph->bearing_x, scale),
                            y + fontScaleMetric(glyph->bearing_y, scale),
                            (s32)(scale << 4), (s32)(scale << 4),
                            GL_FLIP_NONE, &image);
        }
        cursor += fontScaleMetric(glyph->advance_x, scale);
    }
    graphicsOpacityEnd();
}

void graphicsTextDrawTop(int x, int y, unsigned int scale, uint16_t color,
                         const char *text)
{
    drawTextTop(x, y, scale, color, text, 31, false);
}

void graphicsTextDrawTopAlpha(int x, int y, unsigned int scale, uint16_t color,
                              const char *text, unsigned int opacity)
{
    drawTextTop(x, y, scale, color, text, opacity, true);
}

static uint16_t alphaBlend(uint16_t destination, uint16_t source,
                           unsigned int alpha)
{
    unsigned int inverse = 31U - alpha;
    unsigned int red = (((source & 31U) * alpha) +
                        ((destination & 31U) * inverse) + 15U) / 31U;
    unsigned int green = ((((source >> 5) & 31U) * alpha) +
                          (((destination >> 5) & 31U) * inverse) + 15U) / 31U;
    unsigned int blue = ((((source >> 10) & 31U) * alpha) +
                         (((destination >> 10) & 31U) * inverse) + 15U) / 31U;
    return (uint16_t)(red | (green << 5) | (blue << 10) | BIT(15));
}

static void drawGlyphSub(int x, int y, unsigned int scale, uint16_t color,
                         const JimiDooGlyphMetric *glyph, unsigned int opacity)
{
    int width = fontScaleMetric(glyph->width, scale);
    int height = fontScaleMetric(glyph->height, scale);
    if (width <= 0 || height <= 0) {
        return;
    }

    for (int destination_y = 0; destination_y < height; ++destination_y) {
        int screen_y = y + destination_y;
        if ((unsigned int)screen_y >= SCREEN_HEIGHT) {
            continue;
        }
        int source_y = glyph->y + destination_y * glyph->height / height;
        for (int destination_x = 0; destination_x < width; ++destination_x) {
            int screen_x = x + destination_x;
            if ((unsigned int)screen_x >= SCREEN_WIDTH) {
                continue;
            }
            int source_x = glyph->x + destination_x * glyph->width / width;
            unsigned int alpha =
                font_texture_pixels[source_y * font_texture_width + source_x] >> 3;
            if (opacity != 31U) alpha = (alpha * opacity + 15U) / 31U;
            if (alpha != 0) {
                uint16_t *pixel = &sub_pixels[screen_y * SCREEN_WIDTH + screen_x];
                *pixel = alphaBlend(*pixel, color, alpha);
            }
        }
    }
}

void graphicsTextDrawSub(int x, int y, unsigned int scale, uint16_t color,
                         const char *text)
{
    graphicsTextDrawSubAlpha(x, y, scale, color, text, 31);
}

void graphicsTextDrawSubAlpha(int x, int y, unsigned int scale, uint16_t color,
                         const char *text, unsigned int opacity)
{
    if (sub_pixels == NULL || font_texture_id < 0 || text == NULL || scale == 0 || opacity == 0) {
        return;
    }

    if (opacity > 31U) opacity = 31U;
    int cursor = x;
    uint32_t codepoint;
    while (fontUtf8Next(&text, &codepoint)) {
        const JimiDooGlyphMetric *glyph = fontGlyphFind(codepoint);
        if (glyph == NULL) {
            continue;
        }
        drawGlyphSub(cursor + fontScaleMetric(glyph->bearing_x, scale),
                     y + fontScaleMetric(glyph->bearing_y, scale),
                     scale, color, glyph, opacity);
        cursor += fontScaleMetric(glyph->advance_x, scale);
    }
}

static const JimiDooBootstrapGlyphMetric *bootstrapGlyphFind(
    uint32_t codepoint)
{
    unsigned int low = 0U;
    unsigned int high = JIMIDOO_BOOTSTRAP_FONT_GLYPH_COUNT;

    while (low < high) {
        unsigned int middle = low + (high - low) / 2U;
        uint32_t candidate = jimidou_bootstrap_font_glyphs[middle].codepoint;

        if (candidate < codepoint) {
            low = middle + 1U;
        } else {
            high = middle;
        }
    }
    if (low < JIMIDOO_BOOTSTRAP_FONT_GLYPH_COUNT &&
        jimidou_bootstrap_font_glyphs[low].codepoint == codepoint) {
        return &jimidou_bootstrap_font_glyphs[low];
    }
    if (codepoint != UINT32_C(0xFFFD)) {
        return bootstrapGlyphFind(UINT32_C(0xFFFD));
    }
    return NULL;
}

static void drawBootstrapGlyphSub(int x, int y, unsigned int scale,
                                  uint16_t color,
                                  const JimiDooBootstrapGlyphMetric *glyph)
{
    int width = fontScaleMetric(glyph->width, scale);
    int height = fontScaleMetric(glyph->height, scale);
    int destination_y;

    for (destination_y = 0; destination_y < height; ++destination_y) {
        int screen_y = y + destination_y;
        int destination_x;

        if ((unsigned int)screen_y >= SCREEN_HEIGHT) {
            continue;
        }
        for (destination_x = 0; destination_x < width; ++destination_x) {
            int screen_x = x + destination_x;
            int source_x;
            int source_y;
            unsigned int alpha;

            if ((unsigned int)screen_x >= SCREEN_WIDTH) {
                continue;
            }
            source_x = glyph->x + destination_x * glyph->width / width;
            source_y = glyph->y + destination_y * glyph->height / height;
            alpha = bootstrap_font_pixels[
                source_y * JIMIDOO_BOOTSTRAP_FONT_WIDTH + source_x] >> 3;
            if (alpha != 0U) {
                uint16_t *pixel = &sub_pixels[screen_y * SCREEN_WIDTH +
                                              screen_x];
                *pixel = alphaBlend(*pixel, color, alpha);
            }
        }
    }
}

void graphicsBootstrapTextDrawSub(int x, int y, unsigned int scale,
                                  uint16_t color, const char *text)
{
    int cursor = x;
    uint32_t codepoint;

    if (sub_pixels == NULL || text == NULL || scale == 0U) {
        return;
    }
    while (fontUtf8Next(&text, &codepoint)) {
        const JimiDooBootstrapGlyphMetric *glyph =
            bootstrapGlyphFind(codepoint);

        if (glyph == NULL) {
            continue;
        }
        drawBootstrapGlyphSub(
            cursor + fontScaleMetric(glyph->bearing_x, scale),
            y + fontScaleMetric(glyph->bearing_y, scale), scale, color, glyph);
        cursor += fontScaleMetric(glyph->advance_x, scale);
    }
}
