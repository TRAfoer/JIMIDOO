"""Validate that the shipped complete catalog covers every source-font glyph."""

from __future__ import annotations

from pathlib import Path
from bisect import bisect_left
import struct
import sys
import tempfile
import unittest
import zlib

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))

from build_glyph_catalog import (  # noqa: E402 - imported after tools path setup
    BUCKET_COUNT,
    DATA_BITS_PER_PIXEL,
    DATA_HEADER,
    INDEX_HEADER,
    JIMIDOO_GLYPH_DATA_MAGIC,
    JIMIDOO_GLYPH_MAGIC,
    JIMIDOO_GLYPH_VERSION,
    build_bootstrap,
    build_catalog,
    complete_codepoints,
    write_format_header,
)

FONT = ROOT / "assets_src" / "fonts" / "FZG_CN.ttf"
INDEX = ROOT / "nitrofs" / "fonts" / "jimidou_glyph_catalog.index.bin"
DATA = ROOT / "nitrofs" / "fonts" / "jimidou_glyph_catalog.data.bin"
BOOTSTRAP_IMAGE = ROOT / "nitrofs" / "fonts" / "jimidou_bootstrap_font.a5i3.bin"
BOOTSTRAP_HEADER = ROOT / "include" / "generated" / "jimidou_bootstrap_font.h"
FORMAT_HEADER = ROOT / "include" / "generated" / "jimidou_glyph_format.h"
RECORD = struct.Struct("<IIHHBBbbbB")


class FontArtifactTest(unittest.TestCase):
    def test_rebuilt_assets_are_byte_identical_and_catalog_is_well_formed(self) -> None:
        """Committed assets must be the deterministic output of the source font."""
        with tempfile.TemporaryDirectory() as temporary:
            output = Path(temporary)
            rebuilt_index = output / "index.bin"
            rebuilt_data = output / "data.bin"
            rebuilt_bootstrap_image = output / "bootstrap.bin"
            rebuilt_bootstrap_header = output / "bootstrap.h"
            rebuilt_format_header = output / "format.h"
            build_catalog(FONT, rebuilt_index, rebuilt_data)
            build_bootstrap(FONT, rebuilt_bootstrap_image, rebuilt_bootstrap_header)
            write_format_header(rebuilt_format_header)

            for rebuilt, committed in (
                (rebuilt_index, INDEX),
                (rebuilt_data, DATA),
                (rebuilt_bootstrap_image, BOOTSTRAP_IMAGE),
                (rebuilt_bootstrap_header, BOOTSTRAP_HEADER),
                (rebuilt_format_header, FORMAT_HEADER),
            ):
                self.assertEqual(
                    rebuilt.read_bytes(), committed.read_bytes(),
                    f"stale generated asset: {committed.relative_to(ROOT)}",
                )

        index_contents = INDEX.read_bytes()
        data_contents = DATA.read_bytes()
        (magic, version, header_size, pixel_size, record_size, record_count,
         bucket_count, data_file_size, data_payload_size, payload_crc32) = (
            INDEX_HEADER.unpack_from(index_contents)
        )
        self.assertEqual(magic, JIMIDOO_GLYPH_MAGIC)
        self.assertEqual(version, JIMIDOO_GLYPH_VERSION)
        self.assertEqual(header_size, INDEX_HEADER.size)
        self.assertEqual(pixel_size, 24)
        self.assertEqual(record_size, RECORD.size)
        self.assertEqual(bucket_count, BUCKET_COUNT)
        records_offset = header_size + (bucket_count + 1) * 4
        self.assertEqual(
            len(index_contents), records_offset + record_count * record_size
        )
        (data_magic, data_version, data_header_size, declared_payload_size,
         data_pixel_size, bits_per_pixel, data_record_count,
         declared_payload_crc32) = DATA_HEADER.unpack_from(data_contents)
        payload = data_contents[data_header_size:]
        self.assertEqual(data_magic, JIMIDOO_GLYPH_DATA_MAGIC)
        self.assertEqual(data_version, JIMIDOO_GLYPH_VERSION)
        self.assertEqual(data_header_size, DATA_HEADER.size)
        self.assertEqual(data_file_size, len(data_contents))
        self.assertEqual(data_payload_size, len(payload))
        self.assertEqual(declared_payload_size, len(payload))
        self.assertEqual(data_pixel_size, pixel_size)
        self.assertEqual(bits_per_pixel, DATA_BITS_PER_PIXEL)
        self.assertEqual(data_record_count, record_count)
        self.assertEqual(payload_crc32, zlib.crc32(payload))
        self.assertEqual(declared_payload_crc32, payload_crc32)
        bucket_starts = struct.unpack_from(
            f"<{bucket_count + 1}I", index_contents, header_size
        )
        records = [
            RECORD.unpack_from(index_contents, records_offset + index * record_size)
            for index in range(record_count)
        ]
        codepoints = [record[0] for record in records]
        self.assertEqual(codepoints, sorted(set(codepoints)))
        self.assertEqual(bucket_starts[0], 0)
        self.assertEqual(bucket_starts[-1], record_count)
        for bucket in range(bucket_count):
            self.assertEqual(
                bucket_starts[bucket], bisect_left(codepoints, bucket << 8)
            )
            self.assertEqual(
                bucket_starts[bucket + 1],
                bisect_left(codepoints, (bucket + 1) << 8),
            )
        for codepoint, data_offset, data_length, bucket, width, height, _advance, _bearing_x, _bearing_y, flags in records:
            self.assertEqual(bucket, codepoint >> 8)
            expected_length = (width * height + 1) // 2
            self.assertEqual(data_length, expected_length)
            self.assertLessEqual(data_offset + data_length, len(payload))
            self.assertIn(flags, (0, 1))
            coverage = payload[data_offset:data_offset + data_length]
            has_coverage = any(byte & 0xFF for byte in coverage)
            self.assertEqual(flags == 0, has_coverage)

    def test_catalog_matches_the_complete_displayable_24px_source_font_cmap(self) -> None:
        """Dropping any displayable source cmap entry must fail this release check."""
        contents = INDEX.read_bytes()
        (_, _, header_size, pixel_size, record_size, record_count,
         bucket_count, _data_file_size, _data_payload_size, _payload_crc32) = (
            INDEX_HEADER.unpack_from(contents)
        )
        records_offset = header_size + (bucket_count + 1) * 4
        catalog_codepoints = {
            RECORD.unpack_from(contents, records_offset + record_size * index)[0]
            for index in range(record_count)
        }
        source_codepoints = set(complete_codepoints(FONT))

        self.assertEqual(pixel_size, 24)
        self.assertEqual(record_size, RECORD.size)
        self.assertEqual(catalog_codepoints, source_codepoints)


if __name__ == "__main__":
    unittest.main()
