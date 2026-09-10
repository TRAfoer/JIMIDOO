#include "font_catalog.h"

#include <limits.h>
#include <stdio.h>
#include <string.h>

#define FONT_CATALOG_HEADER_SIZE JIMIDOO_GLYPH_INDEX_HEADER_SIZE
#define FONT_CATALOG_DATA_HEADER_SIZE JIMIDOO_GLYPH_DATA_HEADER_SIZE
#define FONT_CATALOG_DIRECTORY_BYTES \
    ((JIMIDOO_GLYPH_BUCKET_COUNT + 1U) * 4U)
#define FONT_CATALOG_DECODE_CHUNK 256U
#define FONT_CATALOG_DIRECTORY_CHUNK 256U

#ifdef FONT_CATALOG_TEST_FREAD
size_t FONT_CATALOG_TEST_FREAD(void *destination, size_t item_size,
                               size_t item_count, FILE *file);
#define catalogFread FONT_CATALOG_TEST_FREAD
#else
#define catalogFread fread
#endif

#ifdef FONT_CATALOG_TEST_FOPEN
FILE *FONT_CATALOG_TEST_FOPEN(const char *path, const char *mode);
#define catalogFopen FONT_CATALOG_TEST_FOPEN
#else
#define catalogFopen fopen
#endif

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

static bool fileSize(FILE *file, uint32_t *size)
{
    long end;

    if (fseek(file, 0L, SEEK_END) != 0) {
        return false;
    }
    end = ftell(file);
    if (end < 0L || (unsigned long)end > UINT32_MAX ||
        fseek(file, 0L, SEEK_SET) != 0) {
        return false;
    }
    *size = (uint32_t)end;
    return true;
}

static bool readExactAt(FILE *file, uint32_t file_size, uint32_t offset,
                        void *destination, size_t size)
{
    if (size > UINT32_MAX || offset > file_size ||
        (uint32_t)size > file_size - offset || offset > LONG_MAX ||
        fseek(file, (long)offset, SEEK_SET) != 0) {
        return false;
    }
    return size == 0U || catalogFread(destination, 1U, size, file) == size;
}

#ifdef JIMIDOO_VERIFY_FONT_PAYLOADS
static bool crc32At(FILE *file, uint32_t file_size, uint32_t offset,
                    uint32_t size, uint32_t *result)
{
    uint8_t bytes[FONT_CATALOG_DECODE_CHUNK];
    uint32_t crc = UINT32_C(0xFFFFFFFF);
    uint32_t consumed = 0U;

    if (result == NULL) {
        return false;
    }
    while (consumed < size) {
        uint32_t chunk_size = size - consumed;
        uint32_t index;

        if (chunk_size > sizeof(bytes)) {
            chunk_size = sizeof(bytes);
        }
        if (!readExactAt(file, file_size, offset + consumed, bytes,
                         chunk_size)) {
            return false;
        }
        for (index = 0U; index < chunk_size; ++index) {
            unsigned int bit;

            crc ^= bytes[index];
            for (bit = 0U; bit < 8U; ++bit) {
                uint32_t mask = (uint32_t)-(int32_t)(crc & 1U);
                crc = (crc >> 1) ^ (UINT32_C(0xEDB88320) & mask);
            }
        }
        consumed += chunk_size;
    }
    *result = ~crc;
    return true;
}
#endif

static bool validDirectory(const FontCatalog *catalog)
{
    uint32_t bucket;

    if (catalog->bucket_starts[0] != 0U ||
        catalog->bucket_starts[JIMIDOO_GLYPH_BUCKET_COUNT] !=
            catalog->record_count) {
        return false;
    }
    for (bucket = 0U; bucket < JIMIDOO_GLYPH_BUCKET_COUNT; ++bucket) {
        if (catalog->bucket_starts[bucket] >
                catalog->bucket_starts[bucket + 1U] ||
            catalog->bucket_starts[bucket + 1U] > catalog->record_count) {
            return false;
        }
    }
    return true;
}

static bool readDirectory(FontCatalog *catalog)
{
    uint8_t bytes[FONT_CATALOG_DIRECTORY_CHUNK];
    uint32_t byte_offset = 0U;
    uint32_t bucket = 0U;

    while (byte_offset < FONT_CATALOG_DIRECTORY_BYTES) {
        uint32_t chunk_size = FONT_CATALOG_DIRECTORY_BYTES - byte_offset;
        uint32_t index;

        if (chunk_size > sizeof(bytes)) {
            chunk_size = sizeof(bytes);
        }
        if (!readExactAt((FILE *)catalog->index_file, catalog->index_size,
                         FONT_CATALOG_HEADER_SIZE + byte_offset, bytes,
                         chunk_size)) {
            return false;
        }
        for (index = 0U; index < chunk_size; index += 4U) {
            catalog->bucket_starts[bucket++] = readU32(&bytes[index]);
        }
        byte_offset += chunk_size;
    }
    return bucket == JIMIDOO_GLYPH_BUCKET_COUNT + 1U;
}

