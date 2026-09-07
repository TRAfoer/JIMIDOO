#include <assert.h>
#include <stddef.h>
#include "ui_animation_draw.h"

static int draws, last_x, last_y, last_w, last_h, last_alpha, last_poly;
static bool last_sub;
void graphicsTextDrawTopAlpha(int x,int y,unsigned int s,uint16_t c,const char *t,unsigned int a)
{ (void)c;(void)t;++draws;last_x=x;last_y=y;last_w=(int)s;last_alpha=(int)a;last_sub=false; }
void graphicsTextDrawSubAlpha(int x,int y,unsigned int s,uint16_t c,const char *t,unsigned int a)
{ graphicsTextDrawTopAlpha(x,y,s,c,t,a);last_sub=true; }
void graphicsTopFillRectAlpha(int x,int y,int w,int h,uint16_t c,unsigned int a)
{ (void)c;++draws;last_x=x;last_y=y;last_w=w;last_h=h;last_alpha=(int)a;last_sub=false; }
void graphicsSubFillRectAlpha(int x,int y,int w,int h,uint16_t c,unsigned int a)
{ graphicsTopFillRectAlpha(x,y,w,h,c,a);last_sub=true; }
void catTextureDrawScaledAlpha(CatId cat,CatAction action,int x,int y,bool flip,unsigned int s,unsigned int a)
{ (void)cat;(void)action;(void)flip;graphicsTextDrawTopAlpha(x,y,s,0,NULL,a); }
void glPolyFmt(int format) { last_poly=format; }
void glColor(uint16_t color) { (void)color; }
void glSpriteScaleXY(int x,int y,int sx,int sy,int flip,const glImage *image)
{ (void)flip;(void)image;++draws;last_x=x;last_y=y;last_w=sx;last_h=sy;last_alpha=last_poly & 31; }

int main(void)
{
    UiAnimation a = {0};
    glImage image = {16, 8, 0, 0, 2};
    a.value = (UiAnimPose){-10, 20, 128, 16};
    uiAnimationDrawText(&a, UI_ANIM_SUB, 0, "test");
    assert(draws == 1 && last_sub && last_x == -10 && last_y == 20 && last_w == 128 && last_alpha == 16);
    uiAnimationDrawRect(&a, UI_ANIM_TOP, 20, 10, 0);
    assert(!last_sub && last_w == 10 && last_h == 5);
    uiAnimationDrawTexture(&a, &image, true);
    assert(last_x == -2 && last_y == 20 && last_w == -2048 && last_h == 2048 && last_alpha == 16);
    assert((last_poly & 31) == 31);
    uiAnimationDrawCat(&a, CAT_ORANGE, CAT_ACTION_IDLE, false);
    assert(last_x == -10 && last_w == 128 && last_alpha == 16);
    draws = 0; a.value.opacity = 0;
    uiAnimationDrawText(&a, UI_ANIM_TOP, 0, "test");
    uiAnimationDrawRect(&a, UI_ANIM_SUB, 10, 10, 0);
    uiAnimationDrawTexture(&a, &image, false);
    uiAnimationDrawCat(&a, CAT_ORANGE, CAT_ACTION_IDLE, false);
    assert(draws == 0);
    uiAnimationDrawText(NULL, UI_ANIM_TOP, 0, "test");
    return 0;
}
