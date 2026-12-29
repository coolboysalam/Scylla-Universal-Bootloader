import struct
import unittest
from tools.validate_bench import validate,BASE

def record(t,offset,data):
    r=bytes([len(data)])+offset.to_bytes(2,"big")+bytes([t])+data
    return ":"+(r+bytes([-sum(r)&255])).hex()
def as_hex(b):
    return "\n".join([record(4,0,b"\x08\x00")]+[record(0,i,b[i:i+16]) for i in range(0,len(b),16)]+[record(1,0,b"")])
class ValidateTest(unittest.TestCase):
    def setUp(self):
        self.b=bytearray(1100)
        self.s={"Reset_Handler":BASE+1024,"SysTick_Handler":BASE+1028,"OTG_HS_IRQHandler":BASE+1032}
        struct.pack_into("<II",self.b,0,0x20020000,BASE+1025)
        struct.pack_into("<I",self.b,60,BASE+1029)
        struct.pack_into("<I",self.b,372,BASE+1033)
    def test_valid(self):validate(self.b,as_hex(self.b),self.s)
    def test_vector(self):
        self.b[60]=0
        with self.assertRaises(ValueError):validate(self.b,as_hex(self.b),self.s)
    def test_mismatch(self):
        h=as_hex(self.b);self.b[-1]=1
        with self.assertRaises(ValueError):validate(self.b,h,self.s)
    def test_forbidden(self):
        self.s["scylla_try_launch"]=BASE+1040
        with self.assertRaises(ValueError):validate(self.b,as_hex(self.b),self.s)