bool fontCatalogOpen(FontCatalog *catalog, const char *index_path,
                     const char *data_path)
{
    uint8_t header[FONT_CATALOG_HEADER_SIZE];
    uint8_t data_header[FONT_CATALOG_DATA_HEADER_SIZE];
    uint32_t expected_index_size;
    uint32_t index_data_size;
    uint32_t index_payload_size;
    uint32_t index_payload_crc;
#ifdef JIMIDOO_VERIFY_FONT_PAYLOADS
    uint32_t computed_payload_crc;
#endif

    if (catalog == NULL || index_path == NULL || data_path == NULL) {
        return false;
    }
    memset(catalog, 0, sizeof(*catalog));
    catalog->index_file = catalogFopen(index_path, "rb");
    if (catalog->index_file == NULL) {
        return false;
    }
    catalog->data_file = catalogFopen(data_path, "rb");
    if (catalog->data_file == NULL ||
        !fileSize((FILE *)catalog->index_file, &catalog->index_size) ||
        !fileSize((FILE *)catalog->data_file, &catalog->data_size) ||
        !readExactAt((FILE *)catalog->index_file, catalog->index_size, 0U,
                     header, sizeof(header)) ||
        !readExactAt((FILE *)catalog->data_file, catalog->data_size, 0U,
                     data_header, sizeof(data_header))) {
        fontCatalogClose(catalog);
        return false;
    }
    catalog->record_count = readU32(&header[12]);
    catalog->records_offset = FONT_CATALOG_HEADER_SIZE +
        FONT_CATALOG_DIRECTORY_BYTES;
    index_data_size = readU32(&header[20]);
    index_payload_size = readU32(&header[24]);
    index_payload_crc = readU32(&header[28]);
    catalog->data_payload_offset = readU16(&data_header[6]);
    catalog->data_payload_size = readU32(&data_header[8]);
    if (readU32(&header[0]) != JIMIDOO_GLYPH_MAGIC ||
        readU16(&header[4]) != JIMIDOO_GLYPH_VERSION ||
        readU16(&header[6]) != FONT_CATALOG_HEADER_SIZE ||
        readU16(&header[8]) != FONT_CATALOG_PIXEL_SIZE ||
        readU16(&header[10]) != JIMIDOO_GLYPH_RECORD_SIZE ||
        readU32(&header[16]) != JIMIDOO_GLYPH_BUCKET_COUNT ||
        readU32(&data_header[0]) != JIMIDOO_GLYPH_DATA_MAGIC ||
        readU16(&data_header[4]) != JIMIDOO_GLYPH_VERSION ||
        catalog->data_payload_offset != FONT_CATALOG_DATA_HEADER_SIZE ||
        readU16(&data_header[12]) != FONT_CATALOG_PIXEL_SIZE ||
        readU16(&data_header[14]) != JIMIDOO_GLYPH_DATA_BITS_PER_PIXEL ||
        readU32(&data_header[16]) != catalog->record_count ||
        readU32(&data_header[20]) != index_payload_crc ||
        index_data_size != catalog->data_size ||
        index_payload_size != catalog->data_payload_size ||
        catalog->data_payload_offset > catalog->data_size ||
        catalog->data_payload_size !=
            catalog->data_size - catalog->data_payload_offset ||
        catalog->record_count >
            (UINT32_MAX - catalog->records_offset) /
                JIMIDOO_GLYPH_RECORD_SIZE) {
        fontCatalogClose(catalog);
        return false;
    }
    expected_index_size = catalog->records_offset +
        catalog->record_count * JIMIDOO_GLYPH_RECORD_SIZE;
    if (catalog->index_size != expected_index_size ||
        !readDirectory(catalog) || !validDirectory(catalog)) {
        fontCatalogClose(catalog);
        return false;
    }
#ifdef JIMIDOO_VERIFY_FONT_PAYLOADS
    if (!crc32At((FILE *)catalog->data_file, catalog->data_size,
                 catalog->data_payload_offset, catalog->data_payload_size,
                 &computed_payload_crc) ||
        computed_payload_crc != index_payload_crc) {
        fontCatalogClose(catalog);
        return false;
    }
#endif
    catalog->is_open = true;
    return true;
}

static bool readRecord(FontCatalog *catalog, uint32_t index,
                       JimiDooGlyphRecord *record)
{
    uint8_t bytes[JIMIDOO_GLYPH_RECORD_SIZE];
    uint32_t offset;

    if (index >= catalog->record_count) {
        return false;
    }
    offset = catalog->records_offset + index * JIMIDOO_GLYPH_RECORD_SIZE;
    if (!readExactAt((FILE *)catalog->index_file, catalog->index_size,
                     offset, bytes, sizeof(bytes))) {
        return false;
    }
    record->codepoint = readU32(&bytes[0]);
    record->data_offset = readU32(&bytes[4]);
    record->data_length = readU16(&bytes[8]);
    record->bucket = readU16(&bytes[10]);
    record->width = bytes[12];
    record->height = bytes[13];
    record->advance_x = (int8_t)bytes[14];
    record->bearing_x = (int8_t)bytes[15];
    record->bearing_y = (int8_t)bytes[16];
    record->flags = bytes[17];
    return true;
}

