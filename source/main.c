#include <nds.h>

#include "audio_service.h"
#include "battle_rng.h"
#include "battle_scene.h"
#include "buff_reward.h"
#include "buff_select_scene.h"
#include "cat_select_scene.h"
#include "cat_selection.h"
#include "crisis_select_scene.h"
#include "debug_scene.h"
#include "fighter_config.h"
#include "graphics_service.h"
#include "loading_scene.h"
#include "localization.h"
#include "prebattle_scene.h"
#include "progression_flow.h"
#include "save_service.h"
#include "scene_font_manifest.h"
#include "ui_scene.h"

static void runSafeLoop(bool audio_available) __attribute__((noreturn));
static bool transition_audio_available;

static void runSafeLoop(bool audio_available)
{
    while (1) {
        swiWaitForVBlank();
        if (audio_available) audioUpdate();
    }
}

static void waitForLoadingVBlank(void *context)
{
    (void)context;
    swiWaitForVBlank();
    if (transition_audio_available) audioUpdate();
}

static SceneFontContext makeSceneFontContext(CatId player, CatId enemy,
                                             bool save_warning,
                                             bool debug_battle)
{
    SceneFontContext context = {0};

    context.player_cat = player;
    context.enemy_cat = enemy;
    context.save_warning = save_warning;
    context.audio_muted = !transition_audio_available;
    context.debug_battle = debug_battle;
    return context;
}

static bool transitionToScene(SceneId scene, const char *item,
                              const SceneFontContext *context)
{
    FontPreloadRequest request;
    GraphicsFontPreloadStatus status;
    Language language = titleSceneLanguage();

    loadingSceneBegin(language, item, waitForLoadingVBlank, NULL);
    if (!sceneFontManifestBuild(scene, language, context, &request)) {
        loadingSceneFail(LOADING_SCENE_FAILURE_TEXT_CAPACITY);
        runSafeLoop(transition_audio_available);
    }
    status = graphicsFontPreload(&request, loadingSceneReport, NULL);
    if (status != GRAPHICS_FONT_PRELOAD_OK) {
        loadingSceneFail(
            status == GRAPHICS_FONT_PRELOAD_WORKING_SET_TOO_LARGE ?
                LOADING_SCENE_FAILURE_TEXT_CAPACITY :
                LOADING_SCENE_FAILURE_GLYPH_LOAD);
        runSafeLoop(transition_audio_available);
    }
    loadingSceneFinish();
    return true;
}

static bool preloadPrebattlePage(const PrebattleContext *context,
                                 PrebattleViewMode mode)
{
    SceneFontContext font_context;
    SceneId scene;

    if (context == NULL || context->selection == NULL) {
        return false;
    }
    font_context = makeSceneFontContext(context->selection->player_cat,
                                       context->selection->enemy_cat,
                                       false, context->debug_mode);
    scene = mode == PREBATTLE_VIEW_PLAYER_BUFFS ?
                SCENE_PREBATTLE_PLAYER_BUFFS :
            mode == PREBATTLE_VIEW_ENEMY_GROWTH ?
                SCENE_PREBATTLE_ENEMY_GROWTH : SCENE_PREBATTLE_OVERVIEW;
    return transitionToScene(scene, "Pre-battle", &font_context);
}

static BattleSetup makeBattleSetup(CatId player, CatId enemy,
                                   FighterSpec player_spec,
                                   FighterSpec enemy_spec,
                                   uint8_t crisis, bool debug_ai)
{
    BattleSetup setup;
    setup.player_cat = player;
    setup.enemy_cat = enemy;
    setup.player = player_spec;
    setup.enemy = enemy_spec;
    setup.crisis = crisis;
    setup.seed = UINT32_C(0x4A694D69);
    setup.debug_ai = debug_ai;
    return setup;
}

static void storeProgress(const SaveStorage *storage, GameSaveData *save,
                          bool *save_warning)
{
    if (!saveStore(storage, save)) {
        *save_warning = true;
        titleSceneSetSaveWarning(true);
    }
}

static bool runRewardChoices(GameSaveData *save,
                             const SaveStorage *storage,
                             CatId player_cat, uint16_t reward_count,
                             BattleRng *reward_rng, bool *save_warning)
{
    BuffRewardState reward;
    buffRewardInit(&reward, reward_count, battleRngNext(reward_rng));
    while (reward.remaining > 0u) {
        BuffId selected;
        size_t index;
        SceneFontContext font_context;
        if (!buffRewardGenerate(&reward, &save->progression, player_cat)) {
            return false;
        }
        font_context = makeSceneFontContext(player_cat, CAT_ORANGE,
                                           *save_warning, false);
        if (!transitionToScene(SCENE_REWARD, "Rewards", &font_context)) {
            return false;
        }
        if (buffSelectSceneRun(&reward, *save_warning, &selected) !=
            BUFF_SELECT_SCENE_CONFIRM) {
            return false;
        }
        for (index = 0u; index < BUFF_REWARD_CHOICE_COUNT; ++index) {
            if (buffRewardChoice(&reward, index) == selected) {
                break;
            }
        }
        if (index >= BUFF_REWARD_CHOICE_COUNT ||
            !buffRewardAdvance(&reward, &save->progression,
                               player_cat, index)) {
            return false;
        }
        buffSelectSceneDrawSaving();
        swiWaitForVBlank();
        storeProgress(storage, save, save_warning);
    }
    return true;
}

