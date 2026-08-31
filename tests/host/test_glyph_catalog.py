"""Validate the versioned complete-glyph catalog asset generator."""

from __future__ import annotations

from dataclasses import dataclass
from pathlib import Path
import re
import struct
import sys
import tempfile
import unittest
import zlib

from fontTools import subset
from fontTools.ttLib import TTFont


ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))

from build_glyph_catalog import (  # noqa: E402 - imported after tools path setup
    JIMIDOO_BOOTSTRAP_MAGIC,
    JIMIDOO_BOOTSTRAP_VERSION,
    JIMIDOO_GLYPH_DATA_MAGIC,
    JIMIDOO_GLYPH_MAGIC,
    JIMIDOO_GLYPH_RECORD_SIZE,
    JIMIDOO_GLYPH_VERSION,
    build_bootstrap,
    build_catalog,
    complete_codepoints,
    is_displayable_codepoint,
)


FONT = ROOT / "assets_src" / "fonts" / "FZG_CN.ttf"
INDEX_HEADER = struct.Struct("<4sHHHHIIIII")
DATA_HEADER = struct.Struct("<4sHHIHHII")
BOOTSTRAP_HEADER = struct.Struct("<4sHHIHHHHII")
RECORD = struct.Struct("<IIHHBBbbbB")
BOOTSTRAP_METRIC = re.compile(
    r"\{ 0x([0-9A-F]+), (\d+), (\d+), (\d+), (\d+), "
    r"(-?\d+), (-?\d+), (-?\d+) \},"
)
LOADING_BOOTSTRAP_TEXT = (
    "前往巷口...当前载入项目Entering the alley...Current item"
    "TitlePre-battleRewardsCat selectorCrisis selectorBattleDebug"
    "文字过多字形载入失败Too much textGlyph loading failed"
)


@dataclass(frozen=True)
class Header:
    pixel_size: int
    record_size: int
    record_count: int
    bucket_count: int


@dataclass(frozen=True)
class Record:
    codepoint: int
    data_offset: int
    data_length: int
    bucket: int
    width: int
    height: int
    advance: int
    bearing_x: int
    bearing_y: int
    flags: int


@dataclass(frozen=True)
class Catalog:
    header: Header
    records: tuple[Record, ...]
    buckets: tuple[int, ...]
    payload: bytes


def build_fixture_font(output: Path, characters: str) -> Path:
    """Make the catalog's cmap contract small enough for a focused test."""
    font = TTFont(FONT, recalcTimestamp=False)
    options = subset.Options()
    options.recalc_timestamp = False
    options.drop_tables.append("ltag")
    subsetter = subset.Subsetter(options=options)
    subsetter.populate(unicodes=[ord(character) for character in characters])
    subsetter.subset(font)
    font.recalcTimestamp = False
    font["head"].created = 0
    font["head"].modified = 0
    font.save(output)
    return output


def build_fixture_catalog(directory: Path, characters: str) -> tuple[Path, Path]:
    font = build_fixture_font(directory / "fixture.ttf", characters)
    index = directory / "catalog.index.bin"
    data = directory / "catalog.data.bin"
    build_catalog(font, index, data)
    return index, data


def parse_catalog(index_path: Path, data_path: Path) -> Catalog:
    contents = index_path.read_bytes()
    data_contents = data_path.read_bytes()
    (magic, version, header_size, pixel_size, record_size, record_count,
     bucket_count, data_file_size, data_payload_size,
     data_crc32) = INDEX_HEADER.unpack_from(contents)
    assert magic == JIMIDOO_GLYPH_MAGIC
    assert version == JIMIDOO_GLYPH_VERSION
    assert header_size == INDEX_HEADER.size
    assert record_size == JIMIDOO_GLYPH_RECORD_SIZE
    assert record_size == RECORD.size
    bucket_offset = header_size
    buckets = struct.unpack_from(f"<{bucket_count + 1}I", contents, bucket_offset)
    records_offset = bucket_offset + 4 * len(buckets)
    records = tuple(
        Record(*RECORD.unpack_from(contents, records_offset + record_size * number))
        for number in range(record_count)
    )
    assert records_offset + record_count * record_size == len(contents)
    (data_magic, data_version, data_header_size, declared_payload_size,
     data_pixel_size, bits_per_pixel, data_record_count,
     declared_crc32) = DATA_HEADER.unpack_from(data_contents)
    payload = data_contents[data_header_size:]
    assert data_magic == JIMIDOO_GLYPH_DATA_MAGIC
    assert data_version == JIMIDOO_GLYPH_VERSION
    assert data_header_size == DATA_HEADER.size
    assert declared_payload_size == len(payload) == data_payload_size
    assert data_pixel_size == pixel_size
    assert bits_per_pixel == 4
    assert data_record_count == record_count
    assert data_file_size == len(data_contents)
    assert declared_crc32 == data_crc32 == zlib.crc32(payload)
    return Catalog(
        Header(pixel_size, record_size, record_count, bucket_count),
        records,
        buckets,
        payload,
    )


