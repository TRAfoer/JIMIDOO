#ifndef JIMIDOO_FONT_PROFILE_H
#define JIMIDOO_FONT_PROFILE_H

#include <stddef.h>

#include "font_cache.h"
#include "generated/jimidou_font_profiles.h"

typedef enum FontProfileLoadStatus {
    FONT_PROFILE_LOAD_OK,
    FONT_PROFILE_LOAD_INVALID_ARGUMENT,
    FONT_PROFILE_LOAD_OPEN_ERROR,
    FONT_PROFILE_LOAD_FORMAT_ERROR,
    FONT_PROFILE_LOAD_SHORT_READ,
    FONT_PROFILE_LOAD_CAPACITY_ERROR,
    FONT_PROFILE_LOAD_CHECKSUM_ERROR
} FontProfileLoadStatus;

typedef void (*FontProfileProgressCallback)(unsigned int loaded,
                                            unsigned int total,
                                            void *context);

FontProfileLoadStatus fontProfileLoad(
    const JimiDooFontProfileDescriptor *descriptor,
    FontCache *cache, uint8_t *pixels, size_t pixel_capacity,
    FontProfileProgressCallback callback, void *context);

#endif
