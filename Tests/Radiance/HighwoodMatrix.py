"""Compare Highwood runs with the original Hardware GI. Never selects a winner by brightness."""
import argparse
import csv
import json
import math
import re
from pathlib import Path
from statistics import mean, median, quantiles

from PIL import Image
from ReadShelter import capture, matched, SHOTS, REGION


def profile(folder):
    file, = (folder/"Profiling/CSV").glob("*.csv")
    with file.open(encoding="utf-8-sig") as stream:
        table = list(csv.DictReader(stream))[:-2]
    start = next(i for i,r in enumerate(table) if "Input.+key W" in r["EVENTS"]) - 951
    skip = [i for i,r in enumerate(table) if "Shot" in r["EVENTS"] or "Input." in r["EVENTS"]]
    motion = [r for i,r in enumerate(table) if all(abs(i-j)>3 for j in skip)
              and (957<=i-start<1080 or 1592<=i-start<1715 or 2382<=i-start<2505)]
    if len(motion)<250:
        raise ValueError("short movement sample")

    def values(k):
        return [float(r[k]) for r in motion]
    ms = values("FrameTime")
    p = quantiles(ms,n=100)
    return [round(x,2) for x in [median(ms),p[94],p[98],1000/mean(sorted(ms,reverse=True)[:math.ceil(len(ms)/100)]),
            median(values("GPUTime")),median(values("GPUMem/LocalUsedMB")),max(values("GPUMem/LocalUsedMB")),
            median(values("RayTracingGeometry/TotalResidentSizeMB")),median(values("RHI/DrawCalls"))]]


def detail(img):
    y = img.convert("L")
    h = y.crop(REGION).histogram()
    n = sum(h)
    def q(p):
        return next(i for i in range(256) if sum(h[:i+1])>=n*p)
    t = y.crop((400,150,600,750)).histogram()
    return [q(.05),q(.5),q(.95),round(100*h[0]/n,2),round(100*h[-1]/n,2),
            round(sum(i*x for i,x in enumerate(t))/sum(t),2)]


def dispatch(log,suffix):
    state,=re.findall(r"RADIANCE_DEVICE allowed=1 requested=1 enabled=1 sun=(\d) lumen=1 lighting=(\d) fog=(\d) safe=0",log)
    sun,mode,fog=map(int,state)
    lamps=re.findall(r"RADIANCE_SUN requested=(\d) actual=(\d) samples=(-?\d+) fog=(\d)",log)
    req,active,count,inject=map(int,lamps[-1])
    if (req,active,inject)!=(sun,sun,fog):
        raise ValueError(name+" light mismatch")
    spp=count if sun else 0
    gpu=[]
    for line in log.splitlines():
        if "LogRHI: Display:" in line and " ms " in line and "┃" in line:
            k=line.split("┃")[-2].strip()
            times=re.findall(r"([\d.]+) ms",line)
            if times:
                gpu.append((k,float(times[-1])))
    def need(key,expected=True):
        values=[v for k,v in gpu if k.startswith(key)]
        if bool(values)!=bool(expected):
            raise ValueError(name+" unexpected GPU record "+key)
        return sum(values)
    need("LumenScreenProbeGatherHardwareRayTracing")
    need("LumenDirectLightingHardwareRayTracingCS")
    if not any(k.startswith(("HardwareRayTracingCS default","HardwareRayTracingRGS","HardwareRayTracing (inline)")) for k,_ in gpu):
        raise ValueError("missing hardware dispatch")
    need("ReflectionHardwareRayTracing")
    if mode:
        need("ReflectionHardwareRayTracingRGS")
    need("RayTracedShadow (spp=",sun)
    if sun:
        if [k for k,_ in gpu if k.startswith("RayTracedShadow (spp=")]!=[f"RayTracedShadow (spp={spp}) 1600x900"]:
            raise ValueError((suffix,"shadow dispatch",spp))
    costs=[need("RayTracingScene"),need("RayTracedShadow (spp=",sun),need("RayTracedShadowedDirectionalLight",fog),need("ScreenSpaceDenoiser(Shadow BatchSize=1)",sun)]
    return spp,fog,mode,costs


