import hashlib
import json
import os
from pathlib import Path
import shutil
import tempfile
import unittest
from unittest.mock import patch
import LanternPrivate as L

class PrivateLanternTests(unittest.TestCase):
    def setUp(self):
        base=Path(r"D:\UnwrittenLands\Evidence\LanternPrivateTests")
        base.mkdir(parents=True,exist_ok=True)
        self.tmp=tempfile.TemporaryDirectory(dir=base)
        self.root=Path(self.tmp.name).resolve();self.assertTrue(self.root.is_relative_to(base.resolve()))
        self.stage=self.root/"private";self.dest=self.root/"Source";self.dest.mkdir()
        rows=[]
        for i,name in enumerate(sorted(L.REQUIRED|{"Content/BlackAlder/Test.uasset","Content/MSPresets/Test.uasset","Content/Megaplant_Library/Test.uasset"})):
            path=self.stage.joinpath(*name.split("/"));path.parent.mkdir(parents=True,exist_ok=True);data=f"test-only-{i}".encode();path.write_bytes(data)
            rows.append({"package":name,"bytes":len(data),"sha256":hashlib.sha256(data).hexdigest()})
        self.receipt=self.stage/"Saved/LanternPrivate/receipt.json";self.receipt.parent.mkdir(parents=True)
        self.rows=rows;self.write(rows)
        self.env={"UNWRITTEN_LANTERN_PRIVATE":"1","UNWRITTEN_LANTERN_STAGE":str(self.stage)}
    def tearDown(self):self.tmp.cleanup()
    def write(self,rows):self.receipt.write_text(json.dumps({"files":rows,"bytes":sum(x["bytes"] for x in rows)}),encoding="utf-8")
    def ticket(self):
        with patch.object(L.shutil,"disk_usage",return_value=shutil._ntuple_diskusage(10**12,0,10**12)):
            return L.requested(self.root,self.env)
    def test_opt_in_copy_hash_cleanup_and_normal_cook(self):
        self.assertIsNone(L.requested(self.root,{}));self.assertEqual(L.cook_args({},self.dest),[])
        t=self.ticket();self.assertEqual(t["files"],6);L.install(self.root,self.dest,t);L.ensure(self.root,self.dest,t)
        self.assertTrue(all(L.sha(self.dest/r["package"])==r["sha256"] for r in self.rows));self.assertTrue(L.cook_args({"lantern_private":t},self.dest)[0].startswith("-cookdir="))
        L.cleanup(self.root,self.dest);self.assertTrue(all(not (self.dest/r["package"]).exists() and (self.stage/r["package"]).exists() for r in self.rows))
    def test_existing_identical_package_preserved(self):
        row=self.rows[0];path=self.dest/row["package"];path.parent.mkdir(parents=True);path.write_bytes((self.stage/row["package"]).read_bytes())
        L.install(self.root,self.dest,self.ticket());L.cleanup(self.root,self.dest);self.assertTrue(path.is_file())
    def test_changed_source_or_unexpected_target_refused(self):
        t=self.ticket();p=self.stage/self.rows[0]["package"];old=p.read_bytes();p.write_bytes(b"wrong")
        with self.assertRaises(RuntimeError):L.install(self.root,self.dest,t)
        p.write_bytes(old);unknown=self.dest/"Content/Foundry/unexpected.uasset";unknown.parent.mkdir(parents=True,exist_ok=True);unknown.write_bytes(b"other data")
        with self.assertRaises(RuntimeError):L.install(self.root,self.dest,t)
        self.assertEqual(unknown.read_bytes(),b"other data")
    def test_changed_receipt_and_traversal_rejected(self):
        t=self.ticket();self.receipt.write_text(self.receipt.read_text()+"\n")
        with self.assertRaises(RuntimeError):L.install(self.root,self.dest,t)
        for name in ("Content/Foundry/../../outside.uasset","Content/Other/asset.uasset","C:/secret.uasset","Content/Foundry/secret.png"):
            with self.assertRaises(ValueError):L.entry_name(name)
        self.write(self.rows[:-1])
        # Force required omission irrespective of row order.
        self.write([r for r in self.rows if r["package"] not in L.REQUIRED])
        with self.assertRaises(ValueError):L.manifest(self.receipt)
    def test_modified_canonical_copy_preserved(self):
        L.install(self.root,self.dest,self.ticket());p=self.dest/self.rows[0]["package"];p.write_bytes(b"changed")
        with self.assertRaises(RuntimeError):L.cleanup(self.root,self.dest)
        self.assertEqual(p.read_bytes(),b"changed")

if __name__=="__main__":unittest.main()
