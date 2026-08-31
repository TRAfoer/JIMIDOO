#include "font_cache.h"

#include <limits.h>
#include <string.h>

#include "font_layout.h"

#define FONT_CACHE_PADDING 1U

static const uint32_t mandatory_codepoints[FONT_PRELOAD_MANDATORY_COUNT] = {
    UINT32_C(0x20),
    UINT32_C(0x25A1),
    UINT32_C(0x2B),
    UINT32_C(0x2D),
    UINT32_C(0x25),
    UINT32_C(0x2E),
    UINT32_C(0x2F),
    UINT32_C(0x3A),
    UINT32_C(0x30),
    UINT32_C(0x31),
    UINT32_C(0x32),
    UINT32_C(0x33),
    UINT32_C(0x34),
    UINT32_C(0x35),
    UINT32_C(0x36),
    UINT32_C(0x37),
    UINT32_C(0x38),
    UINT32_C(0x39),
    UINT32_C(0xFFFD)
};

static FontCache staging_cache;
static const FontCache *active_cache;
static unsigned int active_cache_miss_count;

static bool isUnicodeScalar(uint32_t codepoint)
{
    return codepoint <= UINT32_C(0x10FFFF) &&
        !(codepoint >= UINT32_C(0xD800) && codepoint <= UINT32_C(0xDFFF));
}

static unsigned int lowerBound(const uint32_t *codepoints, unsigned int count,
                               uint32_t codepoint)
{
    unsigned int low = 0;
    unsigned int high = count;

    while (low < high) {
        unsigned int middle = low + (high - low) / 2U;
        if (codepoints[middle] < codepoint) {
            low = middle + 1U;
        }
        else {
            high = middle;
        }
    }
    return low;
}

void fontPreloadRequestInit(FontPreloadRequest *request)
{
    unsigned int index;

    if (request == NULL) {
        return;
    }
    memset(request, 0, sizeof(*request));
    for (index = 0; index < FONT_PRELOAD_MANDATORY_COUNT; ++index) {
        (void)fontPreloadRequestAddCodepoint(request, mandatory_codepoints[index]);
    }
}

bool fontPreloadRequestAddCodepoint(FontPreloadRequest *request,
                                    uint32_t codepoint)
{
    unsigned int insertion;
    unsigned int index;

    if (request == NULL || !isUnicodeScalar(codepoint)) {
        return false;
    }
    insertion = lowerBound(request->codepoints, request->count, codepoint);
    if (insertion < request->count &&
        request->codepoints[insertion] == codepoint) {
        return true;
    }
    if (request->count == FONT_PRELOAD_CAPACITY) {
        return false;
    }
    for (index = request->count; index > insertion; --index) {
        request->codepoints[index] = request->codepoints[index - 1U];
    }
    request->codepoints[insertion] = codepoint;
    ++request->count;
    return true;
}

bool fontPreloadRequestAddText(FontPreloadRequest *request, const char *text)
{
    FontPreloadRequest staged;
    uint32_t codepoint;

    if (request == NULL || text == NULL) {
        return false;
    }
    staged = *request;
    while (fontUtf8Next(&text, &codepoint)) {
        if (!fontPreloadRequestAddCodepoint(&staged, codepoint)) {
            return false;
        }
    }
    *request = staged;
    return true;
}

unsigned int fontPreloadRequestCount(const FontPreloadRequest *request)
{
    return request == NULL ? 0U : request->count;
}

bool fontPreloadRequestContains(const FontPreloadRequest *request,
                                uint32_t codepoint)
{
    unsigned int position;

    if (request == NULL) {
        return false;
    }
    position = lowerBound(request->codepoints, request->count, codepoint);
    return position < request->count && request->codepoints[position] == codepoint;
}

static void insertRecord(FontCache *cache, const JimiDooGlyphRecord *record)
{
    unsigned int position = cache->glyph_count;

    while (position > 0U &&
           cache->glyphs[position - 1U].source.codepoint > record->codepoint) {
        cache->glyphs[position] = cache->glyphs[position - 1U];
        --position;
    }
    cache->glyphs[position].source = *record;
    cache->glyphs[position].metric.codepoint = record->codepoint;
    cache->glyphs[position].metric.width = record->width;
    cache->glyphs[position].metric.height = record->height;
    cache->glyphs[position].metric.advance_x = record->advance_x;
    cache->glyphs[position].metric.bearing_x = record->bearing_x;
    cache->glyphs[position].metric.bearing_y = record->bearing_y;
    ++cache->glyph_count;
}

