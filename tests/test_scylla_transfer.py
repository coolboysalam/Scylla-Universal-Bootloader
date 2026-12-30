import io
import struct
import unittest
from tools.scylla_serial import encode,decode
from tools.scylla_transfer import transfer
class Device:
    def __init__(self):self.rx=io.BytesIO();self.cmds=[];self.n=0;self.phase=0
    def write(self,frame):
        cmd,seq,p=decode(frame);self.cmds.append(cmd)
        if cmd==3:self.phase=1
        if cmd==4:self.n+=len(p)-4
        if cmd==5:self.phase=2
        if cmd==7:self.phase=0;self.n=0
        self.rx=io.BytesIO(encode(cmd|128,seq,struct.pack("<BBI",0,self.phase,self.n)))
        return len(frame)
    def read(self,n):return self.rx.read(min(n,4))
class TestTransfer(unittest.TestCase):
    def test_multi_chunk(self):
        d=Device()
        data=struct.pack("<II",0x20020000,0x08020009)+bytes(1100)
        self.assertTrue(transfer(d,data)["verified"])
        self.assertEqual(d.cmds,[2,3,4,4,4,5,7])
        self.assertNotIn(6,d.cmds)
    def test_bad_image(self):
        d=Device()
        with self.assertRaises(ValueError):transfer(d,b"bad")
        self.assertEqual(d.cmds,[])
    def test_busy(self):
        d=Device();d.phase=1
        with self.assertRaises(ValueError):transfer(d,struct.pack("<II",0x20020000,0x08020009)+bytes(4))
        self.assertEqual(d.cmds,[2])
