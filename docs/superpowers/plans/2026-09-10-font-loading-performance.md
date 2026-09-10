# NDS Font Loading Performance Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Replace normal per-page random glyph loading with reusable build-time font profiles so same-language scene changes perform no font I/O and cold start no longer scans the complete glyph catalog.

**Architecture:** The asset build generates deterministic, pre-laid-out A5I3 profile files and a C descriptor header. Runtime scene transitions resolve a scene to a profile, skip work when that profile is already active, and otherwise load one profile sequentially into the existing staged font cache before an atomic texture swap. The complete Unicode catalog remains available as a development fallback, while Release scene navigation never depends on it.

**Tech Stack:** C11, BlocksDS/libnds, GL2D, NitroFS, Maxmod, Python 3/Pillow/fontTools, MSVC host tests, GNU Make/Wonderful Toolchain.

**Spec:** `docs/superpowers/specs/2026-09-10-font-loading-performance-design.md`

## Global Constraints

- Preserve Simplified Chinese, English, the current 24px appearance, and the complete Unicode catalog as a development/future fallback.
- A runtime font texture is exactly 1024x128 A5I3 and must not exceed 128 KiB.
- Total resident textures must not exceed the existing 384 KiB VRAM budget.
- Same-language formal scene transitions must perform zero font file reads and zero font texture rebuilds after the language profile is active.
- Release startup must not scan the approximately 9.9 MiB complete glyph data file.
- Necessary loading must continue to service `audioUpdate()` independently of visual progress refreshes.
- Existing user changes in unrelated UI animation and cat-sheet files must not be reformatted, reverted, staged, or committed with this work.

## File Structure

- Create `tools/font_profile_manifest.py`: parse the two localization tables and define formal/debug scene text membership without raster or binary-format responsibilities.
- Modify `tools/build_glyph_catalog.py`: reuse glyph rasterization to pack profile assets and emit their generated C descriptors.
- Create `include/generated/jimidou_font_profiles.h`: generated profile IDs, descriptors, scene-class mappings, and binary-format constants.
- Create `nitrofs/fonts/jimidou_*.profile.bin`: generated, sequentially readable font profile assets.
- Create `include/font_profile.h`: public decoder/loader types and status codes.
- Create `source/graphics/font_profile.c`: validate and sequentially read a profile into a staged `FontCache` and pixel buffer.
- Modify `include/graphics_service.h` and `source/graphics/graphics_service.c`: atomically activate profiles and remember the active profile.
- Create `include/scene_font_profile.h` and `source/ui/scene_font_profile.c`: map `SceneId`, language, and debug flag to a generated profile ID.
- Modify `source/main.c`: skip loading entirely when the resolved profile is already active.
- Modify `include/loading_scene.h` and `source/ui/loading_scene.c`: delay visual presentation, remove artificial minimum frames, and keep audio servicing independent.
- Modify `source/graphics/font_catalog.c`: make complete-payload CRC a debug/opt-in operation rather than a Release startup requirement.
- Create `include/transition_profile.h` and `source/diagnostics/transition_profile.c`: compile-time-disabled phase timing for emulator/hardware measurement.
- Modify `Makefile`: generate profile assets, include them in NitroFS dependencies, and expose profiling/CRC build defines.
- Modify `tests/host/Makefile`: compile and run the new C/Python tests.
- Create `tests/host/test_font_profile_assets.py`, `tests/host/test_font_profile.c`, `tests/host/test_scene_font_profile.c`, and `tests/host/test_transition_profile.c`.
- Modify `tests/host/test_font_catalog.c`, `tests/host/test_loading_scene.c`, and `tests/host/test_scene_font_manifest.c` for Release CRC, fast-loading, and profile-coverage contracts.

---

### Task 1: Record a Reproducible Transition Baseline

**Files:**
- Create: `include/transition_profile.h`
- Create: `source/diagnostics/transition_profile.c`
- Create: `tests/host/test_transition_profile.c`
- Modify: `tests/host/Makefile:16-80`
- Modify: `Makefile:61-76`
- Modify: `source/main.c:59-77`
- Modify: `source/graphics/font_catalog.c:151-225`
- Modify: `source/graphics/graphics_service.c:269-312`

