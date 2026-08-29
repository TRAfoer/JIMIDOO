# Unified Progression Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Replace the temporary fixed-crisis loop with one saved global status, five independent cat buff sets, selectable legal crises, post-win rewards, defeat rank loss, prebattle details, and temporary Debug overrides.

**Architecture:** Keep progression rules, reward generation, save encoding, and scene input as host-testable C modules. `main.c` owns the formal-mode state machine and is the only layer that applies battle results or requests persistence; scenes receive explicit context and return events. Save files use a versioned little-endian wire format with CRC, while the platform wrapper provides temp/main/backup replacement and graceful failure.

**Tech Stack:** C11, BlocksDS/libnds, NitroFS/DLDI stdio, existing `BattleRng`, MSVC host tests, Python contract tests, Wonderful Toolchain ROM build.

**Spec:** `docs/superpowers/specs/2026-08-23-jimidou-design.md`

## Global Constraints

- Work directly on `main`; the user explicitly chose main instead of another worktree.
- Preserve the three user-owned untracked files: `tests/host/test_convert_imagegen_cat_sheet.py`, `tools/build_cat_action_sheet.py`, and `tools/convert_imagegen_cat_sheet.py`.
- Global status and crisis use the inclusive range 0–255 and 1–255 respectively.
- All five cats share one global status; each cat owns eight independent `uint32_t` buff layers.
- Defeat changes status to `max(status - 5, 0)` and never removes a buff.
- Debug battles never mutate or save formal progression.
- Buff RNG is a separately seeded `BattleRng`; it must not consume selection, battle-rule, or AI RNG values.
- No dynamic allocation in battle, selector, progression, reward, or scene state.
- Uncapped stat arithmetic saturates at `INT_MAX`; layer increments saturate at `UINT32_MAX`.
- Capped effects are action CD 30 frames minimum, dodge 80% maximum, and warning 100% maximum.
- Specialized five-level enemies and the spectator arena are outside this implementation; prebattle enemy modifiers remain an empty extensible list.

---

### Task 1: Pure Progression Rules and Buff Application

**Files:**
- Create: `include/progression.h`
- Create: `source/progression/progression.c`
- Create: `tests/host/test_progression.c`
- Modify: `tests/host/Makefile`

**Interfaces:**
- Consumes: `CatId`, `FighterSpec`, `fighterSpecForCat()`, and `BattleRng`.
- Produces: `ProgressionState`, `BuffId`, `progressionInit`, `progressionChallengeMin`, `progressionChallengeMax`, `progressionRewardCount`, `progressionRecordVictory`, `progressionRecordDefeat`, `progressionBuffEligible`, `progressionApplyBuff`, and `progressionPlayerSpec`.

- [ ] **Step 1: Write the failing rule and stat tests**

```c
ProgressionState state;
progressionInit(&state);
assert(state.status == 0u);
assert(progressionChallengeMin(0u) == 1u);
assert(progressionChallengeMax(0u) == 5u);
assert(progressionChallengeMin(12u) == 13u);
assert(progressionChallengeMax(12u) == 15u);
assert(progressionChallengeMin(255u) == 255u);
assert(progressionChallengeMax(255u) == 255u);
assert(progressionRewardCount(12u, 15u) == 4u);
state.status = 12u;
progressionRecordVictory(&state, 15u);
assert(state.status == 15u);
progressionRecordDefeat(&state);
assert(state.status == 10u);
```

Also set one cat's layers for all eight buffs and assert exact `FighterSpec` changes, that another cat is unchanged, capped fields stop at 30/80/100, `UINT32_MAX` layers do not overflow, and defeat preserves every layer.

- [ ] **Step 2: Run the focused test and verify RED**

Run: `make -C tests/host test_progression.exe`

Expected: compilation fails because `progression.h` and its functions do not exist.

- [ ] **Step 3: Add the production types and functions**

