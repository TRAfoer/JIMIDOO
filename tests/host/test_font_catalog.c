#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <filesystem.h>
#include <gl2d.h>
#include <nds.h>

#include "font_catalog.h"
#include "graphics_service.h"
#include "generated/jimidou_bootstrap_font.h"

#define TEST_INDEX_PATH "test_font_catalog.index.bin"
#define TEST_DATA_PATH "test_font_catalog.data.bin"
#define TEST_BAD_INDEX_PATH "test_font_catalog_bad.index.bin"
#define TEST_BAD_DATA_PATH "test_font_catalog_bad.data.bin"
#define TEST_BOOTSTRAP_PATH "test_font_catalog_bootstrap.a5i3.bin"
#define TEST_PROFILE_PATH "test_font_catalog.profile.bin"
#define TEST_BUCKET_ENTRIES (JIMIDOO_GLYPH_BUCKET_COUNT + 1U)

typedef struct FixtureGlyph {
    uint32_t codepoint;
    uint32_t data_offset;
    uint16_t data_length;
    uint8_t width;
    uint8_t height;
    int8_t advance_x;
    uint8_t flags;
} FixtureGlyph;

static const FixtureGlyph fixture_glyphs[] = {
    { UINT32_C(0x20), 0U, 0U, 3U, 0U, 3, 1U },
    { UINT32_C(0x41), 0U, 2U, 3U, 1U, 4, 0U },
    { UINT32_C(0x42), 2U, 1U, 2U, 1U, 3, 0U },
    { UINT32_C(0x5A), 6U, 128U, 1U, 255U, 1, 0U },
    { UINT32_C(0x732B), 3U, 2U, 2U, 2U, 4, 0U },
    { UINT32_C(0xFFFD), 5U, 1U, 1U, 1U, 2, 0U }
};

static const uint8_t fixture_data[134] = {
    0xF1U, 0x80U, 0x8FU, 0x12U, 0x34U, 0x00U, 0xF0U
};

static unsigned int catalog_read_count;
static unsigned int data_file_read_count;
static size_t data_file_bytes_read;
static FILE *tracked_data_file;
static unsigned int upload_read_count;
static unsigned int first_progress_read_count;
static unsigned int progress_call_count;
static unsigned int bootstrap_open_count;
static unsigned int legacy_atlas_open_count;
static unsigned int profile_open_count;
static unsigned int profile_read_count;
static unsigned int texture_upload_count;
static bool upload_succeeds = true;
static bool fail_catalog_reads;
static uint32_t absent_during_upload;
static int next_texture_id = 10;
static uint16_t sub_test_pixels[256 * 256];
static unsigned int poly_format_calls;
static int first_poly_format;
static int last_poly_format;
static int last_flush_mode;
static unsigned int filled_box_calls;
static int filled_box_x1;
static int filled_box_y1;
static int filled_box_x2;
static int filled_box_y2;
static uint16_t filled_box_color;

typedef struct ProgressTrace {
    unsigned int last_loaded;
    unsigned int maximum_loaded;
    unsigned int total;
    unsigned int reported_loaded[2];
    unsigned int reported_total[2];
    unsigned int report_count;
    bool saw_complete;
} ProgressTrace;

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

static const JimiDooBootstrapGlyphMetric *bootstrapMetric(uint32_t codepoint)
{
    unsigned int index;

    for (index = 0U; index < JIMIDOO_BOOTSTRAP_FONT_GLYPH_COUNT; ++index) {
        if (jimidou_bootstrap_font_glyphs[index].codepoint == codepoint) {
            return &jimidou_bootstrap_font_glyphs[index];
        }
    }
    return NULL;
}

static void writeU16(FILE *file, uint16_t value)
{
    const uint8_t bytes[] = {
        (uint8_t)value,
        (uint8_t)(value >> 8)
    };
    assert(fwrite(bytes, 1U, sizeof(bytes), file) == sizeof(bytes));
}

static void writeU32(FILE *file, uint32_t value)
{
    const uint8_t bytes[] = {
        (uint8_t)value,
        (uint8_t)(value >> 8),
        (uint8_t)(value >> 16),
        (uint8_t)(value >> 24)
    };
    assert(fwrite(bytes, 1U, sizeof(bytes), file) == sizeof(bytes));
}

static uint32_t bucketStart(uint32_t bucket)
{
    uint32_t index = 0U;
    while (index < (uint32_t)(sizeof(fixture_glyphs) /
                              sizeof(fixture_glyphs[0])) &&
           (fixture_glyphs[index].codepoint >> 8) < bucket) {
        ++index;
    }
    return index;
}

static void writeRecord(FILE *file, const FixtureGlyph *glyph)
{
    writeU32(file, glyph->codepoint);
    writeU32(file, glyph->data_offset);
    writeU16(file, glyph->data_length);
    writeU16(file, (uint16_t)(glyph->codepoint >> 8));
    assert(fputc(glyph->width, file) != EOF);
    assert(fputc(glyph->height, file) != EOF);
    assert(fputc((uint8_t)glyph->advance_x, file) != EOF);
    assert(fputc(0, file) != EOF);
    assert(fputc(0, file) != EOF);
    assert(fputc(glyph->flags, file) != EOF);
}