**Interfaces:**
- Consumes: libnds `cpuStartTiming(0)`, `cpuGetTiming()`, `cpuEndTiming()`, and `timerTicks2usec()` when `JIMIDOO_PROFILE_TRANSITIONS` is defined.
- Produces: `void transitionProfileBegin(const char *transition_name)`, `void transitionProfileMark(const char *phase_name)`, and `void transitionProfileEnd(void)`; all three compile to no-ops when profiling is disabled.

- [ ] **Step 1: Write the failing no-op and trace-order host test**

```c
static void testTraceRecordsOrderedPhases(void)
{
    transitionProfileSetClock(fakeClock, NULL);
    transitionProfileSetWriter(captureLine, NULL);
    transitionProfileBegin("title");
    fake_ticks = 120;
    transitionProfileMark("catalog-open");
    fake_ticks = 300;
    transitionProfileEnd();
    assert(strcmp(lines[0], "font-transition title begin=0") == 0);
    assert(strcmp(lines[1], "font-transition title catalog-open=120") == 0);
    assert(strcmp(lines[2], "font-transition title total=300") == 0);
}
```

- [ ] **Step 2: Add `test_transition_profile.exe` to the host suite and prove the test fails**

Run: `make -C tests/host test_transition_profile.exe`

Expected: FAIL because `transition_profile.h` and the three public functions do not exist.

- [ ] **Step 3: Implement the minimal profiling boundary**

```c
typedef uint32_t (*TransitionProfileClock)(void *context);
typedef void (*TransitionProfileWriter)(const char *line, void *context);

void transitionProfileSetClock(TransitionProfileClock clock, void *context);
void transitionProfileSetWriter(TransitionProfileWriter writer, void *context);
void transitionProfileBegin(const char *transition_name);
void transitionProfileMark(const char *phase_name);
void transitionProfileEnd(void);
```

The NDS default clock must read `cpuGetTiming()` after `cpuStartTiming(0)`; the default writer must use `fprintf(stderr, "%s\n", line)`. Do not call floating-point formatting. With profiling disabled, the header provides `static inline` no-ops so Release adds no timers, strings, or writes.

- [ ] **Step 4: Mark the existing path without changing its behavior**

Add marks for `loading-background`, `catalog-open-and-verify`, `record-lookups`, `pixel-reads-and-layout`, `texture-upload`, `forced-vblank`, and total `transitionToScene`. Keep each mark behind `JIMIDOO_PROFILE_TRANSITIONS`.

- [ ] **Step 5: Run the focused test and current full host suite**

Run: `make -C tests/host test_transition_profile.exe && make -C tests/host`

Expected: PASS, including all existing tests.

- [ ] **Step 6: Build a profiling ROM and capture the pre-change timings**

Run from `C:\DeskBox\Source\JiMiDoo`:

```powershell
cmd.exe /c "C:\msys64\opt\wonderful\wonderful_shell.cmd -no-start -here -c \"make JIMIDOO_PROFILE_TRANSITIONS=1 PussiFight.nds\""
```

Record melonDS output for cold title, title-to-cat, cat-to-crisis, crisis-to-prebattle, prebattle-to-battle, battle-to-reward, return-to-title, and language switch in the commit message body or implementation notes.

- [ ] **Step 7: Commit only the profiling boundary**

```bash
git add include/transition_profile.h source/diagnostics/transition_profile.c tests/host/test_transition_profile.c tests/host/Makefile Makefile source/main.c source/graphics/font_catalog.c source/graphics/graphics_service.c
git commit -m "test: measure NDS font transition phases"
```

### Task 2: Generate Deterministic Runtime Font Profiles

