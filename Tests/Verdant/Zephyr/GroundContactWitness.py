"""Strict packaged Development witness checker. Feed actual private dry and wet logs.
No synthetic qualification: a missing event is a failure/remaining coverage gap.
"""
import argparse
import re
from pathlib import Path

def load(log):
    result={}
    for line in log.read_text(errors="replace").splitlines():
        m=re.search(r"GROUND_WITNESS_(SOLE|MOVE|SETTLE|SNAP_SOUND|ROOT_RECOVER|AIM|GROUP|INVENTORY|CANDIDATES) (.*)",line)
        if m:
            fields=dict(re.findall(r"(\w+)=([^\s]+)",m[2]))
            result.setdefault(m[1].upper(),[]).append(fields)
    return result

def f(row,name):return float(row[name])

def validate(dry,wet,require_scan=False):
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
    if dry.get("AIM"):
        for trial in (dry,wet):
            inventory=trial.get("INVENTORY",[])
            assert len(inventory)==1 and f(inventory[0],"codes")==1023 and f(inventory[0],"leaves")>0 and f(inventory[0],"stock_twigs")>0,"Tagged live stock layer did not survive admission"
        aim=dry["AIM"]
        assert all(f(r,"natural")==1 and f(r,"synthetic_contact")==0 for r in aim),"aim was not a natural item"
        identity=lambda r:(r["code"],r["index"],r["mesh"])
        targets={identity(r) for r in aim}
        assert any(identity(r) in targets for r in leaves),"No actual walking event hit a witnessed natural leaf target"
        assert any(identity(r) in targets for r in broken),"No actual split hit a witnessed natural twig target"
    assert any(f(r,"broken")==1 and f(r,"displacement")>0 for r in dry.get("SETTLE",[])),"fracture settle missing"
    assert any(f(r,"clip")==3 and f(r,"gain")>0 for r in dry.get("SNAP_SOUND",[])),"actual snap sound call not witnessed"
    assert not any(f(r,"broken") for r in wet.get("MOVE",[]) if f(r,"wet")>=.22 or f(r,"rain")>=.22),"soaked twig broke brittly"
    if require_scan:
        fern=[r for r in moves if f(r,"rooted")==1 and "/Game/Foundry/Scans/Fern/" in r["mesh"] and walk(r)]
        assert fern,"No actual scanned fern contact during ordinary walking"
        recover=dry.get("ROOT_RECOVER",[])+wet.get("ROOT_RECOVER",[])
        assert any(f(r,"peak_bend_rad")>.05 and f(r,"heel_error_cm")<.01 and f(r,"end_bend_rad")<1e-5 for r in recover), "No rooted fern bend/recovery"
        assert all(f(r,"distance")==0 and f(r,"broken")==0 for r in fern)
    print(f"PASS packaged ground witness: dry soles={len(dd)}, wet soles={len(dw)}, moved leaves={len(leaves)}, fractures={len(broken)}, all observed cap bounds passed")

if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("dry",type=Path,nargs="?");p.add_argument("wet",type=Path,nargs="?")
    p.add_argument("--route",action="store_true",help="Emit a private normal-input CSV route, never launch the game")
    p.add_argument("--edition",choices=["control","twin"],default="twin")
    p.add_argument("--weather",choices=["dry","wet"],default="dry")
    p.add_argument("--require-scan",action="store_true")
    p.add_argument("--inventory-only",action="store_true",help="Emit early actual runtime inventory, no contact qualification")
    a=p.parse_args()
    if a.route:
        # Existing actual menu callbacks; one surveyed start is allowed,
        # after which every contact comes from ordinary held-key movement.
        menu=["205:Genesis.BookRoute LanternValleys","410:Genesis.BookRoute "+("LanternTwin" if a.edition=="twin" else "LanternControl"),
              "700:Genesis.BookRoute LanternResume","900:Genesis.BookRoute LanternGroundInventory","1100:Genesis.BookRoute LanternSiteDense",
              "1120:Genesis.BookRoute LanternGround"+("Wet" if a.weather=="wet" else "Dry")]
        if a.inventory_only:
            print(",".join([*menu[:4],"1000:Shot"]));raise SystemExit(0)
        events=[(1440,"W",260),(1740,"A",170),(1940,"S",170),(2150,"D",220),(2410,"W",300)]
        edges=[f"{at}:Input.{sign}key {key}" for start,key,length in events
               for at,sign in ((start,"+"),(start+length,"-"))]
        targeted=["2760:Genesis.BookRoute LanternSiteBend",
                  "2800:Genesis.BookRoute LanternGroundStartLeaf","2810:Input.+key W","2840:Input.-key W",
                  "2890:Genesis.BookRoute LanternGroundStartTwig","2900:Input.+key W","2930:Input.-key W",
                  "2980:Genesis.BookRoute LanternGroundStartLeafNear","2990:Input.+key W","3020:Input.-key W",
                  "3070:Genesis.BookRoute LanternGroundStartTwigNear","3080:Input.+key W","3110:Input.-key W",
                  "3160:Genesis.BookRoute LanternGroundStartTwigFar","3170:Input.+key W","3200:Input.-key W",
                  "3250:Shot"]
        print(",".join([*menu,*edges,*targeted]))
    elif a.dry and a.wet:
        validate(load(a.dry),load(a.wet),a.require_scan)
    else:
        p.error("provide dry and wet logs, or --route")
