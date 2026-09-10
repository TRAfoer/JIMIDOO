SHELL := powershell.exe
.SHELLFLAGS := -NoProfile -Command
HOST_TOOL_RESOLVER := resolve_host_tool.ps1
VCVARS ?= $(strip $(shell powershell.exe -NoProfile -ExecutionPolicy Bypass -File "$(HOST_TOOL_RESOLVER)" -Tool VcVars))
PYTHON ?= $(strip $(shell powershell.exe -NoProfile -ExecutionPolicy Bypass -File "$(HOST_TOOL_RESOLVER)" -Tool Python))

ifeq ($(strip $(VCVARS)),)
$(error Unable to discover cl.exe or vcvars64.bat; set VCVARS on the command line)
endif
ifeq ($(strip $(PYTHON)),)
$(error Unable to discover Python 3; set PYTHON on the command line)
endif

MSVC_SETUP = $(if $(filter __PATH__,$(VCVARS)),,call "$(VCVARS)" >nul && )

TESTS := test_transition_profile.exe test_font_profile.exe test_scene_font_profile.exe test_ui_animation_draw.exe test_ui_animation.exe test_config.exe test_fighter_config.exe test_progression.exe test_progression_flow.exe test_progression_layout.exe test_buff_reward.exe test_save_codec.exe test_save_service.exe test_buff_select_scene.exe test_buff_select_scene_draw.exe test_choice_selector.exe test_choice_selector_view.exe test_cat_selection.exe test_cat_select_scene.exe test_cat_select_scene_draw.exe test_crisis_select_scene.exe test_crisis_select_scene_draw.exe test_prebattle_scene.exe test_prebattle_scene_draw.exe test_loading_scene.exe test_scene_font_manifest.exe test_localization.exe test_audio_service.exe test_music_stream.exe test_texture_ids.exe test_texture_cache.exe test_battle_background.exe test_font_layout.exe test_font_cache.exe test_font_catalog.exe test_font_catalog_verify.exe test_scene_init.exe test_title_scene_draw.exe test_debug_scene.exe test_debug_scene_draw.exe test_battle.exe test_ai.exe test_ai_policy.exe test_ai_brain.exe test_touch_layout.exe test_battle_scene_policy.exe test_battle_animation.exe
empty :=
space := $(empty) $(empty)
comma := ,
TESTS_PS := $(subst $(space),$(comma),$(strip $(TESTS)))

.PHONY: all clean host-test test_localization test_battle test_ai test_ai_brain test_touch_layout test_battle_scene_policy test_battle_animation

all: host-test

host-test: $(TESTS)
	./test_transition_profile.exe
	./test_font_profile.exe
	./test_scene_font_profile.exe
	./test_ui_animation_draw.exe
	./test_ui_animation.exe
	./test_config.exe
	./test_fighter_config.exe
	./test_progression.exe
	./test_progression_flow.exe
	./test_progression_layout.exe
	./test_buff_reward.exe
	./test_save_codec.exe
	./test_save_service.exe
	./test_buff_select_scene.exe
	./test_buff_select_scene_draw.exe
	./test_choice_selector.exe
	./test_choice_selector_view.exe
	./test_cat_selection.exe
	./test_cat_select_scene.exe
	./test_cat_select_scene_draw.exe
	./test_crisis_select_scene.exe
	./test_crisis_select_scene_draw.exe
	./test_prebattle_scene.exe
	./test_prebattle_scene_draw.exe
	./test_loading_scene.exe
	./test_scene_font_manifest.exe
	./test_localization.exe
	./test_audio_service.exe
	./test_music_stream.exe
	./test_texture_ids.exe
	./test_texture_cache.exe
	./test_battle_background.exe
	./test_font_layout.exe
	./test_font_cache.exe
	./test_font_catalog.exe
	./test_font_catalog_verify.exe
	./test_scene_init.exe
	./test_title_scene_draw.exe
	./test_debug_scene.exe
	./test_debug_scene_draw.exe
	./test_battle.exe
	./test_ai.exe
	./test_ai_policy.exe
	./test_ai_brain.exe
	./test_touch_layout.exe
	./test_battle_scene_policy.exe
	./test_battle_animation.exe
	& "$(PYTHON)" test_font_assets.py
	& "$(PYTHON)" test_font_profile_assets.py
	& "$(PYTHON)" test_font_runtime_assets.py
	& "$(PYTHON)" test_glyph_catalog.py
	& "$(PYTHON)" test_asset_manifest.py
	& "$(PYTHON)" test_battle_background_assets.py
	& "$(PYTHON)" test_battle_render_contract.py
	& "$(PYTHON)" test_asset_dependencies.py
	& "$(PYTHON)" test_rom_build_contracts.py
	& "$(PYTHON)" test_selection_flow_contract.py
	& "$(PYTHON)" test_font_transition_contract.py
	powershell.exe -NoProfile -ExecutionPolicy Bypass -File test_host_tool_discovery.ps1
	powershell.exe -NoProfile -ExecutionPolicy Bypass -File test_audio_assets.ps1