```c
typedef enum BuffId {
    BUFF_STRONG, BUFF_FIERCE, BUFF_AGILE, BUFF_LOUD_VOICE,
    BUFF_GUM_EXPERT, BUFF_DODGE, BUFF_DANGER_SENSE,
    BUFF_RAGE_CAPACITY, BUFF_COUNT
} BuffId;

typedef struct ProgressionState {
    uint8_t status;
    uint32_t layers[CAT_COUNT][BUFF_COUNT];
} ProgressionState;

uint8_t progressionChallengeMin(uint8_t status);
uint8_t progressionChallengeMax(uint8_t status);
uint16_t progressionRewardCount(uint8_t status_before, uint8_t crisis);
bool progressionApplyBuff(ProgressionState *state, CatId cat, BuffId buff);
FighterSpec progressionPlayerSpec(const ProgressionState *state, CatId cat);
```

Use saturating helpers for `base + layers * increment`. `progressionApplyBuff` returns false for invalid/capped selections and true after one saturating layer increment.

- [ ] **Step 4: Run the focused test and verify GREEN**

Run: `make -C tests/host test_progression.exe; tests/host/test_progression.exe`

Expected: executable builds with `/W4 /WX` and exits 0.

- [ ] **Step 5: Commit the rule model**

```bash
git add include/progression.h source/progression/progression.c tests/host/test_progression.c tests/host/Makefile
git commit -m "feat: add unified progression rules"
```

### Task 2: Isolated Weighted Buff Rewards

**Files:**
- Create: `include/buff_reward.h`
- Create: `source/progression/buff_reward.c`
- Create: `tests/host/test_buff_reward.c`
- Modify: `tests/host/Makefile`

**Interfaces:**
- Consumes: `ProgressionState`, `BuffId`, `progressionBuffEligible`, and an independently seeded `BattleRng`.
- Produces: `BuffRewardState`, `buffRewardWeight`, `buffRewardInit`, `buffRewardGenerate`, `buffRewardChoice`, and `buffRewardAdvance`.

- [ ] **Step 1: Write deterministic candidate tests**

```c
BuffRewardState reward;
ProgressionState progression;
progressionInit(&progression);
buffRewardInit(&reward, 256u, UINT32_C(0xB00F1234));
assert(buffRewardGenerate(&reward, &progression, CAT_ORANGE));
assert(reward.choice[0] != reward.choice[1]);
assert(reward.choice[0] != reward.choice[2]);
assert(reward.choice[1] != reward.choice[2]);
assert(reward.remaining == 256u);
```

Add fixed-seed reproducibility, capped-option exclusion, exact weight assertions (`layer 0 = 65536`, `layer 1 = 32768`, `UINT32_MAX = 1`), decrement-after-valid-choice, no decrement after invalid choice, and a control assertion that advancing reward RNG does not change a separately seeded battle RNG's next value.

- [ ] **Step 2: Run the focused test and verify RED**

Run: `make -C tests/host test_buff_reward.exe`

Expected: compilation fails because `buff_reward.h` is absent.

- [ ] **Step 3: Implement fixed-memory weighted draws**

```c
typedef struct BuffRewardState {
    uint16_t remaining;
    BuffId choice[3];
    BattleRng rng;
    bool choices_valid;
} BuffRewardState;
```

For each eligible buff compute weight `UINT64_C(65536) / ((uint64_t)layers + 1)`, clamped to at least 1. Draw one item from the accumulated `uint64_t` weight, remove it from the local eight-entry pool, and repeat until three distinct choices exist. `buffRewardAdvance` applies the selected buff, decrements `remaining`, invalidates the old triple, and does not save by itself.

- [ ] **Step 4: Run the focused tests and verify GREEN**

Run: `make -C tests/host test_buff_reward.exe; tests/host/test_buff_reward.exe`

Expected: all assertions pass.

- [ ] **Step 5: Commit reward generation**

```bash
git add include/buff_reward.h source/progression/buff_reward.c tests/host/test_buff_reward.c tests/host/Makefile
git commit -m "feat: add weighted buff rewards"
```

### Task 3: Versioned Save Codec and Recoverable File Service

