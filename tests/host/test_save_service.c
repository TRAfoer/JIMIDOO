#include <assert.h>
#include <direct.h>
#include <stdio.h>
#include <string.h>

#include "save_service.h"

static const char *fixture_root = "save_service_fixture";

static void fixturePath(char *path, size_t capacity, const char *name)
{
    int written = snprintf(path, capacity, "%s/%s", fixture_root, name);
    assert(written > 0 && (size_t)written < capacity);
}

static void cleanupFixture(void)
{
    static const char *names[] = {
        "PussiFight.sav", "PussiFight.tmp", "PussiFight.bak"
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

int main(void)
{
    testRootSelectionOrder();
    testMainBackupAndDefaultRecovery();
    testFailedTempWritePreservesMain();
    testUnavailableStorageDefaults();
    return 0;
}