static void runOrdinaryMode(CatSelectionSession *session,
                            GameSaveData *save,
                            const SaveStorage *storage,
                            BattleRng *reward_rng,
                            bool audio_available,
                            bool *save_warning)
{
    while (1) {
        bool return_to_cat = false;
        SceneFontContext font_context = makeSceneFontContext(
            session->player_cat, CAT_ORANGE, *save_warning, false);
        CatSelectSceneResult selected;

        if (!transitionToScene(SCENE_CAT_SELECTOR, "Cat selector",
                               &font_context)) {
            return;
        }
        selected = catSelectSceneRun(session);
        if (selected != CAT_SELECT_SCENE_CONFIRM) return;
        while (!return_to_cat) {
            CrisisSelectSceneResult crisis_result;

            font_context = makeSceneFontContext(session->player_cat,
                                                CAT_ORANGE, *save_warning,
                                                false);
            if (!transitionToScene(SCENE_CRISIS_SELECTOR, "Crisis selector",
                                   &font_context)) {
                return;
            }
            crisis_result = crisisSelectSceneRun(
                session, save->progression.status, *save_warning);
            if (crisis_result == CRISIS_SELECT_SCENE_BACK) break;
            if (crisis_result != CRISIS_SELECT_SCENE_CONFIRM) return;
            (void)catSelectionEnsureEnemy(session);
            while (1) {
                PrebattleContext context;
                PrebattleSceneResult preview;
                FighterSpec player_spec = progressionPlayerSpec(
                    &save->progression, session->player_cat);
                FighterSpec enemy_spec = fighterSpecForCatAtCrisis(
                    session->enemy_cat, session->crisis);
                context.selection = session;
                context.progression = &save->progression;
                context.player_spec = player_spec;
                context.enemy_spec = enemy_spec;
                context.player_status = save->progression.status;
                context.debug_mode = false;
                font_context = makeSceneFontContext(session->player_cat,
                                                    session->enemy_cat,
                                                    *save_warning, false);
                if (!transitionToScene(SCENE_PREBATTLE_OVERVIEW,
                                       "Pre-battle", &font_context)) {
                    return;
                }
                preview = prebattleSceneRun(&context, *save_warning);
                if (preview == PREBATTLE_SCENE_BACK) break;
                if (preview != PREBATTLE_SCENE_START) return;
                {
                    BattleSetup setup = makeBattleSetup(
                        session->player_cat, session->enemy_cat,
                        player_spec, enemy_spec, session->crisis, false);
                    BattleResult result;
                    FormalTransition transition;
                    font_context = makeSceneFontContext(
                        session->player_cat, session->enemy_cat,
                        *save_warning, false);
                    if (!transitionToScene(SCENE_BATTLE, "Battle",
                                           &font_context)) {
                        return;
                    }
                    audioPlaySfx(SFX_ID_START);
                    result = battleSceneRun(&setup);
                    catSelectionFinishBattle(session);
                    transition = progressionFlowApplyBattleResult(
                        &save->progression, result, session->crisis);
                    if (transition.save_required) {
                        storeProgress(storage, save, save_warning);
                    }
                    if (audio_available) audioSetMusic(MUSIC_MENU);
                    if (transition.route == FORMAL_ROUTE_REWARDS) {
                        if (!runRewardChoices(save, storage,
                                              session->player_cat,
                                              transition.reward_count,
                                              reward_rng, save_warning)) {
                            return;
                        }
                    } else if (transition.route == FORMAL_ROUTE_CAT_SELECT) {
                        return_to_cat = true;
                    }
                }
                break;
            }
        }
    }
}