**Files:**
- Create: `tools/font_profile_manifest.py`
- Create: `tests/host/test_font_profile_assets.py`
- Modify: `tools/build_glyph_catalog.py:30-363`
- Modify: `Makefile:47-59,95-104,206-242`
- Generate: `include/generated/jimidou_font_profiles.h`
- Generate: `nitrofs/fonts/jimidou_game_zh_cn.profile.bin`
- Generate: `nitrofs/fonts/jimidou_game_en.profile.bin`
- Generate: `nitrofs/fonts/jimidou_debug_zh_cn.profile.bin`
- Generate: `nitrofs/fonts/jimidou_debug_en.profile.bin`

**Interfaces:**
- Consumes: `_glyph_raster()`, current 24px font, `source/localization/strings_zh_cn.c`, `source/localization/strings_en.c`, and scene text memberships represented by `GameTextId` names.
- Produces: `collect_profile_codepoints(language: str, profile_class: str) -> tuple[int, ...]`, `build_font_profiles(font_path, output_dir, header_path, pixel_size=24) -> list[ProfileDescriptor]`, and generated `FontProfileId`/`JimiDooFontProfileDescriptor` declarations.

- [ ] **Step 1: Write the failing deterministic-asset and capacity tests**

```python
def test_current_formal_scenes_use_one_profile_per_language(tmp_path):
    profiles = build_font_profiles(FONT, tmp_path, tmp_path / "profiles.h")
    assert profile_names(profiles) == {
        "game_zh_cn", "game_en", "debug_zh_cn", "debug_en"
    }
    assert profile(profiles, "game_zh_cn").glyph_count == 202
    assert profile(profiles, "game_zh_cn").used_height == 124
    assert profile(profiles, "game_en").glyph_count == 88
    assert profile(profiles, "game_en").used_height == 46
    assert all(item.image_bytes == 1024 * 128 for item in profiles)

def test_repeated_builds_are_byte_identical(tmp_path):
    first = build_into(tmp_path / "first")
    second = build_into(tmp_path / "second")
    assert file_hashes(first) == file_hashes(second)
```

The numeric counts are the verified baseline for the current strings. If later text changes them, update the expected counts only after reviewing the generated glyph list and confirming capacity remains valid.

- [ ] **Step 2: Run the Python test and prove it fails**

Run: `python tests/host/test_font_profile_assets.py`

Expected: FAIL because `font_profile_manifest.py`, `build_font_profiles()`, and profile files do not exist.

- [ ] **Step 3: Define the profile binary format**

Use a 32-byte little-endian header and 16-byte records:

```python
PROFILE_HEADER = struct.Struct("<4sHHHHHHIIII")
PROFILE_RECORD = struct.Struct("<IHHBBbbbB")
PROFILE_MAGIC = b"JFP1"
PROFILE_VERSION = 1
PROFILE_WIDTH = 1024
PROFILE_HEIGHT = 128
```

Header fields are magic, version, header size, record size, atlas width, atlas height, reserved zero, record count, record bytes, image bytes, and payload CRC32. File layout is header, sorted records, then exactly 131072 bytes of A5I3 pixels. Record fields are codepoint, x, y, width, height, advance, bearing-x, bearing-y, and flags.

- [ ] **Step 4: Implement localization parsing and explicit profile membership**

`font_profile_manifest.py` must parse designated initializer names and adjacent C string literals, including `\xNN` UTF-8 byte escapes. Define explicit formal UI, formal battle, and Debug `GameTextId` sets matching `scene_font_manifest.c`; always add the existing common formatting string and mandatory codepoints.

First pack the union of formal UI and battle text. If it fits, emit one `game_<language>` descriptor used by both scene classes. If it does not fit, emit `ui_<language>` and `battle_<language>`. Always emit a separate `debug_<language>` profile. A profile that individually exceeds 128 KiB is a build error naming the profile and first codepoint that did not fit.

- [ ] **Step 5: Emit exact generated C descriptors**

```c
typedef enum FontProfileId {
    FONT_PROFILE_GAME_ZH_CN,
    FONT_PROFILE_GAME_EN,
    FONT_PROFILE_DEBUG_ZH_CN,
    FONT_PROFILE_DEBUG_EN,
    FONT_PROFILE_COUNT,
    FONT_PROFILE_INVALID = FONT_PROFILE_COUNT
} FontProfileId;

typedef struct JimiDooFontProfileDescriptor {
    const char *path;
    uint16_t atlas_width;
    uint16_t atlas_height;
    uint16_t glyph_count;
} JimiDooFontProfileDescriptor;
```

