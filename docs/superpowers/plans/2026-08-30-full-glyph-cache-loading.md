# Full Glyph Cache and Alley Loading Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Package every displayable FZG_CN Unicode glyph in NitroFS, preload each scene's 24px working set into a 128 KiB runtime cache, and show the approved dual-screen alley Loading during transitions.

**Architecture:** A build-time Python packer emits a versioned random-access 4-bit glyph catalog. ARM9 scene transitions collect UTF-8 manifests, atomically rebuild the existing A5I3 font texture, and render Loading from a separate bootstrap font so battle frames never perform glyph I/O.

**Tech Stack:** Python 3.12, fontTools, Pillow, C11, BlocksDS/libnds, NitroFS, GL2D, host tests built with MSVC.

**Spec:** `docs/superpowers/specs/2026-08-30-full-glyph-cache-loading-design.md`

## Global Constraints

- Work directly on `main`; the user explicitly approved direct-main development.
- Preserve untracked user files `tests/host/test_convert_imagegen_cat_sheet.py`, `tools/build_cat_action_sheet.py`, and `tools/convert_imagegen_cat_sheet.py`.
- Use `assets_src/fonts/FZG_CN.ttf` under OFL-1.1 and restore the base raster size to exactly 24px.
- Keep the main runtime font texture exactly 1024×128 A5I3 (128 KiB).
- The battle loop must never read glyph files from NitroFS.
- Loading uses the approved B alley design, both screens, bootstrap glyphs, and a minimum duration of 12 VBlanks.
- Do not alter battle rules, AI behavior, save data, cats, backgrounds, or audio.

---

### Task 1: Versioned complete glyph catalog

**Files:**
- Create: `tools/build_glyph_catalog.py`
- Create: `tests/host/test_glyph_catalog.py`
- Create: `include/generated/jimidou_glyph_format.h`
- Create: `include/generated/jimidou_bootstrap_font.h`
- Create: `nitrofs/fonts/jimidou_bootstrap_font.a5i3.bin`
- Modify: `tools/requirements-assets.txt`
- Modify: `Makefile`
- Modify: `README.md`

**Interfaces:**
- Produces: `build_catalog(font_path, index_path, data_path, pixel_size=24)`, `build_bootstrap(font_path, image_path, header_path, pixel_size=24)`, and binary constants `JIMIDOO_GLYPH_MAGIC`, `JIMIDOO_GLYPH_VERSION`, `JIMIDOO_GLYPH_RECORD_SIZE`.
- Binary record: little-endian `<IIHHBBbbbB` containing codepoint, data offset, data length, bucket, width, height, advance, bearing_x, bearing_y, flags; the implementation must assert its exact packed size and document any corrected format string in both generator and C header.

- [ ] **Step 1: Write failing catalog tests**

```python
def test_catalog_is_sorted_bucketed_and_nibble_packed(tmp_path):
    index, data = build_fixture_catalog(tmp_path, "A中□")
    parsed = parse_catalog(index, data)
    assert [record.codepoint for record in parsed.records] == [0x41, 0x25A1, 0x4E2D]
    assert parsed.header.pixel_size == 24
    assert all(record.data_offset + record.data_length <= len(data.read_bytes())
               for record in parsed.records)
```

- [ ] **Step 2: Run `python tests/host/test_glyph_catalog.py` and verify failure because `build_glyph_catalog` does not exist.**
- [ ] **Step 3: Implement deterministic cmap filtering, Pillow rasterization, 4-bit coverage packing, bucket directory, headers, fixed records and the independent bootstrap A5I3 atlas/metrics.**
- [ ] **Step 4: Add Make targets for index/data generation and asset dependencies; document FZG_CN/OFL and generated ROM size impact.**
- [ ] **Step 5: Run the catalog test and a two-run SHA256 reproducibility check; require both to pass.**
- [ ] **Step 6: Commit only Task 1 files with `git commit -m "feat: build complete glyph catalog"`.**

### Task 2: Host-testable glyph request and cache layout core

**Files:**
- Create: `include/font_cache.h`
- Create: `source/graphics/font_cache.c`
- Create: `tests/host/test_font_cache.c`
- Modify: `source/graphics/font_layout.c`
- Modify: `include/font_layout.h`
- Modify: `tests/host/Makefile`

**Interfaces:**
- Produces: `fontPreloadRequestInit`, `fontPreloadRequestAddText`, `fontPreloadRequestAddCodepoint`, `fontCacheLayout`, `fontCacheFind`, and `fontCacheResolve`.
- Consumes: UTF-8 decoding from `fontUtf8Next`; catalog metrics from Task 1.

- [ ] **Step 1: Write failing C tests for UTF-8 deduplication, mandatory characters, deterministic sorting, 1px shelf packing, missing-glyph fallback, and 128 KiB overflow.**

```c
FontPreloadRequest request;
fontPreloadRequestInit(&request);
assert(fontPreloadRequestAddText(&request, "猫A猫"));
assert(fontPreloadRequestCount(&request) == 2u + FONT_PRELOAD_MANDATORY_COUNT);
assert(fontCacheLayout(&cache, fixtures, fixture_count, 1024u, 128u));
assert(fontCacheFind(&cache, 0x732Bu) != NULL);
```

