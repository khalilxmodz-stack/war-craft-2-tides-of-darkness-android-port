#!/usr/bin/env python3
"""List assets inside the legacy DOS game archive without extracting executable files."""
from collections import Counter
from pathlib import PurePosixPath
from zipfile import ZipFile, BadZipFile
from pathlib import Path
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
        print("WAR FILE HEADERS:")
        for info in entries:
            if PurePosixPath(info.filename).suffix.lower() == ".war":
                with zf.open(info) as stream:
                    header = stream.read(48)
                print(f"  {info.filename}: {header.hex(' ')}")
        print("ASSET CANDIDATES:")
        for info in entries:
            ext = PurePosixPath(info.filename).suffix.lower()
            if ext in {".bmp", ".png", ".jpg", ".jpeg", ".gif", ".pcx", ".tga", ".lbm", ".iff", ".cel", ".grp", ".til", ".pal", ".wsa", ".shp", ".dat", ".tbl"}:
                print(f"  {info.file_size:>10}  {info.filename}")
except BadZipFile as exc:
    raise SystemExit(f"Invalid ZIP archive: {exc}")