static void writeProfileFixture(unsigned int glyph_count)
{
    FILE *file = fopen(TEST_PROFILE_PATH, "wb");
    uint8_t zeroes[1024] = {0};
    unsigned int index;

    assert(file != NULL);
    writeU32(file, JIMIDOO_FONT_PROFILE_MAGIC);
    writeU16(file, JIMIDOO_FONT_PROFILE_VERSION);
    writeU16(file, JIMIDOO_FONT_PROFILE_HEADER_SIZE);
    writeU16(file, JIMIDOO_FONT_PROFILE_RECORD_SIZE);
    writeU16(file, 1024U);
    writeU16(file, 128U);
    writeU16(file, 0U);
    writeU32(file, glyph_count);
    writeU32(file, glyph_count * JIMIDOO_FONT_PROFILE_RECORD_SIZE);
    writeU32(file, 1024U * 128U);
    writeU32(file, 0U);
    for (index = 0U; index < glyph_count; ++index) {
        writeU32(file, UINT32_C(0x20) + index);
        writeU16(file, 0U);
        writeU16(file, 0U);
        assert(fputc(0, file) != EOF);
        assert(fputc(0, file) != EOF);
        assert(fputc(5, file) != EOF);
        assert(fputc(0, file) != EOF);
        assert(fputc(0, file) != EOF);
        assert(fputc(1, file) != EOF);
        writeU16(file, 0U);
    }
    for (index = 0U; index < 128U; ++index) {
        assert(fwrite(zeroes, 1U, sizeof(zeroes), file) == sizeof(zeroes));
    }
    assert(fclose(file) == 0);
#ifdef JIMIDOO_VERIFY_FONT_PAYLOADS
    {
        size_t payload_size =
            glyph_count * JIMIDOO_FONT_PROFILE_RECORD_SIZE + 1024U * 128U;
        uint8_t *payload = malloc(payload_size);
        uint32_t payload_crc;

        assert(payload != NULL);
        file = fopen(TEST_PROFILE_PATH, "rb");
        assert(file != NULL);
        assert(fseek(file, JIMIDOO_FONT_PROFILE_HEADER_SIZE, SEEK_SET) == 0);
        assert(fread(payload, 1U, payload_size, file) == payload_size);
        assert(fclose(file) == 0);
        payload_crc = crc32(payload, payload_size);
        free(payload);
        file = fopen(TEST_PROFILE_PATH, "r+b");
        assert(file != NULL);
        assert(fseek(file, 28L, SEEK_SET) == 0);
        writeU32(file, payload_crc);
        assert(fclose(file) == 0);
    }
#endif
}

static void writeFixtureWithPixelSize(const char *index_path,
                                     const char *data_path, uint32_t magic,
                                     uint16_t version, uint16_t pixel_size,
                                     bool truncate_directory);

static void writeFixture(const char *index_path, const char *data_path,
                         uint32_t magic, uint16_t version,
                         bool truncate_directory)
{
    writeFixtureWithPixelSize(index_path, data_path, magic, version,
                              FONT_CATALOG_PIXEL_SIZE,
                              truncate_directory);
}

static void writeFixtureWithPixelSize(const char *index_path,
                                     const char *data_path, uint32_t magic,
                                     uint16_t version, uint16_t pixel_size,
                                     bool truncate_directory)
{
    FILE *index_file = fopen(index_path, "wb");
    FILE *data_file = fopen(data_path, "wb");
    uint32_t bucket;
    uint32_t payload_crc = crc32(fixture_data, sizeof(fixture_data));
    unsigned int glyph;

    assert(index_file != NULL);
    assert(data_file != NULL);
    writeU32(index_file, magic);
    writeU16(index_file, version);
    writeU16(index_file, JIMIDOO_GLYPH_INDEX_HEADER_SIZE);
    writeU16(index_file, pixel_size);
    writeU16(index_file, JIMIDOO_GLYPH_RECORD_SIZE);
    writeU32(index_file, (uint32_t)(sizeof(fixture_glyphs) /
                                    sizeof(fixture_glyphs[0])));
    writeU32(index_file, JIMIDOO_GLYPH_BUCKET_COUNT);
    writeU32(index_file, JIMIDOO_GLYPH_DATA_HEADER_SIZE +
                             (uint32_t)sizeof(fixture_data));
    writeU32(index_file, (uint32_t)sizeof(fixture_data));
    writeU32(index_file, payload_crc);
    if (truncate_directory) {
        writeU32(index_file, 0U);
    }
    else {
        for (bucket = 0U; bucket < TEST_BUCKET_ENTRIES; ++bucket) {
            writeU32(index_file, bucketStart(bucket));
        }
        for (glyph = 0U; glyph < sizeof(fixture_glyphs) /
                                   sizeof(fixture_glyphs[0]); ++glyph) {
            writeRecord(index_file, &fixture_glyphs[glyph]);
        }
    }
    writeU32(data_file, JIMIDOO_GLYPH_DATA_MAGIC);
    writeU16(data_file, JIMIDOO_GLYPH_VERSION);
    writeU16(data_file, JIMIDOO_GLYPH_DATA_HEADER_SIZE);
    writeU32(data_file, (uint32_t)sizeof(fixture_data));
    writeU16(data_file, pixel_size);
    writeU16(data_file, JIMIDOO_GLYPH_DATA_BITS_PER_PIXEL);
    writeU32(data_file, (uint32_t)(sizeof(fixture_glyphs) /
                                   sizeof(fixture_glyphs[0])));
    writeU32(data_file, payload_crc);
    assert(fwrite(fixture_data, 1U, sizeof(fixture_data), data_file) ==
           sizeof(fixture_data));
    assert(fclose(index_file) == 0);
    assert(fclose(data_file) == 0);
}

static void writeBootstrapFixture(void)
{
    static uint8_t payload[JIMIDOO_BOOTSTRAP_FONT_WIDTH *
                           JIMIDOO_BOOTSTRAP_FONT_HEIGHT];
    FILE *file = fopen(TEST_BOOTSTRAP_PATH, "wb");
    const JimiDooBootstrapGlyphMetric *metric = bootstrapMetric('A');
    size_t offset;

    assert(file != NULL);
    assert(metric != NULL);
    memset(payload, 0, sizeof(payload));
    offset = (size_t)metric->y * JIMIDOO_BOOTSTRAP_FONT_WIDTH + metric->x;
    payload[offset] = UINT8_C(0xFF);
    writeU32(file, JIMIDOO_BOOTSTRAP_MAGIC);
    writeU16(file, JIMIDOO_BOOTSTRAP_VERSION);
    writeU16(file, JIMIDOO_BOOTSTRAP_HEADER_SIZE);
    writeU32(file, (uint32_t)sizeof(payload));
    writeU16(file, JIMIDOO_BOOTSTRAP_FONT_WIDTH);
    writeU16(file, JIMIDOO_BOOTSTRAP_FONT_HEIGHT);
    writeU16(file, JIMIDOO_BOOTSTRAP_PIXEL_SIZE);
    writeU16(file, JIMIDOO_BOOTSTRAP_PALETTE_INDEX);
    writeU32(file, JIMIDOO_BOOTSTRAP_FONT_GLYPH_COUNT);
    writeU32(file, crc32(payload, sizeof(payload)));
    assert(fwrite(payload, 1U, sizeof(payload), file) == sizeof(payload));
    assert(fclose(file) == 0);
}

