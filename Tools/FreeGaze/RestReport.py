"""Read-only solo PIE seat and optical handoff audit. Measurements are cm and degrees."""
import json
import math
from pathlib import Path
import re
import sys


def inspect(text):
    if text.count("Log file closed,")!=1 or re.search(
            r"GAZE_.* (?:FAIL|DEFER)|LogPython: Error:|Ensure condition failed|Fatal error",text):
        raise ValueError("Missing shutdown, deferral or failure")
    lines=re.findall(r"^LogInit: Command Line: (.*)$",text,re.M)
    if len(lines)!=1:
        raise ValueError("Expected one game session")
    flags=set(lines[0].lower().split())
    if not {"-freegaze","-gazeprobe","-gazerest","-renderoffscreen","-waymarktest",
            "-unattended","-deterministic","-benchmark","-fps=60"}<=flags or flags.intersection(
            {"-embodiment","-explorercourse","-classicwalker","-stockcamera","-fivefaces"}):
        raise ValueError("Expected the ordinary local camera and fitted character")
    if set(re.findall(r"GENESIS_ISLAND digest=(\w+)",text))!={"84a44bd3"}:
        raise ValueError("Unexpected island")
    shots=re.findall(r'Tracing Screenshot "ScreenShot(\d+)" taken with size: 1014 x 550',text)
    count=165 if "-gazefilm" in flags else 0
    if (re.findall(r"GAZE_REST PASS frame=650 shots=(\d+)$",text,re.M)!=[str(count)]
        or len(shots)!=count or len(set(shots))!=count):
        raise ValueError("Incomplete route or missing film frames")
    probes=re.findall(r"GAZE_PROBE (\w+) PASS",text)
    if probes!=["restAhead","restBinocular","restScope","restStow","restAhead"]:
        raise ValueError("Missing or out of order ownership or prediction checks")
    def data(prefix,fields):
        for line in text.splitlines():
            if prefix not in line:
                continue
            parts=line.split(prefix)[1].split()
            if [word.split("=")[0] for word in parts]!=fields:
                raise ValueError("Unexpected fields")
            row={k:float(t.split("=")[1]) for k,t in zip(fields,parts)}
            if not all(map(math.isfinite,row.values())):
                raise ValueError("Nonfinite reading")
            yield row
    samples=list(data("GAZE_REST_MARK ","f z side roll orbit fov sit heading".split()))
    if [r["f"] for r in samples]!=[0,110,159,201,254,328,388,410,450,453,510,535,574,582,588,650]:
        raise ValueError("Missing or reordered checkpoint")
    mark={r["f"]:r for r in samples}
    ahead=list(data("GAZE_REST_AHEAD ",["yaw","z","roll"]))
    if len(ahead)!=2:
        raise ValueError("Missing projection")
    if (abs(mark[0]["z"]-mark[110]["z"]-47.12)>1. or
        any(abs(mark[f]["z"]+12.)>2. for f in (159,201,254)) or
        any(abs(mark[f]["z"]-64.)>2. for f in (328,650)) or
        any(mark[f]["sit"]<.999 for f in (110,159,201,254)) or
        any(mark[f]["sit"]!=0. for f in (0,328,388,650))):
        raise ValueError("Unexpected physical posture")
    if (abs(mark[388]["z"]-16.)>2. or abs(mark[410]["z"]-16.)>2. or
        max(mark[410]["roll"],mark[574]["roll"])>=-2. or
        abs(mark[450]["orbit"]-82.)>.1 or mark[453]["orbit"]<=20.):
        raise ValueError("Support or optical transition did not occur")
    head=max(abs(r["heading"]) for r in samples)
    if head>.05 or mark[201]["orbit"]<18. or mark[254]["orbit"]>.05:
        raise ValueError("Motion outside head-turn contract")
    if any(abs(r["roll"])>3.01 or not 0.<=r["orbit"]<=82.01 for r in samples):
        raise ValueError("View limit")
    if [mark[f]["fov"] for f in (450,453,510,535,574)]!=[90.,90.,18.,7.,90.]:
        raise ValueError("Optical takeover")
    if any(abs(mark[f]["roll"])>.01 for f in (388,510,535,650)):
        raise ValueError("Tilt leaked into stabilized view")
    dyaw=abs(abs(ahead[0]["yaw"])-mark[450]["orbit"])
    dz=abs(ahead[1]["z"]-mark[588]["z"])
    if dyaw>.2 or dz>1.:
        raise ValueError(f"Prediction differs at 100 ms by {dyaw} deg or {dz} cm")
    return dict(film_frames=count,third_lowering_cm=mark[0]["z"]-mark[110]["z"],
                first_lowering_cm=mark[328]["z"]-mark[159]["z"],
                seated_orbit_deg=mark[201]["orbit"],heading_change_deg=head,
                fixture_roll_deg=mark[410]["roll"],yaw_error_deg=dyaw,
                dismount_height_error_cm=dz,restored_fov=mark[650]["fov"])


if __name__=="__main__":
    print(json.dumps(inspect(Path(sys.argv[1]).read_text(encoding="utf-8-sig")),indent=2))