test_localization: test_localization.exe
	./test_localization.exe

test_transition_profile.exe: test_transition_profile.c ../../include/transition_profile.h ../../source/diagnostics/transition_profile.c
	$$env:TEMP = (Get-Location).Path; $$env:TMP = $$env:TEMP; cmd.exe /c '$(MSVC_SETUP)cl.exe /nologo /std:c11 /W4 /WX /DJIMIDOO_PROFILE_TRANSITIONS /I../../include test_transition_profile.c ../../source/diagnostics/transition_profile.c /Fe:$@'

test_font_profile.exe: test_font_profile.c ../../include/font_profile.h ../../source/graphics/font_profile.c ../../include/generated/jimidou_font_profiles.h ../../include/font_cache.h
	$$env:TEMP = (Get-Location).Path; $$env:TMP = $$env:TEMP; cmd.exe /c '$(MSVC_SETUP)cl.exe /nologo /std:c11 /W4 /WX /D_CRT_SECURE_NO_WARNINGS /DJIMIDOO_VERIFY_FONT_PAYLOADS /DFONT_PROFILE_TEST_FOPEN=fontProfileTestFopen /DFONT_PROFILE_TEST_FREAD=fontProfileTestFread /I../../include test_font_profile.c ../../source/graphics/font_profile.c /Fe:$@'

test_scene_font_profile.exe: test_scene_font_profile.c ../../include/scene_font_profile.h ../../source/ui/scene_font_profile.c ../../source/ui/scene_font_manifest.c ../../source/graphics/font_profile.c ../../source/graphics/font_cache.c ../../source/graphics/font_layout.c ../../source/localization/localization.c ../../source/localization/strings_zh_cn.c ../../source/localization/strings_en.c
	$$env:TEMP = (Get-Location).Path; $$env:TMP = $$env:TEMP; cmd.exe /c '$(MSVC_SETUP)cl.exe /nologo /std:c11 /utf-8 /W4 /WX /D_CRT_SECURE_NO_WARNINGS /I../../include test_scene_font_profile.c ../../source/ui/scene_font_profile.c ../../source/ui/scene_font_manifest.c ../../source/graphics/font_profile.c ../../source/graphics/font_cache.c ../../source/graphics/font_layout.c ../../source/localization/localization.c ../../source/localization/strings_zh_cn.c ../../source/localization/strings_en.c /Fe:$@'

test_config.exe: test_config.c ../../include/game_config.h
	$$env:TEMP = (Get-Location).Path; $$env:TMP = $$env:TEMP; cmd.exe /c '$(MSVC_SETUP)cl.exe /nologo /std:c11 /W4 /WX /I../../include $< /Fe:$@'

test_fighter_config.exe: test_fighter_config.c ../../include/fighter_config.h ../../include/game_config.h ../../include/battle.h ../../source/battle/fighter_config.c
	$$env:TEMP = (Get-Location).Path; $$env:TMP = $$env:TEMP; cmd.exe /c '$(MSVC_SETUP)cl.exe /nologo /std:c11 /W4 /WX /I../../include test_fighter_config.c ../../source/battle/fighter_config.c /Fe:$@'

test_progression.exe: test_progression.c ../../include/progression.h ../../include/fighter_config.h ../../include/game_config.h ../../include/battle.h ../../source/progression/progression.c ../../source/battle/fighter_config.c
	$$env:TEMP = (Get-Location).Path; $$env:TMP = $$env:TEMP; cmd.exe /c '$(MSVC_SETUP)cl.exe /nologo /std:c11 /W4 /WX /I../../include test_progression.c ../../source/progression/progression.c ../../source/battle/fighter_config.c /Fe:$@'

test_progression_flow.exe: test_progression_flow.c ../../include/progression_flow.h ../../include/progression.h ../../include/battle_scene.h ../../source/progression/progression_flow.c ../../source/progression/progression.c ../../source/battle/fighter_config.c
	$$env:TEMP = (Get-Location).Path; $$env:TMP = $$env:TEMP; cmd.exe /c '$(MSVC_SETUP)cl.exe /nologo /std:c11 /W4 /WX /I../../include test_progression_flow.c ../../source/progression/progression_flow.c ../../source/progression/progression.c ../../source/battle/fighter_config.c /Fe:$@'

