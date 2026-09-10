#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "font_profile.h"

#define TEST_PATH "test_font_profile.bin"
#define TEST_WIDTH 4U
#define TEST_HEIGHT 4U
#define TEST_IMAGE_BYTES (TEST_WIDTH * TEST_HEIGHT)
#define TEST_RECORD_BYTES (2U * JIMIDOO_FONT_PROFILE_RECORD_SIZE)
#define TEST_FILE_BYTES \
    (JIMIDOO_FONT_PROFILE_HEADER_SIZE + TEST_RECORD_BYTES + TEST_IMAGE_BYTES)

static unsigned int read_call_count;
static unsigned int read_seek_count;
static unsigned int fail_read_call;
static unsigned int progress_calls;
static unsigned int progress_loaded;
static unsigned int progress_total;
static FontCache test_cache;
static FontCache cache_before;
static uint8_t test_pixels[TEST_IMAGE_BYTES];
static uint8_t pixels_before[TEST_IMAGE_BYTES];

static const JimiDooFontProfileDescriptor descriptor = {
    TEST_PATH, TEST_WIDTH, TEST_HEIGHT, 2U
};

static void putU16(uint8_t *bytes, uint16_t value)
{
    bytes[0] = (uint8_t)value;
    bytes[1] = (uint8_t)(value >> 8);
}

