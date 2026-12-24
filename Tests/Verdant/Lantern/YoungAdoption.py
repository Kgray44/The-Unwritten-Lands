"""Native paired young carrier proof for one exact Lantern visit."""
import re
from collections import Counter
ADOPT=r"LANTERN_YOUNG_ADOPT code=(\d+) carrier=(\S+) source=(\S+) count=(\d+) roots=([a-fA-F0-9]{16}) visible=1 registered=1"
DONE=r"LANTERN_FINAL_READINESS PASS frames=(\d+) wall=[.\d]+ young_pairs=(\d+) young_count=(\d+)"
CANON=r"WILDWOOD_(?:YOUNG|SHADE|COLONY) code=(\d+) form=\S+ total=(\d+) class=\d+"
SPRUCE="/Game/Megaplant_Library/Tree_Norway_Spruce/Tree_Norway_Spruce_01/Tree_Norway_Spruce_01_D."
ASPEN="/Game/Megaplant_Library/Tree_European_Aspen/Tree_European_Aspen_01/Tree_European_Aspen_01_D."
def inspect(log,*,aspen_trial=False):
    assert "LANTERN_YOUNG_REJECT" not in log,"Native young source adoption rejected"
    assert "LANDSCAPE stock fallback" not in log,"Native landscape final readiness failed"
    adopted=re.findall(ADOPT,log);done=re.findall(DONE,log)
    canonical=Counter()
    for code,count in re.findall(CANON,log):canonical[(int(code),int(count))]+=1
    assert adopted and len(done)==1,"Missing native hidden-carrier counterpart/final readiness receipt"
    assert len({(r[0],r[4].lower()) for r in adopted})==len(adopted),"Duplicate native young group identity"
    rows=[]
    for code,carrier,source,count,roots in adopted:
        code,count=int(code),int(count)
        assert carrier.startswith("/Game/UnwrittenLands/") and (source.startswith("/Game/BlackAlder/") or source.startswith(SPRUCE) or (aspen_trial and source.startswith(ASPEN))),f"Unexpected source/stock young counterpart {code}"
        assert carrier!=source and count>0 and int(roots,16)!=0 and canonical[(code,count)]>0,f"Native carrier role/count/identity mismatch {code}"
        canonical[(code,count)]-=1
        rows.append({"code":code,"carrier":carrier,"source":source,"count":count,"roots":roots.lower()})
    assert int(done[0][1])==len(rows) and int(done[0][2])==sum(r["count"] for r in rows),"Native young final readiness summary mismatch"
    return sorted(rows,key=lambda r:(r["code"],r["roots"]))

STATIC_YOUNG=r"LANTERN_UNDERWOOD_LIVE code=(\d+) mesh=(\S+) count=(\d+) visible=1 registered=1"
YOUNG_CODES={412,413,414,441,442,443,444}
def residual_roster(log,*,aspen_trial):
    """Count every actual retained rooted source young group, not prior selection."""
    canonical=Counter()
    for code,count in re.findall(CANON,log):
        if int(code) in YOUNG_CODES:canonical[int(code)]+=int(count)
    adopted=inspect(log,aspen_trial=aspen_trial)
    actual=Counter();static=Counter();skeletal=Counter()
    def count(code,path,n):
        if code not in YOUNG_CODES:return
        actual[code]+=n
        if path.startswith("/Game/BlackAlder/"):
            assert "/SM_BlackAlder_Seedling_" in path or "/SM_BlackAlder_Sapling_" in path,path
            static[(code,path)]+=n
        elif path.startswith(SPRUCE) or (aspen_trial and path.startswith(ASPEN)):
            skeletal[(code,path)]+=n
        else:raise AssertionError(f"Unqualified retained young artwork {code} {path}")
    for row in adopted:count(row["code"],row["source"],row["count"])
    for code,path,n in re.findall(STATIC_YOUNG,log):count(int(code),path,int(n))
    assert canonical==actual and actual,"Retained static + skeletal young source population differs from canonical"
    convert=lambda rows:[{"code":code,"asset":asset,"count":n} for (code,asset),n in sorted(rows.items())]
    # Receipt object keys are deliberately strings (JSON object schema). A
    # saved/reloaded exact roster must compare equal to the live native roster.
    # Population reconciliation above remains strict integer-keyed arithmetic.
    return {"canonical":{str(code):n for code,n in sorted(canonical.items())},"static":convert(static),"skeletal":convert(skeletal),
            "static_count":sum(static.values()),"skeletal_count":sum(skeletal.values()),
            "residual_motion_required":bool(static)}
