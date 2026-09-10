#include "font_profile.h"

#include <stdio.h>
#include <string.h>

#ifdef FONT_PROFILE_TEST_FOPEN
FILE *FONT_PROFILE_TEST_FOPEN(const char *path, const char *mode);
#define profileFopen FONT_PROFILE_TEST_FOPEN
#else
#define profileFopen fopen
#endif

#ifdef FONT_PROFILE_TEST_FREAD
size_t FONT_PROFILE_TEST_FREAD(void *destination, size_t item_size,
                               size_t item_count, FILE *file);
#define profileFread FONT_PROFILE_TEST_FREAD
#else
#define profileFread fread
#endif

#define PROFILE_LOAD_PROGRESS_TOTAL 3U
#define PROFILE_MAX_RECORD_BYTES \
    (FONT_CACHE_MAX_GLYPHS * JIMIDOO_FONT_PROFILE_RECORD_SIZE)

static uint8_t staged_record_bytes[PROFILE_MAX_RECORD_BYTES];
static uint8_t staged_pixels[FONT_CACHE_MAX_IMAGE_BYTES];
static FontCache staged_cache;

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

static bool isUnicodeScalar(uint32_t codepoint)
{
    return codepoint <= UINT32_C(0x10FFFF) &&
        !(codepoint >= UINT32_C(0xD800) &&
          codepoint <= UINT32_C(0xDFFF));
}

static void reportProgress(FontProfileProgressCallback callback,
                           unsigned int loaded, void *context)
{
    if (callback != NULL) {
        callback(loaded, PROFILE_LOAD_PROGRESS_TOTAL, context);
    }
}

static bool decodeRecords(unsigned int record_count,
                          unsigned int atlas_width,
                          unsigned int atlas_height)
{
    unsigned int index;
    uint32_t previous_codepoint = 0U;

    memset(&staged_cache, 0, sizeof(staged_cache));
    staged_cache.glyph_count = record_count;
    staged_cache.atlas_width = atlas_width;
    staged_cache.atlas_height = atlas_height;
    staged_cache.image_bytes = atlas_width * atlas_height;
    for (index = 0U; index < record_count; ++index) {
        const uint8_t *record =
            &staged_record_bytes[index * JIMIDOO_FONT_PROFILE_RECORD_SIZE];
        FontCachedGlyph *glyph = &staged_cache.glyphs[index];
        uint32_t codepoint = readU32(&record[0]);
        uint16_t x = readU16(&record[4]);
        uint16_t y = readU16(&record[6]);
        uint8_t width = record[8];
        uint8_t height = record[9];

        if (!isUnicodeScalar(codepoint) ||
            (index > 0U && codepoint <= previous_codepoint) ||
            record[14] != 0U || record[15] != 0U ||
            ((width == 0U || height == 0U) && (x != 0U || y != 0U)) ||
            ((width != 0U && height != 0U) &&
             ((uint32_t)x + width > atlas_width ||
              (uint32_t)y + height > atlas_height))) {
            return false;
        }
        previous_codepoint = codepoint;
        glyph->metric.codepoint = codepoint;
        glyph->metric.x = x;
        glyph->metric.y = y;
        glyph->metric.width = width;
        glyph->metric.height = height;
        glyph->metric.advance_x = (int8_t)record[10];
        glyph->metric.bearing_x = (int8_t)record[11];
        glyph->metric.bearing_y = (int8_t)record[12];
        glyph->source.codepoint = codepoint;
        glyph->source.width = width;
        glyph->source.height = height;
        glyph->source.advance_x = (int8_t)record[10];
        glyph->source.bearing_x = (int8_t)record[11];
        glyph->source.bearing_y = (int8_t)record[12];
        glyph->source.flags = record[13];
    }
    return true;
}

#ifdef JIMIDOO_VERIFY_FONT_PAYLOADS
static uint32_t payloadCrc32(const uint8_t *records, size_t record_bytes,
                             const uint8_t *pixels, size_t image_bytes)
{
    uint32_t crc = UINT32_C(0xFFFFFFFF);
    size_t section;
    const uint8_t *sections[] = {records, pixels};
    const size_t sizes[] = {record_bytes, image_bytes};

    for (section = 0U; section < 2U; ++section) {
        size_t index;
        for (index = 0U; index < sizes[section]; ++index) {
            unsigned int bit;
            crc ^= sections[section][index];
            for (bit = 0U; bit < 8U; ++bit) {
                uint32_t mask = (uint32_t)-(int32_t)(crc & 1U);
                crc = (crc >> 1) ^ (UINT32_C(0xEDB88320) & mask);
            }
        }
    }
    return ~crc;
}
#endif

