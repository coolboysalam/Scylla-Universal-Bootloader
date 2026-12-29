import pathlib
import struct
import tempfile
import unittest
import zlib
from tools.scylla_package import manifest, package, MAX_IMAGE

class TestPackage(unittest.TestCase):
    def setUp(self):
        self.data = struct.pack("<II", 0x20020000, 0x08020009) + b"\x00\xbf\x00\xbf"

    def test_record(self):
        record = manifest(self.data)
        self.assertEqual(len(record), 32)
        self.assertEqual(struct.unpack("<8I", record), (0x53435931, 1, 0x08020000, 12, zlib.crc32(self.data), 0x434f4d54, 0, zlib.crc32(record[:28])))

    def test_invalid(self):
        for data in (b"", b"\xff"*32, self.data + bytes(MAX_IMAGE), struct.pack("<II",0x20020000,0x08000009)+b"1234"):
            with self.assertRaises(ValueError):
                manifest(data)

    def test_output(self):
        with tempfile.TemporaryDirectory() as d:
            root = pathlib.Path(d)
            source = root / "input.bin"
            source.write_bytes(self.data)
            dest = root / "package"
            package(source, dest)
            self.assertEqual((dest / "FIRMWARE.BIN").read_bytes(), self.data)
            self.assertEqual((dest / "FIRMWARE.MAN").read_bytes(), manifest(self.data))
            with self.assertRaises(FileExistsError):
                package(source,dest)

if __name__ == "__main__":
    unittest.main()
