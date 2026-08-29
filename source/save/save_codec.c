#include "save_service.h"

#include <string.h>

enum {
    SAVE_HEADER_SIZE = 12,
    SAVE_PAYLOAD_END = 172,
    SAVE_VERSION = 1
};

static uint32_t readU32(const uint8_t *bytes)
{
    return (uint32_t)bytes[0] |
           (uint32_t)bytes[1] << 8 |
           (uint32_t)bytes[2] << 16 |
           (uint32_t)bytes[3] << 24;
}

static void writeU32(uint8_t *bytes, uint32_t value)
{
    bytes[0] = (uint8_t)value;
    bytes[1] = (uint8_t)(value >> 8);
    bytes[2] = (uint8_t)(value >> 16);
    bytes[3] = (uint8_t)(value >> 24);
}

static uint32_t saveCrc32(const uint8_t *bytes, size_t size)
{
    uint32_t crc = UINT32_MAX;
    size_t i;
    for (i = 0u; i < size; ++i) {
        unsigned int bit;
        crc ^= bytes[i];
        for (bit = 0u; bit < 8u; ++bit) {
            uint32_t mask = (uint32_t)-(int32_t)(crc & 1u);
            crc = (crc >> 1) ^ (UINT32_C(0xEDB88320) & mask);
        }
    }
    return ~crc;
}

void saveDataInit(GameSaveData *data)
{
    if (data == NULL) {
        return;
    }
    memset(data, 0, sizeof(*data));
    data->language = LANG_ZH_CN;
    data->audio_enabled = 1u;
}

bool saveEncode(const GameSaveData *data, uint8_t *bytes, size_t size)
{
    size_t cat;
    size_t buff;
    size_t offset = SAVE_HEADER_SIZE;
    if (data == NULL || bytes == NULL || size != SAVE_WIRE_SIZE) {
        return false;
    }
    memset(bytes, 0, size);
    memcpy(bytes, "JMD2", 4u);
    bytes[4] = SAVE_VERSION;
    bytes[5] = 0u;
    bytes[6] = data->progression.status;
    bytes[7] = data->language;
    bytes[8] = data->audio_enabled;
    for (cat = 0u; cat < CAT_COUNT; ++cat) {
        for (buff = 0u; buff < BUFF_COUNT; ++buff) {
            writeU32(bytes + offset, data->progression.layers[cat][buff]);
            offset += 4u;
        }
    }
    writeU32(bytes + SAVE_PAYLOAD_END,
             saveCrc32(bytes, SAVE_PAYLOAD_END));
    return true;
}

SaveDecodeResult saveDecode(const uint8_t *bytes, size_t size,
                            GameSaveData *data)
{
    GameSaveData decoded;
    size_t cat;
    size_t buff;
    size_t offset = SAVE_HEADER_SIZE;
    if (bytes == NULL || data == NULL || size != SAVE_WIRE_SIZE) {
        return SAVE_DECODE_BAD_SIZE;
    }
    if (memcmp(bytes, "JMD2", 4u) != 0) {
        return SAVE_DECODE_BAD_MAGIC;
    }
    if (bytes[4] != SAVE_VERSION || bytes[5] != 0u) {
        return SAVE_DECODE_BAD_VERSION;
    }
    if (readU32(bytes + SAVE_PAYLOAD_END) !=
        saveCrc32(bytes, SAVE_PAYLOAD_END)) {
        return SAVE_DECODE_BAD_CRC;
    }
    saveDataInit(&decoded);
    decoded.progression.status = bytes[6];
    decoded.language = bytes[7] < LANG_COUNT ? bytes[7] : LANG_ZH_CN;
    decoded.audio_enabled = bytes[8] <= 1u ? bytes[8] : 1u;
    for (cat = 0u; cat < CAT_COUNT; ++cat) {
        for (buff = 0u; buff < BUFF_COUNT; ++buff) {
            decoded.progression.layers[cat][buff] = readU32(bytes + offset);
            offset += 4u;
        }
    }
    *data = decoded;
    return SAVE_DECODE_OK;
}
