#!/usr/bin/env python3
"""Build deterministic complete-glyph and bootstrap font assets for JiMiDoo.

The catalog index uses little-endian records with the corrected exact format
``<IIHHBBbbbB``.  Its 18-byte records deliberately avoid native alignment so
the ROM loader can use the same packed layout on every host.
"""

from __future__ import annotations

import argparse
from dataclasses import dataclass
import os
from pathlib import Path
import struct
import unicodedata
import zlib

from fontTools.ttLib import TTFont
from PIL import Image, ImageDraw, ImageFont

from font_profile_manifest import collect_profile_codepoints


ROOT = Path(__file__).resolve().parents[1]
DEFAULT_FONT = ROOT / "assets_src" / "fonts" / "FZG_CN.ttf"
DEFAULT_INDEX = ROOT / "nitrofs" / "fonts" / "jimidou_glyph_catalog.index.bin"
DEFAULT_DATA = ROOT / "nitrofs" / "fonts" / "jimidou_glyph_catalog.data.bin"
DEFAULT_FORMAT_HEADER = ROOT / "include" / "generated" / "jimidou_glyph_format.h"
DEFAULT_BOOTSTRAP_IMAGE = ROOT / "nitrofs" / "fonts" / "jimidou_bootstrap_font.a5i3.bin"
DEFAULT_BOOTSTRAP_HEADER = ROOT / "include" / "generated" / "jimidou_bootstrap_font.h"
DEFAULT_PROFILE_DIR = ROOT / "nitrofs" / "fonts"
DEFAULT_PROFILE_HEADER = ROOT / "include" / "generated" / "jimidou_font_profiles.h"

JIMIDOO_GLYPH_MAGIC = b"JGI2"
JIMIDOO_GLYPH_DATA_MAGIC = b"JGD2"
JIMIDOO_GLYPH_VERSION = 2
JIMIDOO_GLYPH_RECORD_FORMAT = "<IIHHBBbbbB"
JIMIDOO_GLYPH_RECORD_SIZE = struct.calcsize(JIMIDOO_GLYPH_RECORD_FORMAT)
INDEX_HEADER_FORMAT = "<4sHHHHIIIII"
INDEX_HEADER = struct.Struct(INDEX_HEADER_FORMAT)
DATA_HEADER_FORMAT = "<4sHHIHHII"
DATA_HEADER = struct.Struct(DATA_HEADER_FORMAT)
RECORD = struct.Struct(JIMIDOO_GLYPH_RECORD_FORMAT)
BUCKET_COUNT = 0x1100
FLAG_EMPTY = 0x01
DATA_BITS_PER_PIXEL = 4
BOOTSTRAP_WIDTH = 256
BOOTSTRAP_HEIGHT = 256
BOOTSTRAP_PADDING = 1
JIMIDOO_BOOTSTRAP_MAGIC = b"JBF1"
JIMIDOO_BOOTSTRAP_VERSION = 1
BOOTSTRAP_PALETTE_INDEX = 7
BOOTSTRAP_HEADER_FORMAT = "<4sHHIHHHHII"
BOOTSTRAP_HEADER = struct.Struct(BOOTSTRAP_HEADER_FORMAT)
PROFILE_HEADER = struct.Struct("<4sHHHHHHIIII")
# The described fields total 14 bytes; two zero padding bytes keep each record
# on the specified fixed 16-byte stride without native alignment.
PROFILE_RECORD = struct.Struct("<IHHBBbbbB2x")
PROFILE_MAGIC = b"JFP1"
PROFILE_VERSION = 1
PROFILE_WIDTH = 1024
PROFILE_HEIGHT = 128
PROFILE_PADDING = 1
BOOTSTRAP_LOADING_TEXT = (
    "加载中...Loading..."
    "TitlePre-battleRewardsCat selectorCrisis selectorBattleDebug"
    "文字过多字形载入失败Too much textGlyph loading failed"
)
BOOTSTRAP_CODEPOINTS = tuple(
    sorted(set(range(0x20, 0x7F)) |
           {ord(character) for character in BOOTSTRAP_LOADING_TEXT} |
           {0xFFFD})
)

