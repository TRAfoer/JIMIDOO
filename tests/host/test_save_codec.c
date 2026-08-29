#include <assert.h>
#include <stdint.h>
#include <string.h>

#include "save_service.h"

static void testRoundTripUsesStableWireFormat(void)
{
    GameSaveData input;
    GameSaveData output;
    uint8_t bytes[SAVE_WIRE_SIZE];

    saveDataInit(&input);
    input.progression.status = 255u;
    input.progression.layers[CAT_BANANA][BUFF_FIERCE] = UINT32_MAX;
    input.progression.layers[CAT_ORANGE][BUFF_STRONG] = UINT32_C(0x12345678);
    input.language = LANG_EN;
    input.audio_enabled = 0u;
    assert(saveEncode(&input, bytes, sizeof(bytes)));
    assert(memcmp(bytes, "JMD2", 4u) == 0);
    assert(bytes[4] == 1u && bytes[5] == 0u);
    assert(bytes[6] == 255u && bytes[7] == LANG_EN && bytes[8] == 0u);
    assert(saveDecode(bytes, sizeof(bytes), &output) == SAVE_DECODE_OK);
    assert(output.progression.status == 255u);
    assert(output.progression.layers[CAT_BANANA][BUFF_FIERCE] == UINT32_MAX);
    assert(output.progression.layers[CAT_ORANGE][BUFF_STRONG] ==
           UINT32_C(0x12345678));
    assert(output.language == LANG_EN);
    assert(output.audio_enabled == 0u);
}

static void testCorruptionAndHeadersAreRejected(void)
{
    GameSaveData input;
    GameSaveData output;
    uint8_t bytes[SAVE_WIRE_SIZE];

    saveDataInit(&input);
    assert(saveEncode(&input, bytes, sizeof(bytes)));
    bytes[100] ^= 1u;
    assert(saveDecode(bytes, sizeof(bytes), &output) == SAVE_DECODE_BAD_CRC);
    assert(saveEncode(&input, bytes, sizeof(bytes)));
    bytes[0] = 'X';
    assert(saveDecode(bytes, sizeof(bytes), &output) == SAVE_DECODE_BAD_MAGIC);
    assert(saveEncode(&input, bytes, sizeof(bytes)));
    bytes[4] = 2u;
    assert(saveDecode(bytes, sizeof(bytes), &output) == SAVE_DECODE_BAD_VERSION);
    assert(saveDecode(bytes, sizeof(bytes) - 1u, &output) ==
           SAVE_DECODE_BAD_SIZE);
    assert(!saveEncode(&input, bytes, sizeof(bytes) - 1u));
}

static void testInvalidPreferencesAreNormalized(void)
{
    GameSaveData input;
    GameSaveData output;
    uint8_t bytes[SAVE_WIRE_SIZE];

    saveDataInit(&input);
    input.language = 250u;
    input.audio_enabled = 9u;
    assert(saveEncode(&input, bytes, sizeof(bytes)));
    assert(saveDecode(bytes, sizeof(bytes), &output) == SAVE_DECODE_OK);
    assert(output.language == LANG_ZH_CN);
    assert(output.audio_enabled == 1u);
}

int main(void)
{
    testRoundTripUsesStableWireFormat();
    testCorruptionAndHeadersAreRejected();
    testInvalidPreferencesAreNormalized();
    return 0;
}
