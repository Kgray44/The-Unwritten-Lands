"""Validate the actual 24 Hz frame sequence. Optional local playback uses only existing PNGs."""
import argparse
import json
import math
from pathlib import Path
import re
from AuditFieldWalk import png_size, digest


def player_views(log, files):
    # The owning viewport must issue the exact numbered request before the
    # engine reports it. Distinct images alone include editor viewports.
    views = list(re.finditer(r"FIELD_VIEWPORT i=(\d+) leaf=(ScreenShot\d+) phase=(\d) visible=(\d) wristCm=(-?[\d.]+) "
                             r"supportCm=(-?[\d.]+) buttonCm=(-?[\d.]+) at=(-?[\d.]+),(-?[\d.]+),(-?[\d.]+) "
                             r"first=([01]) fov=([\d.]+)",log))
    edges = list(re.finditer(r"FIELD_FRAME i=\d+ ",log))
    traces = list(re.finditer(r'Tracing Screenshot "ScreenShot\d+" taken with size:',log))
    assert len(views)==len(edges)==len(traces)==len(files)==log.count("FIELD_VIEWPORT")==144, "Missing player viewport receipts"
    assert len({item[0] for item in files})==144
    samples = {(first,phase):[] for first in (0,1) for phase in (1,2,3,4,7,8)}
    rendered,travel = [],[]
    previous = None
    for i,view in enumerate(views):
        end = edges[i+1].start() if i<143 else log.index("FIELD_MOTION PASS")
        assert edges[i].start()<view.start()<traces[i].start()<end
        index,name,phase,visible,distance,support,button,x,y,z,first,fov = view.groups()
        assert 5.<=float(fov)<=120.
        rendered.append([name,int(first),int(phase),float(fov)])
        assert int(index)==i and name==files[i][0]
        phase = int(phase)
        assert int(visible)==int(phase!=0)
        if phase:
            assert 0.<=float(distance)<=.10, (i,name,phase,distance)
            assert phase in (1,2,3,4,7,8)
            point = tuple(map(float,(x,y,z)))
            assert all(math.isfinite(v) for v in point)
            if previous is not None:
                travel.append((math.dist(point,previous),name))
            previous = point
            assert 0.<=float(support)<200. and 0.<=float(button)<200.
            # The second hand intentionally releases during equip/stow.
            # Check settled contact, allowing one tick for the pose to catch up.
            if phase in (2,3,4,7) and i and rendered[i-1][2] in (2,3,4,7):
                assert float(support)<=.1 and float(button)<=1.5, (name,support,button)
            if phase in (1,2,8):
                assert int(first)==i//72
            samples[i//72,phase].append(float(distance))
        else:
            previous = None
            assert float(distance)==float(support)==float(button)==-1.
    assert min(map(len,samples.values()))>=4
    for start in (0,72):
        cycle = rendered[start:start+72]
        poses = [item[2] for item in cycle]
        assert [v for i,v in enumerate(poses) if not i or poses[i-1]!=v]==[0,1,2,3,4,7,2,8,0]
        # The arm reaches the eye before the field of view finishes blending.
        finder = [item[3] for item in cycle if item[2]==4]
        assert all(b<=a+.01 for a,b in zip(finder,finder[1:]))
        assert all(abs(fov-39.598)<.1 for fov in finder[-3:])
    return rendered,max(map(max,samples.values())),max(travel)


# Track both hands in mesh space and relative to the forearm. Finger
# rotations are relative to the preceding segment, including terminal pads.
PARENT = {"lowerarm_r":None,"hand_r":"lowerarm_r","lowerarm_l":None,"hand_l":"lowerarm_l"}
for digit,side in (("index","r"),("thumb","r"),("index","l")):
    parent = "hand_"+side
    for part in (1,2,3):
        child = f"{digit}_0{part}_{side}"
        PARENT[child] = parent
        parent = child


def relative(p,q):
    # conjugate(parent) * child, Unreal xyzw
    x,y,z,w = p
    a,b,c,d = q
    return (w*a-x*d-y*c+z*b,w*b-y*d-z*a+x*c,w*c-z*d-x*b+y*a,w*d+x*a+y*b+z*c)


def pose(line):
    raw = {}
    for pair in line.split():
        name,values = pair.split("=")
        name = name.lower()
        assert name in PARENT and name not in raw,name
        q = tuple(map(float,values.split(",")))
        n = math.hypot(*q)
        assert len(q)==4 and abs(n-1.)<.001,(name,q)
        raw[name] = tuple(v/n for v in q)
    assert raw.keys()==PARENT.keys(),"Incomplete grip pose"
    angles = {name:relative(raw[parent],raw[name]) for name,parent in PARENT.items() if parent}
    for side in ("r","l"):
        angles["palm_"+side] = raw["hand_"+side]
    return angles


def joint_motion(log,rendered):
    joints = list(re.finditer(r"FIELD_JOINTS i=(\d+) leaf=(ScreenShot\d+) ([^\r\n]+)",log))
    views = list(re.finditer(r"FIELD_VIEWPORT i=\d+ ",log))
    shots = list(re.finditer(r'Tracing Screenshot "ScreenShot\d+" taken with size:',log))
    assert len(joints)==len(views)==len(shots)==len(rendered)==log.count("FIELD_JOINTS")==144,"Missing grip samples"
    peaks = {}
    previous = None
    for i,joint in enumerate(joints):
        index,leaf,line = joint.groups()
        assert views[i].start()<joint.start()<shots[i].start()
        assert int(index)==i and leaf==rendered[i][0],(i,leaf)
        current = pose(line)
        if previous:
            for name,q in current.items():
                # Equivalent quaternion signs and wrapped Euler angles are not motion.
                dot = abs(sum(a*b for a,b in zip(q,previous[name])))
                degrees = 2*math.degrees(math.acos(min(1.,dot)))
                key = (i//72,rendered[i][2])
                if key not in peaks or degrees>peaks[key][0]:
                    peaks[key] = (degrees,i,name)
        previous = current
    return sorted(peaks.values(),reverse=True)


def check_turns(peaks,rendered):
    # Gross discontinuity screen for this stationary 24 Hz route only.
    for degrees,i,name in peaks:
        if degrees>90.:
            raise AssertionError(f"{name} turned {degrees:.1f} degrees from {rendered[i-1][0]} to {rendered[i][0]}")


def frames(log,folder):
    assert log.count("FIELD_MOTION PASS frames=144 hz=24")==1 and "Log file closed" in log
    assert not re.search(r"FIELD_MOTION (FAIL|DEFER)|Fatal error|Ensure condition failed|LogPython: Error:|FIELD_PRINT ",log)
    steps = re.findall(r"FIELD_FRAME i=(\d+) t=([\d.]+) first=(\d) state=(\d) fov=([\d.]+)",log)
    files = re.findall(r'Tracing Screenshot "(ScreenShot\d+)" taken with size: (\d+) x (\d+)',log)
    assert len(steps)==len(files)==144
    rendered,worst,peak = player_views(log,files)
    print('Largest two-frame step in actor space (cm), inspect ending frame',peak)
    print("Player viewport confirmed, maximum wrist displacement in cm",worst)
    rows = []
    hashes = set()
    for i,(frame,file) in enumerate(zip(steps,files)):
        index,t,first,state,fov = frame
        assert int(index)==i and abs(float(t)-float(steps[0][1])-i/24.)<.002
        name,w,h = file
        assert (w,h)==files[0][1:] and int(w)*int(h)<=1920*1080
        p = folder/(name+".png")
        assert not p.is_symlink() and p.resolve().parent==folder.resolve() and p.stat().st_size<=12*1024**2
        assert png_size(p)==(int(w),int(h))
        hashes.add(digest(p))
        rows.append([name,int(first),int(state),float(fov)])
    assert len(hashes)==len(rows)
    for start in (0,72):
        poses = [x[2] for x in rows[start:start+66]]
        changes = [v for i,v in enumerate(poses) if i==0 or poses[i-1]!=v]
        assert changes==[0,1,2,3,4,7,2,8,0],changes
        print("first" if start else "third",rows[start][0],changes)
    return rendered


if __name__=="__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("log",type=Path)
    p.add_argument("--playback",action="store_true",help="Create a new local HTML file beside the log")
    args = p.parse_args()
    base = args.log.resolve().parent
    root = Path(__file__).resolve().parents[4]
    assert base==root/"Local"
    log = args.log.read_text(encoding="utf-8-sig",errors="replace")
    rows = frames(log,root/"Saved/Screenshots/WindowsEditor")
    turns = joint_motion(log,rows)
    for degrees,i,name in turns:
        print(f"{'First' if i>=72 else 'Third'} start, phase {rows[i][2]}, {name} {degrees:.1f} degrees",rows[i-1][0],rows[i][0])
    if args.playback:
        template = """<!doctype html><html lang="en"><meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Windward · Field Camera</title>
<style>
body{background:#121a19;color:#f0e3c5;font:16px system-ui;margin:3vh auto;width:min(94%,1100px)}
header,footer{display:flex;align-items:center;gap:1em;flex-wrap:wrap}h1{font:32px Georgia;margin:0 auto 0 0}
img{display:block;width:100%;margin:1.2em auto;background:#101413}button,input{accent-color:#dcc491}
button{background:#f0e3c5;border:0;border-radius:4px;color:#121a19;padding:.6em 1em;font:inherit}
input{flex:1}output{font-variant-numeric:tabular-nums}p{color:#b6c4bb}
</style><header><h1>Windward</h1>Field Camera &nbsp; / &nbsp; Motion study</header>
<img id="scene" alt="Field camera equipment sequence in Windward">
<footer><button id="toggle">Play</button><input type="range" aria-label="Frame" id="scrub" min="0" max="143" value="0">
<output id="info"></output></footer><p>Six seconds of fixed-step gameplay at 24 frames per second. The first pass starts in third person. The second starts in first person. Labels show the body perspective, phase and field of view at render time.</p>
<label>Largest turns by phase &nbsp; <select id="turns"><option value="">Choose a frame pair</option></select></label>
<p id="finding"></p>
<script>
const rows=DATA,turns=PEAKS,labels=['Stowed','Equipping','Held','Raising','Viewing','Focus','Shutter','Lowering','Stowing'];
const get=id=>document.getElementById(id),bar=get('scrub'),button=get('toggle');
const files=rows.map(r=>{let x=new Image(); x.src='../Saved/Screenshots/WindowsEditor/'+r[0]+'.png';return x});
let timer;
function paint(i){
 bar.value=i;let r=rows[i];get('scene').src=files[i].src;
 get('info').textContent=(i+1)+' / 144   ·   '+(r[1]?'First':'Third')+'   ·   '+labels[r[2]]+'   ·   '+r[3].toFixed(1)+'°';
}
function stop(){clearInterval(timer);timer=null;button.textContent='Play'}
for(const [degrees,i,name] of turns){
 const label=(i>=72?'First':'Third')+' start · '+labels[rows[i][2]]+' · '+name+' · '+degrees.toFixed(1)+'° · '+i+' → '+(i+1);
 get('turns').add(new Option(label,i));
}
get('finding').textContent=turns[0][0]>90?'Inspect the abrupt turn above 90°.':'Inspect the largest turns for unnatural poses.';
get('turns').onchange=e=>{if(e.target.value){stop();paint(+e.target.value-1);bar.focus()}};
bar.oninput=()=>{stop();paint(+bar.value)};
button.onclick=()=>{if(timer){stop();return}button.textContent='Pause';timer=setInterval(()=>paint((+bar.value+1)%144),1000/24)};
paint(0);
</script></html>"""
        with args.log.with_suffix(".html").open("x",encoding="utf-8") as page:
            page.write(template.replace("DATA",json.dumps(rows)).replace("PEAKS",json.dumps(turns)))
    check_turns(turns,rows)
    print("PASS 144 distinct Windward frames. Fixed step, no live pacing or anatomical conclusion.")