assert RECORD.size == 18, "catalog record layout must be exactly 18 bytes"
assert INDEX_HEADER.size == 32, "catalog index header layout must be fixed"
assert DATA_HEADER.size == 24, "catalog data header layout must be fixed"
assert BOOTSTRAP_HEADER.size == 28, "bootstrap header layout must be fixed"
assert PROFILE_HEADER.size == 32, "profile header layout must be fixed"
assert PROFILE_RECORD.size == 16, "profile record layout must be fixed"


@dataclass(frozen=True)
class ProfileDescriptor:
    name: str
    path: Path
    glyph_count: int
    used_height: int
    image_bytes: int


class ProfileCapacityError(ValueError):
    """Raised when a named runtime profile cannot fit its fixed atlas."""


_NON_DISPLAYABLE_CATEGORIES = frozenset(("Cc", "Cf", "Cs", "Zl", "Zp"))


def is_displayable_codepoint(codepoint: int) -> bool:
    """Return whether a code point is eligible for the display catalog."""
    return (
        0 < codepoint <= 0x10FFFF
        and not 0xD800 <= codepoint <= 0xDFFF
        and unicodedata.category(chr(codepoint)) not in _NON_DISPLAYABLE_CATEGORIES
    )


def complete_codepoints(font_path: Path) -> list[int]:
    """Return every displayable Unicode scalar mapped by the source font."""
    cmap = TTFont(font_path, recalcTimestamp=False).getBestCmap() or {}
    return sorted(codepoint for codepoint in cmap if is_displayable_codepoint(codepoint))


