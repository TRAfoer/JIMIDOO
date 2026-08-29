#include <nds.h>

#include "audio_service.h"
#include "battle_rng.h"
#include "battle_scene.h"
#include "cat_select_scene.h"
#include "cat_selection.h"
#include "debug_scene.h"
#include "fighter_config.h"
#include "graphics_service.h"
#include "prebattle_scene.h"
#include "ui_scene.h"

static void runSafeLoop(bool audio_available) __attribute__((noreturn));

static void runSafeLoop(bool audio_available)
{
    while (1) {
        swiWaitForVBlank();
        if (audio_available) audioUpdate();
    }
}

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

static void runOrdinaryMode(CatSelectionSession *session,
                            bool audio_available)
{
    const uint8_t crisis = 1u;
    while (1) {
        CatSelectSceneResult selected = catSelectSceneRun(session);
        if (selected != CAT_SELECT_SCENE_CONFIRM) return;
        (void)catSelectionEnsureEnemy(session);
        while (1) {
            PrebattleSceneResult preview = prebattleSceneRun(session, crisis);
            if (preview == PREBATTLE_SCENE_BACK) break;
            if (preview != PREBATTLE_SCENE_START) return;
            {
                BattleSetup setup = makeBattleSetup(session->player_cat,
                                                    session->enemy_cat,
                                                    crisis, false);
                audioPlaySfx(SFX_ID_START);
                (void)battleSceneRun(&setup);
                catSelectionFinishBattle(session);
                if (audio_available) audioSetMusic(MUSIC_MENU);
            }
            break;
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
    uint32_t title_entropy = UINT32_C(0x4A694D69);
    bool selection_initialized = false;
    bool debug_rng_initialized = false;

    if (!graphicsInit()) runSafeLoop(false);
    audio_available = audioInit();
    title_status = titleSceneInit(audio_available);
    if (!titleSceneCanRun(title_status)) runSafeLoop(audio_available);
    if (audio_available) audioSetMusic(MUSIC_MENU);
    debugSceneStateInit(&debug_state);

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
            if (!debug_rng_initialized) {
                battleRngSeed(&debug_rng, title_entropy ^ UINT32_C(0xD3B641A7));
                debug_rng_initialized = true;
            }
            if (debugSceneRun(&debug_state, &debug_rng, &resolved) ==
                DEBUG_SCENE_START) {
                BattleSetup setup = makeBattleSetup(resolved.player_cat,
                                                    resolved.enemy_cat,
                                                    resolved.crisis, true);
                audioPlaySfx(SFX_ID_START);
                (void)battleSceneRun(&setup);
            }
        } else if (ordinary_requested) {
            if (!selection_initialized) {
                catSelectionInit(&selection, CAT_ORANGE,
                                 title_entropy ^ UINT32_C(0x51EC7101));
                selection_initialized = true;
            }
            runOrdinaryMode(&selection, audio_available);
        } else {
            titleSceneUpdate(keys_down);
            audioUpdate();
            titleSceneDraw();
            continue;
        }

        title_status = titleSceneInit(audio_available);
        if (!titleSceneCanRun(title_status)) runSafeLoop(audio_available);
        if (audio_available) audioSetMusic(MUSIC_MENU);
    }
}