test_progression_layout.exe: test_progression_layout.c ../../include/prebattle_scene.h ../../include/font_layout.h ../../include/font_cache.h ../../include/localization.h ../../source/ui/prebattle_format.c ../../source/progression/progression.c ../../source/battle/fighter_config.c ../../source/ui/cat_selection.c ../../source/ui/cat_selector.c ../../source/ui/choice_selector.c ../../source/battle/battle_rng.c ../../source/graphics/font_layout.c ../../source/graphics/font_cache.c ../../source/localization/localization.c ../../source/localization/strings_zh_cn.c ../../source/localization/strings_en.c
	$$env:TEMP = (Get-Location).Path; $$env:TMP = $$env:TEMP; cmd.exe /c '$(MSVC_SETUP)cl.exe /nologo /std:c11 /utf-8 /W4 /WX /I../../include test_progression_layout.c ../../source/ui/prebattle_format.c ../../source/progression/progression.c ../../source/battle/fighter_config.c ../../source/ui/cat_selection.c ../../source/ui/cat_selector.c ../../source/ui/choice_selector.c ../../source/battle/battle_rng.c ../../source/graphics/font_layout.c ../../source/graphics/font_cache.c ../../source/localization/localization.c ../../source/localization/strings_zh_cn.c ../../source/localization/strings_en.c /Fe:$@'

test_buff_reward.exe: test_buff_reward.c ../../include/buff_reward.h ../../include/progression.h ../../include/battle_rng.h ../../source/progression/buff_reward.c ../../source/progression/progression.c ../../source/battle/fighter_config.c ../../source/battle/battle_rng.c
	$$env:TEMP = (Get-Location).Path; $$env:TMP = $$env:TEMP; cmd.exe /c '$(MSVC_SETUP)cl.exe /nologo /std:c11 /W4 /WX /I../../include test_buff_reward.c ../../source/progression/buff_reward.c ../../source/progression/progression.c ../../source/battle/fighter_config.c ../../source/battle/battle_rng.c /Fe:$@'

test_save_codec.exe: test_save_codec.c ../../include/save_service.h ../../include/progression.h ../../include/localization.h ../../source/save/save_codec.c
	$$env:TEMP = (Get-Location).Path; $$env:TMP = $$env:TEMP; cmd.exe /c '$(MSVC_SETUP)cl.exe /nologo /std:c11 /W4 /WX /I../../include test_save_codec.c ../../source/save/save_codec.c /Fe:$@'

test_save_service.exe: test_save_service.c ../../include/save_service.h ../../include/progression.h ../../include/localization.h ../../source/save/save_codec.c ../../source/save/save_service.c
	$$env:TEMP = (Get-Location).Path; $$env:TMP = $$env:TEMP; cmd.exe /c '$(MSVC_SETUP)cl.exe /nologo /std:c11 /W4 /WX /D_CRT_SECURE_NO_WARNINGS /I../../include test_save_service.c ../../source/save/save_codec.c ../../source/save/save_service.c /Fe:$@'

test_buff_select_scene.exe: test_buff_select_scene.c ../../include/buff_select_scene.h ../../include/buff_reward.h ../../source/ui/buff_select_scene.c ../../source/progression/buff_reward.c ../../source/progression/progression.c ../../source/battle/fighter_config.c ../../source/battle/battle_rng.c stubs/nds.h
	$$env:TEMP = (Get-Location).Path; $$env:TMP = $$env:TEMP; cmd.exe /c '$(MSVC_SETUP)cl.exe /nologo /std:c11 /W4 /WX /Istubs /I../../include test_buff_select_scene.c ../../source/ui/buff_select_scene.c ../../source/progression/buff_reward.c ../../source/progression/progression.c ../../source/battle/fighter_config.c ../../source/battle/battle_rng.c /Fe:$@'

test_buff_select_scene_draw.exe: test_buff_select_scene_draw.c ../../include/buff_select_scene.h ../../include/graphics_service.h ../../source/ui/buff_select_scene_view.c ../../source/progression/buff_reward.c ../../source/progression/progression.c ../../source/battle/fighter_config.c ../../source/battle/battle_rng.c stubs/nds.h
	$$env:TEMP = (Get-Location).Path; $$env:TMP = $$env:TEMP; cmd.exe /c '$(MSVC_SETUP)cl.exe /nologo /std:c11 /W4 /WX /Istubs /I../../include test_buff_select_scene_draw.c ../../source/ui/buff_select_scene_view.c ../../source/progression/buff_reward.c ../../source/progression/progression.c ../../source/battle/fighter_config.c ../../source/battle/battle_rng.c /Fe:$@'

test_choice_selector.exe: test_choice_selector.c ../../include/choice_selector.h ../../source/ui/choice_selector.c
	$$env:TEMP = (Get-Location).Path; $$env:TMP = $$env:TEMP; cmd.exe /c '$(MSVC_SETUP)cl.exe /nologo /std:c11 /W4 /WX /I../../include test_choice_selector.c ../../source/ui/choice_selector.c /Fe:$@'