**Files:**
- Create: `include/save_service.h`
- Create: `source/save/save_codec.c`
- Create: `source/save/save_service.c`
- Create: `tests/host/test_save_codec.c`
- Create: `tests/host/test_save_service.c`
- Modify: `tests/host/Makefile`

**Interfaces:**
- Consumes: `ProgressionState` and global `Language`/audio preference bytes.
- Produces: `GameSaveData`, `SaveStorage`, `saveDataInit`, `saveEncode`, `saveDecode`, `saveStorageProbe`, `saveLoad`, and `saveStore`.

- [ ] **Step 1: Write codec and recovery tests**

```c
GameSaveData input, output;
uint8_t bytes[SAVE_WIRE_SIZE];
saveDataInit(&input);
input.progression.status = 255u;
input.progression.layers[CAT_BANANA][BUFF_FIERCE] = UINT32_MAX;
input.language = LANG_EN;
assert(saveEncode(&input, bytes, sizeof bytes));
assert(saveDecode(bytes, sizeof bytes, &output) == SAVE_DECODE_OK);
assert(output.progression.status == 255u);
assert(output.progression.layers[CAT_BANANA][BUFF_FIERCE] == UINT32_MAX);
```

Corrupt one payload byte and expect `SAVE_DECODE_BAD_CRC`; change magic/version and expect the corresponding error. In the file-service test, redirect paths and stdio operations to a temporary fixture: valid main wins, invalid main loads valid backup, both invalid return defaults plus `SAVE_LOAD_DEFAULTED`, an available `sd:/` is preferred in DSi mode while `fat:/` remains the DS fallback, no writable device disables saving without stopping play, and a failed replacement returns false without destroying the previous valid backup.

- [ ] **Step 2: Run both focused tests and verify RED**

Run: `make -C tests/host test_save_codec.exe test_save_service.exe`

Expected: compilation fails because `save_service.h` is absent.

- [ ] **Step 3: Implement a fixed little-endian wire format**

```text
offset  size  field
0       4     magic "JMD2"
4       2     version = 1
6       1     global status
7       1     language
8       1     audio enabled
9       3     reserved zero
12      160   5 cats * 8 buffs * uint32 little-endian
172     4     CRC32 of bytes 0..171
```

Implement CRC32 with polynomial `0xEDB88320`. Reject unknown versions rather than guessing a layout; because the repository has never shipped a growth save, version 1 is the migration baseline and invalid/unknown older bytes safely default.

- [ ] **Step 4: Implement temp/main/backup replacement**

Call `fatInitDefault()` once, then probe explicit roots in platform order: `sd:/` first when `isDSiMode()` is true, followed by `fat:/`; select the first writable root using a small create/remove probe. Build fixed-size paths ending in `PussiFight.sav`, `PussiFight.tmp`, and `PussiFight.bak` without heap allocation. Write and close the temp file, remove the old backup, rename main to backup when present, then rename temp to main. If final rename fails, restore the backup when possible and report false. `saveLoad` validates main first, then backup, otherwise initializes defaults and returns `SAVE_LOAD_DEFAULTED`; unavailable storage also returns defaults plus an unavailable status.

- [ ] **Step 5: Run focused tests and verify GREEN**

Run: `make -C tests/host test_save_codec.exe test_save_service.exe; tests/host/test_save_codec.exe; tests/host/test_save_service.exe`

Expected: both executables exit 0.

- [ ] **Step 6: Commit persistence**

```bash
git add include/save_service.h source/save/save_codec.c source/save/save_service.c tests/host/test_save_codec.c tests/host/test_save_service.c tests/host/Makefile
git commit -m "feat: persist unified progression"
```

### Task 4: Crisis Selection and Enemy Lifecycle

**Files:**
- Create: `include/crisis_select_scene.h`
- Create: `source/ui/crisis_select_scene.c`
- Create: `source/ui/crisis_select_scene_view.c`
- Create: `tests/host/test_crisis_select_scene.c`
- Create: `tests/host/test_crisis_select_scene_draw.c`
- Modify: `include/cat_selection.h`
- Modify: `source/ui/cat_selection.c`
- Modify: `tests/host/test_cat_selection.c`
- Modify: `tests/host/Makefile`

