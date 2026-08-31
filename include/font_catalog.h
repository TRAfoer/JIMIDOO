#ifndef FONT_CATALOG_H
#define FONT_CATALOG_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "generated/jimidou_glyph_format.h"

#define FONT_CATALOG_PIXEL_SIZE 24U

typedef enum FontCatalogLookupStatus {
    FONT_CATALOG_FOUND,
    FONT_CATALOG_NOT_FOUND,
    FONT_CATALOG_INVALID
} FontCatalogLookupStatus;

typedef struct FontCatalog {
    void *index_file;
    void *data_file;
    uint32_t bucket_starts[JIMIDOO_GLYPH_BUCKET_COUNT + 1U];
    uint32_t records_offset;
    uint32_t record_count;
    uint32_t index_size;
    uint32_t data_size;
    uint32_t data_payload_offset;
    uint32_t data_payload_size;
    bool is_open;
} FontCatalog;

bool fontCatalogOpen(FontCatalog *catalog, const char *index_path,
                     const char *data_path);
FontCatalogLookupStatus fontCatalogLookup(FontCatalog *catalog,
                                          uint32_t codepoint,
                                          JimiDooGlyphRecord *record,
                                          uint8_t *a5i3_pixels,
                                          size_t pixel_capacity);
void fontCatalogClose(FontCatalog *catalog);

#endif
