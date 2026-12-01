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
except BadZipFile as exc:
    raise SystemExit(f"Invalid ZIP archive: {exc}")
