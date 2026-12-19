"""Audit footwear, cloak clearance and height from the native seat course."""
import argparse
import re
from pathlib import Path

from EmbodimentMantle import require
from EmbodimentSeams import survey, ZONES


def supports(text):
    names = ["downhill","uphill","across","raised"]
    require(re.findall(r"EMBODY_SUPPORT (\w+) normal=",text)==names,"Missing support orientation")
    require(re.findall(r"EMBODY_WALKOUT (\w+) forward=",text)==names[:2],"Missing walking interruption")
    require(re.findall(r"EMBODY_SEAT rejected (\w+)",text)==["ledge","wall","step"],"Missing refusal")
    measurements = re.findall(r"EMBODY_SOLE stage=(60[0-3]) index=52 foot=(\d) count=\S+ cm=([-\d.,]+)",text)
    require([(int(i),int(f)) for i,f,_ in measurements]==
            [(i,f) for i in range(600,604) for f in range(2)],"Missing hill heel samples")
    for i,f,values in measurements:
        d = list(map(float,values.split(",")))
        require(len(d)==4 and abs(min(d[:2]))<.5 and min(d[2:])>-.5,
                f"Review heel or tread {i} foot {f}")


def audit(text):
    supports(text)
    schedule = [i for i in range(312) if i%3==0 or 12<=i<=54 or 263<=i<=300]
    samples = re.findall(r"EMBODY_SITTING i=(\d+) drop=([\d.]+) pelvis=([-\d.]+) hand=([-\d.]+) wool=([-\d.]+)",text)
    require([int(i) for i,*_ in samples]==list(range(312)),"Incomplete descent or return")
    for name,col in (("pelvis",2),("hand",3),("cloth",4)):
        values = [float(s[col]) for s in samples]
        print(name,"lowest cm, frame, at rest",min(values),values.index(min(values)),values[180])
    cloth = min(float(s[4]) for s in samples)
    seams = [survey(row) for row in re.findall(r"EMBODY_SEAM (shot=.*)$",text,re.M)]
    shoes = [(int(i),int(n)) for i,n in re.findall(r"EMBODY_SHOE shot=(\d+) lod=\d+ boots=\d+ pairs=(\d+)",text)]
    require([s["shot"] for s in seams]==[i for i,n in shoes]==schedule,"Missing garment samples")
    hit = [r["shot"] for r in seams if r["pairs"]]
    boots = [i for i,n in shoes if n]
    print(len(schedule),"checks. Crossings tunic",len(hit),hit[:8],"boots",len(boots),boots[:8])
    print("pairs by area", {k:sum(row[k] for row in seams) for k in ZONES})
    feet = re.findall(r"EMBODY_SOLE stage=0 index=(\d+) foot=(\d) count=\S+ cm=([-\d.,]+)",text)
    require([(int(i),int(f)) for i,f,_ in feet]==[(i,k) for i in schedule for k in range(2)],"Missing heel samples")
    for k in range(2):
        contacts = [(int(i),tuple(map(float,d.split(",")))) for i,f,d in feet if int(f)==k]
        depth,frame = min((min(d),i) for i,d in contacts)
        held = [min(d[:2]) for i,d in contacts if 54<=i<=262]
        print("foot",k,"minimum cm, frame",depth,frame,"held heel range",min(held),max(held),"at rest",dict(contacts)[180])
        require(min(held)>-.5 and max(held)<.5,"Review seated heel")
    require(cloth>=-.1 and not hit and not boots,"Review cloak contact")
    require("Log file closed" in text and "EMBODY_EXPRESSION ROUTE seat" in text and
            not re.search(r": Error:|LogMaterial: Warning:|EMBODY_\w+ (?:FAIL|DEFER)|GENESIS_REVIEW YIELD",text),
            "Incomplete session or errors")
    print("EMBODY_SEATAUDIT PASS 4 supports, 2 walkouts, 312 flat poses and sampled contacts")


if __name__=="__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("log",type=Path)
    audit(p.parse_args().log.read_text(encoding="utf-8-sig"))
