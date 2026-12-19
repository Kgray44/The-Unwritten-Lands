"""Produce matched Core BookRoute commands or read a pair of completed CSV holds.

Default is 30 seconds with no screenshots. --film 12 samples at 12 Hz on
Core's fixed 24 Hz route. Only Core runs Unreal and stores the resulting files.
A matched off/on pair needs the same loaded world, preset, movement, weather,
exposure, frame cap, version and console settings. No timed frames from film.
"""
import argparse
import math
import re
import sys
from pathlib import Path
from Views import route, BEGIN, STORM, CLEAR, SHOWERS, SITES

sys.path.insert(0,str(Path(__file__).resolve().parents[3]/"Tools"))
from FrameAudit import capture, summary, TIMES, GAUGES

SCENES={**SITES,"V06":"MapleBase","OpenRain":"Margin"}
RAIN=SHOWERS|{"OpenRain"}


RISE,FALL=1288,1648


def commands(scene,seconds=30,film=0,wind="moderate"):
    if not (30<=seconds<=60 and film in (0,4,6,8,12,24)):
        raise ValueError("Expected 30–60 seconds and a divisor of 24 Hz")
    # Preserve the actual book selection, normal walk and perspective toggle.
    # Menu Frame is itself a screenshot request. Exclude it along with Shot.
    intro=route("Walker").split(",1120:",1)[0].split(",")
    out={int(i):cmd for i,cmd in (s.split(":",1) for s in intro)
         if cmd not in ("Shot","Genesis.BookRoute Frame")}
    end=BEGIN+seconds*24
    out.update({1120:"Genesis.BookRoute "+SCENES[scene], BEGIN:"Genesis.BookRoute ReadEye",
                end:"Genesis.BookRoute ReadEye",end+28:"Genesis.BookRoute Resume"})
    if wind=="still":
        out[820]="Genesis.BookRoute ZephyrStill"
    elif wind=="gust":
        out[RISE]=out[FALL]="Genesis.BookRoute ZephyrWind"
    else:
        assert wind=="moderate"
    if scene in RAIN:
        out.update({STORM:"Genesis.BookRoute ZephyrStorm",CLEAR:"Genesis.BookRoute ZephyrClear"})
    if scene=="Sprint":
        out.update({1770:"Input.+key LeftShift",1772:"Input.+key W",
                    1816:"Input.-key W",1818:"Input.-key LeftShift"})
    if film:
        for n in range(BEGIN+1,end,24//film):
            if n not in out:
                out[n]="Shot"
    return ",".join(f"{i}:{out[i]}" for i in sorted(out))


def verify_activity(data,seconds,off):
    row, = re.findall(r"ZEPHYR_HOLD ticks=(\d+) drawn=(\d+) triangles=(\d+)",data)
    ticks,submitted,triangles = map(int,row)
    assert ticks == seconds*24
    if off:
        assert submitted == triangles == 0
    else:
        assert 0 < submitted <= ticks and triangles == submitted*384


def observer(scene,data):
    site=SCENES[scene]
    eyes=re.findall(r"REGION_EYE digest=845b1ddb detached=\d xyz=[-.\d,]+ direction=[-.\d,]+ fov=[.\d]+",data)
    detached=site!="Watch"
    assert len(eyes)==2 and all(f"detached={int(detached)} " in eye for eye in eyes)
    sites=re.findall(r"REGION_(?:SITE|SAMPLE|ROOT|WATER|SOURCE) [^\r\n]+",data)
    assert re.findall(r"REGION_SITE name=(\w+) digest=(\w+)",data)==([(site,"845b1ddb")] if detached else [])
    family={"SpruceBase":"1","MapleBase":"2","BirchBase":"3"}.get(site)
    assert re.findall(r"REGION_ROOT family=(\d+) ",data)==([family] if family else [])
    trials=tuple(f for f in ("ZephyrPlant","ZephyrBlooms","ZephyrBrushDrip","ZephyrRegional") if "-"+f in data)
    return eyes,sites,trials


def read(scene,seconds,wind,off,log,csv):
    data=log.read_text(errors="replace")
    assert "LogExit: Exiting." in data and "VERDANT_ARRIVAL placed=1 fallback=0" in data
    assert not re.search(r"REGION_REJECT|Fatal error|Ensure condition|: Error:|ZEPHYR_SIGHT|WOODLAND_DRIFT cadence=frame",data)
    assert "-ZephyrMeasure" in data and ("-ZephyrOff" in data)==off
    assert "-ZephyrAudit" not in data
    controls = re.findall(r"ZEPHYR_CONTROL budget=(\d+) disabled=(\d) material=(\w+) blend=(-?\d+)",data)
    assert len(controls)==1 and controls[0][:3]==("0" if off else "24",str(int(off)),"M_WildPlumage")
    assert int(controls[0][3])>=0
    assert data.count("ZEPHYR_CONTROL calm=1")==int(wind=="still")
    verify_activity(data,seconds,off)
    wind_events=re.findall(r"GENESIS_WIND rising=(\d)",data)
    assert wind_events==(["1","0"] if wind=="gust" else [])
    actual=re.findall(r'CsvExecCommand : ([^"]+)" \[Frame (\d+)\]',data)
    assert ",".join(f"{i}:{c}" for c,i in actual)==commands(scene,seconds,wind=wind)
    ids=re.findall(r"WILDWOOD_FOREST digest=845b1ddb trees=\d+ bodies=\d+ outside=\d+ groups=\d+ ids=\w+",data)
    assert len(ids)==1 and "WILDWOOD_FLOOR roots=" in data
    eyes,sites,trials=observer(scene,data)
    shower=re.findall(r"GENESIS_SHOWER start=[.\d]+ target=([.\d]+)",data)
    if scene in RAIN:
        assert shower[-2:]==["1.000","0.000"]
    with csv.open(encoding="utf-8-sig") as stream:
        columns,rows,context=capture(stream)
    end=BEGIN+24*seconds
    assert len(rows)>=end+28 and all(c in rows[int(i)-1][0] for c,i in actual)
    assert not any("CsvExecCommand : Shot" in r[0] or "BookRoute Frame" in r[0] for r in rows)
    metrics={}
    spans=[("hold",BEGIN,end)]
    if scene in RAIN:
        spans.extend([("rain",STORM+72,CLEAR),("after",CLEAR+72,end)])
    if wind=="gust":
        spans.extend([("lead",BEGIN,RISE),("strong",RISE+168,FALL),("restored",FALL+168,end)])
    for label,start,stop in spans:
        result={}
        for name in columns:
            if name not in TIMES+GAUGES and not re.search("translucen|overdraw|particle",name,re.I):
                continue
            index=columns.index(name)
            values=[float(r[index]) for r in rows[start-1:stop-1] if len(r)>index and r[index]]
            if len(values)!=stop-start or not all(math.isfinite(v) for v in values):
                continue
            if name in TIMES and not max(values)>0:
                continue
            result[name]=summary(values)
        assert "FrameTime" in result
        metrics[label]=result
    return (context,ids,eyes,sites,shower,controls[0][2:],trials),metrics


def compare(scene,seconds,wind,pair):
    off,baseline=read(scene,seconds,wind,True,*pair[:2])
    on,enabled=read(scene,seconds,wind,False,*pair[2:])
    assert off==on, "Mismatched scene, observer or profiler context"
    assert pair[0].resolve()!=pair[2].resolve() and pair[1].resolve()!=pair[3].resolve()
    for segment,a in baseline.items():
        b=enabled[segment]
        shared=sorted(a.keys() & b.keys())
        for name in shared:
            print(segment,name,"n",a[name]["n"],"off / on / difference",
                  {k:tuple(round(x,4) for x in (a[name][k],b[name][k],b[name][k]-a[name][k]))
                   for k in ("median","p95","p99","maximum")})
        for name in ("GPUTime","GPUMem/LocalUsedMB","overdraw","translucen"):
            if not any(name.lower() in k.lower() for k in shared):
                print(segment,name,"unmeasured")
    print("Verify off/on activation and render settings from Core receipts. Translucency time alone cannot establish pixel overdraw.")


if __name__=="__main__":
    if not __debug__:
        raise SystemExit("Keep assertions on")
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("scene",choices=SCENES)
    parser.add_argument("--seconds",type=int,default=30,choices=range(30,61),metavar="30–60")
    parser.add_argument("--wind",choices=("still","moderate","gust"),default="moderate")
    mode=parser.add_mutually_exclusive_group()
    mode.add_argument("--film",type=int,default=0,choices=(4,6,8,12,24))
    mode.add_argument("--compare",nargs=4,type=Path,metavar=("OFF_LOG","OFF_CSV","ON_LOG","ON_CSV"))
    args=parser.parse_args()
    if args.compare:
        compare(args.scene,args.seconds,args.wind,args.compare)
    else:
        print(commands(args.scene,args.seconds,args.film,args.wind))
