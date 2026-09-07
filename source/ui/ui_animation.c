#include "ui_animation.h"

#include <stddef.h>
#include <limits.h>

unsigned int uiAnimationEase(UiEase ease, unsigned int progress)
{
    uint32_t t = progress > UI_ANIM_PROGRESS_ONE ? UI_ANIM_PROGRESS_ONE : progress;
    uint32_t inverse = UI_ANIM_PROGRESS_ONE - t;
    switch (ease) {
        case UI_EASE_QUAD_IN: return (t * t) >> 12;
        case UI_EASE_QUAD_OUT: return UI_ANIM_PROGRESS_ONE - ((inverse * inverse) >> 12);
        case UI_EASE_QUAD_IN_OUT:
            return t < 2048U ? (t * t) >> 11 :
                UI_ANIM_PROGRESS_ONE - ((inverse * inverse) >> 11);
        default: return t;
    }
}

static UiAnimPose normalized(UiAnimPose pose)
{
    if (pose.scale > UI_ANIM_SCALE_MAX) pose.scale = UI_ANIM_SCALE_MAX;
    if (pose.opacity > UI_ANIM_OPAQUE) pose.opacity = UI_ANIM_OPAQUE;
    return pose;
}

/* Signed division (not signed shifts) gives portable rounding toward zero. */
static int32_t interpolate(int32_t from, int32_t to, unsigned int progress)
{
    return from + (to - from) * (int32_t)progress / (int32_t)UI_ANIM_PROGRESS_ONE;
}

void uiAnimationRestart(UiAnimation *animation)
{
    if (animation == NULL) return;
    animation->elapsed = 0;
    animation->delay_left = animation->delay;
    animation->paused = false;
    animation->finished = animation->duration == 0 && animation->delay == 0;
    animation->value = animation->finished ? animation->to : animation->from;
}

void uiAnimationStart(UiAnimation *animation, UiAnimPose from, UiAnimPose to,
                      uint16_t frames, uint16_t delay, UiEase ease)
{
    if (animation == NULL) return;
    animation->from = normalized(from);
    animation->to = normalized(to);
    animation->duration = frames;
    animation->delay = delay;
    animation->ease = ease;
    uiAnimationRestart(animation);
}

void uiAnimationTick(UiAnimation *animation)
{
    unsigned int t;
    if (animation == NULL || animation->paused || animation->finished) return;
    if (animation->delay_left != 0) {
        --animation->delay_left;
        if (animation->delay_left != 0 || animation->duration != 0) return;
    }
    if (animation->elapsed < animation->duration) ++animation->elapsed;
    if (animation->elapsed == animation->duration) {
        animation->value = animation->to;
        animation->finished = true;
        return;
    }
    t = uiAnimationEase(animation->ease,
        ((uint32_t)animation->elapsed << 12) / animation->duration);
    animation->value.x = (int16_t)interpolate(animation->from.x, animation->to.x, t);
    animation->value.y = (int16_t)interpolate(animation->from.y, animation->to.y, t);
    animation->value.scale = (uint16_t)interpolate(animation->from.scale, animation->to.scale, t);
    animation->value.opacity = (uint8_t)interpolate(animation->from.opacity, animation->to.opacity, t);
}

void uiAnimationPause(UiAnimation *animation, bool paused)
{
    if (animation != NULL) animation->paused = paused;
}

bool uiAnimationFinished(const UiAnimation *animation)
{
    return animation == NULL || animation->finished;
}

static int16_t offsetPosition(int16_t position, int16_t offset)
{
    int32_t result = (int32_t)position + offset;
    if (result > INT16_MAX) return INT16_MAX;
    if (result < INT16_MIN) return INT16_MIN;
    return (int16_t)result;
}

void uiAnimationPreset(UiAnimation *animation, UiAnimPreset preset,
                       UiAnimPose visible, int16_t offset_x, int16_t offset_y,
                       uint16_t frames, uint16_t delay, UiEase ease)
{
    UiAnimPose hidden = visible;
    hidden.opacity = 0;
    if (preset == UI_ANIM_SLIDE_IN || preset == UI_ANIM_SLIDE_OUT) {
        hidden.x = offsetPosition(visible.x, offset_x);
        hidden.y = offsetPosition(visible.y, offset_y);
    }
    if (preset == UI_ANIM_FADE_OUT || preset == UI_ANIM_SLIDE_OUT)
        uiAnimationStart(animation, visible, hidden, frames, delay, ease);
    else
        uiAnimationStart(animation, hidden, visible, frames, delay, ease);
}
