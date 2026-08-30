#ifndef FONT_CACHE_H
#define FONT_CACHE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "generated/jimidou_glyph_format.h"
#include "generated/jimidou_font_metrics.h"

#define FONT_PRELOAD_CAPACITY 1024U
#define FONT_PRELOAD_MANDATORY_COUNT 2U
#define FONT_CACHE_MAX_GLYPHS FONT_PRELOAD_CAPACITY
#define FONT_CACHE_MAX_IMAGE_BYTES (128U * 1024U)

typedef struct FontPreloadRequest {
    uint32_t codepoints[FONT_PRELOAD_CAPACITY];
    unsigned int count;
} FontPreloadRequest;

typedef struct FontCachedGlyph {
    JimiDooGlyphMetric metric;
    JimiDooGlyphRecord source;
} FontCachedGlyph;

typedef struct FontCache {
    FontCachedGlyph glyphs[FONT_CACHE_MAX_GLYPHS];
    unsigned int glyph_count;
    unsigned int atlas_width;
    unsigned int atlas_height;
    unsigned int image_bytes;
} FontCache;

void fontPreloadRequestInit(FontPreloadRequest *request);
bool fontPreloadRequestAddText(FontPreloadRequest *request, const char *text);
bool fontPreloadRequestAddCodepoint(FontPreloadRequest *request,
                                    uint32_t codepoint);
unsigned int fontPreloadRequestCount(const FontPreloadRequest *request);
bool fontPreloadRequestContains(const FontPreloadRequest *request,
                                uint32_t codepoint);

bool fontCacheLayout(FontCache *cache, const JimiDooGlyphRecord *records,
                     unsigned int record_count, unsigned int atlas_width,
                     unsigned int atlas_height);
const FontCachedGlyph *fontCacheFind(const FontCache *cache,
                                     uint32_t codepoint);
const FontCachedGlyph *fontCacheResolve(const FontCache *cache,
                                        uint32_t codepoint);
void fontCacheSetActive(const FontCache *cache);
bool fontCacheHasActive(void);
const JimiDooGlyphMetric *fontCacheActiveResolve(uint32_t codepoint);

#endif
