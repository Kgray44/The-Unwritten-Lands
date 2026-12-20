"""Separate GearChain 20:20 mechanical fixture through WorkshopReview.
Requires WorkshopDepth + WorkshopMotor tray hooks. Use a fresh private profile.
"""
import argparse
import math
from pathlib import Path
import re
import sys
import WorkshopDepth


def route():
    events=[]
    for event in WorkshopDepth.route("front").split(","):
        if event.endswith(" BenchTrayShaft"):
            break
        events.append(event)
    if not events[-1].endswith(" BenchFrame"):
        raise ValueError("entry changed")
    frame=int(events[-1].split(":")[0])+10

    def play(actions, gap=8):
        nonlocal frame
        for name in actions.split():
            events.append(f"{frame}:Genesis.BookRoute Bench{name}")
            frame+=gap

    for axis in "ABC":
        play(f"TrayBearing Pointer Chain{axis} Pointer TrayShaft Pointer Chain{axis} Pointer")
    play("TrayCrank Pointer ChainA Pointer StockGear Pointer ChainA Pointer")
    play("StockGear Pointer DepthFree")
    play("ChainSpin "*9, 4)
    play("ChainB Frame Pointer ChainMesh Frame")
    for axis in "BC":
        play("StockSprocket Pointer DepthFree")
        play("FrontStep "*14, 4)
        play(f"Chain{axis} Frame Pointer")
    play("ChainOff Belt ChainIn Pointer ChainOut Pointer Frame Confirm ChainOn Frame Undo ChainOff Redo ChainOn Frame Exit")
    return ",".join(events)


def verify(text):
    if "LogExit: Exiting." not in text or re.search(r"Fatal error|Ensure condition failed|: Error:|GENESIS_BOOK .*handled=0", text):
        raise ValueError("unclean session")
    events=re.findall(r'CsvExecCommand : ([^"]+)" \[Frame (\d+)\]', text)
    if ",".join(f"{f}:{cmd}" for cmd,f in events)!=route():
        raise ValueError("events changed")
    checks=re.findall(r"BENCH_REVIEW command=(Bench\w+) accepted=(\d+)",text)
    if checks!=[(c,"1") for c in re.findall(r"Genesis.BookRoute (Bench\w+)",route())]:
        raise ValueError(("input", [e for e in checks if e[1]!="1"]))
    states=re.findall(r"BENCH_CHAIN parts=(\d+) ratio=-1\.000 overlap=8\.000 joined=(\d)",text)
    if states!=[("9","0"),("11","0"),("11","1"),("11","0"),("11","1")]:
        raise ValueError(("gear contact and chain",states))


if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--check",type=Path)
    args=p.parse_args()
    if args.check:
        verify(args.check.read_text(errors="replace"))
        print("PASS mesh, stacked sprocket, chain fit, undo and redo")
    else:
        commands=route()
        last=int(commands.split(",")[-1].split(":")[0])+52
        print(f"CsvProfile FRAMES={last} -seconds={math.ceil(last/24)+2}",file=sys.stderr)
        print(commands)