static void corruptFirstPayloadOffset(const char *index_path)
{
    const long first_record = JIMIDOO_GLYPH_INDEX_HEADER_SIZE +
                              (long)TEST_BUCKET_ENTRIES * 4L;
    FILE *file = fopen(index_path, "r+b");
    assert(file != NULL);
    assert(fseek(file, first_record + JIMIDOO_GLYPH_RECORD_SIZE + 4L,
                 SEEK_SET) == 0);
    writeU32(file, (uint32_t)sizeof(fixture_data));
    assert(fclose(file) == 0);
}

static void overwriteByte(const char *path, long offset, uint8_t value)
{
    FILE *file = fopen(path, "r+b");

    assert(file != NULL);
    assert(fseek(file, offset, SEEK_SET) == 0);
    assert(fputc(value, file) != EOF);
    assert(fclose(file) == 0);
}

static void writeMismatchedButSelfValidData(const char *path)
{
    uint8_t changed[sizeof(fixture_data)];
    FILE *file = fopen(path, "wb");

    assert(file != NULL);
    memcpy(changed, fixture_data, sizeof(changed));
    changed[0] ^= UINT8_C(0x10);
    writeU32(file, JIMIDOO_GLYPH_DATA_MAGIC);
    writeU16(file, JIMIDOO_GLYPH_VERSION);
    writeU16(file, JIMIDOO_GLYPH_DATA_HEADER_SIZE);
    writeU32(file, (uint32_t)sizeof(changed));
    writeU16(file, FONT_CATALOG_PIXEL_SIZE);
    writeU16(file, JIMIDOO_GLYPH_DATA_BITS_PER_PIXEL);
    writeU32(file, (uint32_t)(sizeof(fixture_glyphs) /
                              sizeof(fixture_glyphs[0])));
    writeU32(file, crc32(changed, sizeof(changed)));
    assert(fwrite(changed, 1U, sizeof(changed), file) == sizeof(changed));
    assert(fclose(file) == 0);
}

static void assertValidLookupReadsOneBucketAndExpandsA5I3(void)
{
    FontCatalog catalog;
    JimiDooGlyphRecord record;
    uint8_t pixels[3] = {0U, 0U, 0U};
    unsigned int reads_after_open;

    writeFixture(TEST_INDEX_PATH, TEST_DATA_PATH, JIMIDOO_GLYPH_MAGIC,
                 JIMIDOO_GLYPH_VERSION, false);
    catalog_read_count = 0U;
    assert(fontCatalogOpen(&catalog, TEST_INDEX_PATH, TEST_DATA_PATH));
    reads_after_open = catalog_read_count;
    assert(fontCatalogLookup(&catalog, UINT32_C(0x41), &record, pixels,
                             sizeof(pixels)) == FONT_CATALOG_FOUND);
    assert(record.codepoint == UINT32_C(0x41));
    assert(record.bucket == 0U);
    assert(record.width == 3U);
    assert(record.height == 1U);
    assert(pixels[0] == 0xFFU);
    assert(pixels[1] == 0x17U);
    assert(pixels[2] == 0x8FU);
    assert(catalog_read_count > reads_after_open);
    assert(catalog_read_count <= reads_after_open + 4U);
    fontCatalogClose(&catalog);
}

static void assertInvalidHeadersAndTruncatedDirectoryAreRejected(void)
{
    FontCatalog catalog;

    writeFixture(TEST_BAD_INDEX_PATH, TEST_BAD_DATA_PATH, UINT32_C(0xDEADBEEF),
                 JIMIDOO_GLYPH_VERSION, false);
    assert(!fontCatalogOpen(&catalog, TEST_BAD_INDEX_PATH, TEST_BAD_DATA_PATH));

    writeFixtureWithPixelSize(TEST_BAD_INDEX_PATH, TEST_BAD_DATA_PATH,
                              JIMIDOO_GLYPH_MAGIC, JIMIDOO_GLYPH_VERSION,
                              22U, false);
    assert(!fontCatalogOpen(&catalog, TEST_BAD_INDEX_PATH, TEST_BAD_DATA_PATH));

    writeFixture(TEST_BAD_INDEX_PATH, TEST_BAD_DATA_PATH, JIMIDOO_GLYPH_MAGIC,
                 (uint16_t)(JIMIDOO_GLYPH_VERSION + 1U), false);
    assert(!fontCatalogOpen(&catalog, TEST_BAD_INDEX_PATH, TEST_BAD_DATA_PATH));

    writeFixture(TEST_BAD_INDEX_PATH, TEST_BAD_DATA_PATH, JIMIDOO_GLYPH_MAGIC,
                 JIMIDOO_GLYPH_VERSION, true);
    assert(!fontCatalogOpen(&catalog, TEST_BAD_INDEX_PATH, TEST_BAD_DATA_PATH));

    writeFixture(TEST_BAD_INDEX_PATH, TEST_BAD_DATA_PATH, JIMIDOO_GLYPH_MAGIC,
                 JIMIDOO_GLYPH_VERSION, false);
    overwriteByte(TEST_BAD_DATA_PATH, 0L, UINT8_C(0x00));
    assert(!fontCatalogOpen(&catalog, TEST_BAD_INDEX_PATH, TEST_BAD_DATA_PATH));
}

