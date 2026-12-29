import pathlib
import tempfile
import unittest
from tools.scylla_esp import backup,restore,command,SIZE

class EspToolTest(unittest.TestCase):
    def test_commands(self):
        c=command("COM3","backup","a.bin")
        self.assertIn("no_reset",c)
        self.assertEqual(c[-4:],["read_flash","0x0","0x400000","a.bin"])
    def test_backup_restore(self):
        data=bytes(SIZE)
        def runner(args,**kw):
            if "read_flash" in args:pathlib.Path(args[-1]).write_bytes(data)
            else:self.assertEqual(pathlib.Path(args[-1]).read_bytes(),data)
        with tempfile.TemporaryDirectory() as d:
            root=pathlib.Path(d)/"backup"
            sha=backup("COM3",root,runner)
            self.assertEqual(restore("COM3",root,runner),sha)
            (root/"esp32-backup.bin").write_bytes(b"bad")
            with self.assertRaises(ValueError):restore("COM3",root,runner)
