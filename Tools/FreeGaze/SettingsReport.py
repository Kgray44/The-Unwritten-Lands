"""Read-only review of the two isolated -game camera preference sessions."""
import argparse
import hashlib
import re
import sys
from datetime import datetime
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/UI/Tests"))
from WayfinderAudit import isolated, png_size, session

SEED = b"Wayfinder/5 0 130 0 0 0 -1 0 -1 -7 100 100 100 100 100 100 0 0 0 100"
APPLIED = SEED.replace(b"/5 ",b"/8 ") + b" 44 500 1 75 0 0 65 75 75 38 0 2 1 100 0 50 75"
RESET = SEED.replace(b"/5 ",b"/8 ").replace(b" -7 ",b" -5 ") + b" 22 400 1 75 0 0 0 50 75 38 1 1 1 75 75 75 100"


def verify_leg(text, profile, restart):
    flags = session(text, profile, "HorizonMode", "UnrealEditor.exe")
    required = {"-game","-wayfinderreview","-unattended","-gazepreferences","-freegaze","-renderoffscreen"}
    if not required <= flags or ("-gazerestart" in flags) != restart:
        raise ValueError("Wrong session flags")
    identity, = re.findall(r"Session CrashGUID >\s+(UECC-Windows-[0-9A-F]{32})\b", text)
    dates = re.findall(r"Log file (open|closed), (\d+/\d+/\d+ \d+:\d+:\d+)", text)
    if [key for key,_ in dates] != ["open","closed"]:
        raise ValueError("Incomplete session")
    start,end = [datetime.strptime(v,"%m/%d/%y %H:%M:%S") for _,v in dates]
    if start >= end:
        raise ValueError("Invalid session clock")
    markers = (["restart PASS eye=65", "PASS reset eye=90"] if restart else
               ["cancel PASS","apply PASS","PASS saved eye=65"])
    if re.findall(r"GAZE_SETTINGS (.*)",text) != markers:
        raise ValueError("Incomplete camera checks")
    rows = re.findall(r"WAYFINDER step=(\d+) page=(-?\d+) focus=(-?\d+) keyboard=([01]) cursor=([01]) pause=([01])$",text,re.M)
    order = []
    for step,page,focus,key,cursor,pause in rows:
        n = int(step)
        # The settling check may span several ticker intervals.
        if not order or order[-1] != n or n!=(10 if restart else 8):
            order.append(n)
        menu = n<=6 or n in (11,13)
        if ((int(page)>=0) != menu or (int(focus)>=0) != menu or
                (key,cursor,pause)!=(str(int(menu)),str(int(menu)),str(int(n==11)))):
            raise ValueError("Input ownership mismatch at step "+step)
    if order != ([0,9,10,11,12] if restart else [*range(7),13,7,8]) or len(rows)!=text.count("WAYFINDER step="):
        raise ValueError("Missing or reordered menu steps")
    if not text.rindex("WAYFINDER step=")<text.rindex("GAZE_SETTINGS ")<text.index("LogExit: Exiting."):
        raise ValueError("Missing final verification before exit")
    return identity,start,end


def verify_pair(before, after):
    first,_,end = before
    second,begin,_ = after
    if first==second or begin<end:
        raise ValueError("Expected a separate subsequent process")


def check(profile, restarted):
    if not profile.name.startswith("WayfinderTest-") or profile.resolve()!=profile.absolute():
        raise ValueError("Expected a dedicated test profile")
    def read(name):
        return isolated(profile,name+".log").read_text(encoding="utf-8",errors="replace")
    before = verify_leg(read("apply"),profile,False)
    if restarted:
        verify_pair(before,verify_leg(read("restart"),profile,True))
    for v,wanted in ((5,SEED),(8,RESET if restarted else APPLIED)):
        contents = isolated(profile,f"Saved/Wayfinder/Player0/Interface.v{v}.txt").read_bytes()
        if contents != wanted:
            raise ValueError(f"Unexpected v{v} profile")
    pictures = [isolated(profile,"Saved/Screenshots/Gaze"+name+".png")
                for name in ("Framing","Movement","Response","Eye","Balance")]
    if any(png_size(p)!=(1280,720) for p in pictures):
        raise ValueError("Expected five full 1280 by 720 screens")
    if len({hashlib.sha256(p.read_bytes()).digest() for p in pictures})!=5:
        raise ValueError("Duplicate menu screenshots")


if __name__=="__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("profile",type=Path)
    cli.add_argument("--restarted",action="store_true")
    opts = cli.parse_args()
    check(opts.profile,opts.restarted)
    print("GAZE_SETTINGS_REPORT PASS", "restart and reset" if opts.restarted else "apply")
