# Glyph Preload Final Corrections Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Prevent a failed font upload from ever displaying 100% progress and reuse the strictly validated 9.93 MiB glyph catalog across page transitions.

**Architecture:** Staging progress treats texture upload as the final work unit, so only a successful upload may report completion. The immutable NitroFS catalog remains open after its first full header/CRC validation; an explicit reset API closes it for tests or a deliberate filesystem reset without affecting the active font cache.

**Tech Stack:** C11, BlocksDS/libnds, NitroFS, GL2D, MSVC host tests, Wonderful ARM toolchain.

**Spec:** `docs/superpowers/specs/2026-08-30-full-glyph-cache-loading-design.md`

## Global Constraints

- Work directly on `main`; the user explicitly approved direct-main development.
- Preserve untracked user files `tests/host/test_convert_imagegen_cat_sheet.py`, `tools/build_cat_action_sheet.py`, and `tools/convert_imagegen_cat_sheet.py`.
- Keep the main runtime font texture exactly 1024×128 A5I3 (128 KiB).
- Keep the independently resident CPU bootstrap Loading renderer and bilingual error screens.
- The battle loop must never read glyph files from NitroFS.
- A failed preload must retain the previous active cache and must never display 100% progress.
- Do not alter battle rules, AI behavior, save data, cats, backgrounds, or audio.

---

### Task 1: Upload-gated completion and resident catalog

**Files:**
- Modify: `include/graphics_service.h`
- Modify: `source/graphics/graphics_service.c`
- Modify: `tests/host/test_font_catalog.c`
- Modify: `tests/host/test_loading_scene.c`

**Interfaces:**
- Consumes: `graphicsFontPreload(const FontPreloadRequest *, FontLoadProgressCallback, void *)`, `FontCatalog.is_open`, `loadingSceneReport`, and `loadingSceneFail`.
- Produces: `void graphicsFontCatalogReset(void)`; it closes the cached catalog handles and directory only, leaving the active texture/cache untouched.
- Progress contract: for `N` requested glyphs, staging callbacks report `(1..N, N+1)`; only after `uploadStagedFont()` succeeds may the callback report `(N+1, N+1)`.

- [ ] **Step 1: Add failing progress tests**

```c
assert(graphicsFontPreload(&request, progress, &trace) ==
       GRAPHICS_FONT_PRELOAD_UPLOAD_ERROR);
assert(trace.maximum_loaded < trace.total);
assert(trace.saw_complete == false);
```

The Loading test must pass the resulting failure to `loadingSceneFail()` and assert that no frame before or after the error contains all 12 progress segments.

- [ ] **Step 2: Run the focused catalog and Loading tests and verify RED because staging currently reports `(N, N)` before the injected upload failure.**

- [ ] **Step 3: Reserve upload as the final work unit**

Change per-glyph callbacks to `(index + 1U, request->count + 1U)`. After and only after a successful `uploadStagedFont()`, call the callback once with `(request->count + 1U, request->count + 1U)`. Do not emit that callback on catalog, capacity, staging, or upload failure.

- [ ] **Step 4: Add failing resident-catalog tests**

```c
assert(graphicsFontPreload(&request, progress, NULL) ==
       GRAPHICS_FONT_PRELOAD_OK);
unsigned int first_reads = catalog_read_count;
assert(graphicsFontPreload(&request, progress, NULL) ==
       GRAPHICS_FONT_PRELOAD_OK);
assert(catalog_read_count - first_reads < first_reads / 4U);
unsigned int second_reads = catalog_read_count;
graphicsFontCatalogReset();
assert(graphicsFontPreload(&request, progress, NULL) ==
       GRAPHICS_FONT_PRELOAD_OK);
assert(catalog_read_count - second_reads >= first_reads);
```

Also assert that `graphicsFontCatalogReset()` does not clear `graphicsFontContains()` or increment the active cache miss counter.

- [ ] **Step 5: Run the focused catalog test and verify RED because `graphicsFontPreload()` currently closes the catalog after every call and the reset API is absent.**

- [ ] **Step 6: Keep the immutable catalog resident after successful validation**

Retain `font_catalog` on success, capacity failure, and upload failure. Close it after a catalog lookup/read failure, during `graphicsFontCatalogReset()`, and if opening/validation fails. The explicit reset must make the next preload reopen and repeat strict header/CRC validation while preserving the active font texture and metrics.

- [ ] **Step 7: Run focused tests, then `make -C tests/host host-test`; require clean exit 0.**

- [ ] **Step 8: Build `PussiFight.nds` through `C:\msys64\opt\wonderful\wonderful_shell.cmd`, record byte size and SHA256, inspect protected untracked files, and run `git diff --check`.**

- [ ] **Step 9: Commit with `git commit -m "fix: finalize glyph preload transitions"`.**
