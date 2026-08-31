#ifndef JIMIDOU_GLYPH_FORMAT_H
#define JIMIDOU_GLYPH_FORMAT_H

#include <stdint.h>

/* Little-endian packed record format: <IIHHBBbbbB (18 bytes). */
#define JIMIDOO_GLYPH_MAGIC UINT32_C(0x3249474A)
#define JIMIDOO_GLYPH_DATA_MAGIC UINT32_C(0x3244474A)
#define JIMIDOO_GLYPH_VERSION 2
#define JIMIDOO_GLYPH_INDEX_HEADER_SIZE 32
#define JIMIDOO_GLYPH_DATA_HEADER_SIZE 24
#define JIMIDOO_GLYPH_DATA_BITS_PER_PIXEL 4
#define JIMIDOO_GLYPH_RECORD_SIZE 18
#define JIMIDOO_GLYPH_BUCKET_COUNT 4352

typedef struct JimiDooGlyphMetric {
    uint32_t codepoint;
    uint16_t x;
    uint16_t y;
    uint16_t width;
    uint16_t height;
    int16_t advance_x;
    int16_t bearing_x;
    int16_t bearing_y;
} JimiDooGlyphMetric;

#if defined(_MSC_VER)
#pragma pack(push, 1)
#define JIMIDOO_GLYPH_PACKED
#else
#define JIMIDOO_GLYPH_PACKED __attribute__((packed))
#endif

typedef struct JIMIDOO_GLYPH_PACKED JimiDooGlyphRecord {
    uint32_t codepoint;
    uint32_t data_offset;
    uint16_t data_length;
    uint16_t bucket;
    uint8_t width;
    uint8_t height;
    int8_t advance_x;
    int8_t bearing_x;
    int8_t bearing_y;
    uint8_t flags;
} JimiDooGlyphRecord;

#if defined(_MSC_VER)
#pragma pack(pop)
#endif
#undef JIMIDOO_GLYPH_PACKED

_Static_assert(sizeof(JimiDooGlyphRecord) == JIMIDOO_GLYPH_RECORD_SIZE,
               "glyph record format must remain packed");

#endif
