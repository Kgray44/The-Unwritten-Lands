"""Compare private 24 Hz Windward replays. Nothing is uploaded or modified."""
import argparse
import GroundAudit
import math
from pathlib import Path
import re
import struct
import subprocess

SHOT = re.compile(r"LANDSCAPE shot=(\d+) ready=(\d+) digest=([0-9a-fA-F]+) pawn=(.*?) eye=(.*?) angle=(.*?) fov=([^ ]+) first=(\d) floor=([^ ]+) face=(.*?) rain=([^ ]+) wind=([\d.]+) "
                  r"valid=(\d) dt=([\d.]+) seconds=([\d.]+) wx=([-\d.]+) wy=([-\d.]+) wet=([\d.]+) "
                  r"elevation=([-\d.]+) yaw=([-\d.]+) light=([\d.]+)")
FACES = ("Morning Stillness","Golden Coast","Passing Squall","Ocean Tempest","Moonlit Waters")
MOVES = ((444, 552), (964, 1108))
WARMUP = 432
STILLS = (26,152)+tuple(WARMUP+k for k in (0,48,107,133,159,176,215,252,322,355,372,397,460,520,689,705,738,803,820,843,1127,1415,1703,1991,2279))


def require(value, message):
    if not value:
        raise ValueError(message)


FORD = tuple(WARMUP+159+277+288*i for i in range(6))


# Verify the actual engine controls. Zero screen percentage denotes the
# engine's selected default, not proof of an internal rendering resolution.
CVARS=("r.ScreenPercentage","r.DynamicRes.OperationMode","r.AntiAliasingMethod",
       "r.VSync","t.MaxFPS","r.LocalFogVolume","r.LocalFogVolume.GlobalStartDistance")


def render_settings(body):
    gpu=re.findall(r"LogRHI:\s+Name: ([^\r\n]+)",body)
    require(len(gpu)==1 and "Creating D3D12 RHI with Max Feature Level SM6" in body,
            "missing or unexpected renderer")
    settings={}
    for key in CVARS:
        values=re.findall(r'\]'+re.escape(key)+r' = "([^"]+)"',body)
        require(len(values)==1,f"missing or repeated {key}")
        settings[key]=values[0]
    return gpu[0].strip(),settings


def matching_run(before,after,*,film=False,valley=False,timing=False,scarp=False):
    controls=[]
    profiles=[]
    for path,enabled in ((before,scarp),(after,True)):
        body=path.read_text(encoding="utf-8-sig",errors="replace")
        command=re.findall(r"LogInit: Command Line: (.*)",body)
        require(len(command)==1,"need one engine session")
        args=re.findall(r'(?:[^\s"]|"[^"]*")+',command[0])
        require({"-game","-Deterministic","-Benchmark","-fps=24","-LandscapeWalk","-WaymarkTest",
                 "-FaceControls","-GroveTest","-RenderOffscreen","-unattended"}<=set(args),
                "wrong private route")
        for flag,state in (("-LivingLandscape",enabled),("-LandscapeTiming",timing),
                           ("-LandscapeFilm",film),("-LandscapeValley",valley),
                           ("-LandscapeOmitScarp",scarp and path==before)):
            require(args.count(flag)==int(state),"incorrect "+flag)
        profile=[s for s in args if s.startswith("-UserDir=")]
        require(len(profile)==1,"missing private directory")
        profiles.extend(profile)
        options=[s for s in args if s not in ("-LivingLandscape","-LandscapeOmitScarp") and
                 not s.startswith(("-UserDir=","-abslog=","-LandscapeSwap="))]
        controls.append((options,render_settings(body)))
    require(controls[0]==controls[1] and profiles[0]!=profiles[1],"different settings or shared session")
    print("Renderer",*controls[0][1])


def contact(body,ground=False):
    rows=re.findall(r"LANDSCAPE trunk_hits=([^\r\n]*)",body)
    require(len(rows)==1,"missing or duplicate contact audit")
    match=re.fullmatch(r"(\d{1,2})/16 visual_bodies=0 stock_visible="+str(int(ground))+r"\s*",rows[0])
    require(match and int(match[1])<=16, "invalid contact, duplicate bodies or visible stock")
    return int(match[1])