Also emit `JIMIDOO_FONT_PROFILE_UI_ZH_CN`, `...BATTLE_ZH_CN`, `...UI_EN`, `...BATTLE_EN`, and Debug mapping macros. For the current assets both formal mappings of one language must name the same `FONT_PROFILE_GAME_*` value.

- [ ] **Step 6: Wire profile outputs into Make dependencies and NitroFS**

Add every generated profile and header to the grouped font-asset rule and `NITROFS_FONT_PAYLOADS`. Do not remove the complete catalog or bootstrap assets.

- [ ] **Step 7: Run focused asset tests twice**

Run: `python tests/host/test_font_profile_assets.py && make glyph-catalog-assets && python tests/host/test_font_profile_assets.py`

Expected: PASS and a clean `git diff --check` for the generated header.

- [ ] **Step 8: Commit the generator and generated assets**

```bash
git add tools/font_profile_manifest.py tools/build_glyph_catalog.py tests/host/test_font_profile_assets.py Makefile include/generated/jimidou_font_profiles.h nitrofs/fonts/*.profile.bin
git commit -m "build: generate reusable NDS font profiles"
```

### Task 3: Decode Profiles with Sequential I/O and Atomic Failure

**Files:**
- Create: `include/font_profile.h`
- Create: `source/graphics/font_profile.c`
- Create: `tests/host/test_font_profile.c`
- Modify: `tests/host/Makefile:16-80`

**Interfaces:**
- Consumes: generated profile format/constants, `FontCache`, a destination pixel buffer, and a progress callback.
- Produces: `FontProfileProgressCallback` and `FontProfileLoadStatus fontProfileLoad(const JimiDooFontProfileDescriptor *descriptor, FontCache *cache, uint8_t *pixels, size_t pixel_capacity, FontProfileProgressCallback callback, void *context)`.

- [ ] **Step 1: Write failing tests for one-pass reading and validation**

```c
static void testValidProfileLoadsSequentially(void)
{
    FontCache cache = {0};
    uint8_t pixels[TEST_IMAGE_BYTES];
    installProfileFile(valid_profile, sizeof(valid_profile));
    assert(fontProfileLoad(&descriptor, &cache, pixels, sizeof(pixels),
                           recordProgress, NULL) == FONT_PROFILE_LOAD_OK);
    assert(cache.glyph_count == 2u);
    assert(cache.glyphs[0].metric.codepoint == 'A');
    assert(read_seek_count == 0u);
    assert(read_call_count == 3u); /* header, records, image */
}
```

Add separate tests for bad magic, version, reserved field, record size, unsorted/duplicate codepoints, record rectangles outside the atlas, mismatched file length, too-small destination, short reads, and payload CRC enabled in Debug mode. Every failure must leave the caller-provided cache and pixels unchanged.

- [ ] **Step 2: Run the focused test and prove it fails**

Run: `make -C tests/host test_font_profile.exe`

Expected: FAIL because `fontProfileLoad()` is undefined.

- [ ] **Step 3: Implement the public status and load API**

```c
typedef enum FontProfileLoadStatus {
    FONT_PROFILE_LOAD_OK,
    FONT_PROFILE_LOAD_INVALID_ARGUMENT,
    FONT_PROFILE_LOAD_OPEN_ERROR,
    FONT_PROFILE_LOAD_FORMAT_ERROR,
    FONT_PROFILE_LOAD_SHORT_READ,
    FONT_PROFILE_LOAD_CAPACITY_ERROR,
    FONT_PROFILE_LOAD_CHECKSUM_ERROR
} FontProfileLoadStatus;

typedef void (*FontProfileProgressCallback)(unsigned int loaded,
                                            unsigned int total,
                                            void *context);
```

Read header, record block, and image using exactly three sequential `fread()` operations. Use local/staged metadata until every check succeeds. Do not call `fseek()` during a valid load. Convert each packed record directly to a `FontCachedGlyph`; no runtime shelf packing is allowed for profile assets.

