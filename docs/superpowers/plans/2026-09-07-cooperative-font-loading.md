# Cooperative Font Loading Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Keep music continuous during font loading, show real lower-screen startup progress, and remove Loading from pre-battle preview switching and repeated reward choices.

**Architecture:** Report truthful `2N + 1` font work units and service audio at every unit while throttling only visual updates. Merge all pre-battle text into one cache and enter the reward scene once per reward sequence.

**Tech Stack:** C11, BlocksDS/libnds, GL2D, Maxmod, MSVC host tests, Python contract tests, GNU Make/Wonderful Toolchain.

**Spec:** `docs/superpowers/specs/2026-09-05-cooperative-font-loading-design.md`

## Global Constraints

- Work directly on `main`; do not create or switch worktrees.
- Preserve pre-existing UI-animation and cat-sheet changes. Merge carefully in `include/graphics_service.h`, `source/graphics/graphics_service.c`, and `tests/host/test_font_catalog.c`.
- Keep the 1024-codepoint and 128 KiB font limits; activate a staged cache only after upload succeeds.
- Service audio at every progress checkpoint, independent of 5% visual throttling.
- Show progress only on the lower screen; never reload the upper Loading background.
- Pre-battle preview switching and repeated rewards must not invoke Loading.
- Use `apply_patch` and stage only files belonging to the current task.

---

### Task 1: Report Truthful Font Work Units

**Files:**
- Modify: `source/graphics/graphics_service.c`
- Modify: `tests/host/test_font_catalog.c`

**Interfaces:**
- Consumes: `FontLoadProgressCallback(unsigned int loaded, unsigned int total, void *context)`.
- Produces: `graphicsFontPreload()` reports `2 * request->count + 1`: record lookups, pixel reads, then successful upload.

- [ ] **Step 1: Write the failing ordered-progress test**

Extend `ProgressTrace` and assert the exact sequence for two codepoints:

```c
typedef struct ProgressTrace {
    unsigned int loaded[5], totals[5], count;
} ProgressTrace;

static void traceProgress(unsigned int loaded, unsigned int total,
                          void *context)
{
    ProgressTrace *trace = context;
    assert(trace->count < 5U);
    trace->loaded[trace->count] = loaded;
    trace->totals[trace->count++] = total;
}

assert(trace.count == 5U);
for (index = 0U; index < 5U; ++index) {
    assert(trace.loaded[index] == index + 1U);
    assert(trace.totals[index] == 5U);
}
```

For lookup/read failure, assert reporting stops after the last successful unit. For upload failure, assert maximum `2N`, no completion, and unchanged active font.

- [ ] **Step 2: Run RED**

```powershell
make -C tests/host test_font_catalog.exe
& tests/host/test_font_catalog.exe
```

Expected: failure because current reporting uses only `N + 1` units.

- [ ] **Step 3: Implement `2N + 1` reporting**

```c
unsigned int total = request->count * 2U + 1U;
/* after each successful lookup */
if (callback != NULL) callback(index + 1U, total, context);
/* after pixel index */
callback(request->count + index + 1U, total, context);
/* only after successful upload */
callback(total, total, context);
```

Never report a unit before it succeeds. Keep failure cleanup and texture transaction behavior intact.

- [ ] **Step 4: Run GREEN**

```powershell
make -C tests/host test_font_catalog.exe test_font_cache.exe test_font_layout.exe
& tests/host/test_font_catalog.exe
& tests/host/test_font_cache.exe
& tests/host/test_font_layout.exe
```

Expected: all exit 0.

- [ ] **Step 5: Commit Task 1**

```powershell
git add -- source/graphics/graphics_service.c tests/host/test_font_catalog.c
git commit -m "feat: report complete font loading progress"
```

---

### Task 2: Service Audio and Draw Lower-Screen Progress

**Files:**
- Modify: `include/loading_scene.h`
- Modify: `source/ui/loading_scene.c`
- Modify: `source/main.c`
- Modify: `tests/host/test_loading_scene.c`
- Modify if required: `tests/host/test_font_assets.py`
- Regenerate only if proven necessary: `include/generated/jimidou_bootstrap_font.h`, `nitrofs/fonts/jimidou_bootstrap_font.a5i3.bin`

