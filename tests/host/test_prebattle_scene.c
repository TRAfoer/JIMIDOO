#include <assert.h>
#include <nds.h>
#include "prebattle_scene.h"

int main(void)
{
    assert(prebattleCommandForKeys(KEY_A) == PREBATTLE_START);
    assert(prebattleCommandForKeys(KEY_B) == PREBATTLE_BACK);
    assert(prebattleTouchCommandAt(64, 165) == PREBATTLE_BACK);
    assert(prebattleTouchCommandAt(192, 165) == PREBATTLE_START);
    assert(prebattleTouchCommandAt(100, 80) == PREBATTLE_NONE);
    return 0;
}
