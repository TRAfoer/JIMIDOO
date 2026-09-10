#ifndef JIMIDOO_SCENE_FONT_PROFILE_H
#define JIMIDOO_SCENE_FONT_PROFILE_H

#include "generated/jimidou_font_profiles.h"
#include "scene_font_manifest.h"

FontProfileId sceneFontProfileResolve(SceneId scene, Language language,
                                      const SceneFontContext *context);

#endif
