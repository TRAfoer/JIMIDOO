#ifndef JIMIDOU_FONT_PROFILES_H
#define JIMIDOU_FONT_PROFILES_H

#include <stdint.h>

#define JIMIDOO_FONT_PROFILE_MAGIC UINT32_C(0x3150464A)
#define JIMIDOO_FONT_PROFILE_VERSION 1
#define JIMIDOO_FONT_PROFILE_HEADER_SIZE 32
#define JIMIDOO_FONT_PROFILE_RECORD_SIZE 16

typedef enum FontProfileId {
    FONT_PROFILE_GAME_ZH_CN,
    FONT_PROFILE_GAME_EN,
    FONT_PROFILE_DEBUG_ZH_CN,
    FONT_PROFILE_DEBUG_EN,
    FONT_PROFILE_COUNT,
    FONT_PROFILE_INVALID = FONT_PROFILE_COUNT
} FontProfileId;

typedef struct JimiDooFontProfileDescriptor {
    const char *path;
    uint16_t atlas_width;
    uint16_t atlas_height;
    uint16_t glyph_count;
} JimiDooFontProfileDescriptor;

static const JimiDooFontProfileDescriptor
jimidou_font_profiles[FONT_PROFILE_COUNT] = {
    [FONT_PROFILE_GAME_ZH_CN] = { "nitro:/fonts/jimidou_game_zh_cn.profile.bin", 1024, 128, 202 },
    [FONT_PROFILE_GAME_EN] = { "nitro:/fonts/jimidou_game_en.profile.bin", 1024, 128, 88 },
    [FONT_PROFILE_DEBUG_ZH_CN] = { "nitro:/fonts/jimidou_debug_zh_cn.profile.bin", 1024, 128, 168 },
    [FONT_PROFILE_DEBUG_EN] = { "nitro:/fonts/jimidou_debug_en.profile.bin", 1024, 128, 87 },
};

#define JIMIDOO_FONT_PROFILE_UI_ZH_CN FONT_PROFILE_GAME_ZH_CN
#define JIMIDOO_FONT_PROFILE_BATTLE_ZH_CN FONT_PROFILE_GAME_ZH_CN
#define JIMIDOO_FONT_PROFILE_UI_EN FONT_PROFILE_GAME_EN
#define JIMIDOO_FONT_PROFILE_BATTLE_EN FONT_PROFILE_GAME_EN
#define JIMIDOO_FONT_PROFILE_DEBUG_ZH_CN FONT_PROFILE_DEBUG_ZH_CN
#define JIMIDOO_FONT_PROFILE_DEBUG_EN FONT_PROFILE_DEBUG_EN

#endif