- [ ] **Step 4: Add opt-in payload CRC validation**

Compile payload CRC only when `JIMIDOO_VERIFY_FONT_PAYLOADS` is defined. Release still performs all structural and boundary checks but skips scanning payload bytes a second time.

- [ ] **Step 5: Run focused and existing font tests**

Run: `make -C tests/host test_font_profile.exe test_font_cache.exe test_font_catalog.exe test_font_layout.exe`

Expected: PASS.

- [ ] **Step 6: Commit the standalone loader**

```bash
git add include/font_profile.h source/graphics/font_profile.c tests/host/test_font_profile.c tests/host/Makefile
git commit -m "feat: load prebuilt font profiles sequentially"
```

### Task 4: Activate and Reuse Profiles in the Graphics Service

**Files:**
- Modify: `include/graphics_service.h:10-20,54-67`
- Modify: `source/graphics/graphics_service.c:39-60,237-318`
- Modify: `tests/host/test_font_catalog.c`
- Modify: `tests/host/Makefile`

**Interfaces:**
- Consumes: `fontProfileLoad()` and generated `FontProfileId` descriptors.
- Produces: `GraphicsFontPreloadStatus graphicsFontActivateProfile(FontProfileId profile, FontLoadProgressCallback callback, void *context)` and `bool graphicsFontProfileActive(FontProfileId profile)`.

- [ ] **Step 1: Write the failing cache-reuse tests**

```c
static void testActiveProfileIsAZeroIoNoOp(void)
{
    assert(graphicsFontActivateProfile(FONT_PROFILE_GAME_EN, NULL, NULL) ==
           GRAPHICS_FONT_PRELOAD_OK);
    unsigned int opens = profile_open_count;
    unsigned int uploads = texture_upload_count;
    assert(graphicsFontActivateProfile(FONT_PROFILE_GAME_EN, NULL, NULL) ==
           GRAPHICS_FONT_PRELOAD_OK);
    assert(profile_open_count == opens);
    assert(texture_upload_count == uploads);
}
```

Also assert that failed activation retains the previous profile ID, `FontCache`, CPU pixel mirror, and texture ID.

- [ ] **Step 2: Run the focused test and prove it fails**

Run: `make -C tests/host test_font_catalog.exe`

Expected: FAIL because the profile activation API does not exist.

- [ ] **Step 3: Implement staged activation**

Validate `profile < FONT_PROFILE_COUNT`, return immediately when it equals the active profile, load into `staged_font_cache` and `staged_font_texture_pixels`, then reuse `uploadStagedFont()` for the single atomic texture swap. Set `active_font_profile` only after upload succeeds.

- [ ] **Step 4: Keep catalog preload as an explicit fallback**

Do not remove `graphicsFontPreload()`. When it succeeds, set `active_font_profile = FONT_PROFILE_INVALID` because its dynamically assembled glyph set is not a generated profile.

- [ ] **Step 5: Run all graphics/font tests**

Run: `make -C tests/host test_font_catalog.exe test_font_profile.exe test_font_cache.exe test_texture_cache.exe test_texture_ids.exe`

Expected: PASS.

- [ ] **Step 6: Commit graphics activation**

```bash
git add include/graphics_service.h source/graphics/graphics_service.c tests/host/test_font_catalog.c tests/host/Makefile
git commit -m "feat: reuse active NDS font profiles"
```

### Task 5: Resolve Every Scene to a Generated Profile

**Files:**
- Create: `include/scene_font_profile.h`
- Create: `source/ui/scene_font_profile.c`
- Create: `tests/host/test_scene_font_profile.c`
- Modify: `tests/host/test_scene_font_manifest.c`
- Modify: `tests/host/Makefile`

**Interfaces:**
- Consumes: `SceneId`, `Language`, `SceneFontContext.debug_battle`, and generated profile mapping macros.
- Produces: `FontProfileId sceneFontProfileResolve(SceneId scene, Language language, const SceneFontContext *context)`.