def verify(root,ref,suffix):
    name="Height179"+suffix
    folder=root/"Tests"/("BookRoute-"+name)/"Saved"
    run,data,frames,_=capture(root,name)
    if not matched(ref,run):
        raise ValueError(name+" motion, eye or forest mismatch")
    log=(root/"Evidence"/(name+".log")).read_text(encoding="utf-8",errors="replace")
    spp,fog,mode,costs=dispatch(log,suffix)
    pp={int(f):(float(leak),float(dist or 0)) for f,leak,dist in re.findall(
        r"WOOD_PP f=(\d+) hist=-10.00,20.00 pct=10.00,90.00 biasCurve=0 localCurve=0 gi=1 indirect=1.000 leak=([.\d]+) (?:range_cm=([.\d]+) )?ao=0.500 lumen=1 trace=1 hw=1 gdf=1 fog=1",log)}
    if not pp:
        raise ValueError(name+" missing final camera")
    metrics=[]
    for i,(f,x,linear,y,sd,dark,bright) in enumerate(data):
        near=min(pp,key=lambda a:abs(a-f))
        if abs(near-f)>13:
            raise ValueError((suffix,"incomplete camera",f,near))
        with Image.open(folder/"Screenshots/WindowsEditor"/f"ScreenShot{i:05d}.png") as image:
            metrics.append([y,round(x,3),linear,sd,dark,bright,*pp[near],*detail(image)])
    if re.fullmatch("GI[A-I]",suffix):
        i=ord(suffix[-1])-65
        expected=[0,0,0,.005,.0075,.010,.015,.020,.025][i]
        if (spp,fog,mode)!=(int(i>0),int(i>1),0) or any(row[6]!=expected for row in metrics):
            raise ValueError((suffix,"wrong effective settings",spp,fog,mode,[row[6] for row in metrics]))
    if re.fullmatch("Eye[1-4]",suffix):
        index=int(suffix[-1])
        if (spp,fog,mode)!=(0,0,0) or any(leak for f,(leak,_) in pp.items() if 940<=f<=2840):
            raise ValueError("Unexpected added light in exposure study")
        response={int(f):(float(amount),float(gamma),float(bias)) for f,amount,gamma,bias in re.findall(
            r"WOOD_ADAPT f=(\d+) .*?amount=([.\d]+) gamma=([.\d]+) method=8 backlight=\S+ bias=([.\d]+)",log)}
        actual={int(f):float(v) for f,v in re.findall(r"RAD_VIEW f=(\d+) .*?evBias=([.\d]+) ",log)}
        for f in range(942,2841,6):
            amount,gamma,bias=response[f]
            if gamma!=1 or abs(bias-.5-index*amount)>.001:
                raise ValueError(("Incorrect exposure request",f,amount,gamma,bias))
        for j in [0,2,9,12,17,18,20,25]:
            if abs(actual[SHOTS[j]]-.5)>.03:
                raise ValueError(("Failed sunlight protection",suffix,j,actual[SHOTS[j]]))
        for j in (8,24):
            if actual[SHOTS[j]]<.5+.65*index:
                raise ValueError(("No exposure lift",j,actual[SHOTS[j]]))
    out=dict(key=suffix,light=mode,samples=spp,mist=fog,stats=profile(folder),costs=costs,shots=metrics,
             exposure=[round(frames[i][0],2) for i in range(940,2841)])
    print(suffix,mode,spp,fog,metrics[8][6:8], [metrics[i][0] for i in (2,8,9,10,12,20,24,25)],out["stats"][:7],costs,flush=True)
    return out


if __name__=="__main__":
    cli=argparse.ArgumentParser()
    cli.add_argument("root",type=Path)
    cli.add_argument("suffixes",nargs="+")
    cli.add_argument("--output",type=Path)
    args=cli.parse_args()
    reference=capture(args.root,"Height179Cache")[0]
    runs=[verify(args.root,reference,k) for k in args.suffixes]
    if args.output:
        args.output.write_text(json.dumps(dict(frames=SHOTS,runs=runs)),encoding="utf-8")
