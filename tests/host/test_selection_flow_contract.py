from pathlib import Path


def extract_function(source: str, name: str) -> str:
    signature = source.index(f"{name}(")
    opening = source.index("{", signature)
    depth = 0
    for index in range(opening, len(source)):
        if source[index] == "{":
            depth += 1
        elif source[index] == "}":
            depth -= 1
            if depth == 0:
                return source[opening : index + 1]
    raise AssertionError(f"unterminated function: {name}")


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

    reward_body = extract_function(source, "runRewardChoices")
    transition_token = 'transitionToScene(SCENE_REWARD, "Rewards"'
    loop_token = "while (reward.remaining > 0u)"
    assert reward_body.count(transition_token) == 1
    transition_at = reward_body.index(transition_token)
    loop_at = reward_body.index(loop_token)
    assert transition_at < loop_at, "reward scene must load once before choice loop"
    assert "buffRewardGenerate" in reward_body[loop_at:]
    assert "storeProgress" in reward_body[loop_at:]


if __name__ == "__main__":
    main()
