import pathlib
import struct
import tempfile
import unittest
from tools.inspect_backup import inspect,SIZE
class BackupTest(unittest.TestCase):
    def test_compare(self):
        with tempfile.TemporaryDirectory() as d:
            a=pathlib.Path(d)/"a.bin";b=pathlib.Path(d)/"b.bin"
            data=bytearray(b"\xff"*SIZE)
            struct.pack_into("<II",data,0,0x20020000,0x08000401)
            a.write_bytes(data);b.write_bytes(data)
            r=inspect(a,b)
            self.assertTrue(r["identical"])
            self.assertTrue(r["vectors"][0]["plausible"])
            self.assertFalse(r["vectors"][1]["plausible"])
            self.assertEqual(len(r["sectors"]),8)
            data[-1]=0;b.write_bytes(data)
            with self.assertRaises(ValueError):inspect(a,b)
            b.write_bytes(b"bad")
            with self.assertRaises(ValueError):inspect(a,b)
