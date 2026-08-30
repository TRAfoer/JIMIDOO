#ifndef TEST_GL2D_H
#define TEST_GL2D_H

#include <stdint.h>

#ifndef __GNUC__
#define __attribute__(value)
#endif

typedef struct glImage {
    int width;
    int height;
    int u_off;
    int v_off;
    int textureID;
} glImage;

typedef int32_t s32;

#define GL_RGB256 1
#define GL_RGB8_A5 2
#define TEXGEN_TEXCOORD 2
#define GL_TEXTURE_COLOR0_TRANSPARENT 4
#define GL_FLIP_NONE (1 << 0)
#define GL_FLIP_H (1 << 2)
#define POLY_CULL_NONE 0
#define POLY_ALPHA(value) (value)
#define POLY_ID(value) ((value) << 8)
#define RGB15(red, green, blue) \
    ((uint16_t)((red) | ((green) << 5) | ((blue) << 10)))

int glLoadTileSet(glImage *sprite, int tile_width, int tile_height,
                  int bitmap_width, int bitmap_height, int type,
                  int size_x, int size_y, int parameters,
                  int palette_width, const void *palette,
                  const void *texture);
int glDeleteTextures(int count, int *texture_ids);
void glGenTextures(int count, int *texture_ids);
void glBindTexture(int target, int texture_id);
int glTexImageNtr2D(int type, int width, int height, int parameters,
                    const void *texture, const void *palette);
int glColorTableNtr(int count, const uint16_t *palette);
void glScreen2D(void);
void glBegin2D(void);
void glEnd2D(void);
void glFlush(int mode);
void glBoxFilledGradient(int x1, int y1, int x2, int y2,
                         uint16_t top_left, uint16_t bottom_left,
                         uint16_t bottom_right, uint16_t top_right);
void glBoxFilled(int x1, int y1, int x2, int y2, uint16_t color);
void glPolyFmt(int format);
void glColor(uint16_t color);
void glSprite(int x, int y, int flip, const glImage *image);
void glSpriteScaleXY(int x, int y, int scale_x, int scale_y, int flip,
                     const glImage *image);

#endif
