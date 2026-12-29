import io
import unittest
from tools.scylla_probe import exchange
from tools.scylla_serial import encode
class Fake:
    def __init__(self,response):self.response=io.BytesIO(response);self.sent=b""
    def write(self,data):self.sent=data;return len(data)
    def read(self,n):return self.response.read(min(n,3))
class TestProbe(unittest.TestCase):
    def test_fragmented(self):
        f=Fake(encode(0x81,123,b"\x00SCYLLA-V1;STM32H723;EXPERIMENTAL;READ-ONLY"))
        self.assertIn("READ-ONLY",exchange(f,123)["info"])
        self.assertEqual(f.sent,encode(1,123))
    def test_wrong_seq(self):
        with self.assertRaises(ValueError):exchange(Fake(encode(0x81,2,b"\x00SCYLLA-V1;STM32H723;")),1)
    def test_crc(self):
        f=bytearray(encode(0x81,1,b"\x00SCYLLA-V1;STM32H723;"));f[-1]^=1
        with self.assertRaises(ValueError):exchange(Fake(f),1)