static void assertDataCorruptionExactEofAndIndexPairingAreRejected(void)
{
    FontCatalog catalog;
    FILE *file;

    writeFixture(TEST_BAD_INDEX_PATH, TEST_BAD_DATA_PATH, JIMIDOO_GLYPH_MAGIC,
                 JIMIDOO_GLYPH_VERSION, false);
    overwriteByte(TEST_BAD_DATA_PATH, JIMIDOO_GLYPH_DATA_HEADER_SIZE,
                  UINT8_C(0x00));
#ifdef JIMIDOO_VERIFY_FONT_PAYLOADS
    assert(!fontCatalogOpen(&catalog, TEST_BAD_INDEX_PATH, TEST_BAD_DATA_PATH));
#else
    assert(fontCatalogOpen(&catalog, TEST_BAD_INDEX_PATH, TEST_BAD_DATA_PATH));
    fontCatalogClose(&catalog);
#endif

    writeFixture(TEST_BAD_INDEX_PATH, TEST_BAD_DATA_PATH, JIMIDOO_GLYPH_MAGIC,
                 JIMIDOO_GLYPH_VERSION, false);
    writeMismatchedButSelfValidData(TEST_BAD_DATA_PATH);
    assert(!fontCatalogOpen(&catalog, TEST_BAD_INDEX_PATH, TEST_BAD_DATA_PATH));

    writeFixture(TEST_BAD_INDEX_PATH, TEST_BAD_DATA_PATH, JIMIDOO_GLYPH_MAGIC,
                 JIMIDOO_GLYPH_VERSION, false);
    file = fopen(TEST_BAD_DATA_PATH, "ab");
    assert(file != NULL);
    assert(fputc(0, file) != EOF);
    assert(fclose(file) == 0);
    assert(!fontCatalogOpen(&catalog, TEST_BAD_INDEX_PATH, TEST_BAD_DATA_PATH));
}

static void assertReleaseCatalogOpenDoesNotReadPixelPayload(void)
{
#ifndef JIMIDOO_VERIFY_FONT_PAYLOADS
    FontCatalog catalog;

    writeFixture(TEST_INDEX_PATH, TEST_DATA_PATH, JIMIDOO_GLYPH_MAGIC,
                 JIMIDOO_GLYPH_VERSION, false);
    data_file_read_count = 0U;
    data_file_bytes_read = 0U;
    tracked_data_file = NULL;
    assert(fontCatalogOpen(&catalog, TEST_INDEX_PATH, TEST_DATA_PATH));
    assert(data_file_read_count == 1U);
    assert(data_file_bytes_read == JIMIDOO_GLYPH_DATA_HEADER_SIZE);
    fontCatalogClose(&catalog);
#endif
}

static void assertOutOfRangeOffsetsAndMissingCodepointsAreDistinct(void)
{
    FontCatalog catalog;
    JimiDooGlyphRecord record;
    uint8_t pixels[3];

    writeFixture(TEST_BAD_INDEX_PATH, TEST_BAD_DATA_PATH, JIMIDOO_GLYPH_MAGIC,
                 JIMIDOO_GLYPH_VERSION, false);
    corruptFirstPayloadOffset(TEST_BAD_INDEX_PATH);
    assert(fontCatalogOpen(&catalog, TEST_BAD_INDEX_PATH, TEST_BAD_DATA_PATH));
    assert(fontCatalogLookup(&catalog, UINT32_C(0x41), &record, pixels,
                             sizeof(pixels)) == FONT_CATALOG_INVALID);
    fontCatalogClose(&catalog);

    writeFixture(TEST_BAD_INDEX_PATH, TEST_BAD_DATA_PATH, JIMIDOO_GLYPH_MAGIC,
                 JIMIDOO_GLYPH_VERSION, false);
    assert(fontCatalogOpen(&catalog, TEST_BAD_INDEX_PATH, TEST_BAD_DATA_PATH));
    assert(fontCatalogLookup(&catalog, UINT32_C(0x43), &record, NULL, 0U) ==
           FONT_CATALOG_NOT_FOUND);
    fontCatalogClose(&catalog);
}

static void progress(unsigned int loaded, unsigned int total, void *context)
{
    ProgressTrace *trace = context;

    if (trace == NULL) {
        return;
    }
    assert(loaded <= total);
    assert(loaded >= trace->last_loaded);
    if (progress_call_count == 0U) {
        first_progress_read_count = catalog_read_count;
    }
    if (trace->report_count < 2U) {
        trace->reported_loaded[trace->report_count] = loaded;
        trace->reported_total[trace->report_count] = total;
    }
    ++trace->report_count;
    ++progress_call_count;
    trace->last_loaded = loaded;
    if (loaded > trace->maximum_loaded) {
        trace->maximum_loaded = loaded;
    }
    trace->total = total;
    if (loaded == total) {
        trace->saw_complete = true;
    }
}

static void assertPreloadFailureStatusesAreDistinct(void)
{
    FontPreloadRequest request;

    graphicsFontCatalogReset();
    fontPreloadRequestInit(&request);
    assert(fontPreloadRequestAddCodepoint(&request, UINT32_C(0x41)));
    writeFixture(TEST_INDEX_PATH, TEST_DATA_PATH, UINT32_C(0xDEADBEEF),
                 JIMIDOO_GLYPH_VERSION, false);
    assert(graphicsFontPreload(&request, NULL, NULL) ==
           GRAPHICS_FONT_PRELOAD_CATALOG_ERROR);

    writeFixture(TEST_INDEX_PATH, TEST_DATA_PATH, JIMIDOO_GLYPH_MAGIC,
                 JIMIDOO_GLYPH_VERSION, false);
    fontPreloadRequestInit(&request);
    assert(fontPreloadRequestAddCodepoint(&request, UINT32_C(0x5A)));
    assert(graphicsFontPreload(&request, NULL, NULL) ==
           GRAPHICS_FONT_PRELOAD_WORKING_SET_TOO_LARGE);

    fontPreloadRequestInit(&request);
    assert(fontPreloadRequestAddCodepoint(&request, UINT32_C(0x41)));
    fail_catalog_reads = true;
    assert(graphicsFontPreload(&request, NULL, NULL) ==
           GRAPHICS_FONT_PRELOAD_CATALOG_ERROR);
    fail_catalog_reads = false;
}

