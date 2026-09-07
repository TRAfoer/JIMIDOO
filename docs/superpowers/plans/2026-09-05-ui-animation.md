# UI animation implementation plan

**Goal:** Shared allocation-free integer animation for text, rectangles and textures.

**Approved design:** Frame-driven X/Y, uniform scale and opacity interpolation;
linear and quadratic in/out/in-out easing; delay, pause, restart and completion;
fade and slide presets. Top rendering uses gl2d, sub text/rectangles blend into
the existing framebuffer. The caller restores the sub background each frame.

**Constraints:** C11, no floating point, no heap allocation or asset copies.
Positions are signed 16-bit pixels, scale is 256 = 1x (maximum 4096), opacity
is 0..31. Duration and delay are unsigned 16-bit frame counts. Existing drawing
entry points remain opaque. Text is animated as a whole string.

## Tasks

- [x] Add `include/ui_animation.h`, `source/ui/ui_animation.c` and
  `tests/host/test_ui_animation.c`. Test easing quarter points, monotonicity,
  endpoints, negative movement, delay, pause/restart, zero duration and clamping.
  Run the missing-feature test first, then implement with 32-bit arithmetic.
- [x] Add explicit opacity drawing to `graphics_service.h/.c` and
  `cat_textures.c`; add generic top sprite drawing and `ui_animation_draw.h/.c`.
  Extend the real graphics host harness to check framebuffer blends, clipping,
  transparent draw suppression and restoration of polygon state. Keep old APIs.
- [x] Add a compilable scene-owned sample and usage documentation in
  `docs/ui-animation.md`, including repaint lifecycle and no per-frame asset I/O.
- [x] Run new host tests, related texture/font tests, full host suite and ROM
  build where available; review diff and report any platform validation limits.

Render adapters consume `UiAnimation.value` and never advance time. A single
`uiAnimationTick()` updates all properties together. Presets take an explicit
visible pose and offset, and replay restores the configured starting state.

## Verification outcome

Final verification after project relocation to C:/DeskBox/Source/JiMiDoo:

- Full `make -C tests/host host-test`: PASS (exit 0).
- `make -j2 PussiFight.nds` with Wonderful/BlocksDS: PASS (exit 0).
- Documented scene example: compiled with MSVC /W4 /WX.
- `git diff --check`: PASS.
- No emulator or physical NDS visual verification performed.

The earlier font resource and dependency failures were caused by system Pillow
12.2.0 instead of the pinned 11.2.1. Installing requirements-assets.txt into
build/animation-tmp/python-packages and using that directory via PYTHONPATH
resolved both without changing the system Python packages or generated assets.
See docs/ui-animation.md for the reproducible command.

Independent review caught automatic translucent sorting and opaque draw ID
consumption. Regression tests now cover manual sorting, separate opaque IDs,
60-call translucent capacity with explicit skip-on-exhaustion, and frame reset.

Legacy graphicsTextDrawTop keeps its original polygon ID and does not consume
the new alpha draw budget; a regression test verifies this alongside alpha
text at opacity 31 consuming a per-pixel-transparency ID.