static bool validRecord(const FontCatalog *catalog,
                        const JimiDooGlyphRecord *record, uint32_t bucket)
{
    uint32_t pixels = (uint32_t)record->width * record->height;
    uint32_t packed_size = (pixels + 1U) / 2U;

    return record->bucket == bucket && record->codepoint >> 8 == bucket &&
        record->data_length == packed_size &&
        record->data_offset <= catalog->data_payload_size &&
        record->data_length <=
            catalog->data_payload_size - record->data_offset;
}

static uint8_t expandNibble(uint8_t coverage)
{
    unsigned int alpha;

    if (coverage == 0U) {
        return 0U;
    }
    alpha = ((unsigned int)coverage * 31U + 7U) / 15U;
    return (uint8_t)((alpha << 3) | 7U);
}

static bool readPixels(FontCatalog *catalog,
                       const JimiDooGlyphRecord *record, uint8_t *pixels,
                       size_t pixel_capacity)
{
    uint8_t packed[FONT_CATALOG_DECODE_CHUNK];
    uint32_t pixel_count = (uint32_t)record->width * record->height;
    uint32_t packed_read = 0U;
    uint32_t pixel_written = 0U;

    if (pixels == NULL) {
        return pixel_capacity == 0U;
    }
    if (pixel_capacity < pixel_count) {
        return false;
    }
    while (packed_read < record->data_length) {
        uint32_t chunk_size = record->data_length - packed_read;
        uint32_t index;

        if (chunk_size > sizeof(packed)) {
            chunk_size = sizeof(packed);
        }
        if (!readExactAt((FILE *)catalog->data_file, catalog->data_size,
                         catalog->data_payload_offset + record->data_offset +
                             packed_read,
                         packed,
                         chunk_size)) {
            return false;
        }
        for (index = 0U; index < chunk_size && pixel_written < pixel_count;
             ++index) {
            pixels[pixel_written++] = expandNibble(packed[index] >> 4);
            if (pixel_written < pixel_count) {
                pixels[pixel_written++] = expandNibble(packed[index] & 15U);
            }
        }
        packed_read += chunk_size;
    }
    return pixel_written == pixel_count;
}

FontCatalogLookupStatus fontCatalogLookup(FontCatalog *catalog,
                                          uint32_t codepoint,
                                          JimiDooGlyphRecord *record,
                                          uint8_t *a5i3_pixels,
                                          size_t pixel_capacity)
{
    uint32_t bucket;
    uint32_t low;
    uint32_t high;
    JimiDooGlyphRecord candidate;

    if (catalog == NULL || !catalog->is_open || record == NULL ||
        codepoint > UINT32_C(0x10FFFF) ||
        (codepoint >= UINT32_C(0xD800) && codepoint <= UINT32_C(0xDFFF))) {
        return FONT_CATALOG_INVALID;
    }
    bucket = codepoint >> 8;
    low = catalog->bucket_starts[bucket];
    high = catalog->bucket_starts[bucket + 1U];
    while (low < high) {
        uint32_t middle = low + (high - low) / 2U;
        if (!readRecord(catalog, middle, &candidate) ||
            !validRecord(catalog, &candidate, bucket)) {
            return FONT_CATALOG_INVALID;
        }
        if (candidate.codepoint == codepoint) {
            if (!readPixels(catalog, &candidate, a5i3_pixels,
                            pixel_capacity)) {
                return FONT_CATALOG_INVALID;
            }
            *record = candidate;
            return FONT_CATALOG_FOUND;
        }
        if (candidate.codepoint < codepoint) {
            low = middle + 1U;
        }
        else {
            high = middle;
        }
    }
    if (low >= catalog->bucket_starts[bucket + 1U] ||
        !readRecord(catalog, low, &candidate) ||
        !validRecord(catalog, &candidate, bucket)) {
        return low >= catalog->bucket_starts[bucket + 1U] ?
            FONT_CATALOG_NOT_FOUND : FONT_CATALOG_INVALID;
    }
    if (candidate.codepoint != codepoint) {
        return FONT_CATALOG_NOT_FOUND;
    }
    if (!readPixels(catalog, &candidate, a5i3_pixels, pixel_capacity)) {
        return FONT_CATALOG_INVALID;
    }
    *record = candidate;
    return FONT_CATALOG_FOUND;
}

void fontCatalogClose(FontCatalog *catalog)
{
    if (catalog == NULL) {
        return;
    }
    if (catalog->index_file != NULL) {
        fclose((FILE *)catalog->index_file);
    }
    if (catalog->data_file != NULL) {
        fclose((FILE *)catalog->data_file);
    }
    memset(catalog, 0, sizeof(*catalog));
}