int main(void)
{
    bool audio_available;
    TitleSceneInitStatus title_status;
    CatSelectionSession selection;
    DebugSceneState debug_state;
    BattleRng debug_rng;
    BattleRng reward_rng;
    SaveStorage storage;
    GameSaveData save;
    SaveLoadResult load_result;
    uint32_t title_entropy = UINT32_C(0x4A694D69);
    bool selection_initialized = false;
    bool debug_rng_initialized = false;
    bool reward_rng_initialized = false;
    bool save_warning;

    if (!graphicsInit()) runSafeLoop(false);
    audio_available = audioInit();
    transition_audio_available = audio_available;
    prebattleSceneSetPagePreloader(preloadPrebattlePage);
    saveDataInit(&save);
    (void)saveStorageInit(&storage);
    load_result = saveLoad(&storage, &save);
    save_warning = load_result == SAVE_LOAD_UNAVAILABLE;
    titleSceneSetLanguage((Language)save.language);
    titleSceneSetSaveWarning(save_warning);
    {
        SceneFontContext font_context = makeSceneFontContext(
            CAT_ORANGE, CAT_TABBY, save_warning, false);
        if (!transitionToScene(SCENE_TITLE, "Title", &font_context)) {
            runSafeLoop(audio_available);
        }
    }
    title_status = titleSceneInit(audio_available);
    if (!titleSceneCanRun(title_status)) runSafeLoop(audio_available);
    if (audio_available) audioSetMusic(MUSIC_MENU);
    debugSceneStateInit(&debug_state, save.progression.status);

    while (1) {
        uint32_t keys_down;
        uint32_t keys_held;
        DebugTitleLaunch launch;
        bool ordinary_requested;

        swiWaitForVBlank();
        scanKeys();
        keys_down = keysDown();
        keys_held = keysHeld();
        title_entropy = title_entropy * UINT32_C(1664525) +
                        UINT32_C(1013904223) + keys_down;
        launch = debugTitleLaunchForKeys(keys_down, keys_held);
        ordinary_requested = (keys_down & (KEY_A | KEY_START)) != 0u ||
                             launch == DEBUG_TITLE_LAUNCH_QUICK_BATTLE;

        if (launch == DEBUG_TITLE_LAUNCH_MENU) {
            DebugBattleSelection resolved;
            SceneFontContext font_context = makeSceneFontContext(
                CAT_ORANGE, CAT_TABBY, save_warning, true);
            if (!debug_rng_initialized) {
                battleRngSeed(&debug_rng, title_entropy ^ UINT32_C(0xD3B641A7));
                debug_rng_initialized = true;
            }
            if (!transitionToScene(SCENE_DEBUG, "Debug", &font_context)) {
                runSafeLoop(audio_available);
            }
            if (debugSceneRun(&debug_state, &debug_rng, &resolved) ==
                DEBUG_SCENE_START) {
                FighterSpec player_spec = progressionPlayerSpec(
                    &save.progression, resolved.player_cat);
                FighterSpec enemy_spec = fighterSpecForCatAtCrisis(
                    resolved.enemy_cat, resolved.crisis);
                BattleSetup setup = makeBattleSetup(
                    resolved.player_cat, resolved.enemy_cat,
                    player_spec, enemy_spec, resolved.crisis, true);
                font_context = makeSceneFontContext(
                    resolved.player_cat, resolved.enemy_cat,
                    save_warning, true);
                if (!transitionToScene(SCENE_BATTLE, "Battle",
                                       &font_context)) {
                    runSafeLoop(audio_available);
                }
                audioPlaySfx(SFX_ID_START);
                (void)battleSceneRun(&setup);
                if (audio_available) audioSetMusic(MUSIC_MENU);
            }
        } else if (ordinary_requested) {
            if (!selection_initialized) {
                catSelectionInit(&selection, CAT_ORANGE,
                                 title_entropy ^ UINT32_C(0x51EC7101));
                selection_initialized = true;
            }
            if (!reward_rng_initialized) {
                battleRngSeed(&reward_rng,
                              title_entropy ^ UINT32_C(0xB00F1234));
                reward_rng_initialized = true;
            }
            runOrdinaryMode(&selection, &save, &storage, &reward_rng,
                            audio_available, &save_warning);
        } else {
            if (titleSceneUpdate(keys_down)) {
                SceneFontContext font_context = makeSceneFontContext(
                    CAT_ORANGE, CAT_TABBY, save_warning, false);
                if (!transitionToScene(SCENE_TITLE, "Title",
                                       &font_context)) {
                    runSafeLoop(audio_available);
                }
                save.language = (uint8_t)titleSceneLanguage();
                storeProgress(&storage, &save, &save_warning);
            }
            audioUpdate();
            titleSceneDraw();
            continue;
        }

        {
            SceneFontContext font_context = makeSceneFontContext(
                CAT_ORANGE, CAT_TABBY, save_warning, false);
            if (!transitionToScene(SCENE_TITLE, "Title", &font_context)) {
                runSafeLoop(audio_available);
            }
        }
        title_status = titleSceneInit(audio_available);
        if (!titleSceneCanRun(title_status)) runSafeLoop(audio_available);
        titleSceneSetSaveWarning(save_warning);
        if (audio_available) audioSetMusic(MUSIC_MENU);
    }
}