static void assertPreloadReadsBeforeActivationAndContainsDoesNoIo(void)
{
    FontPreloadRequest request;
    ProgressTrace trace = {0};
    unsigned int reads_after_preload;

    graphicsFontCatalogReset();
    writeFixture(TEST_INDEX_PATH, TEST_DATA_PATH, JIMIDOO_GLYPH_MAGIC,
                 JIMIDOO_GLYPH_VERSION, false);
    catalog_read_count = 0U;
    upload_succeeds = true;
    absent_during_upload = UINT32_C(0x732B);
    progress_call_count = 0U;
    first_progress_read_count = 0U;
    fontPreloadRequestInit(&request);
    assert(fontPreloadRequestAddCodepoint(&request, UINT32_C(0x41)));
    assert(graphicsFontPreload(&request, progress, &trace) ==
           GRAPHICS_FONT_PRELOAD_OK);
    assert(trace.report_count == fontPreloadRequestCount(&request) * 2U + 1U);
    assert(trace.reported_loaded[0] == 1U);
    assert(trace.reported_loaded[1] == 2U);
    assert(trace.reported_total[0] ==
           fontPreloadRequestCount(&request) * 2U + 1U);
    assert(trace.reported_total[1] ==
           fontPreloadRequestCount(&request) * 2U + 1U);
    assert(trace.last_loaded == fontPreloadRequestCount(&request) * 2U + 1U);
    assert(progress_call_count == fontPreloadRequestCount(&request) * 2U + 1U);
    assert(first_progress_read_count < upload_read_count);
    assert(upload_read_count == catalog_read_count);
    assert(graphicsFontContains(UINT32_C(0x41)));
    assert(!graphicsFontContains(UINT32_C(0x42)));
    reads_after_preload = catalog_read_count;
    assert(graphicsFontContains(UINT32_C(0x41)));
    assert(catalog_read_count == reads_after_preload);
    assert(fontGlyphFind(UINT32_C(0x732C)) != NULL);
    assert(fontCacheMissCount() == 1U);
    assert(catalog_read_count == reads_after_preload);

    fontPreloadRequestInit(&request);
    assert(fontPreloadRequestAddCodepoint(&request, UINT32_C(0x42)));
    upload_succeeds = false;
    absent_during_upload = UINT32_C(0x732B);
    assert(graphicsFontPreload(&request, NULL, NULL) ==
           GRAPHICS_FONT_PRELOAD_UPLOAD_ERROR);
    assert(upload_read_count == catalog_read_count);
    assert(graphicsFontContains(UINT32_C(0x41)));
    assert(!graphicsFontContains(UINT32_C(0x42)));
}

static void assertUploadFailureDoesNotReportCompleteProgress(void)
{
    FontPreloadRequest request;
    ProgressTrace trace = {0};

    graphicsFontCatalogReset();
    writeFixture(TEST_INDEX_PATH, TEST_DATA_PATH, JIMIDOO_GLYPH_MAGIC,
                 JIMIDOO_GLYPH_VERSION, false);
    upload_succeeds = false;
    fontPreloadRequestInit(&request);
    assert(fontPreloadRequestAddCodepoint(&request, UINT32_C(0x41)));
    assert(graphicsFontPreload(&request, progress, &trace) ==
           GRAPHICS_FONT_PRELOAD_UPLOAD_ERROR);
    assert(trace.maximum_loaded < trace.total);
    assert(trace.saw_complete == false);
    upload_succeeds = true;
}

static void assertCatalogStaysResidentUntilExplicitReset(void)
{
    FontPreloadRequest request = {{UINT32_C(0x41)}, 1U};
    unsigned int first_reads;
    unsigned int second_reads;
    unsigned int miss_count;

    graphicsFontCatalogReset();
    writeFixture(TEST_INDEX_PATH, TEST_DATA_PATH, JIMIDOO_GLYPH_MAGIC,
                 JIMIDOO_GLYPH_VERSION, false);
    catalog_read_count = 0U;
    upload_succeeds = true;
    assert(graphicsFontPreload(&request, progress, NULL) ==
           GRAPHICS_FONT_PRELOAD_OK);
    first_reads = catalog_read_count;
    assert(graphicsFontPreload(&request, progress, NULL) ==
           GRAPHICS_FONT_PRELOAD_OK);
    assert(catalog_read_count - first_reads < first_reads / 4U);
    second_reads = catalog_read_count;

    assert(graphicsFontContains(UINT32_C(0x41)));
    (void)fontGlyphFind(UINT32_C(0x732C));
    miss_count = fontCacheMissCount();
    graphicsFontCatalogReset();
    assert(graphicsFontContains(UINT32_C(0x41)));
    assert(fontCacheMissCount() == miss_count);

    assert(graphicsFontPreload(&request, progress, NULL) ==
           GRAPHICS_FONT_PRELOAD_OK);
    assert(catalog_read_count - second_reads >= first_reads);
    graphicsFontCatalogReset();
}

static void assertGraphicsInitUsesBootstrapInsteadOfLegacyAtlas(void)
{
    const JimiDooGlyphMetric *fallback;

    writeBootstrapFixture();
    bootstrap_open_count = 0U;
    legacy_atlas_open_count = 0U;
    assert(graphicsInit());
    assert(bootstrap_open_count == 1U);
    assert(legacy_atlas_open_count == 0U);
    fallback = fontGlyphFind(UINT32_C(0x732B));
    assert(fallback != NULL);
    assert(fallback->codepoint == UINT32_C(0xFFFD));
}

