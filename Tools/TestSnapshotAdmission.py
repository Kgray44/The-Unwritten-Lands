"""Regression for source admission preceding normal slot reservation/retention."""
import contextlib
import hashlib
import json
import os
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch,Mock

import SnapshotAdmission as A
import LanternPrivate
import Package as P

class SnapshotAdmission(unittest.TestCase):
    def setUp(self):
        self.temp=tempfile.TemporaryDirectory()
        self.root=Path(self.temp.name).resolve()
        self.source=self.root/"Source";self.source.mkdir()
        self.repo=self.root/"Repo";self.repo.mkdir()
        (self.source/"Source").mkdir()
    def tearDown(self):self.temp.cleanup()
    def put(self,name,data=b"known",base=None):
        p=(base or self.source)/name;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(data);return p
    def test_reports_every_extra_without_writing_or_removing(self):
        known=self.put("Source/Kept.cpp")
        first=self.put("Source/CanopyReview/Private/LanternAssemblyReadback.cpp",b"diagnostic")
        second=self.put("Source/CanopyReview/Public/LanternAssemblyReadback.h",b"header")
        r=A.inspect(self.source,{"Source/Kept.cpp"})
        self.assertEqual({x["path"] for x in r["unexpected"]},{str(first),str(second)})
        self.assertFalse(A.admitted(r));self.assertEqual(first.read_bytes(),b"diagnostic");self.assertEqual(known.read_bytes(),b"known")
    def test_unexpected_hardlink_is_unsafe_not_ignored(self):
        known=self.put("Source/Kept.cpp")
        link=self.source/"Source/Untrusted.cpp";os.link(known,link)
        r=A.inspect(self.source,{"Source/Kept.cpp"});self.assertFalse(A.admitted(r))
        self.assertEqual({x["path"] for x in r["unsafe"]},{str(known),str(link)})
    def test_review_outfit_missing_target_is_allowed_but_never_installed(self):
        tailor=Path("Content/UnwrittenLands/Characters/Tailor");name="SK_A.uasset";data=b"approved"
        self.put(tailor/name,data,self.repo);want=hashlib.sha256(data).hexdigest()
        expected,issues=A.review_outfits(self.repo,self.source,tailor,{name:want})
        self.assertEqual(expected,{(tailor/name).as_posix()});self.assertEqual(issues,[])
        self.assertFalse((self.source/tailor/name).exists())
        changed=self.put(tailor/name,b"edited")
        _,issues=A.review_outfits(self.repo,self.source,tailor,{name:want})
        self.assertEqual(len(issues),1);self.assertEqual(changed.read_bytes(),b"edited")
    def test_private_ledger_review_never_deletes_and_modified_copy_blocks(self):
        name="Content/Foundry/Scans/Test.uasset";asset=self.put(name,b"reviewed")
        ledger=self.root/"lantern-private-installed.json"
        row={"package":name,"bytes":8,"sha256":hashlib.sha256(b"reviewed").hexdigest()}
        ledger.write_text(json.dumps({"files":[row]}))
        actual,paths=LanternPrivate.review_cleanup(self.root,self.source)
        self.assertEqual(actual,ledger);self.assertEqual(paths,[asset]);self.assertTrue(asset.exists());self.assertTrue(ledger.exists())
        asset.write_bytes(b"modified")
        with self.assertRaises(RuntimeError):LanternPrivate.review_cleanup(self.root,self.source)
        self.assertEqual(asset.read_bytes(),b"modified");self.assertTrue(ledger.exists())
    def test_managed_isolated_source_scan_does_not_read_or_modify_canonical(self):
        isolated=self.root/"DiagSnap"/"probe-123"/"Source";isolated.mkdir(parents=True)
        canonical=self.put("Source/OnlyCanonical.cpp",b"unique")
        r=A.inspect(isolated,set());self.assertTrue(A.admitted(r));self.assertEqual(canonical.read_bytes(),b"unique")
        self.assertFalse((isolated/"Source").exists())
    def test_complete_snapshot_failure_never_retires_or_reserves(self):
        pending=self.root/"pending.json";active=self.root/"active.json";latest=self.root/"latest.json"
        slots=self.root/"Slots";slots.mkdir();evidence=self.root/"Evidence";evidence.mkdir()
        job=dict(id=328,sha="a"*40);pending.write_text(json.dumps(job));latest.write_text(json.dumps(dict(id=271)))
        known={243:{},256:{},271:{},297:{"owner_v7_roster_preview":True}}
        for n in known:(slots/str(n)).mkdir()
        release=Mock();snapshot=Mock(side_effect=RuntimeError("Untracked snapshot input"))
        with patch.multiple(P,ROOT=self.root,SRC=self.source,PENDING=pending,ACTIVE=active,LATEST=latest,SLOTS=slots,LOG=evidence,lock=lambda _:contextlib.nullcontext(),preflight=lambda:None,player_window=lambda:None,defer_protected=lambda *_:False,snapshot=snapshot),patch.object(P.Retention,"inventory",return_value=known),patch.object(P.Retention,"release",release):
            with self.assertRaisesRegex(RuntimeError,"Untracked snapshot input"):P.worker()
        snapshot.assert_called_once_with(job);release.assert_not_called()
        self.assertEqual(json.loads(pending.read_text()),job);self.assertFalse(active.exists());self.assertEqual({d.name for d in slots.iterdir()},{str(n) for n in known})
        rec=list(evidence.glob("328-snapshot-blocked-*.json"));self.assertEqual(len(rec),1);self.assertFalse(json.loads(rec[0].read_text())["reservation_created"])
    def test_successful_snapshot_precedes_normal_retention_and_reservation(self):
        pending=self.root/"pending.json";active=self.root/"active.json";latest=self.root/"latest.json"
        slots=self.root/"Slots";slots.mkdir();evidence=self.root/"Evidence";evidence.mkdir()
        job=dict(id=328,sha="a"*40);pending.write_text(json.dumps(job));latest.write_text(json.dumps(dict(id=271)))
        known={243:{},256:{},271:{},297:{"owner_v7_roster_preview":True}};events=[]
        def snapshot(current):
            self.assertEqual(current,job);self.assertFalse(active.exists());self.assertFalse((slots/"328").exists());events.append("snapshot")
        def release(*args,**kwargs):
            self.assertEqual(events[0],"snapshot");self.assertFalse(active.exists());events.append("release");return "planned"
        def run(*args,**kwargs):
            self.assertEqual(json.loads(active.read_text()),job);self.assertEqual(json.loads((slots/"328"/"receipt.json").read_text()),job)
            self.assertFalse(pending.exists());events.append("editor");raise RuntimeError("stop before real compile")
        with patch.multiple(P,ROOT=self.root,SRC=self.source,PENDING=pending,ACTIVE=active,LATEST=latest,SLOTS=slots,LOG=evidence,lock=lambda _:contextlib.nullcontext(),preflight=lambda:None,player_window=lambda:None,defer_protected=lambda *_:False,snapshot=snapshot,run=run),patch.object(P.Retention,"inventory",return_value=known),patch.object(P.Retention,"release",side_effect=release):
            with self.assertRaisesRegex(RuntimeError,"stop before real compile"):P.worker()
        self.assertEqual(events,["snapshot","release","release","editor"])
    def test_pending_superseded_during_snapshot_never_retires_old_request(self):
        pending=self.root/"pending.json";active=self.root/"active.json";latest=self.root/"latest.json"
        slots=self.root/"Slots";slots.mkdir();evidence=self.root/"Evidence";evidence.mkdir()
        job=dict(id=328,sha="a"*40);new=dict(id=329,sha="b"*40);pending.write_text(json.dumps(job));latest.write_text(json.dumps(dict(id=271)))
        def snapshot(current):
            if current==job:pending.write_text(json.dumps(new))
            else:raise RuntimeError("stop after next legitimate request")
        release=Mock();known={243:{},256:{},271:{},297:{"owner_v7_roster_preview":True}}
        with patch.multiple(P,ROOT=self.root,SRC=self.source,PENDING=pending,ACTIVE=active,LATEST=latest,SLOTS=slots,LOG=evidence,lock=lambda _:contextlib.nullcontext(),preflight=lambda:None,player_window=lambda:None,defer_protected=lambda *_:False,snapshot=snapshot),patch.object(P.Retention,"inventory",return_value=known),patch.object(P.Retention,"release",release):
            with self.assertRaisesRegex(RuntimeError,"next legitimate request"):P.worker()
        release.assert_not_called();self.assertEqual(json.loads(pending.read_text()),new);self.assertFalse(active.exists());self.assertFalse((slots/"328").exists())

if __name__=="__main__":unittest.main()