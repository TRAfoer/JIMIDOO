#include "ui_animation_draw.h"
#include "graphics_opacity.h"
#include <stddef.h>

static bool visible(const UiAnimation *animation)
{
    return animation != NULL && animation->value.opacity != 0 &&
        animation->value.scale != 0;
}

void uiAnimationDrawText(const UiAnimation *animation, UiAnimScreen screen,
                          uint16_t color, const char *text)
{
    if (!visible(animation)) return;
    const UiAnimPose *p = &animation->value;
    if (screen == UI_ANIM_TOP)
        graphicsTextDrawTopAlpha(p->x, p->y, p->scale, color, text, p->opacity);
    else if (screen == UI_ANIM_SUB)
        graphicsTextDrawSubAlpha(p->x, p->y, p->scale, color, text, p->opacity);
}

void uiAnimationDrawRect(const UiAnimation *animation, UiAnimScreen screen,
                          uint16_t width, uint16_t height, uint16_t color)
{
    if (!visible(animation)) return;
    const UiAnimPose *p = &animation->value;
    int w = (int)((uint32_t)width * p->scale / UI_ANIM_SCALE_ONE);
    int h = (int)((uint32_t)height * p->scale / UI_ANIM_SCALE_ONE);
    if (screen == UI_ANIM_TOP)
        graphicsTopFillRectAlpha(p->x, p->y, w, h, color, p->opacity);
    else if (screen == UI_ANIM_SUB)
        graphicsSubFillRectAlpha(p->x, p->y, w, h, color, p->opacity);
}

void uiAnimationDrawTexture(const UiAnimation *animation, const glImage *image,
                             bool horizontal_flip)
{
    if (!visible(animation) || image == NULL || image->width <= 0 ||
        image->height <= 0 || image->textureID < 0) return;
    const UiAnimPose *p = &animation->value;
    int x = p->x;
    int scale_x = (int)p->scale << 4;
    if (horizontal_flip) {
        x += (int)((uint32_t)image->width * p->scale / UI_ANIM_SCALE_ONE);
        scale_x = -scale_x;
    }
    if (!graphicsOpacityBegin(p->opacity, true)) return;
    glColor(RGB15(31, 31, 31));
    glSpriteScaleXY(x, p->y, scale_x, (int)p->scale << 4, GL_FLIP_NONE, image);
    graphicsOpacityEnd();
}

void uiAnimationDrawCat(const UiAnimation *animation, CatId cat,
                         CatAction action, bool horizontal_flip)
{
    if (!visible(animation)) return;
    const UiAnimPose *p = &animation->value;
    catTextureDrawScaledAlpha(cat, action, p->x, p->y, horizontal_flip,
                              p->scale, p->opacity);
}