test_choice_selector_view.exe: test_choice_selector_view.c ../../include/choice_selector_view.h ../../include/graphics_service.h ../../source/ui/choice_selector_input.c ../../source/ui/choice_selector_view.c
	$$env:TEMP = (Get-Location).Path; $$env:TMP = $$env:TEMP; cmd.exe /c '$(MSVC_SETUP)cl.exe /nologo /std:c11 /W4 /WX /Istubs /I../../include test_choice_selector_view.c ../../source/ui/choice_selector_input.c ../../source/ui/choice_selector_view.c /Fe:$@'

test_cat_selection.exe: test_cat_selection.c ../../include/cat_selector.h ../../include/cat_selection.h ../../include/choice_selector.h ../../include/battle_rng.h ../../source/ui/cat_selector.c ../../source/ui/cat_selection.c ../../source/ui/choice_selector.c ../../source/battle/battle_rng.c
	$$env:TEMP = (Get-Location).Path; $$env:TMP = $$env:TEMP; cmd.exe /c '$(MSVC_SETUP)cl.exe /nologo /std:c11 /W4 /WX /I../../include test_cat_selection.c ../../source/ui/cat_selector.c ../../source/ui/cat_selection.c ../../source/ui/choice_selector.c ../../source/battle/battle_rng.c /Fe:$@'

test_cat_select_scene.exe: test_cat_select_scene.c ../../include/cat_select_scene.h ../../source/ui/cat_select_scene.c ../../source/ui/choice_selector_input.c stubs/nds.h
	$$env:TEMP = (Get-Location).Path; $$env:TMP = $$env:TEMP; cmd.exe /c '$(MSVC_SETUP)cl.exe /nologo /std:c11 /W4 /WX /Istubs /I../../include test_cat_select_scene.c ../../source/ui/cat_select_scene.c ../../source/ui/choice_selector_input.c /Fe:$@'

test_cat_select_scene_draw.exe: test_cat_select_scene_draw.c ../../include/cat_select_scene.h ../../source/ui/cat_select_scene_view.c ../../source/ui/choice_selector_view.c stubs/nds.h
	$$env:TEMP = (Get-Location).Path; $$env:TMP = $$env:TEMP; cmd.exe /c '$(MSVC_SETUP)cl.exe /nologo /std:c11 /W4 /WX /Istubs /I../../include test_cat_select_scene_draw.c ../../source/ui/cat_select_scene_view.c ../../source/ui/choice_selector_view.c /Fe:$@'

test_crisis_select_scene.exe: test_crisis_select_scene.c ../../include/crisis_select_scene.h ../../include/progression.h ../../source/ui/crisis_select_scene.c ../../source/progression/progression.c ../../source/battle/fighter_config.c stubs/nds.h
	$$env:TEMP = (Get-Location).Path; $$env:TMP = $$env:TEMP; cmd.exe /c '$(MSVC_SETUP)cl.exe /nologo /std:c11 /W4 /WX /Istubs /I../../include test_crisis_select_scene.c ../../source/ui/crisis_select_scene.c ../../source/progression/progression.c ../../source/battle/fighter_config.c /Fe:$@'

test_crisis_select_scene_draw.exe: test_crisis_select_scene_draw.c ../../include/crisis_select_scene.h ../../include/graphics_service.h ../../include/localization.h ../../source/ui/crisis_select_scene_view.c ../../source/ui/cat_selection.c ../../source/ui/cat_selector.c ../../source/ui/choice_selector.c ../../source/battle/battle_rng.c stubs/nds.h
	$$env:TEMP = (Get-Location).Path; $$env:TMP = $$env:TEMP; cmd.exe /c '$(MSVC_SETUP)cl.exe /nologo /std:c11 /W4 /WX /Istubs /I../../include test_crisis_select_scene_draw.c ../../source/ui/crisis_select_scene_view.c ../../source/ui/cat_selection.c ../../source/ui/cat_selector.c ../../source/ui/choice_selector.c ../../source/battle/battle_rng.c /Fe:$@'

test_prebattle_scene.exe: test_prebattle_scene.c ../../include/prebattle_scene.h ../../source/ui/prebattle_scene.c stubs/nds.h
	$$env:TEMP = (Get-Location).Path; $$env:TMP = $$env:TEMP; cmd.exe /c '$(MSVC_SETUP)cl.exe /nologo /std:c11 /W4 /WX /Istubs /I../../include test_prebattle_scene.c ../../source/ui/prebattle_scene.c /Fe:$@'