class GlyphCatalogTest(unittest.TestCase):
    def test_displayable_codepoint_filter_keeps_text_and_drops_controls(self) -> None:
        """Only the shared generator predicate defines catalog eligibility."""
        font_cmap = TTFont(FONT, recalcTimestamp=False).getBestCmap() or {}
        private_use = next(codepoint for codepoint in font_cmap
                           if 0xE000 <= codepoint <= 0xF8FF)
        self.assertTrue(all(is_displayable_codepoint(codepoint) for codepoint in
                            (0x20, 0x4E2D, private_use)))
        self.assertFalse(any(is_displayable_codepoint(codepoint) for codepoint in
                             (0x0000, 0x0009, 0x200B, 0x2028, 0x2029)))

    def test_catalog_omits_non_displayable_control_codepoints(self) -> None:
        """C0/C1, format, and line-separator controls must not consume records."""
        with tempfile.TemporaryDirectory() as temporary:
            font = build_fixture_font(
                Path(temporary) / "fixture.ttf", "A\x00\x1F\x7F\u00AD\u2028\u2029"
            )
            self.assertEqual(complete_codepoints(font), [0x41])

    def test_catalog_is_sorted_bucketed_and_nibble_packed(self) -> None:
        """A cmap order or coverage-packing regression must be visible on disk."""
        with tempfile.TemporaryDirectory() as temporary:
            index, data = build_fixture_catalog(Path(temporary), "A中□")
            parsed = parse_catalog(index, data)

            self.assertEqual([record.codepoint for record in parsed.records], [0x41, 0x25A1, 0x4E2D])
            self.assertEqual(parsed.header.pixel_size, 24)
            self.assertTrue(all(parsed.buckets[index] <= parsed.buckets[index + 1]
                                for index in range(len(parsed.buckets) - 1)))
            self.assertTrue(all(record.bucket == record.codepoint >> 8 for record in parsed.records))
            self.assertTrue(all(record.data_offset + record.data_length <= len(parsed.payload)
                                for record in parsed.records))
            self.assertTrue(all(record.data_length == (record.width * record.height + 1) // 2
                                for record in parsed.records))

    def test_bootstrap_is_a_deterministic_a5i3_atlas_with_metrics(self) -> None:
        """Bootstrap must remain usable before the full catalog has been loaded."""
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            first_image, first_header = root / "first.bin", root / "first.h"
            second_image, second_header = root / "second.bin", root / "second.h"
            build_bootstrap(FONT, first_image, first_header)
            build_bootstrap(FONT, second_image, second_header)

            image_file = first_image.read_bytes()
            header = first_header.read_text(encoding="utf-8")
            self.assertEqual(image_file, second_image.read_bytes())
            self.assertEqual(header, second_header.read_text(encoding="utf-8"))
            (magic, version, header_size, payload_size, width, height,
             pixel_size, palette_index, glyph_count,
             payload_crc32) = BOOTSTRAP_HEADER.unpack_from(image_file)
            image = image_file[header_size:]
            self.assertEqual(magic, JIMIDOO_BOOTSTRAP_MAGIC)
            self.assertEqual(version, JIMIDOO_BOOTSTRAP_VERSION)
            self.assertEqual(header_size, BOOTSTRAP_HEADER.size)
            self.assertEqual(payload_size, 256 * 256)
            self.assertEqual((width, height, pixel_size), (256, 256, 24))
            self.assertEqual(palette_index, 7)
            self.assertEqual(glyph_count, len(BOOTSTRAP_METRIC.findall(header)))
            self.assertEqual(payload_crc32, zlib.crc32(image))
            self.assertEqual(len(image), payload_size)
            metrics = {
                int(values[0], 16): tuple(int(value) for value in values[1:])
                for values in BOOTSTRAP_METRIC.findall(header)
            }
            required = {ord(character) for character in LOADING_BOOTSTRAP_TEXT}
            required.add(0xFFFD)
            self.assertTrue(required <= metrics.keys())
            for codepoint in {ord(character) for character in "前往巷口当前载入项目"} | {0xFFFD}:
                x, y, width, height, *_ = metrics[codepoint]
                self.assertGreater(width, 0)
                self.assertGreater(height, 0)
                rows = (
                    image[row * 256 + x : row * 256 + x + width]
                    for row in range(y, y + height)
                )
                self.assertTrue(
                    any(pixel >> 3 for row in rows for pixel in row),
                    f"bootstrap U+{codepoint:04X} has no alpha coverage",
                )
            self.assertTrue(any(byte >> 3 for byte in image))
            self.assertTrue(all((byte & 7) == 7 for byte in image if byte != 0))


if __name__ == "__main__":
    unittest.main()