- [ ] **Step 1: Write the failing mapping and coverage tests**

```c
static void testFormalScenesShareOneLanguageProfile(void)
{
    SceneFontContext context = {0};
    assert(sceneFontProfileResolve(SCENE_TITLE, LANG_ZH_CN, &context) ==
           FONT_PROFILE_GAME_ZH_CN);
    assert(sceneFontProfileResolve(SCENE_PREBATTLE, LANG_ZH_CN, &context) ==
           FONT_PROFILE_GAME_ZH_CN);
    assert(sceneFontProfileResolve(SCENE_BATTLE, LANG_ZH_CN, &context) ==
           FONT_PROFILE_GAME_ZH_CN);
}
```

For every language, scene, player cat, enemy cat, save-warning value, audio state, and debug flag, build the existing `FontPreloadRequest` and assert every requested codepoint exists in the resolved generated profile. Invalid scene/language values must return `FONT_PROFILE_INVALID`.

- [ ] **Step 2: Run the new tests and prove they fail**

Run: `make -C tests/host test_scene_font_profile.exe test_scene_font_manifest.exe`

Expected: FAIL because the resolver and generated-profile coverage reader are absent.

- [ ] **Step 3: Implement the pure resolver**

Map title, cat selector, crisis selector, prebattle, reward, and non-debug battle to the language's formal mapping macro. Map `SCENE_DEBUG` and `context->debug_battle == true` to the language's Debug macro. The resolver must not perform I/O or mutate localization state.

- [ ] **Step 4: Run the mapping and coverage tests**

Run: `make -C tests/host test_scene_font_profile.exe test_scene_font_manifest.exe`

Expected: PASS for all enumerated combinations.

- [ ] **Step 5: Commit scene mapping**

```bash
git add include/scene_font_profile.h source/ui/scene_font_profile.c tests/host/test_scene_font_profile.c tests/host/test_scene_font_manifest.c tests/host/Makefile
git commit -m "feat: map scenes to reusable font profiles"
```

### Task 6: Make Loading Conditional and Remove Artificial Delay

**Files:**
- Modify: `include/loading_scene.h:6-25`
- Modify: `source/ui/loading_scene.c:9-32,88-174,203-216`
- Modify: `tests/host/test_loading_scene.c`

**Interfaces:**
- Consumes: an injectable tick reader, profile progress callbacks, VBlank waiter, and audio service callback.
- Produces: `void loadingSceneBeginDeferred(Language language, const char *item, uint32_t threshold_us, LoadingSceneTickReader ticks, LoadingSceneVBlankWaiter waiter, LoadingSceneService service, void *context)`; existing begin may remain as a compatibility wrapper with a zero threshold only if tests still need it.

- [ ] **Step 1: Replace the old minimum-frame assertions with failing fast/slow-path tests**

```c
static void testFastLoadNeverDrawsOrWaits(void)
{
    fake_microseconds = 0;
    loadingSceneBeginDeferred(LANG_EN, "Title", 100000u,
                              fakeTicks, waitForVBlank, serviceAudio, NULL);
    fake_microseconds = 90000;
    loadingSceneReport(3u, 3u, NULL);
    loadingSceneFinish();
    assert(frame_begin_count == 0u);
    assert(vblank_count == 0u);
    assert(service_count > 0u);
}

static void testSlowLoadBecomesVisibleAfterThreshold(void)
{
    fake_microseconds = 100001u;
    loadingSceneReport(1u, 3u, NULL);
    assert(frame_begin_count == 1u);
    assert(vblank_count == 1u);
}
```

Also verify progress remains monotonic, the background is loaded once only after the threshold, no 5% update forces an extra VBlank inside the callback, and finish performs no minimum-frame loop.

- [ ] **Step 2: Run `test_loading_scene.exe` and prove the old behavior fails the new assertions**

Run: `make -C tests/host test_loading_scene.exe`

Expected: FAIL because `loadingSceneBegin()` draws immediately and `loadingSceneFinish()` waits for 12 frames.

- [ ] **Step 3: Implement deferred visibility**

