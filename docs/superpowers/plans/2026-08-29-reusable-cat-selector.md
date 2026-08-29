# Reusable Cat Selector Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Add a reusable fixed-option selector, a player-cat selection and prebattle flow, and configurable player/enemy cat choices in Debug.

**Architecture:** A pure `ChoiceSelector` owns only option traversal, while `CatSelector` adapts the five cats plus an optional random sentinel. A separate `CatSelectionSession` owns ordinary-mode player choice, enemy persistence, and selection RNG; NDS scenes render those models and `main.c` owns transitions.

**Tech Stack:** C11, BlocksDS/libnds, GL2D-backed existing graphics service, host tests built with MSVC `/W4 /WX`, Wonderful Toolchain ROM build.

**Spec:** `docs/superpowers/specs/2026-08-23-jimidou-design.md` section 14.1

## Global Constraints

- NDS display resolution is 256×192 per screen.
- Main-loop and selector code must not allocate dynamic memory.
- All visible Chinese and English strings must use `GameTextId` and `textGet()`.
- Player selection contains only the five concrete cats; Debug player and enemy selectors also contain Random.
- Random choices resolve independently and may resolve to the same cat.
- Selection RNG state must remain separate from battle-rule RNG and AI RNG.
- Preserve the user-owned untracked cat-sheet assets and tools; never stage, modify, or delete them.

---

### Task 1: Pure fixed-option selector

**Files:**
- Create: `include/choice_selector.h`
- Create: `source/ui/choice_selector.c`
- Create: `include/choice_selector_view.h`
- Create: `source/ui/choice_selector_view.c`
- Create: `tests/host/test_choice_selector.c`
- Create: `tests/host/test_choice_selector_view.c`
- Modify: `tests/host/Makefile`

**Interfaces:**
- Consumes: caller-owned static `ChoiceOption` arrays.
- Produces: `choiceSelectorInit`, `choiceSelectorMove`, `choiceSelectorValue`, `choiceSelectorIndex`, `choiceSelectorViewDraw`, and `choiceSelectorViewTouchCommandAt`.

- [ ] **Step 1: Write the failing selector tests**

```c
static const ChoiceOption options[] = {{10}, {20}, {30}};
ChoiceSelector selector;
assert(choiceSelectorInit(&selector, options, 3u, 20));
assert(choiceSelectorValue(&selector, -1) == 20);
choiceSelectorMove(&selector, 1);
assert(choiceSelectorValue(&selector, -1) == 30);
choiceSelectorMove(&selector, 1);
assert(choiceSelectorValue(&selector, -1) == 10);
choiceSelectorMove(&selector, -1);
assert(choiceSelectorValue(&selector, -1) == 30);
assert(!choiceSelectorInit(&selector, NULL, 0u, 10));
assert(choiceSelectorValue(&selector, 99) == 99);
```

- [ ] **Step 2: Add `test_choice_selector.exe` to `TESTS` and run it**

Run: `make test_choice_selector.exe`

Expected: FAIL because `choice_selector.h` and its functions do not exist.

- [ ] **Step 3: Implement the minimal fixed-memory selector**

```c
typedef struct ChoiceOption { int value; } ChoiceOption;
typedef struct ChoiceSelector {
    const ChoiceOption *options;
    uint8_t count;
    uint8_t index;
} ChoiceSelector;

bool choiceSelectorInit(ChoiceSelector *selector,
                        const ChoiceOption *options,
                        uint8_t count,
                        int initial_value);
void choiceSelectorMove(ChoiceSelector *selector, int direction);
int choiceSelectorValue(const ChoiceSelector *selector, int fallback);
uint8_t choiceSelectorIndex(const ChoiceSelector *selector);
```

Initialization selects the matching initial value or index zero. Movement wraps at both ends; null or empty selectors remain inert.

- [ ] **Step 4: Add and test the reusable view/input adapter**

```c
typedef struct ChoiceSelectorView {
    int x;
    int y;
    int width;
    int height;
} ChoiceSelectorView;

typedef enum ChoiceSelectorViewCommand {
    CHOICE_VIEW_NONE,
    CHOICE_VIEW_PREVIOUS,
    CHOICE_VIEW_NEXT
} ChoiceSelectorViewCommand;

ChoiceSelectorViewCommand choiceSelectorViewTouchCommandAt(
    const ChoiceSelectorView *view, int x, int y);
void choiceSelectorViewDraw(const ChoiceSelectorView *view,
                            const char *label, bool selected);
```

