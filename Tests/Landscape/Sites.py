"""Extract one private solo arch trial for the offline Core passage fixture."""
from argparse import ArgumentParser
from pathlib import Path
import re

ROW=re.compile(r"LANDSCAPE reef=(Arch|Stack) xy_cm=(-?\d+),(-?\d+) yaw_mdeg=(-?\d+) permille=(\d+) key=([\da-f]{16}) digest=([\da-f]{8})")
BASE=0x4c4c010700000000


def accepted(body):
    rows=ROW.findall(body)
    if len(rows)!=body.count("LANDSCAPE reef=") or not 1<=len(rows)<=4:
        raise ValueError("incomplete set")
    if "LANDSCAPE walk END active=1 ready=1" not in body or "GENESIS_REVIEW YIELD" in body:
        raise ValueError("missing completed solo walk")
    if {row[-1] for row in rows}!={rows[0][-1]} or set(re.findall(
            r"LANDSCAPE shot=\d+ ready=1 digest=([\da-f]{8})",body))!={rows[0][-1]}:
        raise ValueError("different digests")
    values=[]
    for index,(kind,x,y,yaw,scale,key,_) in enumerate(rows):
        key=int(key,16)
        if (kind=="Arch")!=(index==0) or key>>16!=BASE>>16 or ((key>>8)&255)>=96 or (key&255)>4:
            raise ValueError("unexpected feature")
        s=(key,int(x),int(y),int(yaw),int(scale))
        if not (max(abs(s[1]),abs(s[2]))<=120000 and abs(s[3])<=180000 and 770<=s[4]<=1180):
            raise ValueError("transform range")
        for q in values:
            if key==q[0] or (q[1]-s[1])**2+(q[2]-s[2])**2<12800**2:
                raise ValueError("duplicate or overlapped")
        values.append(s)
    return values


if __name__=="__main__":
    ap=ArgumentParser(description=__doc__)
    ap.add_argument("log",type=Path)
    sites=accepted(ap.parse_args().log.read_text(encoding="utf-8-sig",errors="replace"))
    print(len(sites))
    for site in sites:
        print(*site)
