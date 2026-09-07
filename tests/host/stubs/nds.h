#ifndef TEST_NDS_H
#define TEST_NDS_H

#include <stdint.h>

#define KEY_SELECT (1U << 2)
#define KEY_A (1U << 0)
#define KEY_B (1U << 1)
#define KEY_START (1U << 3)
#define KEY_RIGHT (1U << 4)
#define KEY_LEFT (1U << 5)
#define KEY_UP (1U << 6)
#define KEY_DOWN (1U << 7)
#define KEY_R (1U << 8)
#define KEY_L (1U << 9)
#define RGB15(red, green, blue) \
    ((uint16_t)((red) | ((green) << 5) | ((blue) << 10)))
#define BIT(value) (1U << (value))
#define GL_TRANS_MANUALSORT 1
#define POWER_ALL_2D 1
#define POWER_3D_CORE 2
#define POWER_MATRIX 4
#define MODE_0_3D 1
#define MODE_5_2D 2
#define DISPLAY_BG2_ACTIVE 4
#define VRAM_A_TEXTURE_SLOT0 0
#define VRAM_B_TEXTURE_SLOT1 1
#define VRAM_C_SUB_BG_0x06200000 2
#define VRAM_D_TEXTURE_SLOT3 3
#define VRAM_E_TEX_PALETTE 4
#define BgType_Bmp16 0
#define BgSize_B16_256x256 0

void powerOn(int flags);
void lcdMainOnTop(void);
void videoSetMode(int mode);
void videoSetModeSub(int mode);
void vramSetBankA(int mode);
void vramSetBankB(int mode);
void vramSetBankC(int mode);
void vramSetBankD(int mode);
void vramSetBankE(int mode);
int bgInitSub(int layer, int type, int size, int map_base, int tile_base);
void *bgGetGfxPtr(int background);

void soundDisable(void);
void soundEnable(void);

static inline int enterCriticalSection(void)
{
    return 0;
}

static inline void leaveCriticalSection(int state)
{
    (void)state;
}

#endif