def notice(body,ground=False):
    hits=contact(body,ground)
    return (f"FAIL  {hits}/16 trunk probes reached the expected tree. "
            "Visual review only. Gameplay clearance remains unverified.") if hits<16 else ""


def read(log, active, film, valley=False, *, visual_only=False, ground=False):
    body = Path(log).read_text(encoding="utf-8-sig", errors="replace")
    require("GENESIS_REVIEW YIELD" not in body, "player interrupted window")
    route="valley" if valley else "walk"
    if valley:
        require(not film and "LANDSCAPE valley hold=1728" in body and "LANDSCAPE ford missed" not in body,
                "missing upstream hold")
    require(f"LANDSCAPE {route} END active={active} ready={active}" in body, "walk did not finish")
    require("LANDSCAPE skipped" not in body and "LANDSCAPE walk appearance late" not in body, "missing frame or late load")
    for problem in ("Fatal error:", "Ensure condition failed", "failed to compile material", "LANDSCAPE stock fallback", "LANDSCAPE missing"):
        require(problem.casefold() not in body.casefold(), problem)
    found = SHOT.findall(body)
    frames = {int(row[0]): row[1:] for row in found}
    wanted = ({k for k in STILLS if k<WARMUP+159}|set(FORD)) if valley else set(STILLS)
    # The candidate captures the live canopy switch. Replay the surrounding
    # eight frames on the control with -LandscapeSwap=<observed frame>.
    extra = {k for k in frames if k<WARMUP} - wanted
    swap = re.search(r"LANDSCAPE swap frame=(\d+)",body)
    if ground:
        require(not swap and not extra,"unexpected canopy transition")
        if active:
            GroundAudit.planting(body)
        else:
            require("LANDSCAPE batch=" not in body and "LANDSCAPE layer " not in body,"unexpected planting")
    if active and swap:
        tick=int(swap[1])
        require(4<=tick<WARMUP-3 and set(range(tick-4,tick+4))<=frames.keys(), "incomplete canopy change")
        require(all(tick-305<=k<=tick+3 for k in extra), "unexpected transition")
    elif extra:
        require(not active and len(extra)<=8, "unexpected control transition")
    wanted.update(extra)
    if film:
        for start,end in MOVES:
            wanted.update(range(start,end))
    require(len(found)==len(frames) and set(frames)==wanted, f"{log} frames {len(frames)} expected {len(wanted)}, missing {sorted(wanted-set(frames))[:8]}")
    require(all(int(row[0])==active for k,row in frames.items() if k>=WARMUP), "readiness")
    require(len({row[1] for row in frames.values()})==1, "world changed")
    weather=FORD if valley else STILLS[-5:]
    expected=FACES+(FACES[1],) if valley else FACES
    require(tuple(frames[k][8] for k in weather)==expected, "unexpected climate order or restoration")
    require(all(r[11]=="1" for r in frames.values()), "invalid environment")
    require(all(abs(float(r[12])-1./24.)<.000001 for r in frames.values()), "incorrect time step")
    first=min(frames)
    # UE's single precision world clock accumulates sub-millisecond rounding
    # over this run. Reject a tick-sized gap as well as a wrong fixed rate.
    require(all(abs(float(r[13])-float(frames[first][13])-(k-first)/24.)<.009
                for k,r in frames.items()), "world clock discontinuity")
    require(len({frames[k][2] for k in weather})==1, "unsettled climate position")
    require({row[6] for row in frames.values()}=={"0","1"}, "perspective")
    if valley:
        start=vector(frames[WARMUP][2])
        finish=vector(frames[weather[0]][2])
        require(1200.<math.dist(start[:2],finish[:2])<2300., "unexpected ford approach")
        require(math.dist(vector(frames[WARMUP+133][2]),finish)<1., "moved after reaching ford")
    else:
        require(len({row[2] for k,row in frames.items() if k>=WARMUP})>=8, "lack of walking")
    if not valley:
        k,j=WARMUP+215,WARMUP+252
        require(frames[k][6]==frames[j][6]=="1" and frames[k][2]!=frames[j][2], "no first-person walk")
    if active:
        require(ground or swap is not None, "missing canopy switch")
        warning=notice(body,ground)
        if warning:
            require(visual_only,warning)
            print(warning)
        require("LENS_END_V1 epoch=1 " in body, "missing landscape receipt")
        require(ground or "LANDSCAPE reef=Arch" in body, "no arch selected")
        require("LANDSCAPE reach drop_m=" in body, "no queried channel site")
    return frames


