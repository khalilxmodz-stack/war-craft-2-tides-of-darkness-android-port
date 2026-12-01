import struct, sys, unittest
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from convert_all_assets import decode_grp_complete

class CompleteAssetConversionTests(unittest.TestCase):
    def test_single_pixel_grp(self):
        data = struct.pack("<HHH", 1, 1, 1)
        data += struct.pack("<BBBBI", 0, 0, 1, 1, 14)
        data += struct.pack("<H", 2) + bytes((1, 42))
        cw, ch, frames = decode_grp_complete(data)
        self.assertEqual((cw, ch), (1, 1))
        self.assertEqual(frames[0][2:4], (1, 1))
        self.assertEqual(frames[0][4], bytes((42,)))

    def test_invalid_grp_header(self):
        with self.assertRaises(ValueError):
            decode_grp_complete(struct.pack("<HHH", 1, 0, 0) + bytes(8))

if __name__ == "__main__":
    unittest.main()
