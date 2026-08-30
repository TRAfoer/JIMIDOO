#include <assert.h>
#include <direct.h>
#include <stdio.h>
#include <string.h>

#include "save_service.h"

static const char *fixture_root = "save_service_fixture";

typedef struct RenameFailure {
    const char *blocked_from_suffix;
    const char *blocked_to_suffix;
} RenameFailure;

static void fixturePath(char *path, size_t capacity, const char *name)
{
    int written = snprintf(path, capacity, "%s/%s", fixture_root, name);
    assert(written > 0 && (size_t)written < capacity);
}

static void cleanupFixture(void)
{
    static const char *names[] = {
        "PussiFight.sav", "PussiFight.tmp", "PussiFight.bak",
        "PussiFight.old"
    };
    char path[SAVE_PATH_CAPACITY];
    size_t i;
    for (i = 0u; i < sizeof(names) / sizeof(names[0]); ++i) {
        fixturePath(path, sizeof(path), names[i]);
        (void)remove(path);
        (void)_rmdir(path);
    }
    (void)_rmdir(fixture_root);
}

static bool hasSuffix(const char *text, const char *suffix)
{
    size_t text_length = strlen(text);
    size_t suffix_length = strlen(suffix);
    return text_length >= suffix_length &&
           strcmp(text + text_length - suffix_length, suffix) == 0;
}

static int failSelectedRename(const char *from, const char *to,
                              void *context)
{
    const RenameFailure *failure = (const RenameFailure *)context;
    if (hasSuffix(from, failure->blocked_from_suffix) &&
        hasSuffix(to, failure->blocked_to_suffix)) {
        return -1;
    }
    return rename(from, to);
}

static int failFinalAndRollbackRename(const char *from, const char *to,
                                      void *context)
{
    (void)context;
    if (hasSuffix(to, "PussiFight.sav") &&
        (hasSuffix(from, "PussiFight.tmp") ||
         hasSuffix(from, "PussiFight.old"))) {
        return -1;
    }
    return rename(from, to);
}

static bool rootProbe(const char *root, void *context)
{
    const char *available = (const char *)context;
    return strcmp(root, available) == 0;
}

static void corruptMainFile(void)
{
    char path[SAVE_PATH_CAPACITY];
    FILE *file;
    fixturePath(path, sizeof(path), "PussiFight.sav");
    file = fopen(path, "r+b");
    assert(file != NULL);
    assert(fseek(file, 20L, SEEK_SET) == 0);
    assert(fputc(0x7f, file) != EOF);
    assert(fclose(file) == 0);
}

static void testRootSelectionOrder(void)
{
    SaveStorage storage;
    assert(saveStorageProbe(&storage, true, rootProbe, "sd:/"));
    assert(strcmp(storage.root, "sd:/") == 0);
    assert(saveStorageProbe(&storage, true, rootProbe, "fat:/"));
    assert(strcmp(storage.root, "fat:/") == 0);
    assert(saveStorageProbe(&storage, false, rootProbe, "fat:/"));
    assert(strcmp(storage.root, "fat:/") == 0);
    assert(!saveStorageProbe(&storage, false, rootProbe, "sd:/"));
    assert(!storage.available);
}

static void testMainBackupAndDefaultRecovery(void)
{
    SaveStorage storage;
    GameSaveData first;
    GameSaveData second;
    GameSaveData loaded;

    cleanupFixture();
    assert(_mkdir(fixture_root) == 0);
    assert(saveStorageUseRoot(&storage, fixture_root));
    saveDataInit(&first);
    first.progression.status = 9u;
    assert(saveStore(&storage, &first));
    assert(saveLoad(&storage, &loaded) == SAVE_LOAD_MAIN);
    assert(loaded.progression.status == 9u);

    second = first;
    second.progression.status = 14u;
    assert(saveStore(&storage, &second));
    assert(saveLoad(&storage, &loaded) == SAVE_LOAD_MAIN);
    assert(loaded.progression.status == 14u);
    corruptMainFile();
    assert(saveLoad(&storage, &loaded) == SAVE_LOAD_BACKUP);
    assert(loaded.progression.status == 9u);

    {
        char backup[SAVE_PATH_CAPACITY];
        fixturePath(backup, sizeof(backup), "PussiFight.bak");
        assert(remove(backup) == 0);
    }
    assert(saveLoad(&storage, &loaded) == SAVE_LOAD_DEFAULTED);
    assert(loaded.progression.status == 0u);
    assert(loaded.progression.layers[CAT_ORANGE][BUFF_STRONG] == 0u);
    cleanupFixture();
}

