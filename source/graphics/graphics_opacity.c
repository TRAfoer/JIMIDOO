#include "graphics_opacity.h"
#include <gl2d.h>

static unsigned int next_polygon_id = 2;

void graphicsOpacityFrameBegin(void)
{
    next_polygon_id = 2;
}

unsigned int graphicsTopAlphaDrawsRemaining(void)
{
    return 62U - next_polygon_id;
}

bool graphicsOpacityBegin(unsigned int opacity, bool per_pixel_alpha)
{
    unsigned int id = 0;
    if (opacity == 0U) return false;
    if (opacity > 31U) opacity = 31U;
    if (opacity < 31U || per_pixel_alpha) {
        if (next_polygon_id == 62U) return false;
        id = next_polygon_id++;
    }
    glPolyFmt(POLY_ALPHA(opacity) | POLY_CULL_NONE | POLY_ID(id));
    return true;
}

void graphicsOpacityEnd(void)
{
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1));
    glColor(RGB15(31, 31, 31));
}