static void assertBootstrapHeaderPayloadAndExactEofAreValidated(void)
{
    FILE *file;

    writeBootstrapFixture();
    overwriteByte(TEST_BOOTSTRAP_PATH, 0L, UINT8_C(0x00));
    assert(!graphicsInit());

    writeBootstrapFixture();
    overwriteByte(TEST_BOOTSTRAP_PATH, JIMIDOO_BOOTSTRAP_HEADER_SIZE,
                  UINT8_C(0x7F));
    assert(!graphicsInit());

    writeBootstrapFixture();
    overwriteByte(TEST_BOOTSTRAP_PATH, 18L, UINT8_C(0x06));
    assert(!graphicsInit());

    writeBootstrapFixture();
    file = fopen(TEST_BOOTSTRAP_PATH, "ab");
    assert(file != NULL);
    assert(fputc(0, file) != EOF);
    assert(fclose(file) == 0);
    assert(!graphicsInit());
}

static void assertBootstrapSubDrawIgnoresTheActiveMainCache(void)
{
    FontPreloadRequest request;
    unsigned int index;
    bool changed = false;

    graphicsFontCatalogReset();
    writeFixture(TEST_INDEX_PATH, TEST_DATA_PATH, JIMIDOO_GLYPH_MAGIC,
                 JIMIDOO_GLYPH_VERSION, false);
    writeBootstrapFixture();
    upload_succeeds = true;
    absent_during_upload = UINT32_C(0x732B);
    assert(graphicsInit());
    fontPreloadRequestInit(&request);
    assert(fontPreloadRequestAddCodepoint(&request, UINT32_C(0x42)));
    assert(graphicsFontPreload(&request, NULL, NULL) ==
           GRAPHICS_FONT_PRELOAD_OK);
    assert(!graphicsFontContains(UINT32_C(0x41)));
    graphicsSubClear(0U);
    graphicsBootstrapTextDrawSub(0, 0, FONT_SCALE_ONE, UINT16_C(0x7FFF),
                                 "A");
    for (index = 0U; index < 256U * 192U; ++index) {
        if (sub_test_pixels[index] != BIT(15)) {
            changed = true;
            break;
        }
    }
    assert(changed);
    assert(!graphicsFontContains(UINT32_C(0x41)));
}

static void assertLoadingBackdropTracksAndDimsFrames(void)
{
    uint16_t source = (uint16_t)(RGB15(30, 20, 10) | BIT(15));
    uint16_t expected = (uint16_t)(RGB15(15, 10, 5) | BIT(15));
    unsigned int index;

    writeBootstrapFixture();
    upload_succeeds = true;
    assert(graphicsInit());
    assert(!graphicsPreviousFrameAvailable());

    for (index = 0U; index < 256U * 192U; ++index) {
        sub_test_pixels[index] = source;
    }
    graphicsSubDim();
    for (index = 0U; index < 256U * 192U; ++index) {
        assert(sub_test_pixels[index] == expected);
    }

    poly_format_calls = 0U;
    filled_box_calls = 0U;
    graphicsTopDim();
    assert(poly_format_calls == 2U);
    assert((first_poly_format & 31) == 16);
    assert((last_poly_format & 31) == 31);
    assert(filled_box_calls == 1U);
    assert(filled_box_x1 == 0 && filled_box_y1 == 0);
    assert(filled_box_x2 == 255 && filled_box_y2 == 191);
    assert(filled_box_color == RGB15(0, 0, 0));

    graphicsFrameBegin();
    graphicsFrameEnd();
    assert(graphicsPreviousFrameAvailable());
}

static void assertActiveProfileIsAZeroIoNoOpAndFailureIsAtomic(void)
{
    unsigned int opens;
    unsigned int uploads;

    writeBootstrapFixture();
    assert(graphicsInit());
    writeProfileFixture(
        jimidou_font_profiles[FONT_PROFILE_GAME_EN].glyph_count);
    profile_open_count = 0U;
    profile_read_count = 0U;
    texture_upload_count = 0U;
    upload_succeeds = true;
    assert(graphicsFontActivateProfile(FONT_PROFILE_GAME_EN, NULL, NULL) ==
           GRAPHICS_FONT_PRELOAD_OK);
    assert(graphicsFontProfileActive(FONT_PROFILE_GAME_EN));
    assert(graphicsFontContains(UINT32_C(0x41)));
    opens = profile_open_count;
    uploads = texture_upload_count;
    assert(graphicsFontActivateProfile(FONT_PROFILE_GAME_EN, NULL, NULL) ==
           GRAPHICS_FONT_PRELOAD_OK);
    assert(profile_open_count == opens);
    assert(texture_upload_count == uploads);

    writeProfileFixture(1U);
    assert(graphicsFontActivateProfile(FONT_PROFILE_GAME_ZH_CN, NULL, NULL) ==
           GRAPHICS_FONT_PRELOAD_CATALOG_ERROR);
    assert(graphicsFontProfileActive(FONT_PROFILE_GAME_EN));
    assert(graphicsFontContains(UINT32_C(0x41)));
    assert(texture_upload_count == uploads);

    writeProfileFixture(
        jimidou_font_profiles[FONT_PROFILE_GAME_ZH_CN].glyph_count);
    upload_succeeds = false;
    assert(graphicsFontActivateProfile(FONT_PROFILE_GAME_ZH_CN, NULL, NULL) ==
           GRAPHICS_FONT_PRELOAD_UPLOAD_ERROR);
    assert(graphicsFontProfileActive(FONT_PROFILE_GAME_EN));
    assert(graphicsFontContains(UINT32_C(0x41)));
    upload_succeeds = true;
}

