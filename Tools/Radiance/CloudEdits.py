"""Check the seven WayfinderDeep solo cloud edits against accumulated displacement.

Logged parameters allow a prediction check only. Neither visible motion,
material writes after resume nor shadow response are measured here.
"""
import argparse
import cmath
import json
import math
from pathlib import Path
import re

from CloudTravel import f32, link, SCALE
from Motion import numbers

STEPS = ("drift","multiplier","rise","restore_front","base","bearing","restore_air")
FIELDS = dict(time=1,now=1,old=4,new=4,offset=2,length=1,predictedRG=2)
FRONT = dict(oldFront=2,newFront=2)


def require(condition,message):
    if not condition:
        raise ValueError(message)


def rows(text,legacy):
    require(not re.search(r"WAYFINDER FAIL|Ensure condition failed|Fatal error|: Error:",text),
            "unclean review")
    matches = list(re.finditer(r"\bRAD_CLOUD_EDIT\b([^\r\n]*)",text))
    passed,exit_ = "WAYFINDER PASS tuning and timeout","LogExit: Exiting"
    require(len(matches)==7 and text.count(passed)==text.count(exit_)==1 and
            text.find("GENESIS_CLOUD linked")<matches[0].start()<matches[-1].end()<text.index(passed)<text.index(exit_),
            "need one completed seven-edit route")
    schema = FIELDS if legacy else {**FIELDS,**FRONT}
    for match in matches:
        data = {}
        for part in match[1].split():
            key,sep,value = part.partition("=")
            require(sep and key not in data,"malformed or repeated cloud field")
            data[key] = value
        require(data.keys()==schema.keys(),"missing, mixed or unknown cloud fields")
        yield {k:numbers(data[k],n) for k,n in schema.items()}


def check_step(i,row,initial):
    x,y,d,t = row["old"]
    u,v,e,s = row["new"]
    wind = complex(x,y)
    require(0.<abs(wind) and 0<=d<=5 and min(t,s)>=0.,"invalid wind, drift or travel")
    if i==0:
        d = min(5.,f32(f32(d)+f32(.1)))
        require(d!=row["old"][2],"unchanged drift")
    elif i==3:
        d,t = initial["old"][2:]
    elif i==4:
        wind *= max(.5,min(10.,abs(wind)+.5))/abs(wind)
        require(abs(wind-complex(x,y))>1.e-6,"unchanged base")
    elif i==5:
        wind *= cmath.rect(1.,math.radians(5.))
    elif i==6:
        wind = complex(*initial["old"][:2])
    require(abs(complex(u,v)-wind)<2.e-6 and abs(e-d)<1.e-7,
            f"unexpected {STEPS[i]} controls")
    if i not in (1,2):
        require(s==t,"travel changed outside the front edit or failed to restore")
    if "newFront" in row:
        m,r = row["oldFront"]
        require(1<=m<=3 and 3<=r<=120,"invalid front")
        if i==1:
            m = min(3.,f32(f32(m)+f32(.1)))
            require(m!=f32(row["oldFront"][0]),"unchanged multiplier")
        elif i==2:
            r = min(120.,f32(f32(r)+1.))
            require(r!=f32(row["oldFront"][1]),"unchanged rise")
        elif i==3:
            m,r = initial["oldFront"]
        require(tuple(map(f32,(m,r)))==tuple(map(f32,row["newFront"])),
                f"wrong front at {STEPS[i]}")


def analyse(text,legacy=False):
    require(text.count("GENESIS_CLOUD linked")==1,"ambiguous material link")
    key,rgba = link(text)
    records = list(rows(text,legacy))
    gain = records[0]["length"][0]
    require(gain>0 and abs(gain-math.hypot(*rgba[:2]))<1.e-6,"authored wind length differs")
    expected,previous = 0j,0j
    result = []
    for i,row in enumerate(records):
        now,time = row["now"][0],row["time"][0]
        require(now>=.001 and time>=0 and row["length"][0]==gain,"bad clock or changed material")
        if i:
            last = records[i-1]
            require(row["old"][:3]==last["new"][:3] and row.get("oldFront")==last.get("newFront"),
                    "unobserved parameter change")
            require(now>=last["now"][0] and time>=last["time"][0],"clock reversal")
            if i!=4:
                require(row["time"]==last["time"] and row["now"]==last["now"],"edit batch split")
            if row["time"]==last["time"]:
                require(row["old"][3]==last["new"][3],"same-clock travel mismatch")
            else:
                require(row["old"][3]>=last["new"][3],"backwards travel")
        check_step(i,row,records[0])
        before,after = (complex(x,y)*d*t for x,y,d,t in (row["old"],row["new"]))
        # The reference uses only displacement actually traveled between edits.
        # Never seed the reference from an observed offset or predicted uniform.
        expected += before-previous
        previous = after
        actual = after+complex(*row["offset"])
        error = abs(actual-expected)
        require(math.isfinite(error) and error<=1.e-9+2.e-13*max(abs(before),abs(after),abs(expected)),
                f"phase jump at {STEPS[i]}")
        target = expected*gain/(now*SCALE)
        require(math.isfinite(abs(target)),"invalid target")
        rg = complex(*row["predictedRG"])
        require(all(math.isclose(a,b,rel_tol=1.3e-7,abs_tol=1.e-9)
                    for a,b in zip(row["predictedRG"],(target.real,target.imag))),
                f"wrong predicted material vector at {STEPS[i]}")
        result.append(dict(step=STEPS[i],time=time,now=now,raw_jump_s=abs(after-before)/SCALE,
                           phase_error_s=error/SCALE,prediction_error_s=abs(rg-target)*now/gain))
    return dict(link=key,front_fields="newFront" in records[0],
                travel_sensitive=[result[i]["step"] for i in (1,2) if result[i]["raw_jump_s"]>1.e-9],
                max_phase_error_s=max(x["phase_error_s"] for x in result),
                max_prediction_error_s=max(x["prediction_error_s"] for x in result),edits=result)


if __name__=="__main__":
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument("log",type=Path)
    cli.add_argument("--legacy",action="store_true",help="c80435ed only, no independent proof of front controls")
    args=cli.parse_args()
    try:
        print(json.dumps(analyse(args.log.read_text(encoding="utf-8-sig",errors="replace"),args.legacy),
                         indent=2,allow_nan=False))
    except (ValueError,OverflowError,OSError) as exc:
        cli.error(f"unusable cloud review ({exc})")
