"""Explicit private D: Aspen source intake. Run only with the native slot.

No licensed package is published. Existing verified stage receipt is unchanged
until native RuntimeAspen.py proves the copied geometry/dependencies.
"""
from pathlib import Path
import argparse,hashlib,json,shutil,subprocess,time
BASE="Content/Megaplant_Library/Tree_European_Aspen"

def sha(path):
    with path.open("rb") as f:return hashlib.file_digest(f,"sha256").hexdigest()

def main():
    p=argparse.ArgumentParser()
    p.add_argument("--source",type=Path,required=True);p.add_argument("--destination",type=Path,required=True)
    p.add_argument("--expected-receipt",required=True);p.add_argument("--restore-incomplete",action="store_true");a=p.parse_args()
    src,dst=a.source.resolve(),a.destination.resolve()
    assert src.name=="FoundryTrees" and src!=dst and dst.drive.upper()=="D:" and dst.name=="Wildwood-Lantern-Hollow"
    assert not src.is_relative_to(dst) and not dst.is_relative_to(src)
    original=src/BASE;target=dst/BASE;stage=dst/"Saved/LanternPrivate";receipt=stage/"receipt.json"
    assert original.is_dir() and (src/"FoundryTrees.uproject").is_file()
    assert sha(receipt)==a.expected_receipt
    intake=stage/"aspen-author-input.json"
    prior=json.loads(receipt.read_text(encoding="utf8"))
    for row in prior["files"]:
        f=dst/row["package"]
        assert f.resolve().is_relative_to(dst/"Content") and f.is_file() and not f.is_symlink() and f.stat().st_size==row["bytes"] and sha(f)==row["sha256"],f
    files=sorted(f for f in original.rglob("*") if f.is_file())
    assert files and all(f.suffix==".uasset" and not f.is_symlink() for f in files)
    expected={f"Tree_European_Aspen_01/Tree_European_Aspen_01_{v}{suffix}.uasset" for v in "ABCD" for suffix in ("","_Skeleton")}
    assert expected<={f.relative_to(original).as_posix() for f in files}
    assert shutil.disk_usage(dst).free-sum(f.stat().st_size for f in files)>30*2**30
    # Confirm working repository excludes this exact licensed private root.
    assert subprocess.run(["git","check-ignore","--quiet",BASE+"/Tree_European_Aspen_01/Tree_European_Aspen_01_A.uasset"],cwd=dst).returncode==0
    rows=[{"package":f.relative_to(src).as_posix(),"source_sha256":sha(f),"source_bytes":f.stat().st_size} for f in files]
    signed=json.loads((dst/"Tools/Verdant/Lantern/AspenSource.json").read_text(encoding="utf8"))
    assert rows==signed["source_files"],"Original owner Aspen source inventory differs from reviewed exact file hashes"
    ticket={"source":str(src),"prior_receipt_sha256":a.expected_receipt,"files":rows,"copy_complete":False}
    if a.restore_incomplete:
        # Prior receipt has not changed: only an unfinished private Aspen
        # author attempt may be restored. Preserve every exact affected copy
        # in a uniquely named D-only backup; never delete unknown files.
        previous=json.loads(intake.read_text(encoding="utf8"))
        assert previous["source"]==ticket["source"] and previous["prior_receipt_sha256"]==ticket["prior_receipt_sha256"] and previous["files"]==rows
        known={row["package"] for row in rows}
        park=stage/"AspenAuthoring"
        for parent in (target,park):
            if not parent.exists():continue
            expected_root=dst if parent==target else park
            for file in parent.rglob("*"):
                assert not file.is_symlink() and file.resolve().is_relative_to(parent)
                if file.is_file():assert file.relative_to(expected_root).as_posix() in known,file
        backup=stage/f"AspenFailedAttempt-{time.time_ns()}"
        for row in rows:
            rel=row["package"]
            for origin,tag in ((dst/rel,"Working"),(park/rel,"Parked")):
                if origin.exists():
                    dest=backup/tag/rel;dest.parent.mkdir(parents=True,exist_ok=True);shutil.move(str(origin),str(dest))
        if park.exists():
            for folder in sorted((x for x in park.rglob("*") if x.is_dir()),key=lambda x:len(x.parts),reverse=True):folder.rmdir()
            park.rmdir()
    else:assert not target.exists() and not intake.exists()
    intake.write_text(json.dumps(ticket,indent=2),encoding="utf8")
    for row in rows:
        rel=row["package"];f=src/rel;out=dst/rel
        assert out.resolve().is_relative_to(target) and not out.exists()
        out.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(f,out)
        assert sha(out)==row["source_sha256"] and out.stat().st_size==row["source_bytes"]
    ticket["copy_complete"]=True
    temp=intake.with_suffix(".pending");temp.write_text(json.dumps(ticket,indent=2),encoding="utf8");temp.replace(intake)
    print(f"Private Aspen source copied: {len(rows)} files / {sum(r['source_bytes'] for r in rows)} bytes; verified stage receipt unchanged")
if __name__=="__main__":main()
