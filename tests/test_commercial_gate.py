import hashlib
import importlib.util
from pathlib import Path
import struct
import tempfile
import unittest
import warnings
import zipfile
SPEC=importlib.util.spec_from_file_location("gate",Path(__file__).parents[1]/"tools/commercial_gate.py")
G=importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(G)

class CommercialRelease(unittest.TestCase):
    def setUp(self):
        self.tmp=tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.root=Path(self.tmp.name)
        (self.root/"NOTICE.txt").write_text("Fixture-only notice.")
        with zipfile.ZipFile(self.root/"Milo-Corresponding-Source.zip","w") as z:
            z.writestr("demo/main.c","int main(void){return 0;}")
        app=bytearray(2048);app[0]=0xe9;app[48:57]=b"ota-13107"
        (self.root/"milo-update.bin").write_bytes(app)
        self.index=b'MILOOTA2'+b'MILOSPEAK-S3'.ljust(16,b'\0')+b'PICOOTA2'
        self.index+=struct.pack(">II",13107,len(app))+hashlib.sha256(app).digest()+b'\0\x08'+b"12345678"
        (self.root/"milo-update.index").write_bytes(self.index)
        self.m={"channel":"ota","build":13107,"files":G.inventory(self.root),
                "checks":{k:{"status":"pass","reviewer":"fixture","evidence_sha256":"6"*64} for k in G.BASE_CHECKS},"inputs":{}}
        for k in G.CORE_INPUTS:
            license,sha=G.PIN.get(k,("Apache-2.0","1"*64))
            self.m["inputs"][k]={"license":license,"sha256":sha,"commercial_use":True,"redistribution":True,
              "source":"https://example.org/pin/"+G.OLD_OIDO,"license_evidence":"https://example.org/terms/"+G.OLD_OIDO,"notices":["NOTICE.txt"]}
    def run_gate(self):
        return G.gate(self.root,self.m,"ota")
    def test_clean_fixture(self):
        self.assertEqual(self.run_gate(),5)
    def test_unlisted_card_payload(self):
        (self.root/"unknown.bin").write_bytes(b"x")
        with self.assertRaisesRegex(ValueError,"unlisted"):
            self.run_gate()
    def test_changed_bytes(self):
        (self.root/"NOTICE.txt").write_bytes(b"changed")
        with self.assertRaisesRegex(ValueError,"changed bytes"):
            self.run_gate()
    def test_tinytalk_inside_zip(self):
        with zipfile.ZipFile(self.root/"customer-card.zip","w") as z:
            z.writestr("milo/models/model_neo_q4.bin","restricted")
        with self.assertRaisesRegex(ValueError,"restricted dependency"):
            self.run_gate()
    def test_reject_path_traversal(self):
        with zipfile.ZipFile(self.root/"extra.zip","w") as z:
            z.writestr("../private.txt","bad")
        with self.assertRaisesRegex(ValueError,"unsafe"):
            self.run_gate()
    def test_reject_duplicate_zip_members(self):
        with warnings.catch_warnings():
            warnings.simplefilter("ignore")
            with zipfile.ZipFile(self.root/"extra.zip","w") as z:
                z.writestr("NOTICE.md","one");z.writestr("notice.md","duplicate")
        with self.assertRaisesRegex(ValueError,"duplicate"):
            self.run_gate()
    def test_reject_key(self):
        (self.root/"copy.txt").write_text("-----BEGIN EC PRIVATE KEY-----")
        with self.assertRaisesRegex(ValueError,"secret"):
            self.run_gate()
    def test_product_checks_are_additional(self):
        self.m["channel"]="retail"
        with self.assertRaisesRegex(ValueError,"review categories"):
            G.gate(self.root,self.m,"retail")
    def test_invalid_justification(self):
        self.m["inputs"]["pico-voice"]["license"]="CC-BY-NC-4.0"
        with self.assertRaisesRegex(ValueError,"evidence missing"):
            self.run_gate()
    def test_oido_original_pin_even_when_claimed_commercial(self):
        self.m["inputs"]["oido-v2a-original"]["source"]="https://example.org/latest"
        with self.assertRaisesRegex(ValueError,"pre-change"):
            self.run_gate()
    def test_missing_reviewer(self):
        self.m["checks"]["ota_and_rollback"]["reviewer"]=""
        with self.assertRaisesRegex(ValueError,"incomplete"):
            self.run_gate()
    def test_missing_notice(self):
        self.m["inputs"]["pico-voice"]["notices"]=["missing.txt"]
        with self.assertRaisesRegex(ValueError,"notices missing"):
            self.run_gate()
    def test_mismatched_index_even_after_rehash(self):
        (self.root/"milo-update.index").write_bytes(self.index[:40]+b'x'*32+self.index[72:])
        self.m["files"]=G.inventory(self.root)
        with self.assertRaisesRegex(ValueError,"app/index mismatch"):
            self.run_gate()

class SecretParserConstantTests(unittest.TestCase):
    def test_empty_tls_format_literal_is_allowed_only_in_app(self):
        import io
        phrase=b"-----BEGIN RSA PRIVATE KEY-----\x00-----END EC PRIVATE KEY-----"
        G.read_digest(io.BytesIO(phrase),app_image=True)
        with self.assertRaisesRegex(ValueError,"secret"):
            G.read_digest(io.BytesIO(phrase))

    def test_fake_pem_and_tokens_still_block_app(self):
        import io
        for bad in (b"-----BEGIN EC PRIVATE KEY-----\nZmFrZQ==\n-----END EC PRIVATE KEY-----",
                    b"ghp_"+b"A"*40):
            with self.assertRaisesRegex(ValueError,"secret"):
                G.read_digest(io.BytesIO(bad),app_image=True)


if __name__=="__main__":
    unittest.main()