static void putU32(uint8_t *bytes, uint32_t value)
{
    bytes[0] = (uint8_t)value;
    bytes[1] = (uint8_t)(value >> 8);
    bytes[2] = (uint8_t)(value >> 16);
    bytes[3] = (uint8_t)(value >> 24);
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

static void putRecord(uint8_t *record, uint32_t codepoint,
                      uint16_t x, uint16_t y,
                      uint8_t width, uint8_t height)
{
    memset(record, 0, JIMIDOO_FONT_PROFILE_RECORD_SIZE);
    putU32(&record[0], codepoint);
    putU16(&record[4], x);
    putU16(&record[6], y);
    record[8] = width;
    record[9] = height;
    record[10] = 5U;
}

static void makeValidFixture(uint8_t *fixture)
{
    unsigned int index;
    memset(fixture, 0, TEST_FILE_BYTES + 1U);
    putU32(&fixture[0], JIMIDOO_FONT_PROFILE_MAGIC);
    putU16(&fixture[4], JIMIDOO_FONT_PROFILE_VERSION);
    putU16(&fixture[6], JIMIDOO_FONT_PROFILE_HEADER_SIZE);
    putU16(&fixture[8], JIMIDOO_FONT_PROFILE_RECORD_SIZE);
    putU16(&fixture[10], TEST_WIDTH);
    putU16(&fixture[12], TEST_HEIGHT);
    putU32(&fixture[16], 2U);
    putU32(&fixture[20], TEST_RECORD_BYTES);
    putU32(&fixture[24], TEST_IMAGE_BYTES);
    putRecord(&fixture[JIMIDOO_FONT_PROFILE_HEADER_SIZE], 'A', 0U, 0U,
              1U, 1U);
    putRecord(&fixture[JIMIDOO_FONT_PROFILE_HEADER_SIZE +
                       JIMIDOO_FONT_PROFILE_RECORD_SIZE],
              'B', 3U, 3U, 1U, 1U);
    for (index = 0U; index < TEST_IMAGE_BYTES; ++index) {
        fixture[JIMIDOO_FONT_PROFILE_HEADER_SIZE + TEST_RECORD_BYTES + index] =
            (uint8_t)(index + 1U);
    }
    putU32(&fixture[28], crc32(
        &fixture[JIMIDOO_FONT_PROFILE_HEADER_SIZE],
        TEST_RECORD_BYTES + TEST_IMAGE_BYTES));
}

static void installFixture(const uint8_t *fixture, size_t size)
{
    FILE *file = fopen(TEST_PATH, "wb");
    assert(file != NULL);
    assert(fwrite(fixture, 1U, size, file) == size);
    assert(fclose(file) == 0);
    read_call_count = 0U;
    read_seek_count = 0U;
    fail_read_call = 0U;
    progress_calls = 0U;
}

FILE *fontProfileTestFopen(const char *path, const char *mode)
{
    return fopen(path, mode);
}

size_t fontProfileTestFread(void *destination, size_t item_size,
                            size_t item_count, FILE *file)
{
    ++read_call_count;
    if (read_call_count == fail_read_call && item_count > 0U) {
        return fread(destination, item_size, item_count - 1U, file);
    }
    return fread(destination, item_size, item_count, file);
}

static void recordProgress(unsigned int loaded, unsigned int total,
                           void *context)
{
    (void)context;
    ++progress_calls;
    progress_loaded = loaded;
    progress_total = total;
}

static void prepareSentinels(void)
{
    memset(&test_cache, 0xA5, sizeof(test_cache));
    memset(test_pixels, 0x5A, sizeof(test_pixels));
    cache_before = test_cache;
    memcpy(pixels_before, test_pixels, sizeof(test_pixels));
}

static void assertUnchanged(void)
{
    assert(memcmp(&test_cache, &cache_before, sizeof(test_cache)) == 0);
    assert(memcmp(test_pixels, pixels_before, sizeof(test_pixels)) == 0);
}

static void expectFailure(uint8_t *fixture, size_t size,
                          FontProfileLoadStatus expected)
{
    installFixture(fixture, size);
    prepareSentinels();
    assert(fontProfileLoad(&descriptor, &test_cache, test_pixels,
                           sizeof(test_pixels), NULL, NULL) == expected);
    assertUnchanged();
}

static void testValidProfileLoadsSequentially(void)
{
    uint8_t fixture[TEST_FILE_BYTES + 1U];
    makeValidFixture(fixture);
    installFixture(fixture, TEST_FILE_BYTES);
    memset(&test_cache, 0, sizeof(test_cache));
    memset(test_pixels, 0, sizeof(test_pixels));

    assert(fontProfileLoad(&descriptor, &test_cache, test_pixels,
                           sizeof(test_pixels), recordProgress, NULL) ==
           FONT_PROFILE_LOAD_OK);
    assert(test_cache.glyph_count == 2U);
    assert(test_cache.atlas_width == TEST_WIDTH);
    assert(test_cache.atlas_height == TEST_HEIGHT);
    assert(test_cache.image_bytes == TEST_IMAGE_BYTES);
    assert(test_cache.glyphs[0].metric.codepoint == 'A');
    assert(test_cache.glyphs[1].metric.codepoint == 'B');
    assert(test_cache.glyphs[1].metric.x == 3U);
    assert(test_pixels[0] == 1U);
    assert(test_pixels[15] == 16U);
    assert(read_seek_count == 0U);
    assert(read_call_count == 3U);
    assert(progress_calls == 3U);
    assert(progress_loaded == progress_total);
}

static void testHeaderValidationIsAtomic(void)
{
    uint8_t fixture[TEST_FILE_BYTES + 1U];

    makeValidFixture(fixture);
    putU32(&fixture[0], 0U);
    expectFailure(fixture, TEST_FILE_BYTES, FONT_PROFILE_LOAD_FORMAT_ERROR);
    makeValidFixture(fixture);
    putU16(&fixture[4], JIMIDOO_FONT_PROFILE_VERSION + 1U);
    expectFailure(fixture, TEST_FILE_BYTES, FONT_PROFILE_LOAD_FORMAT_ERROR);
    makeValidFixture(fixture);
    putU16(&fixture[14], 1U);
    expectFailure(fixture, TEST_FILE_BYTES, FONT_PROFILE_LOAD_FORMAT_ERROR);
    makeValidFixture(fixture);
    putU16(&fixture[8], JIMIDOO_FONT_PROFILE_RECORD_SIZE - 1U);
    expectFailure(fixture, TEST_FILE_BYTES, FONT_PROFILE_LOAD_FORMAT_ERROR);
}

static void testRecordValidationIsAtomic(void)
{
    uint8_t fixture[TEST_FILE_BYTES + 1U];
    uint8_t *second = &fixture[JIMIDOO_FONT_PROFILE_HEADER_SIZE +
                               JIMIDOO_FONT_PROFILE_RECORD_SIZE];

    makeValidFixture(fixture);
    putU32(second, 'A');
    putU32(&fixture[28], crc32(&fixture[JIMIDOO_FONT_PROFILE_HEADER_SIZE],
                              TEST_RECORD_BYTES + TEST_IMAGE_BYTES));
    expectFailure(fixture, TEST_FILE_BYTES, FONT_PROFILE_LOAD_FORMAT_ERROR);
    makeValidFixture(fixture);
    putU32(second, '@');
    putU32(&fixture[28], crc32(&fixture[JIMIDOO_FONT_PROFILE_HEADER_SIZE],
                              TEST_RECORD_BYTES + TEST_IMAGE_BYTES));
    expectFailure(fixture, TEST_FILE_BYTES, FONT_PROFILE_LOAD_FORMAT_ERROR);
    makeValidFixture(fixture);
    putU16(&second[4], TEST_WIDTH);
    putU32(&fixture[28], crc32(&fixture[JIMIDOO_FONT_PROFILE_HEADER_SIZE],
                              TEST_RECORD_BYTES + TEST_IMAGE_BYTES));
    expectFailure(fixture, TEST_FILE_BYTES, FONT_PROFILE_LOAD_FORMAT_ERROR);
}

static void testLengthCapacityReadAndChecksumFailuresAreAtomic(void)
{
    uint8_t fixture[TEST_FILE_BYTES + 1U];

    makeValidFixture(fixture);
    fixture[TEST_FILE_BYTES] = 0xEEU;
    expectFailure(fixture, TEST_FILE_BYTES + 1U,
                  FONT_PROFILE_LOAD_FORMAT_ERROR);

    makeValidFixture(fixture);
    installFixture(fixture, TEST_FILE_BYTES);
    prepareSentinels();
    assert(fontProfileLoad(&descriptor, &test_cache, test_pixels,
                           sizeof(test_pixels) - 1U, NULL, NULL) ==
           FONT_PROFILE_LOAD_CAPACITY_ERROR);
    assertUnchanged();

    makeValidFixture(fixture);
    installFixture(fixture, TEST_FILE_BYTES);
    prepareSentinels();
    fail_read_call = 2U;
    assert(fontProfileLoad(&descriptor, &test_cache, test_pixels,
                           sizeof(test_pixels), NULL, NULL) ==
           FONT_PROFILE_LOAD_SHORT_READ);
    assertUnchanged();

    makeValidFixture(fixture);
    fixture[TEST_FILE_BYTES - 1U] ^= 0xFFU;
    expectFailure(fixture, TEST_FILE_BYTES,
                  FONT_PROFILE_LOAD_CHECKSUM_ERROR);
}

int main(void)
{
    testValidProfileLoadsSequentially();
    testHeaderValidationIsAtomic();
    testRecordValidationIsAtomic();
    testLengthCapacityReadAndChecksumFailuresAreAtomic();
    (void)remove(TEST_PATH);
    puts("font profile tests passed");
    return 0;
}
