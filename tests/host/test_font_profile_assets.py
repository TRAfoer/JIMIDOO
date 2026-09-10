"""Validate deterministic, fixed-size runtime font profile assets."""

from __future__ import annotations

import hashlib
from pathlib import Path
import sys
import tempfile
import unittest
import zlib


ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))

from build_glyph_catalog import (  # noqa: E402
    PROFILE_HEADER,
    PROFILE_HEIGHT,
    PROFILE_MAGIC,
    PROFILE_RECORD,
    PROFILE_VERSION,
    PROFILE_WIDTH,
    build_font_profiles,
)
from font_profile_manifest import parse_localization_table  # noqa: E402


FONT = ROOT / "assets_src" / "fonts" / "FZG_CN.ttf"


def build_into(root: Path):
    output_dir = root / "fonts"
    header_path = root / "jimidou_font_profiles.h"
    profiles = build_font_profiles(FONT, output_dir, header_path)
    files = [profile.path for profile in profiles] + [header_path]
    return profiles, {
        path.name: hashlib.sha256(path.read_bytes()).hexdigest()
        for path in files
    }


class FontProfileAssetTest(unittest.TestCase):
    def test_localization_parser_decodes_adjacent_utf8_hex_literals(self) -> None:
        table = parse_localization_table(
            ROOT / "source" / "localization" / "strings_zh_cn.c"
        )
        self.assertEqual(table["TEXT_LOADING_CURRENT_ITEM"], "当前载入项目")

    def test_current_formal_scenes_use_one_profile_per_language(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            profiles, _ = build_into(Path(temporary))
            by_name = {profile.name: profile for profile in profiles}

            self.assertEqual(
                set(by_name),
                {"game_zh_cn", "game_en", "debug_zh_cn", "debug_en"},
            )
            self.assertEqual(by_name["game_zh_cn"].glyph_count, 202)
            self.assertEqual(by_name["game_zh_cn"].used_height, 124)
            self.assertEqual(by_name["game_en"].glyph_count, 88)
            self.assertEqual(by_name["game_en"].used_height, 46)
            self.assertTrue(
                all(profile.image_bytes == 1024 * 128
                    for profile in profiles)
            )
            header = (Path(temporary) / "jimidou_font_profiles.h").read_text(
                encoding="utf-8"
            )
            expected_order = (
                "FONT_PROFILE_GAME_ZH_CN",
                "FONT_PROFILE_GAME_EN",
                "FONT_PROFILE_DEBUG_ZH_CN",
                "FONT_PROFILE_DEBUG_EN",
            )
            self.assertEqual(
                tuple(sorted(expected_order, key=header.index)), expected_order
            )
            self.assertIn(
                "#define JIMIDOO_FONT_PROFILE_UI_ZH_CN "
                "FONT_PROFILE_GAME_ZH_CN",
                header,
            )
            self.assertIn(
                "#define JIMIDOO_FONT_PROFILE_BATTLE_EN "
                "FONT_PROFILE_GAME_EN",
                header,
            )

    def test_profile_binary_has_fixed_sorted_layout(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            profiles, _ = build_into(Path(temporary))
            for profile in profiles:
                contents = profile.path.read_bytes()
                fields = PROFILE_HEADER.unpack_from(contents)
                (magic, version, header_size, record_size, width, height,
                 reserved, record_count, record_bytes, image_bytes,
                 payload_crc32) = fields
                self.assertEqual(magic, PROFILE_MAGIC)
                self.assertEqual(version, PROFILE_VERSION)
                self.assertEqual(header_size, PROFILE_HEADER.size)
                self.assertEqual(record_size, PROFILE_RECORD.size)
                self.assertEqual((width, height), (PROFILE_WIDTH, PROFILE_HEIGHT))
                self.assertEqual(reserved, 0)
                self.assertEqual(record_count, profile.glyph_count)
                self.assertEqual(record_bytes, record_count * record_size)
                self.assertEqual(image_bytes, PROFILE_WIDTH * PROFILE_HEIGHT)
                self.assertEqual(len(contents), header_size + record_bytes + image_bytes)
                payload = contents[header_size:]
                self.assertEqual(payload_crc32, zlib.crc32(payload))
                records = tuple(
                    PROFILE_RECORD.unpack_from(payload, index * record_size)
                    for index in range(record_count)
                )
                codepoints = tuple(record[0] for record in records)
                self.assertEqual(codepoints, tuple(sorted(set(codepoints))))
                for _, x, y, glyph_width, glyph_height, *_ in records:
                    self.assertLessEqual(x + glyph_width, width)
                    self.assertLessEqual(y + glyph_height, height)


    def test_repeated_builds_are_byte_identical(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            _, first = build_into(root / "first")
            _, second = build_into(root / "second")
            self.assertEqual(first, second)


if __name__ == "__main__":
    unittest.main()
