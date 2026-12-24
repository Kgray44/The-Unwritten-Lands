"""Strict additional native wearable coverage with actual render receipts."""
from pathlib import Path
import math
import re
from CompassQualification import png

REQUIRED=("KestrelWearableWalk","KestrelWearableRun","KestrelWearableCrouchReady",
          "KestrelWearableCrouch","KestrelWearableCamera","KestrelWearableWinch")


def inspect(log,profile,*,revision,resolution,exit_code):
    if exit_code!=0 or not re.fullmatch(r"[0-9a-f]{40}",revision):raise ValueError("Exact successful native process required")
    root=Path(profile).resolve()
    if not root.name.startswith("WayfinderTest-Kestrel-Wearable-"):raise ValueError("Private wearable profile required")
    text=Path(log).read_text(encoding="utf-8",errors="replace")
    if not re.search(r"GENESIS_BUILD [^\n]*revision="+revision[:8],text) or "LogExit: Exiting." not in text or any(x in text for x in ("KESTREL_NATIVE_PROBE FAIL","Fatal error","Ensure condition failed","GENESIS_SMOKE YIELD")):
        raise ValueError("Native wearable identity/exit failure")
    records=re.findall(r"KESTREL_WEARABLE_STAGE stage=(\d+) strap_cm=([\d.]+) mount=([\d.]+) speed=([\d.]+) distance=([\d.]+) crouched=(\d+)",text)
    if [int(x[0]) for x in records]!=[30,31,39]:raise ValueError("Missing actual distinct gait samples")
    for stage,strap,mount,speed,distance,crouched in records:
        a,b,c,d=map(float,(strap,mount,speed,distance))
        if not all(map(math.isfinite,(a,b,c,d))) or not .35<=a<=80 or b<.5 or c<{30:120,31:400,39:65}[int(stage)] or d<50 or int(crouched)!=(int(stage)==39):raise ValueError("Gait/strap motion did not pass")
    metrics=re.findall(r"KESTREL_WEARABLE PASS ground walk mount motion=([\d.]+) run=([\d.]+) camera_grip_cm=([\d.]+) winch_grip_cm=([\d.]+) strap_walk_cm=([\d.]+) strap_run_cm=([\d.]+) crouch_mount_cm=([\d.]+) crouch_strap_cm=([\d.]+)",text)
    if len(metrics)!=1 or "KESTREL_NATIVE_PROBE PASS " not in text:raise ValueError("Missing final wearable pass")
    values=list(map(float,metrics[0]))
    if not all(map(math.isfinite,values)) or any(x<.5 for x in (values[0],values[1],values[6])) or any(x<.35 for x in (values[2],values[3])) or any(not .35<=x<=80 for x in (values[4],values[5],values[7])):raise ValueError("Invalid actual mount or grip")
    images={}
    for name in REQUIRED:
        matches=list(root.rglob(name+".png"))
        if len(matches)!=1 or not matches[0].resolve().is_relative_to(root):raise ValueError("Missing distinct private render "+name)
        image=png(matches[0])
        if (image["width"],image["height"])!=tuple(resolution):raise ValueError("Wearable capture resolution mismatch")
        images[name]=image
    if len({v["sha256"] for v in images.values()})!=len(REQUIRED):raise ValueError("Duplicate wearable still")
    return {"status":"LOCAL_WEARABLE_PASS_PENDING_VISUAL_REVIEW","revision":revision,"scope":"actual walk/run/crouch strap mesh movement and camera/winch grip; image judgment still required",
            "metrics":dict(zip(("walk_mount","run_mount","camera_grip_cm","winch_grip_cm","strap_walk_cm","strap_run_cm","crouch_mount","crouch_strap_cm"),values)),
            "images":images,"publication_authority":False}
