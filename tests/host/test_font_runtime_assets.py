"""Validate the committed runtime glyph assets, not the retired subset atlas."""

from __future__ import annotations

from pathlib import Path
import re
import subprocess
import unittest
import sys
import zlib


ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))

from build_glyph_catalog import (  # noqa: E402 - project tool import
    BOOTSTRAP_HEADER as BOOTSTRAP_BINARY_HEADER,
    BOOTSTRAP_PALETTE_INDEX,
    DATA_HEADER,
    INDEX_HEADER,
    JIMIDOO_BOOTSTRAP_MAGIC,
    JIMIDOO_BOOTSTRAP_VERSION,
    JIMIDOO_GLYPH_MAGIC,
    JIMIDOO_GLYPH_VERSION,
)
CATALOG_INDEX = ROOT / "nitrofs" / "fonts" / "jimidou_glyph_catalog.index.bin"
CATALOG_DATA = ROOT / "nitrofs" / "fonts" / "jimidou_glyph_catalog.data.bin"
BOOTSTRAP_IMAGE = ROOT / "nitrofs" / "fonts" / "jimidou_bootstrap_font.a5i3.bin"
BOOTSTRAP_HEADER = ROOT / "include" / "generated" / "jimidou_bootstrap_font.h"
LEGACY_RUNTIME_ARTIFACTS = (
    ROOT / "assets" / "fonts" / "required_glyphs.txt",
    ROOT / "assets" / "fonts" / "jimidou_subset.ttf",
    ROOT / "assets" / "fonts" / "jimidou_font_atlas.png",
    ROOT / "include" / "generated" / "jimidou_font_metrics.h",
    ROOT / "nitrofs" / "fonts" / "jimidou_font.a5i3.bin",
    ROOT / "nitrofs" / "fonts" / "jimidou_font.pal.bin",
)
BOOTSTRAP_METRIC = re.compile(r"\{ 0x([0-9A-F]+), ")
LOADING_TEXT = "前往巷口...当前载入项目Entering the alley...Current item"


class FontRuntimeArtifactTest(unittest.TestCase):
    def test_committed_catalog_is_24px_and_bootstrap_covers_bilingual_loading(self) -> None:
        """A catalog-size regression or Loading glyph omission must fail on disk."""
        (magic, version, header_size, pixel_size, record_size, record_count,
         bucket_count, data_file_size, data_payload_size, payload_crc32) = (
            INDEX_HEADER.unpack_from(CATALOG_INDEX.read_bytes())
        )
        self.assertEqual(magic, JIMIDOO_GLYPH_MAGIC)
        self.assertEqual(version, JIMIDOO_GLYPH_VERSION)
        self.assertEqual(header_size, INDEX_HEADER.size)
        self.assertEqual(pixel_size, 24)
        self.assertEqual(record_size, 18)
        self.assertGreater(record_count, 0)
        self.assertEqual(bucket_count, 0x1100)
        data_contents = CATALOG_DATA.read_bytes()
        self.assertEqual(data_file_size, len(data_contents))
        self.assertEqual(data_payload_size, len(data_contents) - DATA_HEADER.size)
        self.assertEqual(payload_crc32, zlib.crc32(data_contents[DATA_HEADER.size:]))

        metrics = {
            int(codepoint, 16)
            for codepoint in BOOTSTRAP_METRIC.findall(
                BOOTSTRAP_HEADER.read_text(encoding="utf-8")
            )
        }
        self.assertTrue({ord(character) for character in LOADING_TEXT} <= metrics)
        bootstrap = BOOTSTRAP_IMAGE.read_bytes()
        (bootstrap_magic, bootstrap_version, bootstrap_header_size,
         bootstrap_payload_size, width, height, bootstrap_pixel_size,
         palette_index, glyph_count, _bootstrap_crc32) = (
             BOOTSTRAP_BINARY_HEADER.unpack_from(bootstrap)
         )
        self.assertEqual(bootstrap_magic, JIMIDOO_BOOTSTRAP_MAGIC)
        self.assertEqual(bootstrap_version, JIMIDOO_BOOTSTRAP_VERSION)
        self.assertEqual(bootstrap_header_size, BOOTSTRAP_BINARY_HEADER.size)
        self.assertEqual(bootstrap_payload_size, 256 * 256)
        self.assertEqual((width, height, bootstrap_pixel_size), (256, 256, 24))
        self.assertEqual(palette_index, BOOTSTRAP_PALETTE_INDEX)
        self.assertEqual(glyph_count, len(metrics))
        self.assertEqual(len(bootstrap), bootstrap_header_size + bootstrap_payload_size)

    def test_catalog_target_has_no_subset_atlas_prerequisites(self) -> None:
        """Building release glyph assets must invoke only the complete catalog producer."""
        result = subprocess.run(
            ["make", "--no-print-directory", "--dry-run", "--always-make",
             "glyph-catalog-assets"],
            cwd=ROOT,
            check=True,
            text=True,
            capture_output=True,
        )
        self.assertIn("GLYPH.CATALOG", result.stdout)
        self.assertNotIn("GLYPHS", result.stdout)
        self.assertNotIn("FONT    ", result.stdout)
        self.assertNotIn("FONT.NDS", result.stdout)

    def test_retired_subset_atlas_artifacts_are_not_shipped(self) -> None:
        """The old 22px atlas must not be available for runtime fallback."""
        self.assertFalse(
            any(path.exists() for path in LEGACY_RUNTIME_ARTIFACTS),
            "retired runtime artifacts: " + ", ".join(
                str(path.relative_to(ROOT))
                for path in LEGACY_RUNTIME_ARTIFACTS if path.exists()
            ),
        )


if __name__ == "__main__":
    unittest.main()
