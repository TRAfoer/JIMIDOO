#ifndef UI_ANIMATION_DRAW_H
#define UI_ANIMATION_DRAW_H

#include <gl2d.h>
#include "graphics_service.h"
#include "ui_animation.h"

typedef enum UiAnimScreen { UI_ANIM_TOP, UI_ANIM_SUB } UiAnimScreen;

/* Drawing never ticks the animation or loads resources. X/Y are top-left;
 * text metrics/bearings retain the existing graphicsTextDraw semantics.
 * Rect width/height are unscaled pixels. Texture handles must remain resident.
 * Subscreen callers must restore the background before each animated frame. */
void uiAnimationDrawText(const UiAnimation *animation, UiAnimScreen screen,
                          uint16_t color, const char *text);
void uiAnimationDrawRect(const UiAnimation *animation, UiAnimScreen screen,
                          uint16_t width, uint16_t height, uint16_t color);
void uiAnimationDrawTexture(const UiAnimation *animation, const glImage *image,
                             bool horizontal_flip);
void uiAnimationDrawCat(const UiAnimation *animation, CatId cat,
                         CatAction action, bool horizontal_flip);

#endif