The left quarter of the rectangle maps to Previous, the right quarter maps to Next, and its middle half has no navigation command. Drawing uses only the supplied localized label and selected flag; it does not inspect cat data.

- [ ] **Step 5: Run the focused tests**

Run: `make test_choice_selector.exe test_choice_selector_view.exe && ./test_choice_selector.exe && ./test_choice_selector_view.exe`

Expected: both PASS under `/W4 /WX`.

- [ ] **Step 6: Commit**

```bash
git add include/choice_selector.h source/ui/choice_selector.c include/choice_selector_view.h source/ui/choice_selector_view.c tests/host/test_choice_selector.c tests/host/test_choice_selector_view.c tests/host/Makefile
git commit -m "feat: add reusable choice selector"
```

### Task 2: Cat adapter and ordinary selection session

**Files:**
- Create: `include/cat_selector.h`
- Create: `source/ui/cat_selector.c`
- Create: `include/cat_selection.h`
- Create: `source/ui/cat_selection.c`
- Create: `tests/host/test_cat_selection.c`
- Modify: `tests/host/Makefile`

**Interfaces:**
- Consumes: `ChoiceSelector`, `BattleRng`, `CatId`, and `CAT_COUNT`.
- Produces: `CatChoice`, `catSelectorInit`, `catSelectorChoice`, `catChoiceResolve`, `CatSelectionSession`, `catSelectionSetPlayer`, `catSelectionEnsureEnemy`, and `catSelectionFinishBattle`.

- [ ] **Step 1: Write failing adapter and lifecycle tests**

```c
CatSelectionSession session;
catSelectionInit(&session, CAT_MAODIE, UINT32_C(0x12345678));
assert(session.player_cat == CAT_MAODIE);
assert(!session.enemy_valid);
CatId first = catSelectionEnsureEnemy(&session);
assert((unsigned)first < CAT_COUNT);
assert(catSelectionEnsureEnemy(&session) == first);
catSelectionSetPlayer(&session, CAT_MAODIE);
assert(session.enemy_valid);
catSelectionSetPlayer(&session, CAT_CHOUJU);
assert(!session.enemy_valid);
(void)catSelectionEnsureEnemy(&session);
catSelectionFinishBattle(&session);
assert(!session.enemy_valid);

ChoiceSelector player;
ChoiceSelector debug;
assert(catSelectorInit(&player, false, CAT_ORANGE));
assert(catSelectorCount(&player) == CAT_COUNT);
assert(catSelectorInit(&debug, true, CAT_CHOICE_RANDOM));
assert(catSelectorCount(&debug) == CAT_COUNT + 1u);
```

Also resolve two `CAT_CHOICE_RANDOM` values from the same fixed RNG sequentially and assert both results are valid without asserting that they differ.

- [ ] **Step 2: Build and observe RED**

Run: `make test_cat_selection.exe`

Expected: FAIL because the cat adapter and session API do not exist.

- [ ] **Step 3: Implement the cat option adapter**

```c
typedef enum CatChoice {
    CAT_CHOICE_ORANGE = CAT_ORANGE,
    CAT_CHOICE_TABBY = CAT_TABBY,
    CAT_CHOICE_MAODIE = CAT_MAODIE,
    CAT_CHOICE_CHOUJU = CAT_CHOUJU,
    CAT_CHOICE_BANANA = CAT_BANANA,
    CAT_CHOICE_RANDOM = CAT_COUNT
} CatChoice;

bool catSelectorInit(ChoiceSelector *selector, bool allow_random,
                     CatChoice initial);
uint8_t catSelectorCount(const ChoiceSelector *selector);
CatChoice catSelectorChoice(const ChoiceSelector *selector);
CatId catChoiceResolve(CatChoice choice, BattleRng *rng);
```

Use static constant arrays with five and six entries. Any illegal concrete choice falls back to `CAT_ORANGE`; Random uses `battleRngNext(rng) % CAT_COUNT` on the caller-owned RNG object.

- [ ] **Step 4: Implement ordinary enemy persistence**

```c
typedef struct CatSelectionSession {
    CatId player_cat;
    CatId enemy_cat;
    bool enemy_valid;
    BattleRng selection_rng;
} CatSelectionSession;
```

Setting the same player preserves the enemy. Setting a different player invalidates it. `catSelectionEnsureEnemy()` consumes RNG only while invalid; `catSelectionFinishBattle()` invalidates without changing the player.

- [ ] **Step 5: Run focused tests**

Run: `make test_choice_selector.exe test_cat_selection.exe && ./test_choice_selector.exe && ./test_cat_selection.exe`

