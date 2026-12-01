import struct
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from extract_dosbox_assets import WarArchive, W2SP_HEADER, decode_grp, to_rgba, write_w2sp


class AssetPipelineTests(unittest.TestCase):
    def test_uncompressed_war_entry(self):
        payload = b"abc"
        data = struct.pack("<IHHI", 0x18, 1, 1000, 12) + struct.pack("<I", len(payload)) + payload
        self.assertEqual(WarArchive.parse(data).entry(0), payload)


    def test_war_ignores_invalid_empty_offsets(self):
        # Invalid offsets are tolerated as empty slots, as in the DOS WAR tools.
        payload = b"abc"
        blob = struct.pack("<IHHII", 0x18, 2, 1000, 16, 0xFFFFFFFF)
        blob += struct.pack("<I", len(payload)) + payload
        archive = WarArchive.parse(blob)
        self.assertEqual(archive.entry(0), payload)
        with self.assertRaises(ValueError):
            archive.entry(1)

    def test_lzss_literal_stream(self):
        payload = b"\x07ABC"
        data = struct.pack("<IHHI", 0x18, 1, 1000, 12) + struct.pack("<I", (0x20 << 24) | 3) + payload
        self.assertEqual(WarArchive.parse(data).entry(0), b"ABC")

    def test_grp_frame_offsets_and_literal_rle(self):
        # Header + frame record + row-offset table + literal scanline.
        data = struct.pack("<HHH", 1, 2, 1)
        data += struct.pack("<BBBBI", 0, 0, 2, 1, 20)
        data += struct.pack("<H", 2) + bytes((2, 1, 2))
        canvas_w, canvas_h, frames = decode_grp(data)
        self.assertEqual((canvas_w, canvas_h), (2, 1))
        self.assertEqual(frames[0][2:4], (2, 1))
        self.assertEqual(frames[0][4], bytes((1, 2)))

    def test_grp_palette_255_is_transparent(self):
        palette = [(i, i, i, 0 if i == 255 else 255) for i in range(256)]
        rgba = to_rgba(bytes((0, 255)), palette)
        self.assertEqual(rgba, bytes((0, 0, 0, 255, 255, 255, 255, 0)))

    def test_w2sp_header_preserves_canvas_and_offsets(self):
        with tempfile.TemporaryDirectory() as temp:
            path = Path(temp) / "one.w2sp"
            write_w2sp(path, 1, 1, 1, 1, -2, 3, bytes((1, 2, 3, 255)))
            result = path.read_bytes()
            self.assertEqual(W2SP_HEADER.unpack_from(result), (b"W2SP", 1, 1, 1, 1, -2, 3))
            self.assertEqual(result[W2SP_HEADER.size:], bytes((1, 2, 3, 255)))


    def test_grp_frame_table_offset_variant(self):
        data = struct.pack("<HHH", 1, 2, 1)
        data += struct.pack("<BBBBI", 0, 0, 2, 1, 26)
        data += bytes(6) + struct.pack("<H", 2) + bytes((2, 1, 2))
        canvas_w, canvas_h, frames = decode_grp(data)
        self.assertEqual((canvas_w, canvas_h), (2, 1))
        self.assertEqual(frames[0][4], bytes((1, 2)))

if __name__ == "__main__":
    unittest.main()
