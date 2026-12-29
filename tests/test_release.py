import hashlib
import json
import sys
import unittest
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"tools"))
from scylla_release import inspect_release, checked_download, REPO, BOARD, MCU, PROFILE, BASE

class ReleaseTest(unittest.TestCase):
    def setUp(self):
        self.binary = b"example"
        self.meta = {"schema":1,"component":"grblHAL","board":BOARD,"mcu":MCU,"profile":PROFILE,"base":BASE,"version":"v1.2.0","asset":"scylla-grblhal.bin","sha256":hashlib.sha256(self.binary).hexdigest()}
    def fixture(self):
        self.data = {"scylla-grblhal.json":json.dumps(self.meta).encode(),"scylla-grblhal.bin":self.binary}
        return {"tag_name":"v1.2.0","draft":False,"prerelease":False,"assets":[{"name":n,"size":len(b),"digest":"sha256:"+hashlib.sha256(b).hexdigest(),"browser_download_url":f"https://github.com/{REPO}/releases/download/v1.2.0/{n}"} for n,b in self.data.items()]}
    def get(self,url,limit):
        return self.data[url.rsplit("/",1)[1]]
    def test_compatible(self):
        result=inspect_release(self.fixture(),"1.1.0",self.get)
        self.assertEqual(result[0],"v1.2.0")
        self.assertEqual(checked_download(result[1],100,self.get),self.binary)
    def test_no_downgrade(self):
        self.assertIsNone(inspect_release(self.fixture(),"1.3.0",self.get))
    def test_wrong_profile(self):
        self.meta["profile"]="other"
        with self.assertRaises(ValueError): inspect_release(self.fixture(),"1.1.0",self.get)
    def test_corruption(self):
        release=self.fixture()
        self.data["scylla-grblhal.json"]=b"bad"
        with self.assertRaises(ValueError): inspect_release(release,"1.1.0",self.get)
    def test_prerelease(self):
        release=self.fixture();release["prerelease"]=True
        with self.assertRaises(ValueError): inspect_release(release,"1.1.0",self.get)
