#include "save_service.h"

#include <stdio.h>
#include <string.h>

#ifdef __NDS__
#include <fat.h>
#include <nds.h>
#endif

static int platformRename(const char *from, const char *to, void *context)
{
    (void)context;
    return rename(from, to);
}

static bool buildPath(const SaveStorage *storage, const char *name,
                      char *path, size_t capacity)
{
    int written;
    if (storage == NULL || !storage->available || name == NULL ||
        path == NULL) {
        return false;
    }
    written = snprintf(path, capacity, "%s%s", storage->root, name);
    return written > 0 && (size_t)written < capacity;
}

bool saveStorageUseRoot(SaveStorage *storage, const char *root)
{
    size_t length;
    if (storage == NULL || root == NULL) {
        return false;
    }
    storage->root[0] = '\0';
    storage->available = false;
    storage->rename_file = platformRename;
    storage->rename_context = NULL;
    length = strlen(root);
    if (length == 0u || length + 2u > sizeof(storage->root)) {
        return false;
    }
    memcpy(storage->root, root, length);
    if (root[length - 1u] != '/' && root[length - 1u] != '\\') {
        storage->root[length++] = '/';
    }
    storage->root[length] = '\0';
    storage->available = true;
    return true;
}

void saveStorageSetRename(SaveStorage *storage, SaveRenameFile rename_file,
                          void *context)
{
    if (storage == NULL) {
        return;
    }
    storage->rename_file = rename_file != NULL ? rename_file : platformRename;
    storage->rename_context = context;
}

bool saveStorageProbe(SaveStorage *storage, bool dsi_mode,
                      SaveRootProbe probe, void *context)
{
    if (storage == NULL || probe == NULL) {
        return false;
    }
    storage->root[0] = '\0';
    storage->available = false;
    storage->rename_file = platformRename;
    storage->rename_context = NULL;
    if (dsi_mode && probe("sd:/", context)) {
        return saveStorageUseRoot(storage, "sd:/");
    }
    if (probe("fat:/", context)) {
        return saveStorageUseRoot(storage, "fat:/");
    }
    return false;
}

#ifdef __NDS__
static bool platformRootWritable(const char *root, void *context)
{
    char path[SAVE_PATH_CAPACITY];
    FILE *file;
    int written;
    (void)context;
    written = snprintf(path, sizeof(path), "%sPussiFight.probe", root);
    if (written <= 0 || (size_t)written >= sizeof(path)) {
        return false;
    }
    file = fopen(path, "wb");
    if (file == NULL) {
        return false;
    }
    if (fclose(file) != 0) {
        (void)remove(path);
        return false;
    }
    return remove(path) == 0;
}
#endif

bool saveStorageInit(SaveStorage *storage)
{
    if (storage == NULL) {
        return false;
    }
#ifdef __NDS__
    if (!fatInitDefault()) {
        storage->root[0] = '\0';
        storage->available = false;
        storage->rename_file = platformRename;
        storage->rename_context = NULL;
        return false;
    }
    return saveStorageProbe(storage, isDSiMode(), platformRootWritable, NULL);
#else
    storage->root[0] = '\0';
    storage->available = false;
    return false;
#endif
}

static bool readSaveFile(const char *path, GameSaveData *data)
{
    uint8_t bytes[SAVE_WIRE_SIZE];
    FILE *file = fopen(path, "rb");
    bool valid;
    if (file == NULL) {
        return false;
    }
    valid = fread(bytes, 1u, sizeof(bytes), file) == sizeof(bytes);
    if (valid) {
        valid = fgetc(file) == EOF;
    }
    if (fclose(file) != 0) {
        valid = false;
    }
    if (!valid) {
        return false;
    }
    return saveDecode(bytes, sizeof(bytes), data) == SAVE_DECODE_OK;
}