- [ ] **Step 2: Build `test_font_cache.exe` and verify it fails on missing declarations/implementation.**
- [ ] **Step 3: Implement fixed-capacity request storage and cache metrics without heap allocation; make layout atomic by staging into a temporary cache.**
- [ ] **Step 4: Redirect `fontGlyphFind()` and `fontTextWidth()` to the active cache while preserving invalid UTF-8 replacement behavior.**
- [ ] **Step 5: Run `test_font_cache.exe` and the existing `test_font_layout.exe`; require both to pass.**
- [ ] **Step 6: Commit Task 2 files with `git commit -m "feat: add runtime glyph cache core"`.**

### Task 3: NitroFS catalog reader and atomic texture preload

**Files:**
- Create: `include/font_catalog.h`
- Create: `source/graphics/font_catalog.c`
- Create: `tests/host/test_font_catalog.c`
- Modify: `source/graphics/graphics_service.c`
- Modify: `include/graphics_service.h`
- Modify: `tests/host/Makefile`

**Interfaces:**
- Produces: `fontCatalogOpen`, `fontCatalogLookup`, `fontCatalogClose`, `graphicsFontPreload`, and `graphicsFontContains`.
- Consumes: Task 1 binary layout and Task 2 request/cache APIs.

- [ ] **Step 1: Write failing host tests using temporary catalog files for valid lookup, invalid magic/version, truncated directory, out-of-range offsets, missing codepoint, and 4-bit-to-A5I3 expansion.**
- [ ] **Step 2: Build the catalog test and verify the first expected failure is the absent reader API.**
- [ ] **Step 3: Implement bounded little-endian parsing and one-bucket-at-a-time lookup; validate every offset before seeking or reading.**
- [ ] **Step 4: Replace startup whole-atlas loading with bootstrap initialization plus atomic staging/upload of the 1024×128 main cache. Keep the old active texture on preload failure.**
- [ ] **Step 5: Prove with a test seam around reads that cache lookup never performs I/O and that preload performs all reads before activation.**
- [ ] **Step 6: Run new tests plus the complete host suite, then commit with `git commit -m "feat: preload glyphs from NitroFS catalog"`.**

### Task 4: Alley Loading and scene manifests

**Files:**
- Create: `include/loading_scene.h`
- Create: `source/ui/loading_scene.c`
- Create: `include/scene_font_manifest.h`
- Create: `source/ui/scene_font_manifest.c`
- Create: `tests/host/test_loading_scene.c`
- Create: `tests/host/test_scene_font_manifest.c`
- Modify: `include/game_terms.h`
- Modify: `source/localization/strings_zh_cn.c`
- Modify: `source/localization/strings_en.c`
- Modify: `source/main.c`
- Modify: `source/ui/prebattle_scene.c`
- Modify: `source/ui/prebattle_scene_view.c`
- Modify: `tests/host/Makefile`

**Interfaces:**
- Produces: `loadingSceneBegin`, `loadingSceneReport`, `loadingSceneFinish`, and `sceneFontManifestBuild(SceneId, Language, const SceneFontContext *, FontPreloadRequest *)`.
- Consumes: `graphicsFontPreload` and existing graphics primitives.

- [ ] **Step 1: Write failing tests that require both-screen draw calls, Chinese/English Loading strings, monotonic segmented progress, and at least 12 calls to the injected VBlank waiter.**
- [ ] **Step 2: Write failing manifest tests for title, selectors, preview, battle, reward and Debug; assert battle includes digits, punctuation, every action/status and both cat names.**
- [ ] **Step 3: Run both test binaries and verify failures are caused by absent Loading/manifest APIs.**
- [ ] **Step 4: Implement the dark alley silhouette with programmatic rectangles/polygons, a right-facing cat silhouette, bootstrap text and segmented progress.**
- [ ] **Step 5: Add centralized transition helpers in `main.c`; route language change and every listed scene boundary through Loading plus manifest preload.**
- [ ] **Step 6: Ensure L/R buff pages preload their page before drawing and battle contains no preload call inside its frame loop.**
- [ ] **Step 7: Run Loading, manifest, scene draw, battle and full host suites; commit with `git commit -m "feat: add alley loading font transitions"`.**

### Task 5: Asset build, ROM verification and documentation

**Files:**
- Modify: `tests/host/test_font_runtime_assets.py`
- Modify: `tests/host/test_font_assets.py`
- Modify: `README.md`
- Modify: `docs/superpowers/specs/2026-08-23-jimidou-design.md`

**Interfaces:**
- Consumes all Tasks 1–4 outputs.
- Produces a verified `PussiFight.nds` and documented validation record.

- [ ] **Step 1: Change asset tests to require 24px catalog/bootstrapping outputs and to reject the obsolete 22px subset-atlas path.**
- [ ] **Step 2: Run asset tests and verify failure against any remaining old generated assets or Make dependencies.**
- [ ] **Step 3: Remove obsolete generated subset/atlas dependencies from the build while preserving source font and OFL files; regenerate deterministic catalog assets.**
- [ ] **Step 4: Run all Python asset tests and `make -C tests/host`; require a clean pass.**
- [ ] **Step 5: Build through `C:\msys64\opt\wonderful\wonderful\_shell.cmd`, verify `PussiFight.nds`, and record size plus SHA256.**
- [ ] **Step 6: Inspect `git status` to prove the three protected untracked files remain untouched; commit with `git commit -m "build: ship cached full glyph library"`.**