**Interfaces:**
- Consumes: `progressionChallengeMin/Max`, current status, existing graphics/text services, and `CatSelectionSession`.
- Produces: `CrisisSelectState`, `crisisSelectSceneRun`, `catSelectionSetCrisis`, and a session-held `crisis`/`crisis_valid` state.

- [ ] **Step 1: Write lifecycle and input tests**

```c
catSelectionInit(&session, CAT_ORANGE, 123u);
catSelectionSetCrisis(&session, 3u);
first = catSelectionEnsureEnemy(&session);
assert(catSelectionEnsureEnemy(&session) == first);
catSelectionSetCrisis(&session, 4u);
assert(!session.enemy_valid);
catSelectionSetPlayer(&session, CAT_TABBY);
assert(!session.enemy_valid);
catSelectionFinishBattle(&session);
assert(!session.enemy_valid);
```

For status 12, assert the crisis state clamps and cycles only through 13, 14, 15; for status 255 it remains at 255. Test Left/Right, A/B, and touch equivalents.

- [ ] **Step 2: Run the focused tests and verify RED**

Run: `make -C tests/host test_cat_selection.exe test_crisis_select_scene.exe test_crisis_select_scene_draw.exe`

Expected: new fields, functions, and scene headers are missing.

- [ ] **Step 3: Implement numeric selector and drawing**

```c
typedef struct CrisisSelectState {
    uint8_t minimum;
    uint8_t maximum;
    uint8_t value;
} CrisisSelectState;
```

Initialize from status plus the previously selected legal value. Move without leaving the inclusive range. Draw global status, selected crisis, legal range, arrows, Back, and Confirm; keep all text and touch rectangles within 256×192.

- [ ] **Step 4: Extend session invalidation rules**

Add `uint8_t crisis` and `bool crisis_valid`. Changing player or crisis invalidates the enemy; reconfirming the same values preserves it. `catSelectionFinishBattle` invalidates only the enemy so the winning flow can retain selected player/crisis.

- [ ] **Step 5: Run focused tests and verify GREEN**

Run: `make -C tests/host test_cat_selection.exe test_crisis_select_scene.exe test_crisis_select_scene_draw.exe; tests/host/test_cat_selection.exe; tests/host/test_crisis_select_scene.exe; tests/host/test_crisis_select_scene_draw.exe`

Expected: all three executables exit 0.

- [ ] **Step 6: Commit crisis selection**

```bash
git add include/crisis_select_scene.h source/ui/crisis_select_scene.c source/ui/crisis_select_scene_view.c include/cat_selection.h source/ui/cat_selection.c tests/host/test_cat_selection.c tests/host/test_crisis_select_scene.c tests/host/test_crisis_select_scene_draw.c tests/host/Makefile
git commit -m "feat: add legal crisis selection"
```

### Task 5: Buff Choice Scene and Detailed Prebattle Preview

**Files:**
- Create: `include/buff_select_scene.h`
- Create: `source/ui/buff_select_scene.c`
- Create: `source/ui/buff_select_scene_view.c`
- Create: `tests/host/test_buff_select_scene.c`
- Modify: `include/prebattle_scene.h`
- Modify: `source/ui/prebattle_scene.c`
- Modify: `source/ui/prebattle_scene_view.c`
- Modify: `tests/host/test_prebattle_scene.c`
- Modify: `tests/host/test_prebattle_scene_draw.c`
- Modify: `include/game_terms.h`
- Modify: `source/localization/strings_zh_cn.c`
- Modify: `source/localization/strings_en.c`
- Modify: `tests/host/test_localization.c`
- Modify: `tests/host/Makefile`

**Interfaces:**
- Consumes: `BuffRewardState`, `ProgressionState`, selected cats/crisis, and final `FighterSpec` values.
- Produces: `BuffSelectResult`, `PrebattleViewMode`, `PrebattleContext`, and hold/touch detail switching.

- [ ] **Step 1: Write scene input and display-contract tests**