Expected: both PASS.

- [ ] **Step 6: Commit**

```bash
git add include/cat_selector.h source/ui/cat_selector.c include/cat_selection.h source/ui/cat_selection.c tests/host/test_cat_selection.c tests/host/Makefile
git commit -m "feat: add reusable cat selection state"
```

### Task 3: Localized player-select and prebattle scenes

**Files:**
- Create: `include/cat_select_scene.h`
- Create: `source/ui/cat_select_scene.c`
- Create: `include/prebattle_scene.h`
- Create: `source/ui/prebattle_scene.c`
- Create: `tests/host/test_cat_select_scene.c`
- Create: `tests/host/test_prebattle_scene.c`
- Modify: `include/game_terms.h`
- Modify: `source/localization/strings_zh_cn.c`
- Modify: `source/localization/strings_en.c`
- Modify: `tests/host/Makefile`

**Interfaces:**
- Consumes: `CatSelectionSession`, `ChoiceSelector`, `fighterSpecForCat`, `fighterSpecForCatAtCrisis`, texture and text services.
- Produces: `CatSelectSceneResult catSelectSceneRun(CatSelectionSession *)` and `PrebattleSceneResult prebattleSceneRun(const CatSelectionSession *, uint8_t)`.

- [ ] **Step 1: Add failing input and scene-policy tests**

```c
assert(catSelectCommandForKeys(KEY_LEFT) == CAT_SELECT_PREVIOUS);
assert(catSelectCommandForKeys(KEY_RIGHT) == CAT_SELECT_NEXT);
assert(catSelectCommandForKeys(KEY_A) == CAT_SELECT_CONFIRM);
assert(catSelectCommandForKeys(KEY_B) == CAT_SELECT_BACK);
assert(catSelectTouchCommandAt(32, 100) == CAT_SELECT_PREVIOUS);
assert(catSelectTouchCommandAt(224, 100) == CAT_SELECT_NEXT);
assert(catSelectTouchCommandAt(64, 165) == CAT_SELECT_BACK);
assert(catSelectTouchCommandAt(192, 165) == CAT_SELECT_CONFIRM);
assert(prebattleCommandForKeys(KEY_A) == PREBATTLE_START);
assert(prebattleCommandForKeys(KEY_B) == PREBATTLE_BACK);
```

Add draw stubs that assert the selected cat idle texture is loaded/drawn and prebattle loads/draws both cats with the enemy horizontally flipped.

- [ ] **Step 2: Build and observe RED**

Run: `make test_cat_select_scene.exe test_prebattle_scene.exe`

Expected: FAIL because both scene APIs and new localization IDs are absent.

- [ ] **Step 3: Add localization IDs and complete both language tables**

Add these IDs and exact strings, retaining `TEXT_CAT_NAME(cat)` contiguity:

| ID | 简体中文 | English |
|---|---|---|
| `TEXT_SELECT_CAT_TITLE` | 选择玩家猫 | Choose Your Cat |
| `TEXT_LABEL_PLAYER` | 玩家 | Player |
| `TEXT_CHOICE_RANDOM` | 随机 | Random |
| `TEXT_MENU_CONFIRM` | 确认 | Confirm |
| `TEXT_STATUS_ATTACK` | 攻击 | Attack |
| `TEXT_STATUS_RAGE_GAIN` | 攒怒 | Rage Gain |
| `TEXT_STATUS_HEAL_RATE` | 回血 | Healing |
| `TEXT_STATUS_RAGE_CAP` | 怒气上限 | Rage Cap |

Reuse `TEXT_STATUS_HP` and `TEXT_STATUS_COOLDOWN` for the remaining two stat labels.

- [ ] **Step 4: Implement player-select rendering and loop**

Render the current idle cat and six base stats on the top screen. Use `choiceSelectorViewDraw()` for the lower-screen one-card carousel, then render Back/Confirm controls below it. Route arrow touches through `choiceSelectorViewTouchCommandAt()`. Load only the current idle texture, and reset/reload when the selected cat changes. Return unavailable if the texture cannot be loaded.

- [ ] **Step 5: Implement prebattle rendering and loop**

Require `enemy_valid`. Load both idle textures, show the player base `FighterSpec`, the crisis-scaled enemy `FighterSpec`, crisis value, and start/back controls. Draw the enemy with `horizontal_flip=true`.

- [ ] **Step 6: Run focused scene and localization tests**

