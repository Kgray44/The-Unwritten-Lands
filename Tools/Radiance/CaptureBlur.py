"""Check the final game view at each ordinary Shot and the surrounding frames.

Use --archive only to reproduce the known defect in the original 167 runs.
Raw high resolution redraws and movie output need independent capture receipts.
"""
import argparse
from pathlib import Path
import re

LEGACY=("A","B","C","D","E","F","LiveB","XA","XE","XF","XLiveB")
SCHEDULE=(792,873,940,1027,1090,1132,1195,1240,1288,1340,1388,1440,1490)


def rows(s,name,first,last):
    result={}
    for hit in re.finditer(r"\b"+name+r" f=(\d+) ([^\r\n]+)",s):
        f=int(hit[1])
        if not first<=f<=last:
            continue
        parts=re.findall(r"(\w+)=([^\s]+)",hit[2])
        row=dict(parts)
        if len(row)!=len(parts) or f in result:
            raise ValueError(f"{name} duplicate frame or fields at {f}")
        result[f]=row
    if set(result)!=set(range(first,last+1)):
        raise ValueError(f"{name} gap over {first}..{last}")
    return result


def shots(s):
    # CSV requests precede the rendered shot. Confirm the exact log prefix
    # and unique numbered trace in order, including the modulo-1000 wrap.
    event=re.compile(r'CsvExecCommand : Shot" \[Frame (\d+)\]|'
                     r'\[\s*(\d+)\]LogCore: Display: Tracing Screenshot "ScreenShot(\d+)" taken with size: (\d+) x (\d+)')
    pending=None
    records={}
    for hit in event.finditer(s):
        if hit[1]:
            if pending is not None:
                raise ValueError("overlapping shot requests")
            pending=int(hit[1])+1
            continue
        tick,n,w,h=map(int,hit.groups()[1:])
        if (pending is None or tick!=pending%1000 or pending in records or n!=len(records) or
                (records and pending<=max(records))):
            raise ValueError("unmatched Shot or ordering")
        records[pending]=(n,w,h)
        pending=None
    if pending is not None or not records:
        raise ValueError("missing shot delivery")
    return records


def policy(host,view,mode,legacy=False):
    target={"walk":0,"first":0,"third":0,"workshop":1,"optics":2}[mode]
    if legacy:
        target=2
    saved=int(host["saved"])
    if (int(host["view"])!=target or host["trial"]!="1" or not -1<=saved<=100 or
            host["reduced"] not in ("0","1") or float(host["weight"])!=1.):
        raise ValueError("view ownership, policy or blend changed")
    if mode in ("first","third") and host["first"]!=str(int(mode=="first")):
        raise ValueError("wrong perspective")
    amount=saved if target==2 else (0 if host["reduced"]=="1" or saved<0 else saved)
    if int(host["requested"])!=amount:
        raise ValueError("incorrect requested amount")
    if legacy:
        if saved!=-1:
            raise ValueError("unexpected legacy preference")
        amount=12
    if amount>=0 and not abs(float(view["blur"])-amount*.01)<.00002:
        raise ValueError("final amount differs")
    return amount


def audit(s,first=None,last=None,mode="walk",archive=False):
    if (s.count("LogExit: Exiting")!=1 or s.count("RAD_STOP pending=0")!=1 or
            re.search(r"Fatal error|Ensure condition failed|RAD_DROP ",s)):
        raise ValueError("failed or incomplete capture")
    captures=shots(s)
    if archive:
        if tuple(f-1 for f in captures)!=SCHEDULE:
            raise ValueError("wrong 167 archive schedule")
        first,last=780,1540
    first=min(captures)-1 if first is None else first
    last=max(captures)+1 if last is None else last
    if not 0<first<min(captures)<=max(captures)<last or last-first>3200:
        raise ValueError("need the surrounding view interval")
    hosts,views,buffers=(rows(s,tag,first,last) for tag in ("MOTION_HOST","RAD_VIEW","RAD_BUFFER"))
    controls=set()
    for f in range(first,last+1):
        h,v=hosts[f],views[f]
        try:
            amount=policy(h,v,mode,archive and f in captures)
        except ValueError as e:
            raise ValueError(f"f={f} {e}") from e
        if archive and (h["saved"]!="-1" or (f not in captures and amount!=0)):
            raise ValueError("wrong historical control")
        controls.add((h["saved"],h["reduced"],v["key"],v["blurShow"],v["blurQuality"],v["blurMax"]))
        width,height=map(int,buffers[f]["size"].split(","))
        if v["output"]!=f"0,0,{width},{height}" or not int(v["key"]):
            raise ValueError(f"unmatched backbuffer at {f}")
        if f in captures and captures[f][1:]!=(width,height):
            raise ValueError(f"incorrect shot size at {f}")
    if len(controls)!=1:
        raise ValueError("preference, view or blur pipeline changed")
    return captures,hosts,views,buffers


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log",type=Path)
    parser.add_argument("--archive",action="store_true",help="legacy Evidence folder")
    parser.add_argument("--mode",choices=("walk","first","third","optics","workshop"),default="walk")
    args=parser.parse_args()
    paths=[args.log/("ForestLight167"+k+".log") for k in LEGACY] if args.archive else [args.log]
    shots_n=rest=0
    for log in paths:
        c,h,_,_=audit(log.read_text(errors="replace"),mode=args.mode,archive=args.archive)
        shots_n+=len(c)
        rest+=len(h)-len(c)
    print("Reproduced historical blur spikes" if args.archive else "Ordinary Shot policy verified",
          shots_n,"captures and",rest,"surrounding views")
