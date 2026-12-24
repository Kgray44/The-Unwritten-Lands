"""Admission of actual private CP07 editor-game evidence; no editor launch or publication."""
from pathlib import Path
import hashlib
import re
import zlib
from CompassQualification import png

REQUIRED=("CompassCreationBaseline","CompassCreationCancelledPreview","CompassCreationDraft",
          "CompassCreationReviewed","CompassCreationConfirm","CompassCreationReceipt","CompassCreationReentry")
SAVE=r"(Probe_[a-zA-Z0-9_-]+\.sav) bytes=(\d+) crc=([0-9a-fA-F]{8}) world=([0-9a-fA-F-]+)"
RECIPE=r"seed=-42 radius=320 relief=50 digest=([0-9a-fA-F]{8})"
TOKEN=r"COMPASS_CREATION_REVIEW_LOCAL PASS "+RECIPE+r" original_unchanged=1 new_save_unchanged=1 reentry=1"

def inspect(log,actual_profile,*,expected_revision,expected_resolution,exit_code):
    if exit_code!=0 or not re.fullmatch(r"[a-f0-9]{40}",expected_revision):
        raise ValueError("Successful native exit and exact source required")
    root=Path(actual_profile)
    if root.resolve()!=root.absolute() or not root.name.startswith("WayfinderTest-Compass-Creation-"):
        raise ValueError("Fresh private creation profile required")
    text=Path(log).read_text(encoding="utf8",errors="replace")
    if not re.search(r"GENESIS_BUILD [^\n]*revision="+re.escape(expected_revision[:8]),text):
        raise ValueError("Exact build identity absent")
    if re.search(r"COMPASS_CREATION_REVIEW FAIL|Fatal error|Ensure condition failed",text):
        raise ValueError("Creation route failed")
    steps=[int(n) for n in re.findall(r"COMPASS_CREATION_REVIEW step=(\d+) ok=1",text)]
    baseline=re.findall(r"COMPASS_CREATION_REVIEW baseline="+SAVE,text)
    arrival=re.findall(r"COMPASS_CREATION_REVIEW arrival="+SAVE+" "+RECIPE+r" original_unchanged=1",text)
    outcome=re.findall(TOKEN,text)
    if steps!=list(range(29)) or len(baseline)!=1 or len(arrival)!=1 or len(outcome)!=1 or "LogExit: Exiting." not in text:
        raise ValueError("Incomplete actual creation route")
    base,new=baseline[0],arrival[0]
    if base[0]==new[0] or base[3].casefold()==new[3].casefold() or not int(new[4],16) or new[4].casefold()!=outcome[0].casefold():
        raise ValueError("Distinct world/digest receipt missing")
    folder=root/"Saved"/"SaveGames"
    if folder.resolve()!=folder or {p.name for p in folder.glob("*.sav")}!={base[0],new[0]}:
        raise ValueError("Exactly the two private saves must survive")
    saves={}
    for name,size,crc,world in (base,new[:4]):
        path=folder/name
        if path.resolve()!=path or not path.is_file() or path.stat().st_size!=int(size) or not 0<int(size)<=65536:
            raise ValueError("Actual save bytes missing or mismatched")
        data=path.read_bytes()
        if zlib.crc32(data)!=int(crc,16):
            raise ValueError("Final save bytes differ from actual native receipt")
        saves[name]={"bytes":len(data),"crc32":crc.lower(),"sha256":hashlib.sha256(data).hexdigest(),"world":world}
    images={}
    for name in REQUIRED:
        matches=list((root/"Saved"/"Screenshots").rglob(name+".png"))
        if len(matches)!=1 or matches[0].resolve()!=matches[0] or not matches[0].resolve().is_relative_to(root):
            raise ValueError("Actual unique rendered capture missing: "+name)
        item=png(matches[0])
        if (item["width"],item["height"])!=tuple(expected_resolution):raise ValueError("Capture resolution mismatch: "+name)
        images[name]=item
    if len({v["sha256"] for v in images.values()})<5:raise ValueError("Repeated screenshot cannot prove native route")
    return {"status":"LOCAL_CREATION_PASS_PENDING_VISUAL_REVIEW","revision":expected_revision,"steps":len(steps),
            "scope":"Private native recipe edit, cancel, stale preview, create distinct saved arrival, return/reentry; both original and arrival bytes unchanged",
            "recipe":{"seed":-42,"radius":320,"relief":50,"digest":new[4].lower()},"saves":saves,"images":images,
            "publication_authority":False,"remaining":["shared-world owner policy","Lantern no-save comparison runtime","owner rendered visual review","packaged qualification"]}
