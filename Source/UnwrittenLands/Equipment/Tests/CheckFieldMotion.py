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
    rows = frames(args.log.read_text(encoding="utf-8-sig",errors="replace"),root/"Saved/Screenshots/WindowsEditor")
    print("PASS 144 distinct Windward frames. Fixed step, no live pacing conclusion.")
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
<script>
const rows=DATA,labels=['Stowed','Equipping','Held','Raising','Viewing','Focus','Shutter','Lowering','Stowing'];
const get=id=>document.getElementById(id),bar=get('scrub'),button=get('toggle');
const files=rows.map(r=>{let x=new Image(); x.src='../Saved/Screenshots/WindowsEditor/'+r[0]+'.png';return x});
let timer;
function paint(i){
 bar.value=i;let r=rows[i];get('scene').src=files[i].src;
 get('info').textContent=(i+1)+' / 144   ·   '+(r[1]?'First':'Third')+'   ·   '+labels[r[2]]+'   ·   '+r[3].toFixed(1)+'°';
}
function stop(){clearInterval(timer);timer=null;button.textContent='Play'}
bar.oninput=()=>{stop();paint(+bar.value)};
button.onclick=()=>{if(timer){stop();return}button.textContent='Pause';timer=setInterval(()=>paint((+bar.value+1)%144),1000/24)};
paint(0);
</script></html>"""
        with args.log.with_suffix(".html").open("x",encoding="utf-8") as page:
            page.write(template.replace("DATA",json.dumps(rows)))
