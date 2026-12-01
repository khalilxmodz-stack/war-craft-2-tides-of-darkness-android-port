import struct
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from extract_dosbox_assets import WarArchive, decode_grp, to_rgba, write_w2sp


class AssetPipelineTests(unittest.TestCase):
    def test_uncompressed_war_entry(self):
        payload = b"abc"
        data = struct.pack("<IHHI", 0x18, 1, 1000, 12) + struct.pack("<I", len(payload)) + payload
        archive = WarArchive.parse(data)
        self.assertEqual(archive.entry(0), payload)

    def test_lzss_literal_stream(self):
        payload = b"\x07ABC"
        data = struct.pack("<IHHI", 0x18, 1, 1000, 12) + struct.pack("<I", (0x20 << 24) | 3) + payload
        archive = WarArchive.parse(data)
        self.assertEqual(archive.entry(0), b"ABC")

    def test_grp_literal_frame(self):
        # One 2x1 frame; its row offset points to a two-pixel literal run.
        data = struct.pack("<HHH", 1, 2, 1)
        data += struct.pack("<BBBBI", 0, 0, 2, 1, 20)
        data += struct.pack("<H", 2) + bytes((2, 1, 2))
        frames = decode_grp(data)
        self.assertEqual(len(frames), 1)
        self.assertEqual(frames[0][2:4], (2, 1))
        self.assertEqual(frames[0][4], bytes((1, 2)))

    def test_w2sp_output_header_and_payload(self):
        import tempfile
        from extract_dosbox_assets import W2SP_HEADER
        with tempfile.TemporaryDirectory() as temp:
            path = Path(temp) / "pixel.w2sp"
            write_w2sp(path, 1, 1, 1, 1, -2, 3, bytes((1, 2, 3, 255)))
            blob = path.read_bytes()
            self.assertEqual(W2SP_HEADER.unpack_from(blob), (b"W2SP", 1, 1, 1, 1, -2, 3))
            self.assertEqual(blob[W2SP_HEADER.size:], bytes((1, 2, 3, 255)))


if __name__ == "__main__":
    unittest.main()
