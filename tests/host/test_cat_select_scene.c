#include <assert.h>
#include <nds.h>
#include "cat_select_scene.h"

int main(void)
{
    assert(catSelectCommandForKeys(KEY_LEFT) == CAT_SELECT_PREVIOUS);
    assert(catSelectCommandForKeys(KEY_RIGHT) == CAT_SELECT_NEXT);
    assert(catSelectCommandForKeys(KEY_A) == CAT_SELECT_CONFIRM);
    assert(catSelectCommandForKeys(KEY_B) == CAT_SELECT_BACK);
    assert(catSelectTouchCommandAt(20, 100) == CAT_SELECT_PREVIOUS);
    assert(catSelectTouchCommandAt(67, 100) == CAT_SELECT_PREVIOUS);
    assert(catSelectTouchCommandAt(68, 100) == CAT_SELECT_NONE);
    assert(catSelectTouchCommandAt(187, 100) == CAT_SELECT_NONE);
    assert(catSelectTouchCommandAt(188, 100) == CAT_SELECT_NEXT);
    assert(catSelectTouchCommandAt(235, 100) == CAT_SELECT_NEXT);
    assert(catSelectTouchCommandAt(64, 165) == CAT_SELECT_BACK);
    assert(catSelectTouchCommandAt(192, 165) == CAT_SELECT_CONFIRM);
    assert(catSelectTouchCommandAt(-1, 100) == CAT_SELECT_NONE);
    return 0;
}
