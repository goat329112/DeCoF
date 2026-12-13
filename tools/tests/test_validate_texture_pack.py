"""Regression tests for the texture-pack image-header validator."""
import os
import struct
import tempfile
import unittest
import sys

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
from validate_texture_pack import dimensions


class ImageDimensionTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)

    def write(self, name, data):
        path = os.path.join(self.temp.name, name)
        with open(path, "wb") as stream:
            stream.write(data)
        return path

    def test_reads_png_ihdr_dimensions(self):
        header = b"\x89PNG\r\n\x1a\n" + b"\x00\x00\x00\x0dIHDR"
        header += struct.pack(">II", 1024, 512) + b"\x08\x02\x00\x00\x00"
        self.assertEqual(dimensions(self.write("test.png", header), ".png"),
                         (1024, 512))

    def test_reads_valid_truecolor_tga_dimensions(self):
        header = bytearray(18)
        header[2] = 2
        header[12:16] = struct.pack("<HH", 2048, 1024)
        header[16] = 24
        self.assertEqual(dimensions(self.write("test.tga", header), ".tga"),
                         (2048, 1024))

    def test_rejects_tga_with_invalid_image_type(self):
        header = bytearray(18)
        header[2] = 0
        header[12:16] = struct.pack("<HH", 2048, 1024)
        header[16] = 24
        self.assertIsNone(dimensions(self.write("bad.tga", header), ".tga"))


if __name__ == "__main__":
    unittest.main()