**Interfaces:**
- Consumes: Task 1 progress reports.
- Produces: `typedef void (*LoadingSceneService)(void *context);`
- Produces: `loadingSceneBegin(Language, const char *, LoadingSceneVBlankWaiter, LoadingSceneService, void *)`.

- [ ] **Step 1: Write failing service and progress tests**

Capture lower rectangles, percentage text, waits, and service calls. Report `0/0`, `1/41`, `2/41`, `3/41`, backward `2/41`, `21/41`, `41/41`, and overrun `45/41`:

```c
static void serviceLoading(void *context)
{
    (void)context;
    ++service_calls;
}

assert(service_calls == 8U);
assert(last_visible_percent == 100U);
assert(percent_never_decreased && progress_fill_never_decreased);
assert(top_dim_calls == 1U && sub_dim_calls == 1U);
assert(background_load_calls == 1U && background_draw_calls == 1U);
```

Assert VBlank increases only for new 5% buckets and 100%. Assert initial 0%, screen bounds, and failure text below retained progress.

- [ ] **Step 2: Run RED**

```powershell
make -C tests/host test_loading_scene.exe
& tests/host/test_loading_scene.exe
```

Expected: missing service API or behavior assertions fail.

- [ ] **Step 3: Add separate service and visual state**

```c
typedef void (*LoadingSceneService)(void *context);
void loadingSceneBegin(Language language, const char *item,
    LoadingSceneVBlankWaiter waiter, LoadingSceneService service,
    void *context);
```

Call `service(context)` before throttling. Clamp monotonically with overflow-safe arithmetic:

```c
percent = total == 0U ? 0U : loaded >= total ? 100U :
    (unsigned int)(((uint64_t)loaded * 100U) / total);
if (percent < highest_percent) percent = highest_percent;
bucket = percent == 100U ? 100U : (percent / 5U) * 5U;
```

- [ ] **Step 4: Draw the fixed progress region**

Use bootstrap text for heading and centered integer percentage. Draw a 176×8 white-border, dark-track, orange-fill bar near `x=40/y=118`; place heading near `y=70`, percentage `y=96`, and error `y=142`. Clear only this fixed region, never re-dim, skip zero-width fills, and retain progress on failure.

- [ ] **Step 5: Split waiting from audio service**

In `main.c`, make the VBlank callback wait only, then pass:

```c
static void serviceLoading(void *context)
{
    (void)context;
    if (transition_audio_available) audioUpdate();
}
```

Every progress report invokes it. Minimum Loading frames also service audio once per frame.

- [ ] **Step 6: Verify bootstrap coverage**

Assert bootstrap coverage for digits, `%`, both Loading headings, and both localized failures. Regenerate bootstrap files with pinned requirements only if this test fails.

- [ ] **Step 7: Run GREEN**

```powershell
make -C tests/host test_loading_scene.exe test_font_catalog.exe
& tests/host/test_loading_scene.exe
& tests/host/test_font_catalog.exe
python tests/host/test_font_assets.py
```

Expected: all exit 0; no complete glyph-catalog assets change.

- [ ] **Step 8: Commit Task 2**

```powershell
git add -- include/loading_scene.h source/ui/loading_scene.c source/main.c tests/host/test_loading_scene.c tests/host/test_font_assets.py
git add -- include/generated/jimidou_bootstrap_font.h nitrofs/fonts/jimidou_bootstrap_font.a5i3.bin  # only if regenerated
git commit -m "feat: keep audio alive during loading"
```

---

### Task 3: Merge All Pre-Battle Font Text

**Files:**
- Modify: `include/scene_font_manifest.h`
- Modify: `source/ui/scene_font_manifest.c`
- Modify: `include/prebattle_scene.h`
- Modify: `source/ui/prebattle_scene.c`
- Modify: `source/main.c`
- Modify: `tests/host/test_scene_font_manifest.c`
- Modify: `tests/host/test_prebattle_scene.c`
- Modify: `tests/host/test_rom_build_contracts.py`