Store start ticks and the 100000 microsecond threshold without drawing. Every report must call the service callback first. Once elapsed time reaches the threshold, draw the initial frame and permit later visual updates only when a natural frame refresh is explicitly requested by the caller; do not wait merely because percentage crossed a bucket.

- [ ] **Step 4: Delete artificial timing state**

Remove `LOADING_MINIMUM_VBLANKS`, `loading_vblanks`, and the finish loop. Keep background cleanup conditional on whether the Loading screen became visible.

- [ ] **Step 5: Run loading and audio tests**

Run: `make -C tests/host test_loading_scene.exe test_audio_service.exe test_music_stream.exe`

Expected: PASS.

- [ ] **Step 6: Commit conditional Loading behavior**

```bash
git add include/loading_scene.h source/ui/loading_scene.c tests/host/test_loading_scene.c
git commit -m "fix: remove artificial NDS loading delay"
```

### Task 7: Switch Scene Transitions to Profiles

**Files:**
- Modify: `source/main.c:45-77`
- Modify: `tests/host/test_selection_flow_contract.py`
- Create: `tests/host/test_font_transition_contract.py`
- Modify: `tests/host/Makefile:70-80`

**Interfaces:**
- Consumes: `sceneFontProfileResolve()`, `graphicsFontProfileActive()`, `graphicsFontActivateProfile()`, and deferred Loading.
- Produces: a transition path in which active profiles return before initializing Loading and inactive profiles load once while servicing audio.

- [ ] **Step 1: Write the failing transition contract tests**

```python
def test_transition_checks_active_profile_before_loading():
    body = function_body(SOURCE, "transitionToScene")
    assert body.index("graphicsFontProfileActive") < body.index("loadingSceneBeginDeferred")

def test_formal_transition_uses_profile_not_runtime_manifest():
    body = function_body(SOURCE, "transitionToScene")
    assert "sceneFontProfileResolve" in body
    assert "graphicsFontActivateProfile" in body
    assert "sceneFontManifestBuild" not in body
    assert "graphicsFontPreload" not in body
```

- [ ] **Step 2: Run contract tests and prove they fail**

Run: `python tests/host/test_font_transition_contract.py`

Expected: FAIL because `transitionToScene()` still always begins Loading and builds a dynamic manifest.

- [ ] **Step 3: Implement the fast transition**

```c
FontProfileId profile = sceneFontProfileResolve(scene, language, context);
if (profile == FONT_PROFILE_INVALID) return false;
if (graphicsFontProfileActive(profile)) return true;
loadingSceneBeginDeferred(language, item, 100000u, readLoadingTicks,
                          waitForLoadingVBlank, serviceLoading, NULL);
status = graphicsFontActivateProfile(profile, loadingSceneReport, NULL);
if (status != GRAPHICS_FONT_PRELOAD_OK) runSafeLoop(transition_audio_available);
loadingSceneFinish();
return true;
```

Keep `scene_font_manifest` compiled for tests and development validation, but remove it from the formal runtime transition path.

- [ ] **Step 4: Verify the expected reuse routes**

Assert with host fakes/contracts that title -> cat -> crisis -> prebattle -> battle -> reward -> title in one language causes one initial profile activation total. Debug entry may activate the Debug profile once. Language switch activates the other language once.

- [ ] **Step 5: Run all host tests**

Run: `make -C tests/host`

Expected: PASS with zero failures.

- [ ] **Step 6: Commit runtime integration**

```bash
git add source/main.c tests/host/test_selection_flow_contract.py tests/host/test_font_transition_contract.py tests/host/Makefile
git commit -m "feat: skip font I/O across formal scene transitions"
```

### Task 8: Remove Release Catalog Scanning and Verify the ROM

**Files:**
- Modify: `source/graphics/font_catalog.c:70-103,151-225`
- Modify: `tests/host/test_font_catalog.c`
- Modify: `Makefile:61-76`
- Modify: `README.md`

**Interfaces:**
- Consumes: optional `JIMIDOO_VERIFY_FONT_PAYLOADS` define.
- Produces: structural-only Release catalog open and opt-in full payload CRC validation for diagnostic builds.

