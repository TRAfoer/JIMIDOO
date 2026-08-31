#include <assert.h>
#include <stdint.h>
#include <string.h>

#include "font_cache.h"
#include "font_layout.h"

static JimiDooGlyphRecord record(uint32_t codepoint, uint8_t width,
                                 uint8_t height, int8_t advance_x)
{
    JimiDooGlyphRecord value = {0};
    value.codepoint = codepoint;
    value.width = width;
    value.height = height;
    value.advance_x = advance_x;
    return value;
}

static void assertRequestDeduplicatesUtf8AndIncludesMandatoryGlyphs(void)
{
    FontPreloadRequest request;
    static const uint32_t required[] = {
        UINT32_C(0x20), UINT32_C(0x25A1),
        '+', '-', '%', '.', '/', ':',
        '0', '1', '2', '3', '4', '5', '6', '7', '8', '9',
        UINT32_C(0xFFFD)
    };
    unsigned int index;

    fontPreloadRequestInit(&request);

    assert(fontPreloadRequestAddText(&request, "猫A猫"));
    assert(fontPreloadRequestCount(&request) == 2u + FONT_PRELOAD_MANDATORY_COUNT);
    assert(fontPreloadRequestContains(&request, UINT32_C(0x732B)));
    assert(fontPreloadRequestContains(&request, 'A'));
    assert(FONT_PRELOAD_MANDATORY_COUNT ==
           sizeof(required) / sizeof(required[0]));
    for (index = 0u; index < sizeof(required) / sizeof(required[0]); ++index) {
        assert(fontPreloadRequestContains(&request, required[index]));
    }
}

static void assertLayoutSortsAndPacksWithOnePixelShelves(void)
{
    const JimiDooGlyphRecord fixtures[] = {
        record(UINT32_C(0x732B), 4, 3, 7),
        record('A', 5, 4, 6)
    };
    FontCache cache;

    assert(fontCacheLayout(&cache, fixtures, 2u, 12u, 12u));
    assert(cache.glyph_count == 2u);
    assert(fontCacheFind(&cache, 'A')->metric.x == 1u);
    assert(fontCacheFind(&cache, 'A')->metric.y == 1u);
    assert(fontCacheFind(&cache, UINT32_C(0x732B))->metric.x == 1u);
    assert(fontCacheFind(&cache, UINT32_C(0x732B))->metric.y == 7u);
    assert(fontCacheFind(&cache, 'A')->metric.width == 5u);
    assert(fontCacheFind(&cache, UINT32_C(0x732B))->metric.height == 3u);
}

static void assertResolveFallsBackAndTextWidthUsesTheActiveCache(void)
{
    const JimiDooGlyphRecord fixtures[] = {
        record('A', 5, 4, 6),
        record(UINT32_C(0xFFFD), 6, 6, 9)
    };
    FontCache cache;

    assert(fontCacheLayout(&cache, fixtures, 2u, 32u, 16u));
    fontCacheSetActive(&cache);
    assert(fontCacheMissCount() == 0u);
    assert(fontCacheFind(&cache, UINT32_C(0x732B)) == NULL);
    assert(fontCacheResolve(&cache, UINT32_C(0x732B))->metric.codepoint == UINT32_C(0xFFFD));
    assert(fontGlyphFind(UINT32_C(0x732B))->codepoint == UINT32_C(0xFFFD));
    assert(fontCacheMissCount() == 1u);
    assert(fontGlyphFind('A')->codepoint == 'A');
    assert(fontCacheMissCount() == 1u);
    assert(fontTextWidth("\xFF" "A", FONT_SCALE_ONE) == 15);
    assert(fontCacheMissCount() == 1u);
}

static void assertActiveCacheMissDoesNotUseLegacyMetrics(void)
{
    const JimiDooGlyphRecord fixtures[] = { record('A', 5, 4, 6) };
    FontCache cache;

    assert(fontCacheLayout(&cache, fixtures, 1u, 32u, 16u));
    fontCacheSetActive(&cache);
    assert(fontGlyphFind('P') == NULL);
}

static void assertLayoutRejects128KiBOverflowWithoutChangingTheCache(void)
{
    JimiDooGlyphRecord fits[4];
    JimiDooGlyphRecord overflows[5];
    FontCache cache;
    unsigned int index;

    for (index = 0; index < 4u; ++index) {
        fits[index] = record(UINT32_C(0x41) + index, 254, 126, 1);
        overflows[index] = fits[index];
    }
    overflows[4] = record(UINT32_C(0x45), 254, 126, 1);

    assert(fontCacheLayout(&cache, fits, 4u, 1024u, 128u));
    assert(cache.image_bytes == 128u * 1024u);
    assert(!fontCacheLayout(&cache, overflows, 5u, 1024u, 128u));
    assert(cache.glyph_count == 4u);
    assert(fontCacheFind(&cache, 'D') != NULL);
    assert(fontCacheFind(&cache, 'E') == NULL);
}

int main(void)
{
    assertRequestDeduplicatesUtf8AndIncludesMandatoryGlyphs();
    assertLayoutSortsAndPacksWithOnePixelShelves();
    assertResolveFallsBackAndTextWidthUsesTheActiveCache();
    assertActiveCacheMissDoesNotUseLegacyMetrics();
    assertLayoutRejects128KiBOverflowWithoutChangingTheCache();
    return 0;
}
