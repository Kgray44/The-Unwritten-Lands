"""Native paired young carrier proof for one exact Lantern visit."""
import re
from collections import Counter
ADOPT=r"LANTERN_YOUNG_ADOPT code=(\d+) carrier=(\S+) source=(\S+) count=(\d+) roots=([a-fA-F0-9]{16}) visible=1 registered=1"
DONE=r"LANTERN_FINAL_READINESS PASS frames=(\d+) wall=[.\d]+ young_pairs=(\d+) young_count=(\d+)"
CANON=r"WILDWOOD_(?:YOUNG|SHADE|COLONY) code=(\d+) form=\S+ total=(\d+) class=\d+"
SPRUCE="/Game/Megaplant_Library/Tree_Norway_Spruce/Tree_Norway_Spruce_01/Tree_Norway_Spruce_01_D."
def inspect(log):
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
        assert carrier.startswith("/Game/UnwrittenLands/") and (source.startswith("/Game/BlackAlder/") or source.startswith(SPRUCE)),f"Unexpected source/stock young counterpart {code}"
        assert carrier!=source and count>0 and int(roots,16)!=0 and canonical[(code,count)]>0,f"Native carrier role/count/identity mismatch {code}"
        canonical[(code,count)]-=1
        rows.append({"code":code,"carrier":carrier,"source":source,"count":count,"roots":roots.lower()})
    assert int(done[0][1])==len(rows) and int(done[0][2])==sum(r["count"] for r in rows),"Native young final readiness summary mismatch"
    return sorted(rows,key=lambda r:(r["code"],r["roots"]))