test_prebattle_scene_draw.exe: test_prebattle_scene_draw.c ../../include/prebattle_scene.h ../../source/ui/prebattle_scene_view.c ../../source/ui/prebattle_format.c ../../source/progression/progression.c ../../source/battle/fighter_config.c ../../source/ui/cat_selection.c ../../source/ui/cat_selector.c ../../source/ui/choice_selector.c ../../source/battle/battle_rng.c stubs/nds.h
	$$env:TEMP = (Get-Location).Path; $$env:TMP = $$env:TEMP; cmd.exe /c '$(MSVC_SETUP)cl.exe /nologo /std:c11 /W4 /WX /Istubs /I../../include test_prebattle_scene_draw.c ../../source/ui/prebattle_scene_view.c ../../source/ui/prebattle_format.c ../../source/progression/progression.c ../../source/battle/fighter_config.c ../../source/ui/cat_selection.c ../../source/ui/cat_selector.c ../../source/ui/choice_selector.c ../../source/battle/battle_rng.c /Fe:$@'

test_loading_scene.exe: test_loading_scene.c ../../include/loading_scene.h ../../source/ui/loading_scene.c ../../source/localization/localization.c ../../source/localization/strings_zh_cn.c ../../source/localization/strings_en.c stubs/nds.h
	$$env:TEMP = (Get-Location).Path; $$env:TMP = $$env:TEMP; cmd.exe /c '$(MSVC_SETUP)cl.exe /nologo /std:c11 /utf-8 /W4 /WX /Istubs /I../../include test_loading_scene.c ../../source/ui/loading_scene.c ../../source/localization/localization.c ../../source/localization/strings_zh_cn.c ../../source/localization/strings_en.c /Fe:$@'

test_scene_font_manifest.exe: test_scene_font_manifest.c ../../include/scene_font_manifest.h ../../source/ui/scene_font_manifest.c ../../source/graphics/font_catalog.c ../../source/graphics/font_cache.c ../../source/graphics/font_layout.c ../../source/localization/localization.c ../../source/localization/strings_zh_cn.c ../../source/localization/strings_en.c
	$$env:TEMP = (Get-Location).Path; $$env:TMP = $$env:TEMP; cmd.exe /c '$(MSVC_SETUP)cl.exe /nologo /std:c11 /utf-8 /W4 /WX /D_CRT_SECURE_NO_WARNINGS /I../../include test_scene_font_manifest.c ../../source/ui/scene_font_manifest.c ../../source/graphics/font_catalog.c ../../source/graphics/font_cache.c ../../source/graphics/font_layout.c ../../source/localization/localization.c ../../source/localization/strings_zh_cn.c ../../source/localization/strings_en.c /Fe:$@'

test_localization.exe: test_localization.c ../../include/game_terms.h ../../include/localization.h ../../source/localization/localization.c ../../source/localization/strings_zh_cn.c ../../source/localization/strings_en.c
	$$env:TEMP = (Get-Location).Path; $$env:TMP = $$env:TEMP; cmd.exe /c '$(MSVC_SETUP)cl.exe /nologo /std:c11 /utf-8 /W4 /WX /I../../include test_localization.c ../../source/localization/localization.c ../../source/localization/strings_zh_cn.c ../../source/localization/strings_en.c /Fe:$@'

test_audio_service.exe: test_audio_service.c ../../include/audio_service.h ../../source/audio/audio_service.c stubs/filesystem.h stubs/maxmod9.h stubs/nds.h stubs/soundbank.h
	$$env:TEMP = (Get-Location).Path; $$env:TMP = $$env:TEMP; cmd.exe /c '$(MSVC_SETUP)cl.exe /nologo /std:c11 /W4 /WX /Drand=testRand /Istubs /I../../include test_audio_service.c ../../source/audio/audio_service.c /Fe:$@'

test_music_stream.exe: test_music_stream.c ../../include/audio_service.h ../../source/audio/music_stream.c stubs/maxmod9.h stubs/nds.h
	$$env:TEMP = (Get-Location).Path; $$env:TMP = $$env:TEMP; cmd.exe /c '$(MSVC_SETUP)cl.exe /nologo /std:c11 /W4 /WX /D_CRT_SECURE_NO_WARNINGS /Dfopen=testFopen /Istubs /I../../include test_music_stream.c ../../source/audio/music_stream.c /Fe:$@'

test_texture_ids.exe: test_texture_ids.c ../../include/graphics_service.h ../../include/font_layout.h ../../include/generated/jimidou_glyph_format.h ../../include/game_config.h
	$$env:TEMP = (Get-Location).Path; $$env:TMP = $$env:TEMP; cmd.exe /c '$(MSVC_SETUP)cl.exe /nologo /std:c11 /W4 /WX /I../../include $< /Fe:$@'

test_texture_cache.exe: test_texture_cache.c ../../include/graphics_opacity.h ../../include/graphics_service.h ../../source/graphics/cat_textures.c ../../source/graphics/graphics_opacity.c stubs/gl2d.h
	$$env:TEMP = (Get-Location).Path; $$env:TMP = $$env:TEMP; cmd.exe /c '$(MSVC_SETUP)cl.exe /nologo /std:c11 /W4 /WX /Dfopen=testFopen /Istubs /I../../include test_texture_cache.c ../../source/graphics/cat_textures.c ../../source/graphics/graphics_opacity.c /Fe:$@'