def _glyph_raster(font: ImageFont.FreeTypeFont, codepoint: int) -> tuple[bytes, int, int, int, int, int, int]:
    character = chr(codepoint)
    left, top, right, bottom = font.getbbox(character)
    width = max(right - left, 0)
    height = max(bottom - top, 0)
    advance = int(round(font.getlength(character)))
    for name, value, lower, upper in (
        ("width", width, 0, 0xFF),
        ("height", height, 0, 0xFF),
        ("advance", advance, -0x80, 0x7F),
        ("bearing_x", left, -0x80, 0x7F),
        ("bearing_y", top, -0x80, 0x7F),
    ):
        if not lower <= value <= upper:
            raise ValueError(f"U+{codepoint:04X} {name} cannot fit catalog record: {value}")
    if not width or not height:
        return b"", width, height, advance, left, top, FLAG_EMPTY

    bitmap = Image.new("L", (width, height), 0)
    ImageDraw.Draw(bitmap).text((-left, -top), character, font=font, fill=255)
    coverage = bitmap.tobytes()
    packed = bytearray((len(coverage) + 1) // 2)
    nonempty = False
    for index, alpha in enumerate(coverage):
        nibble = (alpha * 15 + 127) // 255
        nonempty |= bool(nibble)
        packed[index // 2] |= nibble << (4 if index % 2 == 0 else 0)
    return bytes(packed), width, height, advance, left, top, 0 if nonempty else FLAG_EMPTY


def build_catalog(font_path: Path, index_path: Path, data_path: Path, pixel_size: int = 24) -> None:
    """Rasterize every cmap glyph into a sorted, bucket-addressable binary catalog."""
    if pixel_size <= 0:
        raise ValueError("pixel size must be positive")
    codepoints = complete_codepoints(font_path)
    if not codepoints:
        raise ValueError(f"font has no valid Unicode cmap entries: {font_path}")
    font = ImageFont.truetype(str(font_path), pixel_size)
    payload = bytearray()
    records: list[bytes] = []
    bucket_ends = [0] * (BUCKET_COUNT + 1)
    current_bucket = 0
    for record_index, codepoint in enumerate(codepoints):
        bucket = codepoint >> 8
        while current_bucket <= bucket:
            bucket_ends[current_bucket] = record_index
            current_bucket += 1
        bitmap, width, height, advance, bearing_x, bearing_y, flags = _glyph_raster(font, codepoint)
        if len(bitmap) > 0xFFFF:
            raise ValueError(f"U+{codepoint:04X} raster data cannot fit catalog record")
        records.append(
            RECORD.pack(
                codepoint,
                len(payload),
                len(bitmap),
                bucket,
                width,
                height,
                advance,
                bearing_x,
                bearing_y,
                flags,
            )
        )
        payload.extend(bitmap)
    while current_bucket <= BUCKET_COUNT:
        bucket_ends[current_bucket] = len(records)
        current_bucket += 1

    index_path.parent.mkdir(parents=True, exist_ok=True)
    data_path.parent.mkdir(parents=True, exist_ok=True)
    payload_crc32 = zlib.crc32(payload)
    data_file = DATA_HEADER.pack(
        JIMIDOO_GLYPH_DATA_MAGIC,
        JIMIDOO_GLYPH_VERSION,
        DATA_HEADER.size,
        len(payload),
        pixel_size,
        DATA_BITS_PER_PIXEL,
        len(records),
        payload_crc32,
    ) + payload
    index = bytearray(
        INDEX_HEADER.pack(
            JIMIDOO_GLYPH_MAGIC,
            JIMIDOO_GLYPH_VERSION,
            INDEX_HEADER.size,
            pixel_size,
            RECORD.size,
            len(records),
            BUCKET_COUNT,
            len(data_file),
            len(payload),
            payload_crc32,
        )
    )
    index.extend(struct.pack(f"<{len(bucket_ends)}I", *bucket_ends))
    index.extend(b"".join(records))
    index_path.write_bytes(index)
    data_path.write_bytes(data_file)


def _a5i3(alpha: int) -> int:
    if alpha == 0:
        return 0
    return (max(1, (alpha * 31 + 127) // 255) << 3) | BOOTSTRAP_PALETTE_INDEX


def _profile_asset(font: ImageFont.FreeTypeFont, name: str,
                   codepoints: tuple[int, ...]) -> tuple[bytes, int]:
    image = bytearray(PROFILE_WIDTH * PROFILE_HEIGHT)
    records: list[bytes] = []
    cursor_x = 0
    cursor_y = 0
    shelf_height = 0
    for codepoint in codepoints:
        packed, width, height, advance, bearing_x, bearing_y, flags = \
            _glyph_raster(font, codepoint)
        x = 0
        y = 0
        if width and height:
            outer_width = width + PROFILE_PADDING * 2
            outer_height = height + PROFILE_PADDING * 2
            if outer_width > PROFILE_WIDTH or outer_height > PROFILE_HEIGHT:
                raise ProfileCapacityError(
                    f"font profile {name} cannot fit U+{codepoint:04X}"
                )
            if cursor_x + outer_width > PROFILE_WIDTH:
                cursor_x = 0
                cursor_y += shelf_height
                shelf_height = 0
            if cursor_y + outer_height > PROFILE_HEIGHT:
                raise ProfileCapacityError(
                    f"font profile {name} cannot fit U+{codepoint:04X}"
                )
            x = cursor_x + PROFILE_PADDING
            y = cursor_y + PROFILE_PADDING
            for pixel_index in range(width * height):
                source = packed[pixel_index // 2]
                alpha4 = (source >> (4 if pixel_index % 2 == 0 else 0)) & 15
                if alpha4:
                    alpha5 = (alpha4 * 31 + 7) // 15
                    row = pixel_index // width
                    column = pixel_index % width
                    image[(y + row) * PROFILE_WIDTH + x + column] = \
                        (alpha5 << 3) | BOOTSTRAP_PALETTE_INDEX
            cursor_x += outer_width
            shelf_height = max(shelf_height, outer_height)
        records.append(PROFILE_RECORD.pack(
            codepoint, x, y, width, height, advance, bearing_x, bearing_y,
            flags,
        ))
    used_height = cursor_y + shelf_height
    payload = b"".join(records) + bytes(image)
    header = PROFILE_HEADER.pack(
        PROFILE_MAGIC, PROFILE_VERSION, PROFILE_HEADER.size,
        PROFILE_RECORD.size, PROFILE_WIDTH, PROFILE_HEIGHT, 0,
        len(records), len(records) * PROFILE_RECORD.size, len(image),
        zlib.crc32(payload),
    )
    return header + payload, used_height


def _write_profile(font: ImageFont.FreeTypeFont, name: str,
                   codepoints: tuple[int, ...],
                   output_dir: Path) -> ProfileDescriptor:
    contents, used_height = _profile_asset(font, name, codepoints)
    path = output_dir / f"jimidou_{name}.profile.bin"
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(contents)
    return ProfileDescriptor(name, path, len(codepoints), used_height,
                             PROFILE_WIDTH * PROFILE_HEIGHT)


def _write_profile_header(profiles: list[ProfileDescriptor],
                          header_path: Path,
                          mappings: dict[str, str]) -> None:
    enum_names = {
        profile.name: "FONT_PROFILE_" + profile.name.upper()
        for profile in profiles
    }
    lines = [
        "#ifndef JIMIDOU_FONT_PROFILES_H",
        "#define JIMIDOU_FONT_PROFILES_H",
        "",
        "#include <stdint.h>",
        "",
        f"#define JIMIDOO_FONT_PROFILE_MAGIC UINT32_C(0x{int.from_bytes(PROFILE_MAGIC, 'little'):08X})",
        f"#define JIMIDOO_FONT_PROFILE_VERSION {PROFILE_VERSION}",
        f"#define JIMIDOO_FONT_PROFILE_HEADER_SIZE {PROFILE_HEADER.size}",
        f"#define JIMIDOO_FONT_PROFILE_RECORD_SIZE {PROFILE_RECORD.size}",
        "",
        "typedef enum FontProfileId {",
    ]
    lines.extend(f"    {enum_names[profile.name]}," for profile in profiles)
    lines.extend([
        "    FONT_PROFILE_COUNT,",
        "    FONT_PROFILE_INVALID = FONT_PROFILE_COUNT",
        "} FontProfileId;",
        "",
        "typedef struct JimiDooFontProfileDescriptor {",
        "    const char *path;",
        "    uint16_t atlas_width;",
        "    uint16_t atlas_height;",
        "    uint16_t glyph_count;",
        "} JimiDooFontProfileDescriptor;",
        "",
        "static const JimiDooFontProfileDescriptor",
        "jimidou_font_profiles[FONT_PROFILE_COUNT] = {",
    ])
    lines.extend(
        f'    [{enum_names[profile.name]}] = {{ "nitro:/fonts/{profile.path.name}", '
        f"{PROFILE_WIDTH}, {PROFILE_HEIGHT}, {profile.glyph_count} }},"
        for profile in profiles
    )
    lines.extend(["};", ""])
    for mapping_name in (
        "UI_ZH_CN", "BATTLE_ZH_CN", "UI_EN", "BATTLE_EN",
        "DEBUG_ZH_CN", "DEBUG_EN",
    ):
        lines.append(
            f"#define JIMIDOO_FONT_PROFILE_{mapping_name} "
            f"{enum_names[mappings[mapping_name]]}"
        )
    lines.extend(["", "#endif", ""])
    header_path.parent.mkdir(parents=True, exist_ok=True)
    header_path.write_text("\n".join(lines), encoding="utf-8", newline="\n")


def build_font_profiles(font_path: Path, output_dir: Path,
                        header_path: Path,
                        pixel_size: int = 24) -> list[ProfileDescriptor]:
    """Build fixed runtime atlases, splitting formal UI/battle if required."""
    if pixel_size <= 0:
        raise ValueError("pixel size must be positive")
    font = ImageFont.truetype(str(font_path), pixel_size)
    profiles: list[ProfileDescriptor] = []
    mappings: dict[str, str] = {}
    for language, suffix in (("zh_cn", "ZH_CN"), ("en", "EN")):
        game_name = f"game_{language}"
        try:
            profile = _write_profile(
                font, game_name,
                collect_profile_codepoints(language, "game"), output_dir,
            )
        except ProfileCapacityError:
            ui_name = f"ui_{language}"
            battle_name = f"battle_{language}"
            profiles.extend((
                _write_profile(
                    font, ui_name,
                    collect_profile_codepoints(language, "ui"), output_dir,
                ),
                _write_profile(
                    font, battle_name,
                    collect_profile_codepoints(language, "battle"), output_dir,
                ),
            ))
            mappings[f"UI_{suffix}"] = ui_name
            mappings[f"BATTLE_{suffix}"] = battle_name
        else:
            profiles.append(profile)
            mappings[f"UI_{suffix}"] = game_name
            mappings[f"BATTLE_{suffix}"] = game_name
    for language, suffix in (("zh_cn", "ZH_CN"), ("en", "EN")):
        debug_name = f"debug_{language}"
        profiles.append(_write_profile(
            font, debug_name,
            collect_profile_codepoints(language, "debug"), output_dir,
        ))
        mappings[f"DEBUG_{suffix}"] = debug_name
    _write_profile_header(profiles, header_path, mappings)
    return profiles


def build_bootstrap(font_path: Path, image_path: Path, header_path: Path, pixel_size: int = 24) -> None:
    """Build the CPU-resident Loading A5I3 atlas used during cache swaps."""
    cmap = TTFont(font_path, recalcTimestamp=False).getBestCmap() or {}
    missing = [codepoint for codepoint in BOOTSTRAP_CODEPOINTS if codepoint not in cmap]
    if missing:
        raise ValueError("font lacks bootstrap glyphs: " + ", ".join(f"U+{value:04X}" for value in missing))
    if pixel_size <= 0 or pixel_size > BOOTSTRAP_HEIGHT:
        raise ValueError(f"bootstrap pixel size must be in 1..{BOOTSTRAP_HEIGHT}")
    font = ImageFont.truetype(str(font_path), pixel_size)
    atlas = Image.new("L", (BOOTSTRAP_WIDTH, BOOTSTRAP_HEIGHT), 0)
    draw = ImageDraw.Draw(atlas)
    metrics: list[tuple[int, int, int, int, int, int, int, int]] = []
    cursor_x = 0
    cursor_y = 0
    shelf_height = 0
    for codepoint in BOOTSTRAP_CODEPOINTS:
        left, top, right, bottom = font.getbbox(chr(codepoint))
        width, height = max(right - left, 0), max(bottom - top, 0)
        if width > BOOTSTRAP_WIDTH or height > BOOTSTRAP_HEIGHT:
            raise ValueError(f"bootstrap U+{codepoint:04X} does not fit the atlas")
        if width and cursor_x + width > BOOTSTRAP_WIDTH:
            cursor_x = 0
            cursor_y += shelf_height
            shelf_height = 0
        if cursor_y + height > BOOTSTRAP_HEIGHT:
            raise ValueError("bootstrap glyphs do not fit the 256x256 CPU atlas")
        x, y = cursor_x, cursor_y
        draw.text((x - left, y - top), chr(codepoint), font=font, fill=255)
        metrics.append((codepoint, x, y, width, height, int(round(font.getlength(chr(codepoint)))), left, top))
        if width:
            cursor_x += width + BOOTSTRAP_PADDING
            shelf_height = max(shelf_height, height + BOOTSTRAP_PADDING)
    image_path.parent.mkdir(parents=True, exist_ok=True)
    header_path.parent.mkdir(parents=True, exist_ok=True)
    payload = bytes(_a5i3(alpha) for alpha in atlas.tobytes())
    image_path.write_bytes(
        BOOTSTRAP_HEADER.pack(
            JIMIDOO_BOOTSTRAP_MAGIC,
            JIMIDOO_BOOTSTRAP_VERSION,
            BOOTSTRAP_HEADER.size,
            len(payload),
            BOOTSTRAP_WIDTH,
            BOOTSTRAP_HEIGHT,
            pixel_size,
            BOOTSTRAP_PALETTE_INDEX,
            len(metrics),
            zlib.crc32(payload),
        ) + payload
    )
    lines = [
        "#ifndef JIMIDOU_BOOTSTRAP_FONT_H",
        "#define JIMIDOU_BOOTSTRAP_FONT_H",
        "",
        "#include <stdint.h>",
        "",
        "typedef struct JimiDooBootstrapGlyphMetric {",
        "    uint32_t codepoint;",
        "    uint8_t x;",
        "    uint8_t y;",
        "    uint8_t width;",
        "    uint8_t height;",
        "    int8_t advance_x;",
        "    int8_t bearing_x;",
        "    int8_t bearing_y;",
        "} JimiDooBootstrapGlyphMetric;",
        "",
        f"#define JIMIDOO_BOOTSTRAP_FONT_WIDTH {BOOTSTRAP_WIDTH}",
        f"#define JIMIDOO_BOOTSTRAP_FONT_HEIGHT {BOOTSTRAP_HEIGHT}",
        f"#define JIMIDOO_BOOTSTRAP_FONT_GLYPH_COUNT {len(metrics)}",
        "#define JIMIDOO_BOOTSTRAP_FONT_PALETTE_COLOR UINT16_C(0x7FFF)",
        "#define JIMIDOO_BOOTSTRAP_MAGIC UINT32_C(0x3146424A)",
        f"#define JIMIDOO_BOOTSTRAP_VERSION {JIMIDOO_BOOTSTRAP_VERSION}",
        f"#define JIMIDOO_BOOTSTRAP_HEADER_SIZE {BOOTSTRAP_HEADER.size}",
        f"#define JIMIDOO_BOOTSTRAP_PALETTE_INDEX {BOOTSTRAP_PALETTE_INDEX}",
        f"#define JIMIDOO_BOOTSTRAP_PIXEL_SIZE {pixel_size}",
        "",
        "static const JimiDooBootstrapGlyphMetric jimidou_bootstrap_font_glyphs[JIMIDOO_BOOTSTRAP_FONT_GLYPH_COUNT] = {",
    ]
    lines.extend(
        f"    {{ 0x{codepoint:X}, {x}, {y}, {width}, {height}, {advance}, {bearing_x}, {bearing_y} }},"
        for codepoint, x, y, width, height, advance, bearing_x, bearing_y in metrics
    )
    lines.extend(["};", "", "#endif", ""])
    header_path.write_text("\n".join(lines), encoding="utf-8", newline="\n")


def write_format_header(header_path: Path) -> None:
    """Emit C constants matching the fixed binary catalog layout."""
    header_path.parent.mkdir(parents=True, exist_ok=True)
    header_path.write_text(
        "\n".join(
            [
                "#ifndef JIMIDOU_GLYPH_FORMAT_H",
                "#define JIMIDOU_GLYPH_FORMAT_H",
                "",
                "#include <stdint.h>",
                "",
                "/* Little-endian packed record format: <IIHHBBbbbB (18 bytes). */",
                "#define JIMIDOO_GLYPH_MAGIC UINT32_C(0x3249474A)",
                "#define JIMIDOO_GLYPH_DATA_MAGIC UINT32_C(0x3244474A)",
                f"#define JIMIDOO_GLYPH_VERSION {JIMIDOO_GLYPH_VERSION}",
                f"#define JIMIDOO_GLYPH_INDEX_HEADER_SIZE {INDEX_HEADER.size}",
                f"#define JIMIDOO_GLYPH_DATA_HEADER_SIZE {DATA_HEADER.size}",
                f"#define JIMIDOO_GLYPH_DATA_BITS_PER_PIXEL {DATA_BITS_PER_PIXEL}",
                f"#define JIMIDOO_GLYPH_RECORD_SIZE {JIMIDOO_GLYPH_RECORD_SIZE}",
                f"#define JIMIDOO_GLYPH_BUCKET_COUNT {BUCKET_COUNT}",
                "",
                "typedef struct JimiDooGlyphMetric {",
                "    uint32_t codepoint;",
                "    uint16_t x;",
                "    uint16_t y;",
                "    uint16_t width;",
                "    uint16_t height;",
                "    int16_t advance_x;",
                "    int16_t bearing_x;",
                "    int16_t bearing_y;",
                "} JimiDooGlyphMetric;",
                "",
                "#if defined(_MSC_VER)",
                "#pragma pack(push, 1)",
                "#define JIMIDOO_GLYPH_PACKED",
                "#else",
                "#define JIMIDOO_GLYPH_PACKED __attribute__((packed))",
                "#endif",
                "",
                "typedef struct JIMIDOO_GLYPH_PACKED JimiDooGlyphRecord {",
                "    uint32_t codepoint;",
                "    uint32_t data_offset;",
                "    uint16_t data_length;",
                "    uint16_t bucket;",
                "    uint8_t width;",
                "    uint8_t height;",
                "    int8_t advance_x;",
                "    int8_t bearing_x;",
                "    int8_t bearing_y;",
                "    uint8_t flags;",
                "} JimiDooGlyphRecord;",
                "",
                "#if defined(_MSC_VER)",
                "#pragma pack(pop)",
                "#endif",
                "#undef JIMIDOO_GLYPH_PACKED",
                "",
                "_Static_assert(sizeof(JimiDooGlyphRecord) == JIMIDOO_GLYPH_RECORD_SIZE,",
                "               \"glyph record format must remain packed\");",
                "",
                "#endif",
                "",
            ]
        ),
        encoding="utf-8",
        newline="\n",
    )


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--font", type=Path, default=Path(os.environ.get("FONT_FILE", DEFAULT_FONT)))
    parser.add_argument("--index", type=Path, default=DEFAULT_INDEX)
    parser.add_argument("--data", type=Path, default=DEFAULT_DATA)
    parser.add_argument("--format-header", type=Path, default=DEFAULT_FORMAT_HEADER)
    parser.add_argument("--bootstrap-image", type=Path, default=DEFAULT_BOOTSTRAP_IMAGE)
    parser.add_argument("--bootstrap-header", type=Path, default=DEFAULT_BOOTSTRAP_HEADER)
    parser.add_argument("--profile-dir", type=Path, default=DEFAULT_PROFILE_DIR)
    parser.add_argument("--profile-header", type=Path, default=DEFAULT_PROFILE_HEADER)
    parser.add_argument("--pixel-size", type=int, default=24)
    arguments = parser.parse_args()
    if not arguments.font.is_file():
        raise FileNotFoundError(f"font does not exist: {arguments.font}")
    build_catalog(arguments.font, arguments.index, arguments.data, arguments.pixel_size)
    build_bootstrap(arguments.font, arguments.bootstrap_image, arguments.bootstrap_header, arguments.pixel_size)
    write_format_header(arguments.format_header)
    build_font_profiles(arguments.font, arguments.profile_dir,
                        arguments.profile_header, arguments.pixel_size)


if __name__ == "__main__":
    main()
