import hashlib, json, pathlib, tempfile, unittest, zipfile
from pack_sd import pack
class PackTests(unittest.TestCase):
    def setUp(self):
        self.t=tempfile.TemporaryDirectory()
        self.addCleanup(self.t.cleanup)
        self.root=pathlib.Path(self.t.name)
        (self.root/'milo').mkdir()
        (self.root/'milo/config.json').write_bytes(b'{"name":"Milo Speak"}')
    def test_card_pack_and_hash(self):
        z=self.root/'starter.zip'
        m=pack(self.root,{"files":[{"path":"milo/config.json","redistribution_basis":"Original settings template"}]},z)
        with zipfile.ZipFile(z) as archive:
            self.assertEqual(m,json.loads(archive.read("starter-manifest.json")))
            self.assertEqual(m["files"][0]["sha256"],hashlib.sha256(archive.read("milo/config.json")).hexdigest())
            self.assertIsNone(archive.testzip())
    def test_reject_unreviewed_files(self):
        with self.assertRaises(ValueError):
            pack(self.root,{"files":[{"path":"milo/config.json"}]},self.root/'starter.zip')
    def test_reject_path_escape(self):
        with self.assertRaises(ValueError):
            pack(self.root,{"files":[{"path":"milo/../config.json","redistribution_basis":"test"}]},self.root/'starter.zip')
if __name__=="__main__": unittest.main()