size_t fontCatalogTestFread(void *destination, size_t item_size,
                            size_t item_count, FILE *file)
{
    ++catalog_read_count;
    if (file == tracked_data_file) {
        ++data_file_read_count;
        data_file_bytes_read += item_size * item_count;
    }
    if (fail_catalog_reads) {
        return 0U;
    }
    return fread(destination, item_size, item_count, file);
}

size_t fontProfileTestFread(void *destination, size_t item_size,
                            size_t item_count, FILE *file)
{
    ++profile_read_count;
    return fread(destination, item_size, item_count, file);
}

FILE *fontProfileTestFopen(const char *path, const char *mode)
{
    if (strstr(path, ".profile.bin") != NULL) {
        ++profile_open_count;
        path = TEST_PROFILE_PATH;
    }
    return fopen(path, mode);
}

FILE *fontCatalogTestFopen(const char *path, const char *mode)
{
    bool clone = false;
    bool data_file = strcmp(path, TEST_DATA_PATH) == 0;
    if (strcmp(path, "nitro:/fonts/jimidou_glyph_catalog.index.bin") == 0) {
        path = TEST_INDEX_PATH;
        clone = true;
    }
    else if (strcmp(path,
                    "nitro:/fonts/jimidou_glyph_catalog.data.bin") == 0) {
        path = TEST_DATA_PATH;
        clone = true;
        data_file = true;
    }
    if (clone) {
        FILE *source = fopen(path, mode);
        FILE *copy = tmpfile();
        uint8_t bytes[256];
        size_t count;

        assert(source != NULL);
        assert(copy != NULL);
        while ((count = fread(bytes, 1U, sizeof(bytes), source)) != 0U) {
            assert(fwrite(bytes, 1U, count, copy) == count);
        }
        assert(ferror(source) == 0);
        assert(fclose(source) == 0);
        rewind(copy);
        if (data_file) {
            tracked_data_file = copy;
        }
        return copy;
    }
    {
        FILE *file = fopen(path, mode);
        if (data_file) tracked_data_file = file;
        return file;
    }
}

FILE *graphicsTestFopen(const char *path, const char *mode)
{
    if (strcmp(path, "nitro:/fonts/jimidou_bootstrap_font.a5i3.bin") == 0) {
        FILE *source = fopen(TEST_BOOTSTRAP_PATH, mode);
        FILE *copy = tmpfile();
        uint8_t bytes[256];
        size_t count;

        ++bootstrap_open_count;
        assert(source != NULL);
        assert(copy != NULL);
        while ((count = fread(bytes, 1U, sizeof(bytes), source)) != 0U) {
            assert(fwrite(bytes, 1U, count, copy) == count);
        }
        assert(ferror(source) == 0);
        assert(fclose(source) == 0);
        rewind(copy);
        return copy;
    }
    if (strcmp(path, "nitro:/fonts/jimidou_font.a5i3.bin") == 0 ||
        strcmp(path, "nitro:/fonts/jimidou_font.pal.bin") == 0) {
        ++legacy_atlas_open_count;
    }
    return fopen(path, mode);
}

void glGenTextures(int count, int *texture_ids)
{
    assert(count == 1);
    *texture_ids = next_texture_id++;
}

void glBindTexture(int target, int texture_id)
{
    (void)target;
    (void)texture_id;
}

int glTexImageNtr2D(int type, int width, int height, int parameters,
                    const void *texture, const void *palette)
{
    (void)type;
    (void)parameters;
    (void)texture;
    (void)palette;
    assert((width == 1024 && height == 128) ||
           (width == 256 && height == 256));
    if (width == 1024 && height == 128) {
        ++texture_upload_count;
    }
    upload_read_count = catalog_read_count;
    assert(!graphicsFontContains(absent_during_upload));
    return upload_succeeds;
}

int glColorTableNtr(int count, const uint16_t *palette)
{
    assert(count == 8);
    assert(palette[7] == UINT16_C(0x7FFF));
    return upload_succeeds;
}

int glDeleteTextures(int count, int *texture_ids)
{
    (void)texture_ids;
    assert(count == 1);
    return 1;
}

bool nitroFSInit(const char *path)
{
    (void)path;
    return true;
}

void powerOn(int flags) { (void)flags; }
void lcdMainOnTop(void) { }
void glScreen2D(void) { }
void videoSetMode(int mode) { (void)mode; }
void videoSetModeSub(int mode) { (void)mode; }
void vramSetBankA(int mode) { (void)mode; }
void vramSetBankB(int mode) { (void)mode; }
void vramSetBankC(int mode) { (void)mode; }
void vramSetBankD(int mode) { (void)mode; }
void vramSetBankE(int mode) { (void)mode; }

int bgInitSub(int layer, int type, int size, int map_base, int tile_base)
{
    (void)layer;
    (void)type;
    (void)size;
    (void)map_base;
    (void)tile_base;
    return 0;
}

void *bgGetGfxPtr(int background)
{
    (void)background;
    return sub_test_pixels;
}

void glBegin2D(void) { }
void glEnd2D(void) { }
void glFlush(int mode) { last_flush_mode = mode; }

void glBoxFilledGradient(int x1, int y1, int x2, int y2,
                         uint16_t top_left, uint16_t bottom_left,
                         uint16_t bottom_right, uint16_t top_right)
{
    (void)x1;
    (void)y1;
    (void)x2;
    (void)y2;
    (void)top_left;
    (void)bottom_left;
    (void)bottom_right;
    (void)top_right;
}

void glBoxFilled(int x1, int y1, int x2, int y2, uint16_t color)
{
    ++filled_box_calls;
    filled_box_x1 = x1;
    filled_box_y1 = y1;
    filled_box_x2 = x2;
    filled_box_y2 = y2;
    filled_box_color = color;
}

void glPolyFmt(int format)
{
    if (poly_format_calls == 0U) {
        first_poly_format = format;
    }
    last_poly_format = format;
    ++poly_format_calls;
}
void glColor(uint16_t color) { (void)color; }
void glSprite(int x, int y, int flip, const glImage *image)
{
    (void)x;
    (void)y;
    (void)flip;
    (void)image;
}

