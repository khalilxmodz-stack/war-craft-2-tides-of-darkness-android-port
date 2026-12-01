#!/usr/bin/env python3
"""Extract Warcraft II demo sprites and terrain tiles into the engine's W2SP RGBA format.

The original DOS archive is treated as an input data source only. DOS executables,
drivers, setup utilities, sound data and unrelated documents are never copied to APK assets.
"""
from __future__ import annotations

import json
import math
import shutil
import struct
import sys
import zipfile
from dataclasses import dataclass
from pathlib import Path
from typing import Iterable

W2SP_HEADER = struct.Struct("<4sHHHHhh")
PLAYER_SWATCHES = {
    "human": (
        ((0x44, 0x04, 0x00), (0x5C, 0x04, 0x00), (0x7C, 0x00, 0x00), (0xA4, 0x00, 0x00)),
        ((0x44, 0x04, 0x00), (0x5C, 0x04, 0x00), (0x7C, 0x00, 0x00), (0xA4, 0x00, 0x00)),
    ),
    "orc": (
        ((0x44, 0x04, 0x00), (0x5C, 0x04, 0x00), (0x7C, 0x00, 0x00), (0xA4, 0x00, 0x00)),
        ((0x00, 0x04, 0x4C), (0x00, 0x14, 0x6C), (0x00, 0x24, 0x94), (0x00, 0x3C, 0xC0)),
    ),
}


@dataclass
class WarArchive:
    data: bytes
    magic: int
    file_id: int
    offsets: list[int]

    @classmethod
    def parse(cls, data: bytes) -> "WarArchive":
        if len(data) < 8:
            raise ValueError("WAR file is shorter than its header")
        magic, count, file_id = struct.unpack_from("<IHH", data, 0)
        if magic not in (0x18, 0x19):
            raise ValueError(f"unsupported WAR magic 0x{magic:08x}")
        if count == 0 or count > 4096 or 8 + count * 4 > len(data):
            raise ValueError("invalid WAR entry table")
        offsets = list(struct.unpack_from(f"<{count}I", data, 8))
        for offset in offsets:
            if offset != 0xFFFFFFFF and (offset < 8 + count * 4 or offset + 4 > len(data)):
                raise ValueError("WAR entry offset is outside the file")
        return cls(data, magic, file_id, offsets)

    def entry(self, index: int) -> bytes:
        if index < 0 or index >= len(self.offsets):
            raise IndexError(f"WAR entry {index} is out of range")
        offset = self.offsets[index]
        if offset == 0xFFFFFFFF:
            raise ValueError(f"WAR entry {index} is empty")
        descriptor = struct.unpack_from("<I", self.data, offset)[0]
        flags, unpacked_size = descriptor >> 24, descriptor & 0x00FFFFFF
        if unpacked_size <= 0 or unpacked_size > 64 * 1024 * 1024:
            raise ValueError(f"WAR entry {index} has invalid decoded size {unpacked_size}")
        cursor = offset + 4
        if flags == 0x00:
            end = cursor + unpacked_size
            if end > len(self.data):
                raise ValueError(f"WAR entry {index} is truncated")
            return self.data[cursor:end]
        if flags != 0x20:
            raise ValueError(f"WAR entry {index} uses unsupported compression flag 0x{flags:02x}")

        output = bytearray()
        history = bytearray(4096)
        history_pos = 0
        while len(output) < unpacked_size:
            if cursor >= len(self.data):
                raise ValueError(f"WAR entry {index} has a truncated LZ stream")
            bits = self.data[cursor]
            cursor += 1
            for _ in range(8):
                if len(output) >= unpacked_size:
                    break
                if bits & 1:
                    if cursor >= len(self.data):
                        raise ValueError(f"WAR entry {index} has a truncated literal")
                    value = self.data[cursor]
                    cursor += 1
                    output.append(value)
                    history[history_pos & 0xFFF] = value
                    history_pos += 1
                else:
                    if cursor + 2 > len(self.data):
                        raise ValueError(f"WAR entry {index} has a truncated back-reference")
                    word = struct.unpack_from("<H", self.data, cursor)[0]
                    cursor += 2
                    count = (word >> 12) + 3
                    source = word & 0x0FFF
                    for _ in range(count):
                        if len(output) >= unpacked_size:
                            break
                        value = history[source & 0xFFF]
                        source += 1
                        output.append(value)
                        history[history_pos & 0xFFF] = value
                        history_pos += 1
                bits >>= 1
        return bytes(output)


