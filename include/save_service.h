#ifndef SAVE_SERVICE_H
#define SAVE_SERVICE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "localization.h"
#include "progression.h"

enum {
    SAVE_WIRE_SIZE = 176,
    SAVE_PATH_CAPACITY = 260
};

typedef struct GameSaveData {
    ProgressionState progression;
    uint8_t language;
    uint8_t audio_enabled;
} GameSaveData;

typedef int (*SaveRenameFile)(const char *from, const char *to,
                              void *context);

typedef struct SaveStorage {
    char root[SAVE_PATH_CAPACITY];
    bool available;
    SaveRenameFile rename_file;
    void *rename_context;
} SaveStorage;

typedef bool (*SaveRootProbe)(const char *root, void *context);

typedef enum SaveDecodeResult {
    SAVE_DECODE_OK,
    SAVE_DECODE_BAD_SIZE,
    SAVE_DECODE_BAD_MAGIC,
    SAVE_DECODE_BAD_VERSION,
    SAVE_DECODE_BAD_CRC
} SaveDecodeResult;

typedef enum SaveLoadResult {
    SAVE_LOAD_MAIN,
    SAVE_LOAD_BACKUP,
    SAVE_LOAD_DEFAULTED,
    SAVE_LOAD_UNAVAILABLE
} SaveLoadResult;

void saveDataInit(GameSaveData *data);
bool saveEncode(const GameSaveData *data, uint8_t *bytes, size_t size);
SaveDecodeResult saveDecode(const uint8_t *bytes, size_t size,
                            GameSaveData *data);
bool saveStorageUseRoot(SaveStorage *storage, const char *root);
void saveStorageSetRename(SaveStorage *storage, SaveRenameFile rename_file,
                          void *context);
bool saveStorageProbe(SaveStorage *storage, bool dsi_mode,
                      SaveRootProbe probe, void *context);
bool saveStorageInit(SaveStorage *storage);
SaveLoadResult saveLoad(const SaveStorage *storage, GameSaveData *data);
bool saveStore(const SaveStorage *storage, const GameSaveData *data);

#endif