**Interfaces:**
- Produces: one `SCENE_PREBATTLE` manifest containing overview, player-buff, and enemy-growth strings.
- Removes: `PrebattleScenePagePreloader`, `prebattleSceneSetPagePreloader()`, and `prebattleScenePreloadView()`.

- [ ] **Step 1: Write the failing union test**

Replace the three page builds with one request and check both languages:

```c
request = build(SCENE_PREBATTLE, LANG_ZH_CN, &context);
assertContainsText(&request, textGet(TEXT_PREBATTLE_TITLE));
assertContainsText(&request, textGet(TEXT_CAT_ORANGE));
assertContainsText(&request, textGet(TEXT_CAT_TABBY));
assertContainsText(&request, textGet(TEXT_BUFF_STRONG));
assertContainsText(&request, textGet(TEXT_BUFF_RAGE_CAPACITY));
assertContainsText(&request, textGet(TEXT_STAT_BASE));
assertContainsText(&request, textGet(TEXT_STAT_FINAL));
```

Keep the every-scene Loading-failure coverage loop valid after the enum change.

- [ ] **Step 2: Write the failing no-preloader test**

Remove test preloader wiring from `test_prebattle_scene.c`. Verify L/R and touch still select each `PrebattleViewMode`, while no preload API remains exposed or invoked.

- [ ] **Step 3: Run RED**

```powershell
make -C tests/host test_scene_font_manifest.exe test_prebattle_scene.exe
```

Expected: compile failure because `SCENE_PREBATTLE` is absent and the old preloader still exists.

- [ ] **Step 4: Build the combined manifest**

Replace the three pre-battle scene IDs with `SCENE_PREBATTLE`. Its case explicitly adds the union:

```c
case SCENE_PREBATTLE:
    return addPrebattleNavigation(request) &&
        addTextId(request, TEXT_PREBATTLE_CRISIS) &&
        addTextId(request, TEXT_CAT_NAME(player)) &&
        addTextId(request, TEXT_CAT_NAME(enemy)) &&
        addFighterStats(request) &&
        addTextRange(request, TEXT_BUFF_STRONG, TEXT_BUFF_RAGE_CAPACITY) &&
        addTextId(request, TEXT_BUFF_LEVEL) &&
        addTextId(request, TEXT_STAT_BASE) &&
        addTextId(request, TEXT_STAT_FINAL) &&
        addTextId(request, TEXT_NO_SPECIALIZATION);
```

Use it once before `prebattleSceneRun()` in ordinary and debug flows.

- [ ] **Step 5: Remove runtime page loading**

Delete the preloader typedef, setter, wrapper, callback, and setup call. A mode change inside `prebattleSceneRun()` only sets `dirty = true` and updates `previous_mode`.

- [ ] **Step 6: Add a real-font capacity contract**

For both languages and every player/enemy cat pair, construct `SCENE_PREBATTLE`, resolve actual FZG metrics, and apply runtime atlas layout rules. Fail on missing glyph or failed packing, and assert:

```python
assert glyph_count <= 1024
assert image_bytes <= 128 * 1024
```

Do not substitute a unique-character-count-only check.

- [ ] **Step 7: Run GREEN**

```powershell
make -C tests/host test_scene_font_manifest.exe test_prebattle_scene.exe test_prebattle_scene_draw.exe
& tests/host/test_scene_font_manifest.exe
& tests/host/test_prebattle_scene.exe
& tests/host/test_prebattle_scene_draw.exe
python tests/host/test_rom_build_contracts.py
```

Expected: all exit 0 and both-language/all-cat capacity passes.

- [ ] **Step 8: Commit Task 3**

```powershell
git add -- include/scene_font_manifest.h source/ui/scene_font_manifest.c include/prebattle_scene.h source/ui/prebattle_scene.c source/main.c tests/host/test_scene_font_manifest.c tests/host/test_prebattle_scene.c tests/host/test_rom_build_contracts.py
git commit -m "feat: preload all prebattle text together"
```

---

### Task 4: Reuse One Reward Scene

**Files:**
- Modify: `source/main.c`
- Modify: `tests/host/test_selection_flow_contract.py`

**Interfaces:**
- Consumes: existing `SCENE_REWARD`, which already includes all buff and save captions.
- Produces: one reward transition before the choice loop when `reward_count > 0`.