static bool cacheRecords(FontCache *cache, const JimiDooGlyphRecord *records,
                         unsigned int record_count)
{
    unsigned int index;

    for (index = 0; index < record_count; ++index) {
        const JimiDooGlyphRecord *record = &records[index];
        if (!isUnicodeScalar(record->codepoint)) {
            return false;
        }
        if (fontCacheFind(cache, record->codepoint) != NULL) {
            continue;
        }
        if (cache->glyph_count == FONT_CACHE_MAX_GLYPHS) {
            return false;
        }
        insertRecord(cache, record);
    }
    return true;
}

static bool packCache(FontCache *cache)
{
    unsigned int cursor_x = 0;
    unsigned int cursor_y = 0;
    unsigned int shelf_height = 0;
    unsigned int index;

    for (index = 0; index < cache->glyph_count; ++index) {
        FontCachedGlyph *glyph = &cache->glyphs[index];
        unsigned int width = glyph->metric.width;
        unsigned int height = glyph->metric.height;
        unsigned int outer_width;
        unsigned int outer_height;

        if (width == 0U || height == 0U) {
            glyph->metric.x = 0;
            glyph->metric.y = 0;
            continue;
        }
        outer_width = width + FONT_CACHE_PADDING * 2U;
        outer_height = height + FONT_CACHE_PADDING * 2U;
        if (outer_width > cache->atlas_width || outer_height > cache->atlas_height) {
            return false;
        }
        if (cursor_x + outer_width > cache->atlas_width) {
            cursor_x = 0;
            cursor_y += shelf_height;
            shelf_height = 0;
        }
        if (cursor_y + outer_height > cache->atlas_height) {
            return false;
        }
        glyph->metric.x = (uint16_t)(cursor_x + FONT_CACHE_PADDING);
        glyph->metric.y = (uint16_t)(cursor_y + FONT_CACHE_PADDING);
        cursor_x += outer_width;
        if (outer_height > shelf_height) {
            shelf_height = outer_height;
        }
    }
    return true;
}

bool fontCacheLayout(FontCache *cache, const JimiDooGlyphRecord *records,
                     unsigned int record_count, unsigned int atlas_width,
                     unsigned int atlas_height)
{
    unsigned int image_bytes;

    if (cache == NULL || (records == NULL && record_count != 0U) ||
        atlas_width == 0U || atlas_height == 0U ||
        atlas_width > UINT16_MAX || atlas_height > UINT16_MAX ||
        atlas_width > FONT_CACHE_MAX_IMAGE_BYTES / atlas_height) {
        return false;
    }
    image_bytes = atlas_width * atlas_height;
    if (image_bytes > FONT_CACHE_MAX_IMAGE_BYTES) {
        return false;
    }

    memset(&staging_cache, 0, sizeof(staging_cache));
    staging_cache.atlas_width = atlas_width;
    staging_cache.atlas_height = atlas_height;
    staging_cache.image_bytes = image_bytes;
    if (!cacheRecords(&staging_cache, records, record_count) ||
        !packCache(&staging_cache)) {
        return false;
    }
    *cache = staging_cache;
    return true;
}

const FontCachedGlyph *fontCacheFind(const FontCache *cache,
                                     uint32_t codepoint)
{
    unsigned int low = 0;
    unsigned int high;

    if (cache == NULL) {
        return NULL;
    }
    high = cache->glyph_count;
    while (low < high) {
        unsigned int middle = low + (high - low) / 2U;
        uint32_t candidate = cache->glyphs[middle].metric.codepoint;
        if (candidate < codepoint) {
            low = middle + 1U;
        }
        else {
            high = middle;
        }
    }
    if (low < cache->glyph_count &&
        cache->glyphs[low].metric.codepoint == codepoint) {
        return &cache->glyphs[low];
    }
    return NULL;
}

const FontCachedGlyph *fontCacheResolve(const FontCache *cache,
                                        uint32_t codepoint)
{
    const FontCachedGlyph *glyph = fontCacheFind(cache, codepoint);

    if (glyph != NULL) {
        return glyph;
    }
    return fontCacheFind(cache, UINT32_C(0xFFFD));
}

void fontCacheSetActive(const FontCache *cache)
{
    active_cache = cache;
    active_cache_miss_count = 0U;
}

bool fontCacheHasActive(void)
{
    return active_cache != NULL;
}

const JimiDooGlyphMetric *fontCacheActiveResolve(uint32_t codepoint)
{
    const FontCachedGlyph *glyph = fontCacheFind(active_cache, codepoint);

    if (glyph == NULL && active_cache != NULL) {
        if (active_cache_miss_count != UINT_MAX) {
            ++active_cache_miss_count;
        }
        glyph = fontCacheFind(active_cache, UINT32_C(0xFFFD));
    }

    return glyph == NULL ? NULL : &glyph->metric;
}

unsigned int fontCacheMissCount(void)
{
    return active_cache_miss_count;
}
