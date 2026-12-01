#!/usr/bin/env python3
"""Inspect legacy DOS archive structure and Warcraft II resource tables."""
from collections import Counter
from pathlib import Path, PurePosixPath
from struct import unpack_from
from zipfile import ZipFile, BadZipFile
import sys

archive = Path(sys.argv[1] if len(sys.argv) > 1 else "DOSBOX_WAR2.ZIP")
if not archive.is_file():
    raise SystemExit(f"Asset archive not found: {archive}")
try:
    with ZipFile(archive) as zf:
        entries = [i for i in zf.infolist() if not i.is_dir()]
        counts = Counter(PurePosixPath(i.filename).suffix.lower() or "<no extension>" for i in entries)
        print(f"ARCHIVE: {archive.name}")
        print(f"FILES: {len(entries)}")
        print("EXTENSION COUNTS:")
        for ext, count in sorted(counts.items()):
            print(f"  {ext}: {count}")
        print("ALL FILES:")
        for info in entries:
            print(f"  {info.file_size:>10}  {info.filename}")
        print("WAR RESOURCE TABLES:")
        for info in entries:
            if PurePosixPath(info.filename).suffix.lower() != ".war":
                continue
            data = zf.read(info)
            if len(data) < 8:
                continue
            magic, count, fid = unpack_from("<IHH", data, 0)
            print(f"  {info.filename}: magic=0x{magic:08x} entries={count} file_id={fid}")
            palettes = []
            for index in range(min(count, max(0, (len(data) - 8) // 4))):
                offset = unpack_from("<I", data, 8 + index * 4)[0]
                if offset == 0xffffffff or offset + 4 > len(data):
                    continue
                descriptor = unpack_from("<I", data, offset)[0]
                unpacked_size = descriptor & 0x00ffffff
                flags = descriptor >> 24
                if unpacked_size == 768:
                    palettes.append(index)
                if index < 8:
                    print(f"    entry {index}: offset={offset} flags=0x{flags:02x} unpacked={unpacked_size}")
            print(f"    768-byte palette candidates: {palettes}")
            probe = [2, 3, 4, 5, 10, 18, *range(33, 64), *range(80, 120), 251, 314, 315, 316, 317, 318, 319]
            for index in probe:
                if index >= count:
                    continue
                offset = unpack_from("<I", data, 8 + index * 4)[0]
                if offset == 0xffffffff or offset + 4 > len(data):
                    continue
                descriptor = unpack_from("<I", data, offset)[0]
                raw = data[offset + 4:offset + 20]
                if index in (2, 3, 4, 5, 10, 18, 251, 314, 315, 316, 317, 318, 319):
                    print(f"    probe {index}: size={descriptor & 0x00ffffff} data={raw.hex(' ')}")
                elif len(raw) >= 6:
                    frames, width, height = unpack_from("<HHH", raw, 0)
                    if frames and frames <= 256 and width and height and width <= 512 and height <= 512:
                        print(f"    possible sprite {index}: frames={frames} canvas={width}x{height}")
except BadZipFile as exc:
    raise SystemExit(f"Invalid ZIP archive: {exc}")