test_battle_background.exe: test_battle_background.c ../../source/graphics/battle_background.c stubs/gl2d.h
	$$env:TEMP = (Get-Location).Path; $$env:TMP = $$env:TEMP; cmd.exe /c '$(MSVC_SETUP)cl.exe /nologo /std:c11 /W4 /WX /Dfopen=testFopen /Istubs /I../../include test_battle_background.c ../../source/graphics/battle_background.c /Fe:$@'

test_font_layout.exe: test_font_layout.c ../../include/font_layout.h ../../include/font_cache.h ../../include/generated/jimidou_glyph_format.h ../../include/localization.h ../../source/graphics/font_layout.c ../../source/graphics/font_cache.c ../../source/localization/localization.c ../../source/localization/strings_zh_cn.c ../../source/localization/strings_en.c
	$$env:TEMP = (Get-Location).Path; $$env:TMP = $$env:TEMP; cmd.exe /c '$(MSVC_SETUP)cl.exe /nologo /std:c11 /utf-8 /W4 /WX /I../../include test_font_layout.c ../../source/graphics/font_layout.c ../../source/graphics/font_cache.c ../../source/localization/localization.c ../../source/localization/strings_zh_cn.c ../../source/localization/strings_en.c /Fe:$@'

test_font_cache.exe: test_font_cache.c ../../include/font_cache.h ../../include/font_layout.h ../../include/generated/jimidou_glyph_format.h ../../source/graphics/font_cache.c ../../source/graphics/font_layout.c
	$$env:TEMP = (Get-Location).Path; $$env:TMP = $$env:TEMP; cmd.exe /c '$(MSVC_SETUP)cl.exe /nologo /std:c11 /utf-8 /W4 /WX /I../../include test_font_cache.c ../../source/graphics/font_cache.c ../../source/graphics/font_layout.c /Fe:$@'

test_font_catalog.exe: test_font_catalog.c ../../include/graphics_opacity.h ../../include/font_catalog.h ../../include/font_profile.h ../../include/font_cache.h ../../include/graphics_service.h ../../source/graphics/font_catalog.c ../../source/graphics/font_profile.c ../../source/graphics/font_cache.c ../../source/graphics/font_layout.c ../../source/graphics/graphics_service.c ../../source/graphics/graphics_opacity.c stubs/filesystem.h stubs/gl2d.h stubs/nds.h
	$$env:TEMP = (Get-Location).Path; $$env:TMP = $$env:TEMP; cmd.exe /c '$(MSVC_SETUP)cl.exe /nologo /std:c11 /utf-8 /W4 /WX /D_CRT_SECURE_NO_WARNINGS /DFONT_CATALOG_TEST_FREAD=fontCatalogTestFread /DFONT_CATALOG_TEST_FOPEN=fontCatalogTestFopen /DFONT_PROFILE_TEST_FREAD=fontProfileTestFread /DFONT_PROFILE_TEST_FOPEN=fontProfileTestFopen /DGRAPHICS_TEST_FOPEN=graphicsTestFopen /Istubs /I../../include test_font_catalog.c ../../source/graphics/font_catalog.c ../../source/graphics/font_profile.c ../../source/graphics/font_cache.c ../../source/graphics/font_layout.c ../../source/graphics/graphics_service.c ../../source/graphics/graphics_opacity.c /Fe:$@'

test_font_catalog_verify.exe: test_font_catalog.c ../../include/graphics_opacity.h ../../include/font_catalog.h ../../include/font_profile.h ../../include/font_cache.h ../../include/graphics_service.h ../../source/graphics/font_catalog.c ../../source/graphics/font_profile.c ../../source/graphics/font_cache.c ../../source/graphics/font_layout.c ../../source/graphics/graphics_service.c ../../source/graphics/graphics_opacity.c stubs/filesystem.h stubs/gl2d.h stubs/nds.h
	$$env:TEMP = (Get-Location).Path; $$env:TMP = $$env:TEMP; cmd.exe /c '$(MSVC_SETUP)cl.exe /nologo /std:c11 /utf-8 /W4 /WX /D_CRT_SECURE_NO_WARNINGS /DJIMIDOO_VERIFY_FONT_PAYLOADS /DFONT_CATALOG_TEST_FREAD=fontCatalogTestFread /DFONT_CATALOG_TEST_FOPEN=fontCatalogTestFopen /DFONT_PROFILE_TEST_FREAD=fontProfileTestFread /DFONT_PROFILE_TEST_FOPEN=fontProfileTestFopen /DGRAPHICS_TEST_FOPEN=graphicsTestFopen /Istubs /I../../include test_font_catalog.c ../../source/graphics/font_catalog.c ../../source/graphics/font_profile.c ../../source/graphics/font_cache.c ../../source/graphics/font_layout.c ../../source/graphics/graphics_service.c ../../source/graphics/graphics_opacity.c /Fe:$@'