Run: `make test_cat_select_scene.exe test_prebattle_scene.exe test_localization.exe && ./test_cat_select_scene.exe && ./test_prebattle_scene.exe && ./test_localization.exe`

Expected: PASS with no missing text IDs.

- [ ] **Step 7: Commit**

```bash
git add include/cat_select_scene.h source/ui/cat_select_scene.c include/prebattle_scene.h source/ui/prebattle_scene.c include/game_terms.h source/localization/strings_zh_cn.c source/localization/strings_en.c tests/host/test_cat_select_scene.c tests/host/test_prebattle_scene.c tests/host/Makefile
git commit -m "feat: add cat select and prebattle scenes"
```

### Task 4: Debug player/enemy selectors

**Files:**
- Modify: `include/debug_scene.h`
- Modify: `source/ui/debug_scene.c`
- Modify: `source/ui/debug_scene_view.c`
- Modify: `tests/host/test_debug_scene.c`
- Modify: `tests/host/test_debug_scene_draw.c`
- Modify: `include/game_terms.h`
- Modify: `source/localization/strings_zh_cn.c`
- Modify: `source/localization/strings_en.c`
- Modify: `tests/host/Makefile`

**Interfaces:**
- Consumes: `ChoiceSelector` and `CatChoice` from Tasks 1–2.
- Produces: persistent `DebugSceneState`, resolved `DebugBattleSelection`, and `debugSceneRun(DebugSceneState *, BattleRng *, DebugBattleSelection *)`.

- [ ] **Step 1: Rewrite Debug tests for three rows**

```c
DebugSceneState state;
debugSceneStateInit(&state);
assert(state.crisis == 1u);
assert(state.row == DEBUG_ROW_CRISIS);
debugSceneApplyCommand(&state, DEBUG_COMMAND_ROW_NEXT);
assert(state.row == DEBUG_ROW_PLAYER);
debugSceneApplyCommand(&state, DEBUG_COMMAND_NEXT);
assert(catSelectorChoice(&state.player_selector) == CAT_CHOICE_TABBY);
debugSceneApplyCommand(&state, DEBUG_COMMAND_ROW_NEXT);
assert(state.row == DEBUG_ROW_ENEMY);
```

Verify Up/Down select rows, Left/Right change the active value, L/R change crisis by ten only on the crisis row, touch selects rows and controls, and Start resolves each Random independently while retaining the Random modes in `DebugSceneState`.

- [ ] **Step 2: Build and observe RED**

Run: `make test_debug_scene.exe test_debug_scene_draw.exe`

Expected: FAIL against the old crisis-only API.

- [ ] **Step 3: Implement Debug state and input mapping**

```c
typedef enum DebugSceneRow {
    DEBUG_ROW_CRISIS,
    DEBUG_ROW_PLAYER,
    DEBUG_ROW_ENEMY,
    DEBUG_ROW_COUNT
} DebugSceneRow;

typedef struct DebugSceneState {
    uint8_t crisis;
    DebugSceneRow row;
    ChoiceSelector player_selector;
    ChoiceSelector enemy_selector;
} DebugSceneState;

typedef struct DebugBattleSelection {
    uint8_t crisis;
    CatId player_cat;
    CatId enemy_cat;
} DebugBattleSelection;
```

The input layer produces semantic row/previous/next/minus-ten/plus-ten/back/start commands. Applying commands changes only the active row.

- [ ] **Step 4: Update Debug rendering and texture preparation**

Render all three rows on the lower screen with the active row highlighted. Use `choiceSelectorViewDraw()` for the player and enemy rows so their arrows, selected styling, and touch behavior match the ordinary page. Concrete cats load/draw idle textures and show their stats; Random shows localized Random text and a question mark without resolving. Texture preparation loads zero, one, or two distinct selected concrete cats safely within the two-cat cache limit.

- [ ] **Step 5: Resolve choices only on Start**

`debugSceneRun()` calls `catChoiceResolve()` once per Random side using a caller-owned selection RNG, fills `DebugBattleSelection`, and returns `DEBUG_SCENE_START`. It does not replace the selector values in persistent state.

- [ ] **Step 6: Run Debug and localization tests**

Run: `make test_debug_scene.exe test_debug_scene_draw.exe test_localization.exe && ./test_debug_scene.exe && ./test_debug_scene_draw.exe && ./test_localization.exe`

Expected: PASS.

- [ ] **Step 7: Commit**