static void testFailedTempWritePreservesMain(void)
{
    SaveStorage storage;
    GameSaveData saved;
    GameSaveData changed;
    GameSaveData loaded;
    char temp_path[SAVE_PATH_CAPACITY];

    cleanupFixture();
    assert(_mkdir(fixture_root) == 0);
    assert(saveStorageUseRoot(&storage, fixture_root));
    saveDataInit(&saved);
    saved.progression.status = 22u;
    assert(saveStore(&storage, &saved));
    fixturePath(temp_path, sizeof(temp_path), "PussiFight.tmp");
    assert(_mkdir(temp_path) == 0);
    changed = saved;
    changed.progression.status = 99u;
    assert(!saveStore(&storage, &changed));
    assert(saveLoad(&storage, &loaded) == SAVE_LOAD_MAIN);
    assert(loaded.progression.status == 22u);
    cleanupFixture();
}

static void testUnavailableStorageDefaults(void)
{
    SaveStorage storage = {{0}, false};
    GameSaveData loaded;
    assert(saveLoad(&storage, &loaded) == SAVE_LOAD_UNAVAILABLE);
    assert(loaded.progression.status == 0u);
    assert(!saveStore(&storage, &loaded));
}

static void testFinalRenameFailurePreservesValidBackup(void)
{
    SaveStorage storage;
    GameSaveData backup_data;
    GameSaveData corrupt_main_data;
    GameSaveData changed;
    GameSaveData loaded;
    RenameFailure failure = {"PussiFight.tmp", "PussiFight.sav"};

    cleanupFixture();
    assert(_mkdir(fixture_root) == 0);
    assert(saveStorageUseRoot(&storage, fixture_root));
    saveDataInit(&backup_data);
    backup_data.progression.status = 9u;
    assert(saveStore(&storage, &backup_data));
    corrupt_main_data = backup_data;
    corrupt_main_data.progression.status = 14u;
    assert(saveStore(&storage, &corrupt_main_data));
    corruptMainFile();
    assert(saveLoad(&storage, &loaded) == SAVE_LOAD_BACKUP);
    assert(loaded.progression.status == 9u);

    saveStorageSetRename(&storage, failSelectedRename, &failure);
    changed = backup_data;
    changed.progression.status = 99u;
    assert(!saveStore(&storage, &changed));
    assert(saveLoad(&storage, &loaded) == SAVE_LOAD_BACKUP);
    assert(loaded.progression.status == 9u);
    cleanupFixture();
}

static void testBackupRefreshFailureLeavesRecoverableOldSave(void)
{
    SaveStorage storage;
    GameSaveData first;
    GameSaveData second;
    GameSaveData loaded;
    RenameFailure failure = {"PussiFight.old", "PussiFight.bak"};

    cleanupFixture();
    assert(_mkdir(fixture_root) == 0);
    assert(saveStorageUseRoot(&storage, fixture_root));
    saveDataInit(&first);
    first.progression.status = 31u;
    assert(saveStore(&storage, &first));
    second = first;
    second.progression.status = 32u;
    saveStorageSetRename(&storage, failSelectedRename, &failure);
    assert(!saveStore(&storage, &second));
    assert(saveLoad(&storage, &loaded) == SAVE_LOAD_MAIN);
    assert(loaded.progression.status == 32u);
    corruptMainFile();
    assert(saveLoad(&storage, &loaded) == SAVE_LOAD_BACKUP);
    assert(loaded.progression.status == 31u);
    cleanupFixture();
}

static void testInterruptedRotationLoadsOldWithoutBackup(void)
{
    SaveStorage storage;
    GameSaveData saved;
    GameSaveData changed;
    GameSaveData loaded;

    cleanupFixture();
    assert(_mkdir(fixture_root) == 0);
    assert(saveStorageUseRoot(&storage, fixture_root));
    saveDataInit(&saved);
    saved.progression.status = 44u;
    assert(saveStore(&storage, &saved));
    saveStorageSetRename(&storage, failFinalAndRollbackRename, NULL);
    changed = saved;
    changed.progression.status = 45u;
    assert(!saveStore(&storage, &changed));
    assert(saveLoad(&storage, &loaded) == SAVE_LOAD_BACKUP);
    assert(loaded.progression.status == 44u);
    cleanupFixture();
}

int main(void)
{
    testRootSelectionOrder();
    testMainBackupAndDefaultRecovery();
    testFailedTempWritePreservesMain();
    testFinalRenameFailurePreservesValidBackup();
    testBackupRefreshFailureLeavesRecoverableOldSave();
    testInterruptedRotationLoadsOldWithoutBackup();
    testUnavailableStorageDefaults();
    return 0;
}
