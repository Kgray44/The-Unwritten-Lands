"""Strict packaged Development witness checker. Feed actual private dry and wet logs.
No synthetic qualification: a missing event is a failure/remaining coverage gap.
"""
import argparse
import re
from pathlib import Path

def load(log):
    result={}
    for line in log.read_text(errors="replace").splitlines():
        m=re.search(r"GROUND_WITNESS_(SOLE|MOVE|SETTLE|SNAP_SOUND) (.*)",line)
        if m:
            fields=dict(re.findall(r"(\w+)=([^\s]+)",m[2]))
            result.setdefault(m[1].upper(),[]).append(fields)
    return result

def f(row,name):return float(row[name])

def validate(dry,wet):
    # The ordinary grounded speed band excludes sprint-only qualification.
    walk=lambda r:65<=f(r,"speed")<=460 and f(r,"landing")<140
    dd=[r for r in dry.get("SOLE",[]) if walk(r) and f(r,"soil")>.1 and f(r,"depth")<=0 and f(r,"wet")<.16 and f(r,"rain")<.025]
    dw=[r for r in wet.get("SOLE",[]) if walk(r) and f(r,"soil")>.1 and f(r,"depth")<=0 and (f(r,"wet")>=.16 or f(r,"rain")>=.025)]
    assert dd and dw,"ordinary walking on both dry and wet soil required"
    assert any(f(r,"dust")>.04 and f(r,"spray")==1 for r in dd),"actual dry dust emission not observed"
    assert all(f(r,"dust")==0 for r in dw),"wet dust not suppressed"
    moves=dry.get("MOVE",[])+wet.get("MOVE",[])
    leaves=[r for r in dry.get("MOVE",[]) if walk(r) and 401<=f(r,"code")<=406 and f(r,"distance")>0 and f(r,"lift")>0]
    assert leaves,"ordinary walking did not move an actual leaf mesh"
    assert any(f(r,"displacement")>0 for r in dry.get("SETTLE",[])),"no settled displacement witnessed"
    assert all(1<=f(r,"active")<=8 and 0<=f(r,"resting")<=4 for r in moves),"interaction cap violated"
    broken=[r for r in dry.get("MOVE",[]) if f(r,"broken")==1 and f(r,"pieces")==2 and f(r,"code") in (407,408)]
    assert broken,"actual source twig two-piece fracture not witnessed"
    assert any(f(r,"broken")==1 and f(r,"displacement")>0 for r in dry.get("SETTLE",[])),"fracture settle missing"
    assert any(f(r,"clip")==3 and f(r,"gain")>0 for r in dry.get("SNAP_SOUND",[])),"actual snap sound call not witnessed"
    assert not any(f(r,"broken") for r in wet.get("MOVE",[]) if f(r,"wet")>=.22 or f(r,"rain")>=.22),"soaked twig broke brittly"
    print(f"PASS packaged ground witness: dry soles={len(dd)}, wet soles={len(dw)}, moved leaves={len(leaves)}, fractures={len(broken)}, all observed cap bounds passed")

if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("dry",type=Path,nargs="?");p.add_argument("wet",type=Path,nargs="?")
    p.add_argument("--route",action="store_true",help="Emit a private normal-input CSV route, never launch the game")
    a=p.parse_args()
    if a.route:
        import sys
        sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
        from Cove import book_route
        menu=book_route("menu","Wildwood").split("831:Input.+key W,")[0].rstrip(",")
        # Ordinary input only; no advance teleport or synthetic foot invocation.
        events=[(1100,"W",260),(1400,"A",170),(1600,"S",170),(1810,"D",220),(2070,"W",300)]
        edges=[f"{at}:Input.{sign}key {key}" for start,key,length in events
               for at,sign in ((start,"+"),(start+length,"-"))]
        print(",".join([menu,*edges]))
    elif a.dry and a.wet:
        validate(load(a.dry),load(a.wet))
    else:
        p.error("provide dry and wet logs, or --route")
