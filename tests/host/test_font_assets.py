"""Validate that the shipped complete catalog covers every source-font glyph."""

from __future__ import annotations

from pathlib import Path
import struct
import unicodedata
import unittest

from fontTools.ttLib import TTFont


ROOT = Path(__file__).resolve().parents[2]
FONT = ROOT / "assets_src" / "fonts" / "FZG_CN.ttf"
INDEX = ROOT / "nitrofs" / "fonts" / "jimidou_glyph_catalog.index.bin"
INDEX_HEADER = struct.Struct("<4sHHHHII")
RECORD = struct.Struct("<IIHHBBbbbB")


class FontArtifactTest(unittest.TestCase):
    def test_catalog_matches_the_complete_displayable_24px_source_font_cmap(self) -> None:
        """Dropping any displayable source cmap entry must fail this release check."""
        contents = INDEX.read_bytes()
        _, _, header_size, pixel_size, record_size, record_count, bucket_count = (
            INDEX_HEADER.unpack_from(contents)
        )
        records_offset = header_size + (bucket_count + 1) * 4
        catalog_codepoints = {
            RECORD.unpack_from(contents, records_offset + record_size * index)[0]
            for index in range(record_count)
        }
        source_codepoints = {
            codepoint
            for codepoint in (TTFont(FONT, recalcTimestamp=False).getBestCmap() or {})
            if 0 < codepoint <= 0x10FFFF
            and not 0xD800 <= codepoint <= 0xDFFF
            and unicodedata.category(chr(codepoint)) not in {"Cc", "Cf"}
        }

        self.assertEqual(pixel_size, 24)
        self.assertEqual(record_size, RECORD.size)
        self.assertEqual(catalog_codepoints, source_codepoints)


if __name__ == "__main__":
    unittest.main()
