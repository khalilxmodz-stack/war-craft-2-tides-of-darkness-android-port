#!/usr/bin/env python3
"""Extract Warcraft II DOS GRP sprites and terrain mini-tiles into engine W2SP assets."""
from __future__ import annotations

import json
import struct
import sys
import zipfile
from dataclasses import dataclass
from pathlib import Path

W2SP_HEADER = struct.Struct("<4sHHHHhh")
PLAYER_SWATCHES = {
    "human": ((0x44, 0x04, 0x00), (0x5C, 0x04, 0x00), (0x7C, 0x00, 0x00), (0xA4, 0x00, 0x00)),
    "orc": ((0x00, 0x04, 0x4C), (0x00, 0x14, 0x6C), (0x00, 0x24, 0x94), (0x00, 0x3C, 0xC0)),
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
        raw_offsets = struct.unpack_from(f"<{count}I", data, 8)
        offsets = []
        table_end = 8 + count * 4
        for offset in raw_offsets:
            # DOS game archives can contain unused/invalid table slots. The
            # original wartool ignores them instead of rejecting the archive.
            if offset == 0xFFFFFFFF or offset < table_end or offset + 4 > len(data):
                offsets.append(0xFFFFFFFF)
                continue
            descriptor = struct.unpack_from("<I", data, offset)[0]
            flags, decoded_size = descriptor >> 24, descriptor & 0x00FFFFFF
            if flags not in (0x00, 0x20) or decoded_size == 0:
                offsets.append(0xFFFFFFFF)
                continue
            if flags == 0x00 and offset + 4 + decoded_size > len(data):
                offsets.append(0xFFFFFFFF)
                continue
            offsets.append(offset)
        if not any(offset != 0xFFFFFFFF for offset in offsets):
            raise ValueError("WAR archive has no valid entry offsets")
        return cls(data, magic, file_id, offsets)

    def entry(self, index: int) -> bytes:
        if index < 0 or index >= len(self.offsets):
            raise IndexError(f"WAR entry {index} is out of range")
        offset = self.offsets[index]
        if offset == 0xFFFFFFFF:
            raise ValueError(f"WAR entry {index} is empty")
        descriptor = struct.unpack_from("<I", self.data, offset)[0]
        flags, decoded_size = descriptor >> 24, descriptor & 0x00FFFFFF
        if decoded_size <= 0 or decoded_size > 64 * 1024 * 1024:
            raise ValueError(f"WAR entry {index} has invalid decoded size {decoded_size}")
        cursor = offset + 4
        if flags == 0:
            end = cursor + decoded_size
            if end > len(self.data):
                raise ValueError(f"WAR entry {index} is truncated")
            return self.data[cursor:end]
        if flags != 0x20:
            raise ValueError(f"WAR entry {index} uses unsupported compression flag 0x{flags:02x}")

        output = bytearray()
        history = bytearray(4096)
        history_pos = 0
        while len(output) < decoded_size:
            if cursor >= len(self.data):
                raise ValueError(f"WAR entry {index} has a truncated LZ stream")
            control = self.data[cursor]
            cursor += 1
            for _ in range(8):
                if len(output) >= decoded_size:
                    break
                if control & 1:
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
                    run = (word >> 12) + 3
                    source = word & 0x0FFF
                    for _ in range(run):
                        if len(output) >= decoded_size:
                            break
                        value = history[source & 0x0FFF]
                        source += 1
                        output.append(value)
                        history[history_pos & 0x0FFF] = value
                        history_pos += 1
                control >>= 1
        return bytes(output)


def read_palette(archive: WarArchive) -> tuple[int, list[tuple[int, int, int, int]]]:
    candidates = [2, 18, 10, 251, 314, 315, 316, 317, 318, 319]
    selected = None
    palette_data = None
    for index in candidates + [i for i in range(len(archive.offsets)) if i not in candidates]:
        try:
            candidate = archive.entry(index)
        except (IndexError, ValueError):
            continue
        if len(candidate) == 768:
            selected, palette_data = index, candidate
            break
    if palette_data is None or selected is None:
        raise ValueError("no 256-colour palette (768 bytes) was found in MAINDAT.WAR")
    palette = []
    for index in range(256):
        r, g, b = palette_data[index * 3:index * 3 + 3]
        # GRP transparent pixels are palette index 255 in Warcraft II.
        palette.append((min(255, r << 2), min(255, g << 2), min(255, b << 2),
                        0 if index == 255 else 255))
    return selected, palette


def to_rgba(indices: bytes, palette: list[tuple[int, int, int, int]], team: str = "human") -> bytes:
    out = bytearray(len(indices) * 4)
    human = PLAYER_SWATCHES["human"]
    orc = PLAYER_SWATCHES["orc"]
    for i, index in enumerate(indices):
        r, g, b, alpha = palette[index]
        if team == "orc" and index != 255:
            for source, target in zip(human, orc):
                if (r, g, b) == source:
                    r, g, b = target
                    break
        out[i * 4:i * 4 + 4] = bytes((r, g, b, alpha))
    return bytes(out)


def decode_grp(data: bytes) -> tuple[int, int, list[tuple[int, int, int, int, bytes]]]:
    """Decode a Warcraft II GRP frame directory and per-scanline RLE."""
    if len(data) < 6:
        raise ValueError("GRP entry has no header")
    count, canvas_width, canvas_height = struct.unpack_from("<HHH", data, 0)
    if not (1 <= count <= 512 and 1 <= canvas_width <= 1024 and 1 <= canvas_height <= 1024):
        raise ValueError("GRP dimensions or frame count are invalid")
    if 6 + count * 8 > len(data):
        raise ValueError("GRP frame directory is truncated")

    frames = []
    for frame_index in range(count):
        xoff, yoff, width, height, encoded_offset = struct.unpack_from(
            "<BBBBI", data, 6 + frame_index * 8
        )
        if encoded_offset & 0x80000000:
            width += 256
        data_offset = encoded_offset & 0x7FFFFFFF
        if width <= 0 or height <= 0 or width > canvas_width or height > canvas_height:
            raise ValueError("GRP frame has invalid dimensions")

        # Archive variants differ in whether frame offsets include the 6-byte
        # GRP header. Validate both bases instead of rejecting the whole archive.
        minimum_table = 6 + count * 8
        rows = next((base for base in (data_offset - 6, data_offset)
                     if base >= minimum_table and base + height * 2 <= len(data)), None)
        if rows is None:
            raise ValueError("GRP frame scanline table is out of range")

        pixels = bytearray([255]) * (width * height)
        for y in range(height):
            relative = struct.unpack_from("<H", data, rows + y * 2)[0]
            cursor = rows + relative
            if cursor < rows + height * 2 or cursor >= len(data):
                cursor = data_offset + relative
            if cursor < 0 or cursor >= len(data):
                raise ValueError("GRP scanline offset is out of range")
            x = 0
            while x < width:
                if cursor >= len(data):
                    raise ValueError("GRP scanline is truncated")
                control = data[cursor]
                cursor += 1
                if control & 0x80:
                    run = control & 0x7F
                    if run == 0:
                        raise ValueError("GRP has a zero-length transparent run")
                    x += min(run, width - x)
                elif control & 0x40:
                    run = control & 0x3F
                    if run == 0 or cursor >= len(data):
                        raise ValueError("GRP has an invalid repeated run")
                    value = data[cursor]
                    cursor += 1
                    run = min(run, width - x)
                    pixels[y * width + x:y * width + x + run] = bytes([value]) * run
                    x += run
                else:
                    run = control & 0x3F
                    if run == 0 or cursor + run > len(data):
                        raise ValueError("GRP has an invalid literal run")
                    run = min(run, width - x)
                    pixels[y * width + x:y * width + x + run] = data[cursor:cursor + run]
                    cursor += run
                    x += run
        frames.append((xoff, yoff, width, height, bytes(pixels)))
    return canvas_width, canvas_height, frames


def write_w2sp(path: Path, width: int, height: int, canvas_width: int,
               canvas_height: int, xoff: int, yoff: int, rgba: bytes) -> None:
    if width <= 0 or height <= 0 or canvas_width < width or canvas_height < height:
        raise ValueError("invalid W2SP dimensions")
    if len(rgba) != width * height * 4:
        raise ValueError("invalid W2SP RGBA payload")
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("wb") as output:
        output.write(W2SP_HEADER.pack(b"W2SP", width, height, canvas_width,
                                      canvas_height, xoff, yoff))
        output.write(rgba)


def decode_tileset(archive: WarArchive, palette: list[tuple[int, int, int, int]],
                   palette_entry: int) -> list[tuple[int, int, bytes]]:
    """Compose 32x32 megatiles using each terrain palette's mini-tile tables."""
    terrain_sections = {2: (3, 4), 10: (11, 12), 18: (19, 20), 438: (439, 440)}
    if palette_entry not in terrain_sections:
        raise ValueError(f"no terrain section is known for palette entry {palette_entry}")
    mega_entry, mini_entry = terrain_sections[palette_entry]
    mega, mini = archive.entry(mega_entry), archive.entry(mini_entry)
    tile_count = len(mega) // 32
    flip_lookup = tuple(range(7, -1, -1))
    result = []
    for tile_id in range(16, tile_count):  # first sixteen are fog-of-war masks
        indices = bytearray([255]) * (32 * 32)
        valid = True
        for block in range(16):
            word = struct.unpack_from("<H", mega, tile_id * 32 + block * 2)[0]
            offset = (word & 0xFFFC) * 16
            if offset + 64 > len(mini):
                valid = False
                break
            flip_x, flip_y = bool(word & 2), bool(word & 1)
            block_x, block_y = (block % 4) * 8, (block // 4) * 8
            for y in range(8):
                source_y = flip_lookup[y] if flip_y else y
                for x in range(8):
                    source_x = flip_lookup[x] if flip_x else x
                    indices[(block_y + y) * 32 + block_x + x] = mini[offset + source_y * 8 + source_x]
        if valid and any(pixel != 255 for pixel in indices):
            result.append((tile_id, 32, to_rgba(bytes(indices), palette)))
    return result


def choose_terrain_tiles(tiles: list[tuple[int, int, bytes]]) -> dict[str, tuple[int, bytes]]:
    targets = {
        "grass": (110, 145, 185), "water": (45, 105, 180),
        "forest": (45, 75, 90), "dirt": (125, 115, 105),
        "rock": (125, 125, 135), "gold": (190, 175, 120),
    }
    scored = []
    for tile_id, _, rgba in tiles:
        visible = [rgba[i:i + 4] for i in range(0, len(rgba), 4) if rgba[i + 3] > 0]
        if not visible:
            continue
        average = tuple(sum(pixel[c] for pixel in visible) / len(visible) for c in range(3))
        scored.append((tile_id, rgba, average))
    selected = {}
    used = set()
    for name, target in targets.items():
        options = sorted(
            ((sum((average[c] - target[c]) ** 2 for c in range(3)), tile_id, rgba)
             for tile_id, rgba, average in scored if tile_id not in used),
            key=lambda item: item[0],
        )
        if options:
            _, tile_id, rgba = options[0]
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
BUILDING_ENTRIES_BY_PALETTE = {
    2: {
        "farm_human": 92, "farm_orc": 93, "barracks_human": 94, "barracks_orc": 95,
        "guardtower_human": 80, "guardtower_orc": 81, "townhall_human": 100,
        "townhall_orc": 101, "techcenter_human": 84, "techcenter_orc": 85,
    },
    18: {
        "farm_human": 134, "farm_orc": 135, "barracks_human": 136, "barracks_orc": 137,
        "guardtower_human": 169, "guardtower_orc": 170, "townhall_human": 142,
        "townhall_orc": 143, "techcenter_human": 160, "techcenter_orc": 161,
        "wall": 273,
    },
}


def extract_archive(archive_path: Path, output_dir: Path) -> dict:
    with zipfile.ZipFile(archive_path) as source:
        candidates = [name for name in source.namelist()
                      if name.upper().endswith("/MAINDAT.WAR")]
        if not candidates:
            raise ValueError("DOS archive does not contain MAINDAT.WAR")
        member = next((name for name in candidates if "DEMODATA" in name.upper()),
                      candidates[0])
        war = WarArchive.parse(source.read(member))
    if war.file_id != 1000:
        raise ValueError(f"MAINDAT.WAR has unexpected file id {war.file_id}")

    palette_entry, palette = read_palette(war)
    building_entries = BUILDING_ENTRIES_BY_PALETTE.get(palette_entry)
    if building_entries is None:
        raise ValueError(f"unsupported terrain palette entry {palette_entry}")

    sprite_dir, tile_dir = output_dir / "sprites", output_dir / "tiles"
    for directory in (sprite_dir, tile_dir):
        directory.mkdir(parents=True, exist_ok=True)
        for old_file in directory.glob("*.w2sp"):
            old_file.unlink()

    report = {
        "source": member, "war_magic": war.magic, "war_entries": len(war.offsets),
        "palette_entry": palette_entry, "sprites": {}, "terrain": {},
    }
    for key, entry_id in {**UNIT_ENTRIES, **building_entries}.items():
        try:
            canvas_w, canvas_h, frames = decode_grp(war.entry(entry_id))
        except (IndexError, ValueError, struct.error) as exc:
            print(f"Skipping {key} (WAR entry {entry_id}): {exc}")
            continue
        team = "orc" if key.endswith("_orc") else "human"
        for frame_index, (xoff, yoff, width, height, indices) in enumerate(frames[:8]):
            filename = f"{key}_{frame_index:02d}.w2sp"
            write_w2sp(sprite_dir / filename, width, height, canvas_w, canvas_h,
                       xoff, yoff, to_rgba(indices, palette, team))
        if frames:
            report["sprites"][key] = {"entry": entry_id, "frames": min(8, len(frames))}

    tiles = decode_tileset(war, palette, palette_entry)
    selected = choose_terrain_tiles(tiles)
    for name, (tile_id, rgba) in selected.items():
        write_w2sp(tile_dir / f"terrain_{name}.w2sp", 32, 32, 32, 32, 0, 0, rgba)
        report["terrain"][name] = {"tile_id": tile_id, "size": "32x32"}

    if not report["sprites"]:
        raise ValueError("no usable GRP unit or building sprites were decoded")
    if not report["terrain"]:
        raise ValueError("no usable terrain megatiles were decoded")
    output_dir.mkdir(parents=True, exist_ok=True)
    (output_dir / "asset_manifest.json").write_text(json.dumps(report, indent=2), encoding="utf-8")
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
