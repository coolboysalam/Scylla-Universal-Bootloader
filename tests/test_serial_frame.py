import sys
import unittest
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"tools"))
from scylla_serial import encode,decode
class FrameTest(unittest.TestCase):
    def test_roundtrip(self):
        for size in (0,1,516):
            p=bytes(size)
            self.assertEqual(decode(encode(1,123,p)),(1,123,p))
    def test_crc(self):
        f=bytearray(encode(1,123));f[4]^=1
        with self.assertRaises(ValueError):decode(f)
    def test_size(self):
        with self.assertRaises(ValueError):encode(1,0,bytes(517))
        with self.assertRaises(ValueError):decode(encode(1,0)[:-1])