Assert buff choices move among exactly three candidates, A confirms the selected `BuffId`, and touch maps to the same selection. For prebattle, assert held L selects `PREBATTLE_VIEW_PLAYER_BUFFS`, held R selects `PREBATTLE_VIEW_ENEMY_GROWTH`, neither returns `PREBATTLE_VIEW_OVERVIEW`, A/B remain start/back, and the view receives already computed final specs.

- [ ] **Step 2: Run focused tests and verify RED**

Run: `make -C tests/host test_buff_select_scene.exe test_prebattle_scene.exe test_prebattle_scene_draw.exe`

Expected: the new scene and prebattle context types are missing.

- [ ] **Step 3: Add all visible terminology in both languages**

Add stable IDs for global status, select crisis, challenge range, reward count, buff level/effect, player buffs, enemy growth, base/growth/final stats, no specialization, save warning, and Back/Confirm. Add one entry for every new ID to both language arrays and extend the localization completeness test.

- [ ] **Step 4: Implement the buff scene**

Draw the remaining choice count and three localized buff cards. Left/Right and touch select; A returns the chosen `BuffId`; B is disabled because an awarded opportunity must be resolved. The scene does not mutate progression or write files.

- [ ] **Step 5: Refactor prebattle around explicit context**

```c
typedef struct PrebattleContext {
    const CatSelectionSession *selection;
    const ProgressionState *progression;
    FighterSpec player_spec;
    FighterSpec enemy_spec;
    uint8_t player_status;
    bool debug_mode;
} PrebattleContext;
```

Overview draws both final stat blocks. Player detail draws all eight layer counts and actual accumulated effects for the selected player cat. Enemy detail draws crisis HP/attack/CD growth plus an empty modifier list labelled “No specialization”/“暂无特化”. Poll `keysHeld()` and touch-held regions each frame; release returns to overview.

- [ ] **Step 6: Run focused tests and verify GREEN**

Run: `make -C tests/host test_buff_select_scene.exe test_prebattle_scene.exe test_prebattle_scene_draw.exe test_localization.exe; tests/host/test_buff_select_scene.exe; tests/host/test_prebattle_scene.exe; tests/host/test_prebattle_scene_draw.exe; tests/host/test_localization.exe`

Expected: all executables exit 0.

- [ ] **Step 7: Regenerate font assets and commit UI**

Run the project font target so all new Chinese and English glyphs enter `required_glyphs.txt`, the subset, atlas, metrics, and NitroFS font binaries.

```bash
git add include/buff_select_scene.h source/ui/buff_select_scene.c source/ui/buff_select_scene_view.c tests/host/test_buff_select_scene.c include/prebattle_scene.h source/ui/prebattle_scene.c source/ui/prebattle_scene_view.c tests/host/test_prebattle_scene.c tests/host/test_prebattle_scene_draw.c include/game_terms.h source/localization/strings_zh_cn.c source/localization/strings_en.c tests/host/test_localization.c tests/host/Makefile assets/fonts nitrofs/fonts include/generated/jimidou_font_metrics.h
git commit -m "feat: add progression reward and preview UI"
```

### Task 6: Four-Row Debug Configuration

**Files:**
- Modify: `include/debug_scene.h`
- Modify: `source/ui/debug_scene.c`
- Modify: `source/ui/debug_scene_view.c`
- Modify: `tests/host/test_debug_scene.c`
- Modify: `tests/host/test_debug_scene_draw.c`
- Modify: `tests/host/Makefile`

**Interfaces:**
- Consumes: formal `ProgressionState`, `progressionRewardCount`, and existing cat selectors.
- Produces: `debugSceneStateInit(DebugSceneState *, uint8_t formal_status)` and `DebugBattleSelection.player_status`.

- [ ] **Step 1: Extend tests for four rows and temporary status**

```c
debugSceneStateInit(&state, 37u);
assert(state.player_status == 37u);
assert(state.row == DEBUG_ROW_PLAYER_STATUS);
debugSceneApplyCommand(&state, DEBUG_COMMAND_PLUS_10);
assert(state.player_status == 47u);
debugSceneApplyCommand(&state, DEBUG_COMMAND_ROW_NEXT);
assert(state.row == DEBUG_ROW_CRISIS);
```