test_scene_init.exe: test_scene_init.c ../../include/ui_scene.h
	$$env:TEMP = (Get-Location).Path; $$env:TMP = $$env:TEMP; cmd.exe /c '$(MSVC_SETUP)cl.exe /nologo /std:c11 /W4 /WX /I../../include test_scene_init.c ../../source/ui/scene_status.c /Fe:$@'

test_title_scene_draw.exe: test_title_scene_draw.c ../../include/ui_scene.h ../../include/graphics_service.h ../../include/localization.h ../../source/ui/title_scene.c ../../source/ui/scene_status.c stubs/nds.h
	$$env:TEMP = (Get-Location).Path; $$env:TMP = $$env:TEMP; cmd.exe /c '$(MSVC_SETUP)cl.exe /nologo /std:c11 /W4 /WX /Istubs /I../../include test_title_scene_draw.c ../../source/ui/title_scene.c ../../source/ui/scene_status.c /Fe:$@'

test_debug_scene.exe: test_debug_scene.c ../../include/debug_scene.h ../../source/ui/debug_scene.c ../../source/ui/cat_selector.c ../../source/ui/choice_selector.c ../../source/ui/choice_selector_input.c ../../source/progression/progression.c ../../source/battle/fighter_config.c ../../source/battle/battle_rng.c stubs/nds.h
	$$env:TEMP = (Get-Location).Path; $$env:TMP = $$env:TEMP; cmd.exe /c '$(MSVC_SETUP)cl.exe /nologo /std:c11 /W4 /WX /Istubs /I../../include test_debug_scene.c ../../source/ui/debug_scene.c ../../source/ui/cat_selector.c ../../source/ui/choice_selector.c ../../source/ui/choice_selector_input.c ../../source/progression/progression.c ../../source/battle/fighter_config.c ../../source/battle/battle_rng.c /Fe:$@'

test_debug_scene_draw.exe: test_debug_scene_draw.c ../../include/debug_scene.h ../../include/graphics_service.h ../../include/localization.h ../../source/ui/debug_scene.c ../../source/ui/debug_scene_view.c ../../source/ui/cat_selector.c ../../source/ui/choice_selector.c ../../source/ui/choice_selector_input.c ../../source/ui/choice_selector_view.c ../../source/progression/progression.c ../../source/battle/fighter_config.c ../../source/battle/battle_rng.c stubs/nds.h
	$$env:TEMP = (Get-Location).Path; $$env:TMP = $$env:TEMP; cmd.exe /c '$(MSVC_SETUP)cl.exe /nologo /std:c11 /W4 /WX /Istubs /I../../include test_debug_scene_draw.c ../../source/ui/debug_scene.c ../../source/ui/debug_scene_view.c ../../source/ui/cat_selector.c ../../source/ui/choice_selector.c ../../source/ui/choice_selector_input.c ../../source/ui/choice_selector_view.c ../../source/progression/progression.c ../../source/battle/fighter_config.c ../../source/battle/battle_rng.c /Fe:$@'

test_battle.exe: test_battle.c ../../include/battle.h ../../include/battle_rng.h ../../source/battle/battle_core.c ../../source/battle/battle_rng.c
	$$env:TEMP = (Get-Location).Path; $$env:TMP = $$env:TEMP; cmd.exe /c '$(MSVC_SETUP)cl.exe /nologo /std:c11 /W4 /WX /I../../include test_battle.c ../../source/battle/battle_core.c ../../source/battle/battle_rng.c /Fe:$@'

test_battle: test_battle.exe
	./test_battle.exe

test_ai.exe: test_ai.c ../../include/ai.h ../../include/ai_internal.h ../../include/battle.h ../../include/battle_rng.h ../../include/game_config.h ../../source/ai/ai.c ../../source/ai/ai_policy.c ../../source/battle/battle_core.c ../../source/battle/battle_rng.c
	$$env:TEMP = (Get-Location).Path; $$env:TMP = $$env:TEMP; cmd.exe /c '$(MSVC_SETUP)cl.exe /nologo /std:c11 /W4 /WX /I../../include test_ai.c ../../source/ai/ai.c ../../source/ai/ai_policy.c ../../source/battle/battle_core.c ../../source/battle/battle_rng.c /Fe:$@'

test_ai: test_ai.exe
	./test_ai.exe

test_ai_policy.exe: test_ai_policy.c ../../include/ai.h ../../include/ai_internal.h ../../source/ai/ai.c ../../source/ai/ai_policy.c ../../source/battle/battle_core.c ../../source/battle/battle_rng.c
	$$env:TEMP = (Get-Location).Path; $$env:TMP = $$env:TEMP; cmd.exe /c '$(MSVC_SETUP)cl.exe /nologo /std:c11 /W4 /WX /I../../include test_ai_policy.c ../../source/ai/ai.c ../../source/ai/ai_policy.c ../../source/battle/battle_core.c ../../source/battle/battle_rng.c /Fe:$@'

