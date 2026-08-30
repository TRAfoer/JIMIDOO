#include <assert.h>
#include <stdint.h>

#include "font_layout.h"
#include "localization.h"
#include "prebattle_scene.h"

int main(void)
{
    CatSelectionSession selection;
    ProgressionState progression;
    PrebattleContext context;
    char line[96];
    unsigned int cat;
    unsigned int buff;
    int language;

    for (cat = 0u; cat < CAT_COUNT; ++cat) {
        progressionInit(&progression);
        for (buff = 0u; buff < BUFF_COUNT; ++buff) {
            progression.layers[cat][buff] = UINT32_MAX;
        }
        catSelectionInit(&selection, (CatId)cat, 1u);
        catSelectionSetCrisis(&selection, 255u);
        selection.enemy_cat = CAT_ORANGE;
        selection.enemy_valid = true;
        context.selection = &selection;
        context.progression = &progression;
        context.player_spec = progressionPlayerSpec(&progression, (CatId)cat);
        context.enemy_spec = fighterSpecForCatAtCrisis(CAT_ORANGE, 255u);
        context.player_status = 255u;
        context.debug_mode = false;
        for (language = 0; language < LANG_COUNT; ++language) {
            textSetLanguage((Language)language);
            for (buff = 0u; buff < BUFF_COUNT; ++buff) {
                assert(prebattleFormatBuffLine(line, sizeof(line), &context,
                                               (BuffId)buff));
                assert(fontTextWidth(line, FONT_SCALE_HALF) <= 244);
            }
        }
    }
    return 0;
}