SaveLoadResult saveLoad(const SaveStorage *storage, GameSaveData *data)
{
    char main_path[SAVE_PATH_CAPACITY];
    char backup_path[SAVE_PATH_CAPACITY];
    char old_path[SAVE_PATH_CAPACITY];
    if (data == NULL) {
        return SAVE_LOAD_DEFAULTED;
    }
    saveDataInit(data);
    if (storage == NULL || !storage->available) {
        return SAVE_LOAD_UNAVAILABLE;
    }
    if (!buildPath(storage, "PussiFight.sav", main_path,
                   sizeof(main_path)) ||
        !buildPath(storage, "PussiFight.bak", backup_path,
                   sizeof(backup_path)) ||
        !buildPath(storage, "PussiFight.old", old_path,
                   sizeof(old_path))) {
        return SAVE_LOAD_DEFAULTED;
    }
    if (readSaveFile(main_path, data)) {
        return SAVE_LOAD_MAIN;
    }
    if (readSaveFile(backup_path, data)) {
        return SAVE_LOAD_BACKUP;
    }
    if (readSaveFile(old_path, data)) {
        return SAVE_LOAD_BACKUP;
    }
    saveDataInit(data);
    return SAVE_LOAD_DEFAULTED;
}

static bool writeTempFile(const char *path, const GameSaveData *data)
{
    uint8_t bytes[SAVE_WIRE_SIZE];
    FILE *file;
    bool written;
    if (!saveEncode(data, bytes, sizeof(bytes))) {
        return false;
    }
    file = fopen(path, "wb");
    if (file == NULL) {
        return false;
    }
    written = fwrite(bytes, 1u, sizeof(bytes), file) == sizeof(bytes);
    if (fclose(file) != 0) {
        written = false;
    }
    if (!written) {
        (void)remove(path);
    }
    return written;
}

static bool fileExists(const char *path)
{
    FILE *file = fopen(path, "rb");
    if (file == NULL) {
        return false;
    }
    (void)fclose(file);
    return true;
}

bool saveStore(const SaveStorage *storage, const GameSaveData *data)
{
    char main_path[SAVE_PATH_CAPACITY];
    char temp_path[SAVE_PATH_CAPACITY];
    char backup_path[SAVE_PATH_CAPACITY];
    char old_path[SAVE_PATH_CAPACITY];
    bool had_main;
    bool old_is_valid = false;
    bool backup_is_valid = false;
    GameSaveData old_data;
    GameSaveData recovery_data;
    SaveRenameFile rename_file;

    if (storage == NULL || !storage->available || data == NULL ||
        !buildPath(storage, "PussiFight.sav", main_path,
                   sizeof(main_path)) ||
        !buildPath(storage, "PussiFight.tmp", temp_path,
                   sizeof(temp_path)) ||
        !buildPath(storage, "PussiFight.bak", backup_path,
                   sizeof(backup_path)) ||
        !buildPath(storage, "PussiFight.old", old_path,
                   sizeof(old_path)) ||
        !writeTempFile(temp_path, data)) {
        return false;
    }
    rename_file = storage->rename_file != NULL ? storage->rename_file :
                                                  platformRename;
    had_main = fileExists(main_path);
    old_is_valid = readSaveFile(old_path, &recovery_data);
    backup_is_valid = readSaveFile(backup_path, &recovery_data);
    if (old_is_valid && !backup_is_valid) {
        (void)remove(backup_path);
        if (rename_file(old_path, backup_path,
                        storage->rename_context) != 0) {
            (void)remove(temp_path);
            return false;
        }
    } else {
        (void)remove(old_path);
    }
    if (had_main) {
        if (rename_file(main_path, old_path,
                        storage->rename_context) != 0) {
            (void)remove(temp_path);
            return false;
        }
    }
    if (rename_file(temp_path, main_path,
                    storage->rename_context) != 0) {
        if (had_main) {
            (void)rename_file(old_path, main_path,
                              storage->rename_context);
        }
        (void)remove(temp_path);
        return false;
    }

    if (!had_main) {
        return true;
    }
    old_is_valid = readSaveFile(old_path, &old_data);
    if (!old_is_valid) {
        (void)remove(old_path);
        return true;
    }
    (void)remove(backup_path);
    if (rename_file(old_path, backup_path,
                    storage->rename_context) != 0) {
        return false;
    }
    return true;
}
