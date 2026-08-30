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

    debug_start = source.index("if (launch == DEBUG_TITLE_LAUNCH_MENU)")
    ordinary_start = source.index("} else if (ordinary_requested)", debug_start)
    debug_branch = source[debug_start:ordinary_start]
    for forbidden in (
        "progressionFlowApplyBattleResult",
        "runRewardChoices",
        "storeProgress",
    ):
        assert forbidden not in debug_branch, (
            f"debug battle must not persist progression: found {forbidden}"
        )


if __name__ == "__main__":
    main()
