"""Compare two fixed-step EmbodimentCrossing runs, dry bank to dry bank."""
import argparse
from pathlib import Path
import re


def read(path, pickup):
    text = path.read_text(encoding="utf-8-sig",errors="replace")
    cmd, = re.findall(r"LogInit: Command Line: (.+)", text)
    args = cmd.split()
    if (("-NoPlantPickup" in args)==pickup or not {"-fps=60", "-benchmark", "-CreekReview"}<=set(args)
            or any(msg in text for msg in (": Error:", "LogMaterial: Warning:", "EMBODY_CROSSING FAIL",
                                           "GENESIS_REVIEW YIELD")) or "Log file closed" not in text):
        raise ValueError("Need a completed 60 Hz crossing in control then pickup order")
    count, creek = re.findall(rf"EMBODY_CROSSING PASS pickup={int(pickup)} plants=(\d+) creek=(\d+)",text)[0]
    start, = re.findall(r"EMBODY_BANK start_cm=([\d.]+)",text)
    records = []
    for kind,line in re.findall(r"EMBODY_(PICKUP|FOOTING) (.+)",text):
        fields = {k:float(v) for k,v in re.findall(r"(\w+)=(-?[\d.]+)",line)}
        records.append((kind,fields))
    if (int(count)!=sum(k=="FOOTING" for k,_ in records) or int(creek)==0
            or int(creek)!=sum(v.get("creek",0) for _,v in records)):
        raise ValueError("Incomplete plant log")
    flags = {k for k in args if k.startswith("-") and not k.startswith(("-abslog=", "-ExecCmds=", "-NoPlantPickup"))}
    if {"-ExplorerTrack","-ExplorerWelt"} & flags:
        name = "M_WeltLeather" if "-ExplorerWelt" in flags else "M_TrackLeather"
        if text.count("EMBODY_TRACK active="+name)!=1:
            raise ValueError("Need the per-foot material")
        for kind,sample in records:
            if kind=="PICKUP":
                l,r = sample["left"],sample["right"]
                if not 0.<=min(l,r)<=max(l,r)<=1. or abs(max(l,r)-sample["wet"])>.0002:
                    raise ValueError("Invalid left/right wetness or aggregate")
                if not pickup and abs(l-r)>.0002:
                    raise ValueError("Control boots must have equal moisture")
    return flags,start,records


def compare(base,new):
    if base[:2]!=new[:2] or len(base[2])!=len(new[2]):
        raise ValueError("Crossing settings, counts or approach differ")
    pending = None
    proof = []
    entered = False
    for (ka,a),(kb,b) in zip(base[2],new[2]):
        for key in ("t","along","side","surface","creek","depth","ground","body"):
            if ka!=kb or a.get(key)!=b.get(key):
                raise ValueError(f"Unmatched sample at {a['t']} s for {key}")
        entered |= bool(a["body"])
        if entered:
            continue
        if ka=="FOOTING" and a["creek"] and a["depth"]>.5:
            pending = a
        if ka=="PICKUP" and pending:
            dt = a["t"]-pending["t"]
            expected = .18*min(1.,pending["depth"]/6.)
            if (0.<dt<=.15 and a["wet"]<.001 and abs(b["wet"]-expected)<.001
                    and pending["boots"]<.001):
                if {"-ExplorerTrack","-ExplorerWelt"} & base[0]:
                    side = "left" if pending["side"] else "right"
                    other = "right" if pending["side"] else "left"
                    if abs(b[side]-expected)>.001 or abs(b[other]-a[other])>.001:
                        raise ValueError("First splash did not stay on the planted boot")
                    if "-ExplorerWelt" in base[0]:
                        if (abs(b[side+"_cm"]-pending["depth"])>.002 or b[other+"_cm"]>.001 or
                                max(a["left_cm"],a["right_cm"])>.001):
                            raise ValueError("Waterline missed the sole depth or crossed to the other boot")
                    print("PASS isolated contact",side,b[side],other,b[other])
                proof.append((pending["t"],pending["depth"],round(dt,4),a["wet"],b["wet"]))
            pending = None
    if not entered or not proof:
        raise ValueError("No isolated wet plant on a dry stance before immersion. Check route phase.")
    return proof


if __name__=="__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("control",type=Path)
    parser.add_argument("candidate",type=Path)
    args = parser.parse_args()
    hits = compare(read(args.control,False),read(args.candidate,True))
    print("PASS matched pre-immersion t, depth cm, delay s, control, pickup",hits)