Test own status clamps 0–255, crisis clamps 1–255, L/R changes either numeric row by 10, cat rows ignore ±10, state survives reopening, resolution copies temporary status, and displayed reward is `progressionRewardCount(player_status, crisis)`.

- [ ] **Step 2: Run focused tests and verify RED**

Run: `make -C tests/host test_debug_scene.exe test_debug_scene_draw.exe`

Expected: old three-row API fails the new assertions or does not compile.

- [ ] **Step 3: Implement four-row state, touch layout, and drawing**

Use rows `DEBUG_ROW_PLAYER_STATUS`, `DEBUG_ROW_CRISIS`, `DEBUG_ROW_PLAYER`, and `DEBUG_ROW_ENEMY`. Give each row a non-overlapping 32-pixel touch band, keep Back/Start in the bottom region, and show the hypothetical reward count. Do not pass mutable formal progression into this scene.

- [ ] **Step 4: Run focused tests and verify GREEN**

Run: `make -C tests/host test_debug_scene.exe test_debug_scene_draw.exe; tests/host/test_debug_scene.exe; tests/host/test_debug_scene_draw.exe`

Expected: both executables exit 0.

- [ ] **Step 5: Commit Debug changes**

```bash
git add include/debug_scene.h source/ui/debug_scene.c source/ui/debug_scene_view.c tests/host/test_debug_scene.c tests/host/test_debug_scene_draw.c tests/host/Makefile
git commit -m "feat: add temporary player status to debug"
```

### Task 7: Formal Flow, Battle Results, and Save Warning

**Files:**
- Modify: `source/main.c`
- Modify: `include/ui_scene.h`
- Modify: `source/ui/title_scene.c`
- Modify: `include/battle_scene.h`
- Modify: `source/ui/battle_scene.c`
- Modify: `tests/host/test_selection_flow_contract.py`
- Create: `tests/host/test_progression_flow.c`
- Modify: `tests/host/test_title_scene_draw.c`
- Modify: `tests/host/Makefile`

**Interfaces:**
- Consumes: all model/service/scene APIs from Tasks 1–6.
- Produces: the complete ordinary-mode state machine and a pure `progressionFlowApplyBattleResult` transition helper for host testing.

- [ ] **Step 1: Write failing flow tests and source contract**

Test victory from status 12/crisis 15 sets status 15 and returns 4 pending rewards; applying each reward requests one save; after the fourth it routes to crisis selection. Test defeat from 12 routes to cat selection at status 7 with buffs unchanged and one save. Test abort changes nothing. Test Debug result handling changes nothing and requests no save. Extend the Python contract to require crisis selection, progression-derived player specs, buff selection, save load/store, battle-result branching, and enemy invalidation.

- [ ] **Step 2: Run focused tests and verify RED**

Run: `make -C tests/host test_progression_flow.exe; python tests/host/test_selection_flow_contract.py`

Expected: transition helper and required main-flow calls are absent.

- [ ] **Step 3: Add the pure result transition**

```c
typedef enum FormalRoute {
    FORMAL_ROUTE_CAT_SELECT,
    FORMAL_ROUTE_CRISIS_SELECT,
    FORMAL_ROUTE_REWARDS
} FormalRoute;

FormalRoute progressionFlowApplyBattleResult(
    ProgressionState *progression, BattleResult result,
    uint8_t crisis, uint16_t *reward_count);
```

Victory computes rewards from prebattle status before assigning the new status. Defeat decrements by five. Abort is side-effect free.

- [ ] **Step 4: Replace the fixed crisis loop in `main.c`**

At startup initialize defaults, call `saveLoad`, seed selection and reward RNG independently, and initialize Debug's temporary status once from the loaded formal status. Ordinary mode executes cat select → legal crisis select → ensure enemy → detailed prebattle → battle. Build the player with `progressionPlayerSpec` and enemy with `fighterSpecForCatAtCrisis`. On victory save the new status, run one buff scene per reward, and save after every accepted choice; return to crisis selection. On defeat save once and return to cat selection. Clear the enemy after every completed battle.

