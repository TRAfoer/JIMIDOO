#ifndef UI_ANIMATION_H
#define UI_ANIMATION_H

#include <stdbool.h>
#include <stdint.h>

#define UI_ANIM_SCALE_ONE 256U
#define UI_ANIM_SCALE_MAX 4096U
#define UI_ANIM_OPAQUE 31U
#define UI_ANIM_PROGRESS_ONE 4096U

typedef enum UiEase {
    UI_EASE_LINEAR, UI_EASE_QUAD_IN, UI_EASE_QUAD_OUT, UI_EASE_QUAD_IN_OUT
} UiEase;

typedef struct UiAnimPose {
    int16_t x, y;
    uint16_t scale;
    uint8_t opacity;
} UiAnimPose;

/* Scene-owned, zero-initializable. Do not edit fields during playback. */
typedef struct UiAnimation {
    UiAnimPose from, to, value;
    uint16_t duration, delay, elapsed, delay_left;
    UiEase ease;
    bool paused, finished;
} UiAnimation;

typedef enum UiAnimPreset {
    UI_ANIM_FADE_IN, UI_ANIM_FADE_OUT, UI_ANIM_SLIDE_IN, UI_ANIM_SLIDE_OUT
} UiAnimPreset;

/* Q12 input/output; out-of-range progress clamps, unknown easing is linear. */
unsigned int uiAnimationEase(UiEase ease, unsigned int progress);
void uiAnimationStart(UiAnimation *animation, UiAnimPose from, UiAnimPose to,
                      uint16_t frames, uint16_t delay, UiEase ease);
void uiAnimationTick(UiAnimation *animation);
void uiAnimationPause(UiAnimation *animation, bool paused);
void uiAnimationRestart(UiAnimation *animation);
bool uiAnimationFinished(const UiAnimation *animation);
/* Offset is relative to the visible pose; slides also fade. */
void uiAnimationPreset(UiAnimation *animation, UiAnimPreset preset,
                       UiAnimPose visible, int16_t offset_x, int16_t offset_y,
                       uint16_t frames, uint16_t delay, UiEase ease);

#endif
