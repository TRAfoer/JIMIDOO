"""Extract localized text and define runtime font-profile membership."""

from __future__ import annotations

from pathlib import Path
import re


ROOT = Path(__file__).resolve().parents[1]

COMMON_TEXT = (
    " 0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz"
    "+-%./:<>?[]加载中文字过多字形载入失败"
    "Too much textGlyph loading failed"
)
MANDATORY_CODEPOINTS = frozenset(
    (0x20, 0x25A1, 0x2B, 0x2D, 0x25, 0x2E, 0x2F, 0x3A,
     *range(0x30, 0x3A), 0xFFFD)
)

CAT_NAMES = frozenset((
    "TEXT_CAT_ORANGE", "TEXT_CAT_TABBY", "TEXT_CAT_MAODIE",
    "TEXT_CAT_CHOUJU", "TEXT_CAT_BANANA",
))
BUFF_NAMES = frozenset((
    "TEXT_BUFF_STRONG", "TEXT_BUFF_FIERCE", "TEXT_BUFF_AGILE",
    "TEXT_BUFF_LOUD_VOICE", "TEXT_BUFF_GUM_EXPERT", "TEXT_BUFF_DODGE",
    "TEXT_BUFF_DANGER_SENSE", "TEXT_BUFF_RAGE_CAPACITY",
))
FIGHTER_STATS = frozenset((
    "TEXT_STATUS_HP", "TEXT_STATUS_ATTACK", "TEXT_STATUS_RAGE_GAIN",
    "TEXT_STATUS_HEAL_RATE", "TEXT_STATUS_RAGE_CAP",
    "TEXT_STATUS_COOLDOWN", "TEXT_UNIT_SECONDS_SHORT",
))
NAVIGATION = frozenset((
    "TEXT_MENU_BACK", "TEXT_MENU_CONFIRM", "TEXT_ERROR_SAVE_FAILED",
))
FORMAL_UI_TEXT_IDS = frozenset((
    "TEXT_GAME_TITLE", "TEXT_TITLE_LANGUAGE_TOGGLE",
    "TEXT_ERROR_AUDIO_MUTED", "TEXT_ERROR_SAVE_FAILED",
    "TEXT_SELECT_CAT_TITLE", "TEXT_SELECT_CRISIS_TITLE",
    "TEXT_STATUS_GLOBAL_STATUS", "TEXT_PREBATTLE_CRISIS",
    "TEXT_CHALLENGE_RANGE", "TEXT_PLAYER_BUFFS", "TEXT_ENEMY_GROWTH",
    "TEXT_PREBATTLE_TITLE", "TEXT_PREBATTLE_START",
    "TEXT_BUFF_LEVEL", "TEXT_STAT_BASE", "TEXT_STAT_FINAL",
    "TEXT_NO_SPECIALIZATION", "TEXT_BUFF_CHOOSE_TITLE",
    "TEXT_REWARD_COUNT", "TEXT_STATUS_SAVING",
)) | CAT_NAMES | BUFF_NAMES | FIGHTER_STATS | NAVIGATION
FORMAL_BATTLE_TEXT_IDS = frozenset((
    "TEXT_ACTION_HISS", "TEXT_ACTION_SCRATCH", "TEXT_ACTION_LAOWU_YOWL",
    "TEXT_ACTION_CHEW_GUM", "TEXT_STATUS_HP", "TEXT_STATUS_RAGE",
    "TEXT_STATUS_COOLDOWN", "TEXT_STATUS_STUNNED", "TEXT_STATUS_PAUSED",
    "TEXT_STATUS_VICTORY", "TEXT_STATUS_DEFEAT", "TEXT_STATUS_DODGED",
    "TEXT_STATUS_COUNTERED", "TEXT_STATUS_WARNING", "TEXT_STATUS_ATTACK",
    "TEXT_STATUS_RAGE_GAIN", "TEXT_STATUS_HEAL_RATE", "TEXT_STATUS_RAGE_CAP",
    "TEXT_UNIT_SECONDS_SHORT", "TEXT_STATUS_SAVING",
)) | CAT_NAMES
DEBUG_MENU_TEXT_IDS = frozenset((
    "TEXT_DEBUG_TITLE", "TEXT_CHOICE_RANDOM", "TEXT_STATUS_GLOBAL_STATUS",
    "TEXT_PREBATTLE_CRISIS", "TEXT_REWARD_COUNT", "TEXT_MENU_BACK",
    "TEXT_PREBATTLE_START",
)) | CAT_NAMES | FIGHTER_STATS
DEBUG_BATTLE_TEXT_IDS = FORMAL_BATTLE_TEXT_IDS | frozenset((
    "TEXT_DEBUG_AI_PROFILE", "TEXT_DEBUG_AI_MEMORY",
    "TEXT_DEBUG_AI_OBSERVATION", "TEXT_AI_PROFILE_AGGRESSIVE",
    "TEXT_AI_PROFILE_COUNTER", "TEXT_AI_PROFILE_RAGE",
    "TEXT_AI_PROFILE_SURVIVAL", "TEXT_AI_PROFILE_OPPORTUNIST",
    "TEXT_AI_PROFILE_TRICKSTER",
))