def read_palette(archive: WarArchive) -> tuple[int, list[tuple[int, int, int, int]]]:
    candidates = [2, 18, 10, 251, 314, 315, 316, 317, 318, 319]
    palette_data = None
    selected = None
    for index in candidates:
        try:
            candidate = archive.entry(index)
        except (IndexError, ValueError):
            continue
        if len(candidate) == 768:
            palette_data, selected = candidate, index
            break
    if palette_data is None:
        for index in range(len(archive.offsets)):
            try:
                candidate = archive.entry(index)
            except (IndexError, ValueError):
                continue
            if len(candidate) == 768:
                palette_data, selected = candidate, index
                break
    if palette_data is None:
        raise ValueError("no 256-colour palette (768 bytes) was found in MAINDAT.WAR")
    palette = []
    for i in range(256):
        r, g, b = palette_data[i * 3:i * 3 + 3]
        palette.append((min(255, r << 2), min(255, g << 2), min(255, b << 2), 0 if i == 0 else 255))
    print(f"Using palette entry {selected}")
    return palette


def recolor(rgb: tuple[int, int, int], team: str) -> tuple[int, int, int]:
    if team == "human":
        return rgb
    source, target = PLAYER_SWATCHES[team]
    for original, replacement in zip(source[0], target[1]):
        if rgb == original:
            return replacement
    return rgb


def decode_grp(data: bytes) -> tuple[int, int, list[tuple[int, int, int, int, bytes]]]:
    if len(data) < 6:
        raise ValueError("GRP entry has no header")
    count, max_width, max_height = struct.unpack_from("<HHH", data, 0)
    if not (1 <= count <= 512 and 1 <= max_width <= 1024 and 1 <= max_height <= 1024):
        raise ValueError("GRP dimensions or frame count are invalid")
    if 6 + count * 8 > len(data):
        raise ValueError("GRP frame directory is truncated")
    frames = []
    for frame_index in range(count):
        xoff, yoff, width, height, data_offset = struct.unpack_from("<BBBBI", data, 6 + frame_index * 8)
        if not width or not height or width > max_width or height > max_height:
            raise ValueError("GRP frame has invalid dimensions")
        if data_offset + height * 2 > len(data):
            raise ValueError("GRP frame scanline table is out of range")
        pixels = bytearray(width * height)
        rows = data_offset
        for y in range(height):
            relative = struct.unpack_from("<H", data, rows + y * 2)[0]
            cursor = rows + relative
            if cursor >= len(data):
                raise ValueError("GRP scanline offset is out of range")
            x = 0
            while x < width:
                if cursor >= len(data):
                    raise ValueError("GRP scanline is truncated")
                code = data[cursor]
                cursor += 1
                if code & 0x80:
                    run = code & 0x7F
                    if run == 0:
                        raise ValueError("GRP contains a zero-length transparent run")
                    x += min(run, width - x)
                elif code & 0x40:
                    run = code & 0x3F
                    if run == 0 or cursor >= len(data):
                        raise ValueError("GRP contains an invalid repeat run")
                    value = data[cursor]
                    cursor += 1
                    run = min(run, width - x)
                    pixels[y * width + x:y * width + x + run] = bytes([value]) * run
                    x += run
                else:
                    run = code
                    if run == 0 or cursor + run > len(data):
                        raise ValueError("GRP contains an invalid literal run")
                    run = min(run, width - x)
                    pixels[y * width + x:y * width + x + run] = data[cursor:cursor + run]
                    cursor += run
                    x += run
        frames.append((xoff, yoff, width, height, bytes(pixels)))
    return frames