```bash
git add include/debug_scene.h source/ui/debug_scene.c source/ui/debug_scene_view.c tests/host/test_debug_scene.c tests/host/test_debug_scene_draw.c include/game_terms.h source/localization/strings_zh_cn.c source/localization/strings_en.c tests/host/Makefile
git commit -m "feat: configure both cats in debug mode"
```

### Task 5: Main scene flow and battle setup

**Files:**
- Modify: `source/main.c`
- Create: `tests/host/test_selection_flow_contract.py`
- Modify: `tests/host/Makefile`

**Interfaces:**
- Consumes: ordinary and Debug scene results plus `fighterSpecForCat*`.
- Produces: title → select → prebattle → battle → select flow and selected-cat-aware `BattleSetup`.

- [ ] **Step 1: Add a failing source contract test**

Assert that `main.c` calls `catSelectSceneRun`, `catSelectionEnsureEnemy`, `prebattleSceneRun`, and `catSelectionFinishBattle`; assert both `KEY_A` and plain `KEY_START` enter ordinary selection and `L+START` still enters Debug.

- [ ] **Step 2: Run and observe RED**

Run: `python test_selection_flow_contract.py`

Expected: FAIL because `main.c` still launches a fixed Orange-versus-Tabby quick battle.

- [ ] **Step 3: Replace fixed setup with selected setup**

```c
static BattleSetup makeBattleSetup(CatId player, CatId enemy,
                                   uint8_t crisis, bool debug_ai)
{
    BattleSetup setup;
    setup.player_cat = player;
    setup.enemy_cat = enemy;
    setup.player = fighterSpecForCat(player);
    setup.enemy = fighterSpecForCatAtCrisis(enemy, crisis);
    setup.crisis = crisis;
    setup.seed = UINT32_C(0x4A694D69);
    setup.debug_ai = debug_ai;
    return setup;
}
```

- [ ] **Step 4: Add the ordinary selection loop**

Initialize one `CatSelectionSession` with Orange selected and a session seed accumulated from title-frame timing. A/START enters selection; selection Back returns title; selection Confirm ensures one enemy and enters prebattle; prebattle Back returns selection; after any battle result, call `catSelectionFinishBattle()` and return to selection with the player unchanged.

- [ ] **Step 5: Wire persistent Debug state**

Keep `DebugSceneState` outside the title loop. L+START runs Debug, resolves its output into `DebugBattleSelection`, and builds a battle from those cats and crisis. Returning to title retains the configured concrete/Random modes.

- [ ] **Step 6: Run the contract and focused host suite**

Run: `python test_selection_flow_contract.py` and `make test_choice_selector.exe test_cat_selection.exe test_cat_select_scene.exe test_prebattle_scene.exe test_debug_scene.exe test_debug_scene_draw.exe test_localization.exe`

Expected: all PASS.

- [ ] **Step 7: Commit**

```bash
git add source/main.c tests/host/test_selection_flow_contract.py tests/host/Makefile
git commit -m "feat: route battles through cat selection"
```

### Task 6: Full verification and ROM build

**Files:**
- Modify only if verification reveals an in-scope defect.

**Interfaces:**
- Consumes: all previous tasks.
- Produces: host-test evidence and a rebuilt `PussiFight.nds`.

- [ ] **Step 1: Run all compiled host tests**

Run: `make -C tests/host`.

Expected: all C tests pass. If `test_asset_manifest.py` reports only the known user-owned untracked cat-sheet files, record that separately and run every later test explicitly; do not alter those files.

- [ ] **Step 2: Run resource and contract tests**

Run each Python and PowerShell test listed after `test_asset_manifest.py` in `tests/host/Makefile`, including font, background, render, dependency, ROM-contract, tool-discovery, and audio tests.

Expected: PASS.

- [ ] **Step 3: Force a Wonderful Toolchain ROM rebuild**

Run from the Wonderful shell: `make -B PussiFight.nds`.

Expected: ARM9 compile/link and `ndstool` complete successfully.

- [ ] **Step 4: Inspect git scope and ROM artifact**

Run: `git status --short`, `git diff --check`, and compute the ROM size and SHA-256. Confirm the protected untracked files remain untouched and unstaged.

- [ ] **Step 5: Request code review and address only verified findings**

Review selector boundaries, random persistence, texture cache use, input parity, localization completeness, and NDS fixed-memory constraints. Re-run focused tests after any correction.

- [ ] **Step 6: Commit verified corrections only when review changed code**

Stage only the exact tracked source or test files changed for a verified review finding, confirm them with `git diff --cached --name-only`, and commit them as `fix: harden reusable cat selection flow`. If review is clean, skip this commit.