- [ ] **Step 1: Write the failing Release read-volume test**

```c
static void testReleaseCatalogOpenDoesNotReadPixelPayload(void)
{
    resetFakeIoCounters();
    assert(fontCatalogOpen(&catalog, INDEX_PATH, DATA_PATH));
    assert(data_payload_bytes_read == 0u);
    assert(total_data_file_reads == 1u); /* fixed header only */
}
```

Compile a second focused test variant with `JIMIDOO_VERIFY_FONT_PAYLOADS` and assert corrupted payload data returns false.

- [ ] **Step 2: Run the focused tests and prove the Release assertion fails**

Run: `make -C tests/host test_font_catalog.exe`

Expected: FAIL because current `fontCatalogOpen()` scans the complete payload.

- [ ] **Step 3: Guard full CRC calculation**

Always validate both headers, sizes, offsets, record count, directory ordering, and the stored cross-file CRC value. Only call `crc32At()` and compare its computed value when `JIMIDOO_VERIFY_FONT_PAYLOADS` is defined.

- [ ] **Step 4: Document Release and diagnostic behavior**

Update the README font section to say that formal scenes use generated profiles, the complete catalog is a fallback, build/host tests validate full payload integrity, and `JIMIDOO_VERIFY_FONT_PAYLOADS=1` enables expensive runtime verification.

- [ ] **Step 5: Run complete host verification**

Run: `make -C tests/host`

Expected: every C, Python, and PowerShell test passes.

- [ ] **Step 6: Force a clean Wonderful build**

Run:

```powershell
cmd.exe /c "C:\msys64\opt\wonderful\wonderful_shell.cmd -no-start -here -c \"make clean && make PussiFight.nds\""
```

Expected: exit code 0 and a newly generated `PussiFight.nds`, `build/PussiFight.elf`, and `build/PussiFight.map`.

- [ ] **Step 7: Check memory and asset budgets**

Run:

```powershell
Select-String -Path build/PussiFight.map -Pattern '^\.text\s','^\.rodata\s','^\.data\s','^\.bss\s'
Get-ChildItem nitrofs/fonts -File | Select-Object Name,Length
Get-Item PussiFight.nds | Select-Object Length,LastWriteTime
```

Expected: `.bss` remains within the 3.5 MiB EWRAM region, each profile image declaration is at most 131072 bytes, and compile-time graphics assertions confirm the 384 KiB texture budget.

- [ ] **Step 8: Compare post-change timing with Task 1**

Build once with `JIMIDOO_PROFILE_TRANSITIONS=1`, repeat the same melonDS route, and record phase/total deltas. Same-language transitions after title must report no profile file open and no texture upload.

- [ ] **Step 9: Perform hardware acceptance**

On at least one DS/DS Lite/DSi or representative flashcart, verify cold title, the full formal route, return navigation, language switch, Debug entry, continuous menu/battle music, and localized bootstrap failure output. Record the device/loader used and observed transition times.

- [ ] **Step 10: Commit final validation and documentation**

```bash
git add source/graphics/font_catalog.c tests/host/test_font_catalog.c Makefile README.md
git commit -m "perf: eliminate release font catalog scans"
```

## Final Review Checklist

- [ ] `git diff --check` reports no whitespace errors.
- [ ] `git status --short` contains only intended task changes plus the user's pre-existing unrelated changes.
- [ ] `make -C tests/host` passes completely.
- [ ] Clean Wonderful Toolchain build succeeds.
- [ ] Generated profile output is deterministic across two builds.
- [ ] Every scene manifest is covered by its resolved profile.
- [ ] Same-language formal navigation performs zero font I/O after initial activation.
- [ ] Release cold start does not scan the complete Unicode pixel payload.
- [ ] Loading does not impose minimum frames and only becomes visible after 100 ms of real work.
- [ ] Music remains continuous during actual loads.
- [ ] EWRAM, BSS, profile, and texture VRAM budgets remain within limits.
- [ ] melonDS and hardware timing evidence is recorded before claiming the optimization complete.
