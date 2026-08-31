"""Validate the committed runtime glyph assets, not the retired subset atlas."""

from __future__ import annotations

from pathlib import Path
import re
import struct
import subprocess
import unittest


ROOT = Path(__file__).resolve().parents[2]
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
INDEX_HEADER = struct.Struct("<4sHHHHII")
BOOTSTRAP_METRIC = re.compile(r"\{ 0x([0-9A-F]+), ")
LOADING_TEXT = "前往巷口...当前载入项目Entering the alley...Current item"


class FontRuntimeArtifactTest(unittest.TestCase):
    def test_committed_catalog_is_24px_and_bootstrap_covers_bilingual_loading(self) -> None:
        """A catalog-size regression or Loading glyph omission must fail on disk."""
        magic, version, header_size, pixel_size, record_size, record_count, bucket_count = (
            INDEX_HEADER.unpack_from(CATALOG_INDEX.read_bytes())
        )
        self.assertEqual(magic, b"JGC1")
        self.assertEqual(version, 1)
        self.assertEqual(header_size, INDEX_HEADER.size)
        self.assertEqual(pixel_size, 24)
        self.assertEqual(record_size, 18)
        self.assertGreater(record_count, 0)
        self.assertEqual(bucket_count, 0x1100)
        self.assertGreater(CATALOG_DATA.stat().st_size, 0)

        metrics = {
            int(codepoint, 16)
            for codepoint in BOOTSTRAP_METRIC.findall(
                BOOTSTRAP_HEADER.read_text(encoding="utf-8")
            )
        }
        self.assertTrue({ord(character) for character in LOADING_TEXT} <= metrics)
        self.assertEqual(BOOTSTRAP_IMAGE.stat().st_size, 256 * 256)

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