FontProfileLoadStatus fontProfileLoad(
    const JimiDooFontProfileDescriptor *descriptor,
    FontCache *cache, uint8_t *pixels, size_t pixel_capacity,
    FontProfileProgressCallback callback, void *context)
{
    uint8_t header[JIMIDOO_FONT_PROFILE_HEADER_SIZE];
    FILE *file;
    uint32_t record_count;
    uint32_t record_bytes;
    uint32_t image_bytes;
    uint32_t expected_crc;
    FontProfileLoadStatus status = FONT_PROFILE_LOAD_FORMAT_ERROR;

    if (descriptor == NULL || descriptor->path == NULL || cache == NULL ||
        pixels == NULL || descriptor->atlas_width == 0U ||
        descriptor->atlas_height == 0U) {
        return FONT_PROFILE_LOAD_INVALID_ARGUMENT;
    }
    file = profileFopen(descriptor->path, "rb");
    if (file == NULL) {
        return FONT_PROFILE_LOAD_OPEN_ERROR;
    }
    if (profileFread(header, 1U, sizeof(header), file) != sizeof(header)) {
        status = FONT_PROFILE_LOAD_SHORT_READ;
        goto close_file;
    }
    reportProgress(callback, 1U, context);
    record_count = readU32(&header[16]);
    record_bytes = readU32(&header[20]);
    image_bytes = readU32(&header[24]);
    expected_crc = readU32(&header[28]);
    if (readU32(&header[0]) != JIMIDOO_FONT_PROFILE_MAGIC ||
        readU16(&header[4]) != JIMIDOO_FONT_PROFILE_VERSION ||
        readU16(&header[6]) != JIMIDOO_FONT_PROFILE_HEADER_SIZE ||
        readU16(&header[8]) != JIMIDOO_FONT_PROFILE_RECORD_SIZE ||
        readU16(&header[10]) != descriptor->atlas_width ||
        readU16(&header[12]) != descriptor->atlas_height ||
        readU16(&header[14]) != 0U ||
        record_count != descriptor->glyph_count ||
        record_count > FONT_CACHE_MAX_GLYPHS ||
        record_bytes != record_count * JIMIDOO_FONT_PROFILE_RECORD_SIZE ||
        descriptor->atlas_width >
            FONT_CACHE_MAX_IMAGE_BYTES / descriptor->atlas_height ||
        image_bytes != (uint32_t)descriptor->atlas_width *
                       descriptor->atlas_height) {
        goto close_file;
    }
    if (image_bytes > FONT_CACHE_MAX_IMAGE_BYTES ||
        image_bytes > pixel_capacity) {
        status = FONT_PROFILE_LOAD_CAPACITY_ERROR;
        goto close_file;
    }
    if (profileFread(staged_record_bytes, 1U, record_bytes, file) !=
        record_bytes) {
        status = FONT_PROFILE_LOAD_SHORT_READ;
        goto close_file;
    }
    reportProgress(callback, 2U, context);
    if (!decodeRecords(record_count, descriptor->atlas_width,
                       descriptor->atlas_height)) {
        goto close_file;
    }
    if (profileFread(staged_pixels, 1U, image_bytes, file) != image_bytes) {
        status = FONT_PROFILE_LOAD_SHORT_READ;
        goto close_file;
    }
    reportProgress(callback, 3U, context);
    if (fgetc(file) != EOF) {
        goto close_file;
    }
#ifdef JIMIDOO_VERIFY_FONT_PAYLOADS
    if (payloadCrc32(staged_record_bytes, record_bytes,
                     staged_pixels, image_bytes) != expected_crc) {
        status = FONT_PROFILE_LOAD_CHECKSUM_ERROR;
        goto close_file;
    }
#else
    (void)expected_crc;
#endif
    *cache = staged_cache;
    memcpy(pixels, staged_pixels, image_bytes);
    status = FONT_PROFILE_LOAD_OK;

close_file:
    (void)fclose(file);
    return status;
}