def vector(value):
    coords = [float(k) for k in re.findall(r"=(-?[\d.]+)",value)]
    require(len(coords)==3 and all(math.isfinite(x) for x in coords), f"bad vector {value}")
    return coords


def pairs(a, b):
    mismatches = []
    for k,p in a.items():
        q = b[k]
        if p[1]!=q[1] or p[5:]!=q[5:] or any(math.dist(vector(p[i]), vector(q[i]))>.02 for i in (2,3,4)):
            mismatches.append(k)
    return mismatches


def size(path):
    with path.open("rb") as src:
        header = src.read(24)
    require(header[:8]==b"\x89PNG\r\n\x1a\n", str(path))
    return struct.unpack(">II",header[16:24])


def compare(args):
    matching_run(args.before,args.after,film=args.film,valley=args.valley)
    stock, stand = read(args.before,0,args.film,args.valley,ground=args.ground), read(args.after,1,args.film,args.valley,visual_only=args.visual_only,ground=args.ground)
    require(stock.keys()<=stand.keys(),"missing paired transition")
    body=args.after.read_text(encoding="utf-8-sig",errors="replace")
    if not args.ground:
        swap=int(re.search(r"LANDSCAPE swap frame=(\d+)",body)[1])
        require(set(range(swap-4,swap+4))<=stock.keys(),"missing control during switch")
    sizes = set()
    for k in stock:
        for folder,label in ((args.stock,"Stock"),(args.stand,"Stand")):
            sizes.add(size(folder/f"{label}-{k:04d}.png"))
    require(len(sizes)==1, f"output sizes {sizes}")
    unmatched = pairs(stock,stand)
    print("samples",len(stock),"matched",len(stock)-len(unmatched),"resolution",sizes,"unmatched",unmatched[:10])
    print("faces",[stand[k][8] for k in (FORD if args.valley else STILLS[-5:])])
    require(not unmatched,"check raw pose / lens / weather / digest before comparing")
    if args.movie:
        require(args.film and args.ffmpeg and not args.movie.exists(), "need two films, ffmpeg and unused path")
        # Two unretouched same-scale panels. No retiming, frame interpolation
        # or camera edits. The cut separates creek and coastal approaches.
        ff = [str(args.ffmpeg), "-hide_banner", "-loglevel", "error", "-n", "-filter_complex_threads", "1"]
        for start,end in MOVES:
            for folder,label in ((args.stock,"Stock"),(args.stand,"Stand")):
                ff.extend(["-threads","1","-framerate","24","-start_number",str(start),"-t",str((end-start)/24),
                           "-i",str(folder/(label+"-%04d.png"))])
        subprocess.run(ff+["-filter_complex","[0:v][1:v]hstack=inputs=2[a];[2:v][3:v]hstack=inputs=2[b];[a][b]concat=n=2:v=1:a=0[v]",
                           "-map","[v]","-metadata","comment="+(notice(body,args.ground) or "Windward editor comparison"),
                           "-c:v","libx264","-threads","1","-crf","17","-pix_fmt","yuv420p","-movflags","+faststart",str(args.movie)],
                       creationflags=getattr(subprocess,"BELOW_NORMAL_PRIORITY_CLASS",0),check=True)


if __name__=="__main__":
    ap = argparse.ArgumentParser(description=__doc__)
    for item in ("before","after","stock","stand"):
        ap.add_argument(item,type=Path)
    ap.add_argument("--ground",action="store_true",help="Expect the original forest and only the ground layer")
    ap.add_argument("--film",action="store_true")
    ap.add_argument("--visual-only",action="store_true",help="Report failed contact while comparing images")
    ap.add_argument("--valley",action="store_true")
    ap.add_argument("--movie",type=Path)
    ap.add_argument("--ffmpeg",type=Path)
    compare(ap.parse_args())
