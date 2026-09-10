"""Lock the runtime transition path to reusable generated font profiles."""

from pathlib import Path


ROOT = Path(__file__).resolve().parents[2]
SOURCE = ROOT / "source" / "main.c"


def function_body(source: str, name: str) -> str:
    signature = source.index(f"{name}(")
    opening = source.index("{", signature)
    depth = 0
    for index in range(opening, len(source)):
        if source[index] == "{":
            depth += 1
        elif source[index] == "}":
            depth -= 1
            if depth == 0:
                return source[opening:index + 1]
    raise AssertionError(f"unterminated function: {name}")


def main() -> None:
    source = SOURCE.read_text(encoding="utf-8")
    body = function_body(source, "transitionToScene")
    assert body.index("graphicsFontProfileActive") < body.index(
        "loadingSceneBeginDeferred"
    )
    assert "sceneFontProfileResolve" in body
    assert "graphicsFontActivateProfile" in body
    assert "sceneFontManifestBuild" not in body
    assert "graphicsFontPreload" not in body
    assert "serviceLoading" in body

    resolver = (ROOT / "source" / "ui" / "scene_font_profile.c").read_text(
        encoding="utf-8"
    )
    generated = (
        ROOT / "include" / "generated" / "jimidou_font_profiles.h"
    ).read_text(encoding="utf-8")
    assert "scene == SCENE_BATTLE" in resolver
    assert "scene == SCENE_DEBUG" in resolver
    assert (
        "#define JIMIDOO_FONT_PROFILE_UI_ZH_CN FONT_PROFILE_GAME_ZH_CN"
        in generated
    )
    assert (
        "#define JIMIDOO_FONT_PROFILE_BATTLE_ZH_CN FONT_PROFILE_GAME_ZH_CN"
        in generated
    )
    assert "#define JIMIDOO_FONT_PROFILE_UI_EN FONT_PROFILE_GAME_EN" in generated
    assert "#define JIMIDOO_FONT_PROFILE_BATTLE_EN FONT_PROFILE_GAME_EN" in generated


if __name__ == "__main__":
    main()