- [ ] **Step 1: Write a failing flow contract**

Add a brace-aware function extractor and assert:

```python
reward_body = extract_function(source, "runRewardChoices")
assert reward_body.count("transitionToScene(SCENE_REWARD") == 1
transition_at = reward_body.index("transitionToScene(SCENE_REWARD")
loop_at = reward_body.index("while (reward.remaining > 0u)")
assert transition_at < loop_at
assert "buffRewardGenerate" in reward_body[loop_at:]
assert "storeProgress" in reward_body[loop_at:]
```

- [ ] **Step 2: Run RED**

```powershell
python tests/host/test_selection_flow_contract.py
```

Expected: failure because transition is currently inside the loop.

- [ ] **Step 3: Move transition before the loop**

```c
buffRewardInit(&reward, reward_count, battleRngNext(reward_rng));
if (reward.remaining == 0U) return true;
font_context = makeSceneFontContext(player_cat, CAT_ORANGE,
                                    *save_warning, false);
if (!transitionToScene(SCENE_REWARD, "Rewards", &font_context)) return false;
while (reward.remaining > 0U) {
    /* generate, choose, apply, draw saving, store */
}
```

Keep generation, selection, application, saving indicator, VBlank, and storage inside the loop.

- [ ] **Step 4: Run GREEN**

```powershell
make -C tests/host test_buff_reward.exe test_buff_select_scene.exe test_buff_select_scene_draw.exe
& tests/host/test_buff_reward.exe
& tests/host/test_buff_select_scene.exe
& tests/host/test_buff_select_scene_draw.exe
python tests/host/test_selection_flow_contract.py
```

Expected: all exit 0.

- [ ] **Step 5: Commit Task 4**

```powershell
git add -- source/main.c tests/host/test_selection_flow_contract.py
git commit -m "fix: keep repeated rewards on one scene"
```

---

### Task 5: Integrate, Review, and Build

**Files:**
- Verify: every file touched by Tasks 1–4
- Preserve: every unrelated dirty/untracked UI-animation or cat-sheet file

**Interfaces:**
- Consumes: Tasks 1–4.
- Produces: verified `PussiFight.nds` plus size and SHA-256 evidence.

- [ ] **Step 1: Audit scope and spec coverage**

```powershell
git log --oneline 4006fd4..HEAD
git diff --check 4006fd4..HEAD
git diff --stat 4006fd4..HEAD
git status --short
```

Map every spec requirement to code/test and confirm unrelated files remain outside feature commits.

- [ ] **Step 2: Run the complete host suite with pinned dependencies**

Install `tools/requirements-assets.txt` into a verified project-local temporary directory, set `PYTHONPATH` to it, then run:

```powershell
make -C tests/host host-test
```

Expected: all C tests, Python contracts, host-tool discovery, and audio-format checks exit 0. Remove only the verified temporary directory afterward.

- [ ] **Step 3: Force-build the ROM**

With the same pinned `PYTHONPATH`:

```powershell
& 'C:\msys64\opt\wonderful\wonderful_shell.cmd' -defterm -no-start -here -c 'make -B PYTHON=/c/Users/lhf19/AppData/Local/Programs/Python/Python312/python.exe PussiFight.nds'
```

Expected: compilation, `LD`, and `NDSTOOL PussiFight.nds` exit 0.

- [ ] **Step 4: Request independent review**

Review progress truthfulness, audio cadence, incremental lower drawing, font transaction behavior, pre-battle capacity, absence of preview Loading, reward transition count, and protection of unrelated work. Fix confirmed findings only after a failing regression test.

- [ ] **Step 5: Reverify after findings**

If production changed, rerun the complete host suite and force-build. Otherwise rerun the focused tests named by the reviewer.

- [ ] **Step 6: Record artifact evidence**

```powershell
$rom = Get-Item -LiteralPath 'PussiFight.nds'
$hash = Get-FileHash -Algorithm SHA256 -LiteralPath 'PussiFight.nds'
git diff --check
git status --short
```

Report absolute ROM path, size, SHA-256, commits, test result, and remaining emulator/hardware audio-visual risk.