- [ ] **Step 5: Keep loaded language and save warnings visible**

Add `titleSceneSetLanguage`/`titleSceneLanguage` and make `titleSceneUpdate` report whether SELECT changed the language, so the loaded language is applied before title drawing and every language change immediately calls `saveStore`. Track a sticky `save_failed` boolean in `main.c`; pass it to title, crisis, prebattle, and buff view contexts so `TEXT_ERROR_SAVE_FAILED` remains visible after unavailable storage or any failed store while play continues.

- [ ] **Step 6: Keep Debug entirely temporary**

Resolve random cats, build Debug player's base spec plus that resolved cat's formal buff layers, apply the temporary player status only to reward preview, and use enemy crisis scaling. Run battle with `debug_ai=true`; ignore the battle result, do not call progression transitions, and do not call `saveStore`.

- [ ] **Step 7: Run focused tests and verify GREEN**

Run: `make -C tests/host test_progression_flow.exe test_title_scene_draw.exe; tests/host/test_progression_flow.exe; tests/host/test_title_scene_draw.exe; python tests/host/test_selection_flow_contract.py`

Expected: C tests and source contract pass.

- [ ] **Step 8: Commit the complete loop**

```bash
git add source/main.c include/ui_scene.h source/ui/title_scene.c include/battle_scene.h source/ui/battle_scene.c tests/host/test_selection_flow_contract.py tests/host/test_progression_flow.c tests/host/test_title_scene_draw.c tests/host/Makefile
git commit -m "feat: integrate unified progression flow"
```

### Task 8: Full Verification, Layout Review, and ROM Build

**Files:**
- Modify only files revealed by verification failures.
- Verify: `PussiFight.nds`

**Interfaces:**
- Consumes: the complete feature.
- Produces: a warning-clean host suite and a fresh playable ROM.

- [ ] **Step 1: Run every host executable and Python/PowerShell contract**

Run: `make -C tests/host clean; make -C tests/host`

Expected: every C executable, asset test, localization/font test, flow contract, and audio contract passes.

- [ ] **Step 2: Inspect localized layout at 256×192 constraints**

Use draw tests to record all text/rect coordinates for crisis, buff, prebattle details, Debug, and save warning. Assert `x >= 0`, `y >= 0`, `x + width <= 256`, `y + height <= 192`, and no actionable touch rectangles overlap.

- [ ] **Step 3: Build the ROM from scratch**

Run:

```bash
C:\msys64\usr\bin\bash.exe -lc 'export PATH=/opt/wonderful/bin:/usr/local/bin:/usr/bin:/bin:$PATH; export BLOCKSDS=/opt/wonderful/thirdparty/blocksds/core; export BLOCKSDSEXT=/opt/wonderful/thirdparty/blocksds/external; export WONDERFUL_TOOLCHAIN=/opt/wonderful; cd /c/Desktop/JiMiDoo; make -B PussiFight.nds PYTHON=/c/Users/lhf19/AppData/Local/Programs/Python/Python312/python.exe'
```

Expected: compiler and linker finish without warnings/errors and `PussiFight.nds` is regenerated.

- [ ] **Step 4: Verify artifact and working tree scope**

Run: `Get-Item PussiFight.nds | Select-Object FullName,Length,LastWriteTime; Get-FileHash PussiFight.nds -Algorithm SHA256; git status --short`

Expected: non-zero ROM length, a new SHA256, no implementation files left unstaged, and only the three protected user-owned untracked files remain untracked.

- [ ] **Step 5: Request code review and fix actionable findings**

Review progression math, overflow boundaries, save recovery, RNG isolation, scene transitions, Debug non-persistence, and NDS layout. Re-run the focused test for each corrected finding, then rerun the full suite.

- [ ] **Step 6: Commit verification fixes and rebuilt artifacts**

```bash
git add <only files changed by verified fixes> PussiFight.nds
git commit -m "fix: harden unified progression flow"
```
