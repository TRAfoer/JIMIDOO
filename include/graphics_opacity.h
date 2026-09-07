#ifndef GRAPHICS_OPACITY_H
#define GRAPHICS_OPACITY_H

#include <stdbool.h>

/* Internal gl2d state helpers. IDs 2..61 are reserved for these draws;
 * 0/1 are legacy opaque draws, 62 is dim overlay, 63 is clear plane.
 * Exhaustion skips further translucent draws until the next frame. */
void graphicsOpacityFrameBegin(void);
bool graphicsOpacityBegin(unsigned int opacity, bool per_pixel_alpha);
void graphicsOpacityEnd(void);
unsigned int graphicsTopAlphaDrawsRemaining(void);

#endif
