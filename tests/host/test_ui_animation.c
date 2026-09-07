#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include "ui_animation.h"

int main(void)
{
    UiAnimation a;
    UiAnimPose from = { -100, 80, 256, 0 };
    UiAnimPose to = { 100, -80, 512, 31 };
    unsigned int curve;
    assert(uiAnimationEase(UI_EASE_QUAD_IN, 1024) == 256);
    assert(uiAnimationEase(UI_EASE_QUAD_OUT, 1024) == 1792);
    assert(uiAnimationEase(UI_EASE_QUAD_IN_OUT, 1024) == 512);
    assert(uiAnimationEase(UI_EASE_QUAD_IN_OUT, 3072) == 3584);
    for (curve = UI_EASE_LINEAR; curve <= UI_EASE_QUAD_IN_OUT; ++curve) {
        unsigned int t, previous = 0;
        for (t = 0; t <= 4096; ++t) {
            unsigned int value = uiAnimationEase((UiEase)curve, t);
            assert(value >= previous && value <= 4096);
            previous = value;
        }
        assert(previous == 4096);
        assert(uiAnimationEase((UiEase)curve, 0) == 0);
    }
    uiAnimationStart(&a, from, to, 4, 2, UI_EASE_LINEAR);
    assert(a.value.x == -100 && !uiAnimationFinished(&a));
    uiAnimationTick(&a);
    uiAnimationTick(&a);
    assert(a.value.x == -100);
    uiAnimationTick(&a);
    assert(a.value.x == -50 && a.value.y == 40 && a.value.scale == 320);
    uiAnimationPause(&a, true);
    uiAnimationTick(&a);
    assert(a.value.x == -50);
    uiAnimationPause(&a, false);
    uiAnimationTick(&a);
    assert(a.value.x == 0 && a.value.y == 0);
    uiAnimationTick(&a);
    uiAnimationTick(&a);
    assert(uiAnimationFinished(&a) && a.value.x == 100 && a.value.opacity == 31);
    uiAnimationTick(&a);
    assert(a.value.scale == 512);
    uiAnimationRestart(&a);
    assert(!uiAnimationFinished(&a) && a.value.x == -100);
    uiAnimationStart(&a, from, to, 0, 0, UI_EASE_LINEAR);
    assert(uiAnimationFinished(&a) && a.value.x == 100);
    uiAnimationStart(&a, from, to, 0, 1, UI_EASE_LINEAR);
    assert(!uiAnimationFinished(&a));
    uiAnimationTick(&a);
    assert(uiAnimationFinished(&a) && a.value.x == 100);
    from.x = INT16_MIN; to.x = INT16_MAX;
    to.scale = UINT16_MAX; to.opacity = 255;
    uiAnimationStart(&a, from, to, 2, 0, UI_EASE_LINEAR);
    uiAnimationTick(&a);
    assert(a.value.x == -1);
    uiAnimationTick(&a);
    assert(a.value.x == INT16_MAX && a.value.scale == 4096 && a.value.opacity == 31);
    to = (UiAnimPose){ 10, 20, 256, 31 };
    uiAnimationPreset(&a, UI_ANIM_SLIDE_IN, to, -30, 40, 2, 0, UI_EASE_QUAD_OUT);
    assert(a.value.x == -20 && a.value.y == 60 && a.value.opacity == 0);
    uiAnimationTick(&a); uiAnimationTick(&a);
    assert(a.value.x == 10 && a.value.y == 20 && a.value.opacity == 31);
    uiAnimationPreset(&a, UI_ANIM_FADE_OUT, to, 0, 0, 1, 0, UI_EASE_LINEAR);
    uiAnimationTick(&a);
    assert(a.value.opacity == 0 && a.value.x == 10);
    uiAnimationPreset(&a, UI_ANIM_SLIDE_OUT, to, 30, -40, 1, 0, UI_EASE_LINEAR);
    uiAnimationTick(&a);
    assert(a.value.x == 40 && a.value.y == -20 && a.value.opacity == 0);
    uiAnimationPreset(&a, UI_ANIM_FADE_IN, to, 0, 0, 1, 0, UI_EASE_LINEAR);
    assert(a.value.opacity == 0);
    uiAnimationTick(&a);
    assert(a.value.opacity == 31);
    assert(uiAnimationEase(UI_EASE_QUAD_IN, UINT_MAX) == 4096);
    assert(uiAnimationEase((UiEase)99, 1024) == 1024);
    uiAnimationStart(&a, from, to, UINT16_MAX, UINT16_MAX, UI_EASE_LINEAR);
    for (unsigned int i = 0; i < UINT16_MAX; ++i) uiAnimationTick(&a);
    assert(a.value.x == from.x && !uiAnimationFinished(&a));
    for (unsigned int i = 0; i < UINT16_MAX; ++i) uiAnimationTick(&a);
    assert(a.value.x == to.x && uiAnimationFinished(&a));
    uiAnimationPreset(&a, UI_ANIM_SLIDE_IN,
                       (UiAnimPose){INT16_MAX, INT16_MIN, 256, 31},
                       100, -100, 1, 0, UI_EASE_LINEAR);
    assert(a.value.x == INT16_MAX && a.value.y == INT16_MIN);
    puts("ui animation: OK");
    return 0;
}