void glSpriteScaleXY(int x, int y, int scale_x, int scale_y, int flip,
                     const glImage *image)
{
    (void)x;
    (void)y;
    (void)scale_x;
    (void)scale_y;
    (void)flip;
    (void)image;
}

static void assertAnimationOpacityRendersAndRestoresState(void)
{
    unsigned int calls;
    writeBootstrapFixture();
    upload_succeeds = true;
    assert(graphicsInit());
    graphicsSubClear(RGB15(0, 0, 31));
    graphicsSubFillRectAlpha(-1, -1, 2, 2, RGB15(31, 0, 0), 16);
    assert(sub_test_pixels[0] == (RGB15(16, 0, 15) | BIT(15)));
    assert(sub_test_pixels[1] == (RGB15(0, 0, 31) | BIT(15)));
    graphicsSubFillRectAlpha(0, 0, 1, 1, 0, 0);
    assert(sub_test_pixels[0] == (RGB15(16, 0, 15) | BIT(15)));
    graphicsSubFillRectAlpha(0, 0, 1, 1, RGB15(1, 2, 3), 255);
    assert(sub_test_pixels[0] == (RGB15(1, 2, 3) | BIT(15)));
    graphicsFrameBegin();
    poly_format_calls = 0;
    calls = filled_box_calls;
    graphicsTopFillRectAlpha(0, 0, 10, 10, 0, 0);
    assert(filled_box_calls == calls && poly_format_calls == 0);
    graphicsTopFillRectAlpha(0, 0, 10, 10, 0, 16);
    assert(filled_box_calls == calls + 1);
    assert((first_poly_format & 31) == 16 && (last_poly_format & 31) == 31);
    graphicsFrameEnd();
    assert(last_flush_mode == GL_TRANS_MANUALSORT);
    /* Opaque decoration must not exhaust the translucent polygon ID pool. */
    graphicsFrameBegin();
    graphicsTopFillRectAlpha(0, 0, 10, 10, 0, 16);
    for (unsigned int i = 0; i < 100; ++i)
        graphicsTopFillRect(30, 30, 10, 10, 0);
    poly_format_calls = 0;
    graphicsTopFillRectAlpha(0, 0, 10, 10, 0, 16);
    assert(((first_poly_format >> 8) & 63) == 3);
    assert(graphicsTopAlphaDrawsRemaining() == 58);
    for (unsigned int i = 0; i < 58; ++i)
        graphicsTopFillRectAlpha(0, 0, 10, 10, 0, 16);
    calls = filled_box_calls;
    assert(graphicsTopAlphaDrawsRemaining() == 0);
    graphicsTopFillRectAlpha(0, 0, 10, 10, 0, 16);
    assert(filled_box_calls == calls); /* Never reuse an active translucent ID. */
    graphicsTopFillRect(0, 0, 10, 10, 0);
    assert(filled_box_calls == calls + 1);
    graphicsFrameBegin();
    assert(graphicsTopAlphaDrawsRemaining() == 60);
    poly_format_calls = 0;
    graphicsTextDrawTopAlpha(0, 0, FONT_SCALE_ONE, 0, "A", 16);
    assert((first_poly_format & 31) == 16 && (last_poly_format & 31) == 31);
    assert(graphicsTopAlphaDrawsRemaining() == 59);
    graphicsTextDrawTop(0, 0, FONT_SCALE_ONE, 0, "A");
    assert(graphicsTopAlphaDrawsRemaining() == 59);
    graphicsTextDrawTopAlpha(0, 0, FONT_SCALE_ONE, 0, "A", 31);
    assert(graphicsTopAlphaDrawsRemaining() == 58);
    graphicsSubClear(0);
    graphicsTextDrawSubAlpha(0, 0, FONT_SCALE_ONE, RGB15(31, 31, 31), "A", 0);
    for (unsigned int i = 0; i < 256 * 192; ++i) assert(sub_test_pixels[i] == BIT(15));
    graphicsTextDrawSubAlpha(0, 0, FONT_SCALE_ONE, RGB15(31, 31, 31), "A", 16);
    {
        bool visible = false;
        for (unsigned int i = 0; i < 256 * 192; ++i) {
            assert((sub_test_pixels[i] & 31) <= 16);
            if ((sub_test_pixels[i] & 31) != 0) visible = true;
        }
        assert(visible);
    }
}

int main(void)
{
    assertAnimationOpacityRendersAndRestoresState();
    assertInvalidHeadersAndTruncatedDirectoryAreRejected();
    assertDataCorruptionExactEofAndIndexPairingAreRejected();
    assertReleaseCatalogOpenDoesNotReadPixelPayload();
    assertGraphicsInitUsesBootstrapInsteadOfLegacyAtlas();
    assertBootstrapHeaderPayloadAndExactEofAreValidated();
    assertBootstrapSubDrawIgnoresTheActiveMainCache();
    assertLoadingBackdropTracksAndDimsFrames();
    assertValidLookupReadsOneBucketAndExpandsA5I3();
    assertOutOfRangeOffsetsAndMissingCodepointsAreDistinct();
    assertPreloadFailureStatusesAreDistinct();
    assertUploadFailureDoesNotReportCompleteProgress();
    assertPreloadReadsBeforeActivationAndContainsDoesNoIo();
    assertCatalogStaysResidentUntilExplicitReset();
    assertActiveProfileIsAZeroIoNoOpAndFailureIsAtomic();
    remove(TEST_INDEX_PATH);
    remove(TEST_DATA_PATH);
    remove(TEST_BAD_INDEX_PATH);
    remove(TEST_BAD_DATA_PATH);
    remove(TEST_BOOTSTRAP_PATH);
    remove(TEST_PROFILE_PATH);
    return 0;
}