_ENTRY = re.compile(
    r"\[(TEXT_[A-Z0-9_]+)\]\s*=\s*((?:\"(?:\\.|[^\"\\])*\"\s*)+),",
    re.DOTALL,
)
_STRING = re.compile(r'\"((?:\\.|[^\"\\])*)\"', re.DOTALL)


def _decode_c_string(contents: str) -> str:
    encoded = bytearray()
    index = 0
    escapes = {"a": 7, "b": 8, "f": 12, "n": 10, "r": 13,
               "t": 9, "v": 11, "\\": 92, "\"": 34, "'": 39,
               "?": 63}
    while index < len(contents):
        character = contents[index]
        if character != "\\":
            encoded.extend(character.encode("utf-8"))
            index += 1
            continue
        index += 1
        if index >= len(contents):
            raise ValueError("unterminated C string escape")
        escape = contents[index]
        if escape == "x":
            index += 1
            start = index
            while index < len(contents) and contents[index] in \
                    "0123456789abcdefABCDEF":
                index += 1
            if start == index:
                raise ValueError("empty hexadecimal C string escape")
            encoded.append(int(contents[start:index], 16) & 0xFF)
            continue
        if escape in "01234567":
            start = index
            index += 1
            while index < min(start + 3, len(contents)) and \
                    contents[index] in "01234567":
                index += 1
            encoded.append(int(contents[start:index], 8) & 0xFF)
            continue
        if escape not in escapes:
            raise ValueError(f"unsupported C string escape: \\{escape}")
        encoded.append(escapes[escape])
        index += 1
    return encoded.decode("utf-8")


def parse_localization_table(path: Path) -> dict[str, str]:
    source = path.read_text(encoding="utf-8")
    table: dict[str, str] = {}
    for match in _ENTRY.finditer(source):
        table[match.group(1)] = "".join(
            _decode_c_string(string.group(1))
            for string in _STRING.finditer(match.group(2))
        )
    if not table:
        raise ValueError(f"no designated localization entries found: {path}")
    return table


def collect_profile_codepoints(language: str,
                               profile_class: str) -> tuple[int, ...]:
    language_files = {
        "zh_cn": ROOT / "source" / "localization" / "strings_zh_cn.c",
        "en": ROOT / "source" / "localization" / "strings_en.c",
    }
    memberships = {
        "ui": FORMAL_UI_TEXT_IDS,
        "battle": FORMAL_BATTLE_TEXT_IDS,
        "game": FORMAL_UI_TEXT_IDS | FORMAL_BATTLE_TEXT_IDS,
        "debug": DEBUG_MENU_TEXT_IDS | DEBUG_BATTLE_TEXT_IDS,
    }
    if language not in language_files:
        raise ValueError(f"unknown profile language: {language}")
    if profile_class not in memberships:
        raise ValueError(f"unknown font profile class: {profile_class}")
    table = parse_localization_table(language_files[language])
    missing = sorted(memberships[profile_class] - table.keys())
    if missing:
        raise ValueError("localization entries missing: " + ", ".join(missing))
    text = COMMON_TEXT + "".join(
        table[text_id] for text_id in sorted(memberships[profile_class])
    )
    return tuple(sorted(MANDATORY_CODEPOINTS | {ord(value) for value in text}))