def to_rgba(indices: bytes, palette: list[tuple[int, int, int, int]], team: str = "human") -> bytes:
    out = bytearray(len(indices) * 4)
    for i, index in enumerate(indices):
        r, g, b, a = palette[index]
        if index != 0:
            r, g, b = recolor((r, g, b), team)
        out[i * 4:i * 4 + 4] = bytes((r, g, b, a))
    return bytes(out)


def write_w2sp(path: Path, width: int, height: int, xoff: int, yoff: int, rgba: bytes) -> None:
    if width <= 0 or height <= 0 or len(rgba) != width * height * 4:
        raise ValueError("invalid W2SP image")
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("wb") as f:
        f.write(W2SP_HEADER.pack(b"W2SP", width, height, canvas_width, canvas_height, xoff, yoff))
        f.write(rgba)


def decode_tileset(archive: WarArchive, palette: list[tuple[int, int, int, int]]) -> list[tuple[int, int, bytes]]:
    minitile_offsets = archive.entry(3)
    minitile_pixels = archive.entry(4)
    tile_map = archive.entry(5)
    result = []
    tile_ids = [j * 16 + i for j in range(1, 13) for i in range(16)]
    tile_ids += [j * 0x100 + i * 0x10 + k for j in range(1, 10) for i in range(14) for k in range(16)]
    flip = [7, 6, 5, 4, 3, 2, 1, 0]
    for tile_id in tile_ids:
        map_offset = ((tile_id >> 4) * 42) + ((tile_id & 0x0F) * 2)
        if map_offset + 2 > len(tile_map):
            continue
        mini_block = struct.unpack_from("<H", tile_map, map_offset)[0] * 32
        if mini_block == 0 or mini_block + 32 > len(minitile_offsets):
            continue
        indices = bytearray(32 * 32)
        valid = True
        for block in range(16):
            word = struct.unpack_from("<H", minitile_offsets, mini_block + block * 2)[0]
            offset = (word & 0xFFFC) * 16
            if offset + 64 > len(minitile_pixels):
                valid = False
                break
            flip_x, flip_y = bool(word & 2), bool(word & 1)
            block_x, block_y = (block % 4) * 8, (block // 4) * 8
            for y in range(8):
                sy = flip[y] if flip_y else y
                for x in range(8):
                    sx = flip[x] if flip_x else x
                    indices[(block_y + y) * 32 + block_x + x] = minitile_pixels[offset + sy * 8 + sx]
        if valid and any(indices):
            rgba = to_rgba(bytes(indices), palette)
            result.append((tile_id, 32, rgba))
    return result


def choose_terrain_tiles(tiles: list[tuple[int, int, bytes]]) -> dict[str, tuple[int, bytes]]:
    targets = {
        "grass": (75, 130, 55),
        "water": (35, 100, 170),
        "forest": (28, 76, 35),
        "dirt": (135, 102, 64),
        "rock": (112, 112, 112),
        "gold": (205, 175, 45),
    }
    scored = []
    for tile_id, size, rgba in tiles:
        pixels = [rgba[i:i + 4] for i in range(0, len(rgba), 4) if rgba[i + 3] > 0]
        if not pixels:
            continue
        avg = tuple(sum(px[channel] for px in pixels) / len(pixels) for channel in range(3))
        scored.append((tile_id, rgba, avg))
    selected = {}
    used = set()
    for name, target in targets.items():
        candidates = sorted(
            ((sum((avg[i] - target[i]) ** 2 for i in range(3)), tile_id, rgba) for tile_id, rgba, avg in scored if tile_id not in used),
            key=lambda item: item[0],
        )
        if candidates:
            _, tile_id, rgba = candidates[0]
            selected[name] = (tile_id, rgba)
            used.add(tile_id)
    return selected


UNIT_ENTRIES = {
    "worker_human": 47, "worker_orc": 48,
    "soldier_human": 45, "soldier_orc": 46,
    "archer_human": 53, "archer_orc": 54,
    "siege_human": 49, "siege_orc": 50,
    "scout_human": 51, "scout_orc": 52,
}
BUILDING_ENTRIES = {
    "farm_human": 92, "farm_orc": 93,
    "barracks_human": 94, "barracks_orc": 95,
    "guardtower_human": 80, "guardtower_orc": 81,
    "townhall_human": 100, "townhall_orc": 101,
    "techcenter_human": 84, "techcenter_orc": 85,
}


def extract_archive(archive_path: Path, output_dir: Path) -> dict:
    with zipfile.ZipFile(archive_path) as zf:
        candidates = [n for n in zf.namelist() if n.upper().endswith("/MAINDAT.WAR")]
        if not candidates:
            raise ValueError("DOSBOX archive does not contain DEMODATA/MAINDAT.WAR")
        member = next((n for n in candidates if "DEMODATA" in n.upper()), candidates[0])
        war = WarArchive.parse(zf.read(member))
    palette = read_palette(war)
    output_dir.mkdir(parents=True, exist_ok=True)
    sprite_dir, tile_dir = output_dir / "sprites", output_dir / "tiles"
    for directory in (sprite_dir, tile_dir):
        directory.mkdir(parents=True, exist_ok=True)
        for old in directory.glob("*.w2sp"):
            old.unlink()

    report = {"source": member, "war_magic": war.magic, "war_entries": len(war.offsets), "palette_entry": palette_entry, "sprites": {}, "terrain": {}}
    for key, entry_id in {**UNIT_ENTRIES, **building_entries}.items():
        try:
            raw = war.entry(entry_id)
            canvas_width, canvas_height, frames = decode_grp(raw)
        except (IndexError, ValueError, struct.error):
            continue
        team = key.rsplit("_", 1)[-1]
        written = 0
        for frame_index, (xoff, yoff, width, height, indices) in enumerate(frames[:8]):
            filename = f"{key}_{frame_index:02d}.w2sp"
            write_w2sp(sprite_dir / filename, width, height, canvas_width, canvas_height, xoff, yoff, to_rgba(indices, palette, team))
            written += 1
        if written:
            report["sprites"][key] = {"entry": entry_id, "frames": written}

    try:
        tiles = decode_tileset(war, palette, palette_entry)
        selected = choose_terrain_tiles(tiles)
    except (IndexError, ValueError, struct.error):
        tiles, selected = [], {}
    for name, (tile_id, rgba) in selected.items():
        write_w2sp(tile_dir / f"terrain_{name}.w2sp", 32, 32, 32, 32, 0, 0, rgba)
        report["terrain"][name] = {"tile_id": tile_id, "size": "32x32"}

    if not report["sprites"]:
        raise ValueError("no usable unit/building GRP sprites were decoded from MAINDAT.WAR")
    if not report["terrain"]:
        print("WARNING: no tileset decoded; terrain will use engine fallback colors")
    with (output_dir / "asset_manifest.json").open("w", encoding="utf-8") as f:
        json.dump(report, f, indent=2)
    print(f"Extracted {len(report['sprites'])} sprite groups and {len(report['terrain'])} terrain textures")
    return report


def main(argv: list[str]) -> int:
    archive = Path(argv[1] if len(argv) > 1 else "DOSBOX_WAR2.ZIP")
    output = Path(argv[2] if len(argv) > 2 else "android/app/src/main/assets/warcraft2")
    try:
        report = extract_archive(archive, output)
    except (OSError, zipfile.BadZipFile, ValueError, struct.error) as exc:
        print(f"Asset extraction failed: {exc}", file=sys.stderr)
        return 1
    print(json.dumps(report, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv))