test_ai_brain.exe: test_ai_brain.c ../../include/ai.h ../../source/ai/ai.c ../../source/ai/ai_policy.c ../../source/ai/ai_brain.c ../../source/battle/battle_core.c ../../source/battle/battle_rng.c
	$$env:TEMP = (Get-Location).Path; $$env:TMP = $$env:TEMP; cmd.exe /c '$(MSVC_SETUP)cl.exe /nologo /std:c11 /W4 /WX /I../../include test_ai_brain.c ../../source/ai/ai.c ../../source/ai/ai_policy.c ../../source/ai/ai_brain.c ../../source/battle/battle_core.c ../../source/battle/battle_rng.c /Fe:$@'

test_ai_brain: test_ai_brain.exe
	./test_ai_brain.exe

test_touch_layout.exe: test_touch_layout.c ../../include/ai.h ../../include/battle_scene.h ../../include/battle_scene_internal.h ../../include/battle.h ../../source/ui/battle_scene.c ../../source/ui/battle_hud.c ../../source/ai/ai.c ../../source/ai/ai_policy.c ../../source/ai/ai_brain.c ../../source/battle/battle_core.c ../../source/battle/battle_rng.c
	$$env:TEMP = (Get-Location).Path; $$env:TMP = $$env:TEMP; cmd.exe /c '$(MSVC_SETUP)cl.exe /nologo /std:c11 /W4 /WX /I../../include test_touch_layout.c ../../source/ui/battle_scene.c ../../source/ui/battle_hud.c ../../source/ai/ai.c ../../source/ai/ai_policy.c ../../source/ai/ai_brain.c ../../source/battle/battle_core.c ../../source/battle/battle_rng.c /Fe:$@'

test_touch_layout: test_touch_layout.exe
	./test_touch_layout.exe

test_battle_scene_policy.exe: test_battle_scene_policy.c ../../include/ai.h ../../include/battle_scene_internal.h ../../include/battle.h ../../source/ui/battle_scene.c ../../source/ai/ai.c ../../source/ai/ai_policy.c ../../source/ai/ai_brain.c ../../source/battle/battle_core.c ../../source/battle/battle_rng.c
	$$env:TEMP = (Get-Location).Path; $$env:TMP = $$env:TEMP; cmd.exe /c '$(MSVC_SETUP)cl.exe /nologo /std:c11 /W4 /WX /I../../include test_battle_scene_policy.c ../../source/ui/battle_scene.c ../../source/ai/ai.c ../../source/ai/ai_policy.c ../../source/ai/ai_brain.c ../../source/battle/battle_core.c ../../source/battle/battle_rng.c /Fe:$@'

test_battle_scene_policy: test_battle_scene_policy.exe
	./test_battle_scene_policy.exe

test_battle_animation.exe: test_battle_animation.c ../../include/ai.h ../../include/battle_scene_internal.h ../../include/battle.h ../../source/graphics/battle_animation.c ../../source/battle/battle_core.c ../../source/battle/battle_rng.c stubs/nds.h
	$$env:TEMP = (Get-Location).Path; $$env:TMP = $$env:TEMP; cmd.exe /c '$(MSVC_SETUP)cl.exe /nologo /std:c11 /W4 /WX /D__NDS__ /Istubs /I../../include test_battle_animation.c ../../source/graphics/battle_animation.c ../../source/battle/battle_core.c ../../source/battle/battle_rng.c /Fe:$@'

test_battle_animation: test_battle_animation.exe
	./test_battle_animation.exe

clean:
	Remove-Item -Force -ErrorAction SilentlyContinue $(TESTS_PS)

test_ui_animation.exe: test_ui_animation.c ../../include/ui_animation.h ../../source/ui/ui_animation.c
	$$env:TEMP = (Get-Location).Path; $$env:TMP = $$env:TEMP; cmd.exe /c '$(MSVC_SETUP)cl.exe /nologo /std:c11 /W4 /WX /I../../include test_ui_animation.c ../../source/ui/ui_animation.c /Fe:$@'

test_ui_animation_draw.exe: test_ui_animation_draw.c ../../include/graphics_opacity.h ../../include/ui_animation_draw.h ../../include/ui_animation.h ../../source/ui/ui_animation_draw.c ../../source/graphics/graphics_opacity.c
	$$env:TEMP = (Get-Location).Path; $$env:TMP = $$env:TEMP; cmd.exe /c '$(MSVC_SETUP)cl.exe /nologo /std:c11 /W4 /WX /Istubs /I../../include test_ui_animation_draw.c ../../source/ui/ui_animation_draw.c ../../source/graphics/graphics_opacity.c /Fe:$@'
