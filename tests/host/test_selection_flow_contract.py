from pathlib import Path


def main() -> None:
    source = (Path(__file__).parents[2] / "source" / "main.c").read_text(encoding="utf-8")
    for token in (
        "catSelectSceneRun",
        "catSelectionEnsureEnemy",
        "prebattleSceneRun",
        "catSelectionFinishBattle",
        "KEY_A",
        "KEY_START",
        "DEBUG_TITLE_LAUNCH_MENU",
    ):
        assert token in source, f"main flow missing {token}"


if __name__ == "__main__":
    main()
