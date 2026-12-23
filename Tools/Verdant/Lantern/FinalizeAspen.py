"""Finalize exact native Aspen receipt only after successful editor exit."""
from pathlib import Path
import argparse,hashlib,json,re,sys
ROOT=Path(__file__).resolve().parents[3]
sys.path.insert(0,str(ROOT/"Tools"))
from AspenAdmission import validate

def sha(p):
    with p.open("rb") as f:return hashlib.file_digest(f,"sha256").hexdigest()

def main():
    a=argparse.ArgumentParser();a.add_argument("--log",type=Path,required=True);a.add_argument("--prior",required=True);args=a.parse_args()
    assert ROOT.drive.upper()=="D:" and ROOT.name=="Wildwood-Lantern-Hollow"
    assert not (ROOT.parent/"lantern-private-installed.json").exists() and not (ROOT.parent/"active.json").exists()
    stage=ROOT/"Saved/LanternPrivate";log=args.log.resolve();assert log.is_relative_to(stage)
    text=log.read_text(errors="replace")
    assert "LogExit: Exiting." in text and text.count("Log file closed,")==1 and not re.search(r"LogPython: Error|Fatal error|Ensure condition failed",text)
    assert len(re.findall(r"LANTERN_ASPEN_DERIVATION_PREPARED runtime=\d+ excluded=\d+ dynamic_wind=4 reparented=3 editor_refs=0",text))==1
    rp=stage/"receipt.json";pending=stage/"aspen-native-pending.json";old=json.loads(rp.read_text());new=json.loads(pending.read_text());receipt=new["receipt"]
    assert sha(rp)==args.prior==new["prior_receipt_sha256"]
    oldrows={r["package"]:r for r in old["files"]};rows={r["package"]:r for r in receipt["files"]}
    assert len(rows)==len(receipt["files"]) and all(rows[k]==v for k,v in oldrows.items())
    assert all(receipt[k]==v for k,v in old.items() if k not in ("files","bytes"))
    # Validate provenance before touching excluded files; the final receipt is
    # not persisted until every exact excluded package is parked.
    receipt["aspen_derivation"]["author_log_sha256"]=sha(log)
    receipt["aspen_derivation"]["post_exit_parking_verified"]=True
    assert receipt["bytes"]==sum(r["bytes"] for r in rows.values()) and validate(receipt,receipt["files"])
    for path,row in rows.items():
        f=ROOT/path;assert f.resolve().is_relative_to(ROOT/"Content") and f.is_file() and not f.is_symlink() and f.stat().st_size==row["bytes"] and sha(f)==row["sha256"],path
    park=stage/"AspenAuthoring"
    for row in receipt["aspen_derivation"]["excluded_author_packages"]:
        path=row["package"];source=ROOT/path;target=park/path
        assert source.resolve().is_relative_to(ROOT/"Content/Megaplant_Library/Tree_European_Aspen") and target.resolve().is_relative_to(park)
        assert source.exists()!=target.exists(),path
        f=source if source.exists() else target;assert not f.is_symlink() and f.stat().st_size==row["source_bytes"] and sha(f)==row["source_sha256"],path
    for row in receipt["aspen_derivation"]["excluded_author_packages"]:
        path=row["package"];source=ROOT/path;target=park/path
        if source.exists():
            target.parent.mkdir(parents=True,exist_ok=True);source.replace(target)
        assert sha(target)==row["source_sha256"] and not source.exists()
    assert {p.relative_to(ROOT).as_posix() for p in (ROOT/"Content/Megaplant_Library/Tree_European_Aspen").rglob("*") if p.is_file()}==set(receipt["aspen_derivation"]["runtime_packages"])
    temp=rp.with_suffix(".aspen-pending");temp.write_text(json.dumps(receipt,indent=2),encoding="utf8");assert sha(rp)==args.prior;temp.replace(rp)
    print(f"PRIVATE ASPEN RECEIPT {sha(rp)} files={len(rows)} bytes={receipt['bytes']} parked={len(receipt['aspen_derivation']['excluded_author_packages'])}")
if __name__=="__main__":main()
