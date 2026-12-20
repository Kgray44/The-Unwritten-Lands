"""Read the paired MouthWalk PIE logs. Fail on missing or unmatched evidence."""
from pathlib import Path
import math
import re
import sys

STAGES="setup walk enter stop stand jump air land after turn return coast end".split()


def scan(path,active):
    text=Path(path).read_text(encoding="utf-8",errors="replace")
    if ("DRIFT_WALK PASS route only" not in text or "Log file closed," not in text or
            re.search(r"Fatal error|Ensure condition failed|: Error:|DRIFT_WALK (?:FAIL|DEFER)",text)):
        raise ValueError("Incomplete game capture")
    def records(tag):
        return [dict(re.findall(r"(\w+)=([^\s]+)",line.split(tag+" ",1)[1]))
                for line in text.splitlines() if tag+" " in line]
    head,*events=records("DRIFT_WALK")
    assert int(head["active"])==active
    pins=records("DRIFT_PINS")
    contacts=records("DRIFT_CONTACT")
    assert pins and all(int(r["active"])==active and 0<=int(r["river"])<=8
                        and 0<=int(r["sea"])<=8 for r in pins)
    if not active:
        assert not contacts and all(int(p["trail"])==int(p["shared"])==0 for p in pins)
    sites=("ford","mouth")
    assert [(e["site"],e["stage"]) for e in events if "site" in e]==[(s,k) for s in sites for k in STAGES]
    route={}
    for site in sites:
        sample={e["stage"]:e for e in events if e.get("site")==site}
        def xy(k):
            return tuple(float(sample[k][a]) for a in ("x","y"))
        def stamp(k):
            return float(sample[k]["t"])
        def window(rows,first,last):
            return [r for r in rows if stamp(first)<=float(r["t"])<stamp(last)]
        assert all(stamp(a)<stamp(b) for a,b in zip(STAGES,STAGES[1:]))
        assert math.dist(xy("walk"),xy("stand"))>150. and math.dist(xy("walk"),xy("end"))<115.
        assert stamp("jump")-stamp("stand")>1. and math.dist(xy("stand"),xy("jump"))<5.
        assert float(sample["air"]["z"])>float(sample["jump"]["z"])+5.
        for k in ("stand","land"):
            assert int(sample[k]["wet"]) and int(sample[k]["creek"])==(site=="ford")
        key="river" if site=="ford" else "sea"
        assert any(int(p[key]) for p in window(pins,"stand","jump"))
        if active:
            idle=window(contacts,"stand","jump")
            assert idle and any(float(p["speed_cm_s"])<3 and float(p["slip"])>.01 for p in idle)
            assert not any(int(p["spray"]) for p in idle)
            if site=="mouth":
                assert any(int(p["shared"]) and int(p["river"]) and int(p["sea"])
                           for p in window(pins,"walk","end"))
            assert any(int(p["trail"]) for p in window(pins,"walk","end"))
            hits=[p for p in window(contacts,"air","after") if float(p["impact_cm_s"])>60. and int(p["spray"])]
            assert len(hits)==1,(site,hits)
            print(site,"measured normal cm/s",hits[0]["impact_cm_s"],"allocated",hits[0]["spray"])
        if site=="ford":
            assert not int(sample["end"]["wet"])
        route[site]=[(xy(k),stamp(k)-stamp("setup")) for k in STAGES]
    banks=records("DRIFT_BANK")
    assert int(head.get("banks","0"))==int(bool(banks))
    if banks:
        assert [b["side"] for b in banks]==["-1","1"]
        edges=records("DRIFT_EDGE")
        for bank in banks:
            x,y,t,w=(float(bank[k]) for k in ("x","y","t","wetness"))
            route["bank"+bank["side"]]=[((x*100.,y*100.),t),((w*1000.,0.),0.)]
            if active:
                near=[r for r in edges if t-.55<float(r["t"])<=t and
                      math.hypot(float(r["x"])-x,float(r["y"])-y)<.60]
                assert len(near)>=4
                for row in near:
                    changed=float(row["actual"])-float(row["before"])
                    assert changed>=-.00002
                    if float(row["actual"])>.00101:
                        assert int(row["sent"])==1
                assert any(float(r["wet_rate"])>float(r["rate"]) and int(r["sent"]) and
                           float(r["actual"])>float(r["before"])+.02 for r in near), (
                               "Runoff contrast not established",bank)
    return head["viewport"],route


def compare(control,candidate):
    size,a=scan(control,0)
    other,b=scan(candidate,1)
    assert size==other and a.keys()==b.keys()
    for site in a:
        for (p,t),(q,v) in zip(a[site],b[site]):
            assert math.dist(p,q)<8. and abs(t-v)<.10,(site,p,q,t,v)
    print("Matched routes and telemetry",size,"inspect the time-ordered captures independently")


if __name__=="__main__":
    if len(sys.argv)!=3 or not __debug__:
        raise SystemExit("Use Python with assertions and supply control.log then default.log")
    compare(*sys.argv[1:])
