#ifndef JIMIDOU_GLYPH_FORMAT_H
#define JIMIDOU_GLYPH_FORMAT_H

#include <stdint.h>

/* Little-endian packed record format: <IIHHBBbbbB (18 bytes). */
#define JIMIDOO_GLYPH_MAGIC UINT32_C(0x3143474A)
#define JIMIDOO_GLYPH_VERSION 1
#define JIMIDOO_GLYPH_RECORD_SIZE 18
#define JIMIDOO_GLYPH_BUCKET_COUNT 4352

typedef struct __attribute__((packed)) JimiDooGlyphRecord {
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

_Static_assert(sizeof(JimiDooGlyphRecord) == JIMIDOO_GLYPH_RECORD_SIZE,
               "glyph record format must remain packed");

#endif
