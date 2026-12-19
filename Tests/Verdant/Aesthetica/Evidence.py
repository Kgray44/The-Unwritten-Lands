"""Local paired playback of the original UE PNGs. No rendering or alterations."""
import argparse
import json
from pathlib import Path
import re

from PIL import Image


def pairs(root,swale=False):
    def logs(name):
        return (root/"Evidence"/(name+".log")).read_text(errors="replace")

    def images(name,file):
        path=root/"Tests"/name/"Saved/Screenshots/WindowsEditor"/file
        with Image.open(path) as image:
            if image.format!="PNG" or image.size!=(1280,720):
                raise ValueError("Different capture size or format "+path.name)
            image.verify()
        return path.resolve().as_uri()

    def same(left,right):
        if not left or left!=right:
            raise ValueError("Mismatched route "+str(left))

    rows=[]
    if swale:
        jobs = {k:"118-WildwoodWalkRoam"+k for k in "EFG"}
        shots = {k:logs(name) for k,name in jobs.items()}
        for k,text in shots.items():
            kind = "Drift" if k=="E" else "Swale"
            if ("VERDANT_SURFACES rock=MI_Gneiss soil=MI_"+kind not in text or
                "WILDWOOD_LITTER building=1 digest=845b1ddb snapshot=f369b846551a948a" not in text or
                "WILDWOOD_FOREST digest=845b1ddb trees=1608 bodies=1541 outside=1566 groups=13 ids=6911f098e9386a2b" not in text):
                raise ValueError("Unexpected material or canopy "+k)
            flags, = re.findall(r"Command Line: (.*)",text)
            for switch,expected in (("Drift",True),("Swale",k!="E"),("WhortleFull",k=="G"),
                                    ("SpruceFlush",k=="G")):
                if ("-Wildwood"+switch in flags.split())!=expected:
                    raise ValueError("Unexpected "+switch+" state "+k)
        for name,first,versions,note in (
            ("Divide",35,"EF","Inspect the lower meadow and the slope right of the creek. "
             "The two broad bands left of the central trees remain."),
            ("Pool",29,"EF","The soft gravel edge on the right persists. The bright reflection is still visible."),
            ("Grove",19,"EF","Golden thatch persists beneath the trees. These views predate the Mulch trial."),
            ("Margin",21,"EF","Compare the pale ground in the sun and the darker grass between tree shadows."),
            ("Grove",19,"FG","Both use Swale. The fuller low shrub and the spruce changes are separate vegetation work."),
            ("Divide",35,"FG","Both use Swale. Compare the hills under the updated vegetation.")):
            poses=[]
            for k in versions:
                text = shots[k]
                match, = re.finditer("REGION_SITE name="+name+r" (digest=845b1ddb .*)",text)
                block = text[match.end():].split("REGION_SITE ",1)[0]
                eye, = re.findall(r"REGION_EYE (digest=845b1ddb detached=1 .*)",block)
                if (text.index("WILDWOOD_LITTER bound=1")>=match.start() or
                    [int(v) for v in re.findall(r'Tracing Screenshot "ScreenShot(\d+)"',block)][:2]!=[first,first+1]):
                    raise ValueError("Unregistered holds "+name)
                poses.append((match.group(1),eye))
            same(*poses)
            frames=[[*[images("BookRoute-"+jobs[k],f"ScreenShot{n:05d}.png") for k in versions],f"Hold {n}"]
                    for n in (first,first+1)]
            terrain=versions=="EF"
            rows.append(dict(label=name+(" · Ground" if terrain else " · Vegetation"),
                             frames=frames,walk=False,note=note+" Two stationary captures.",
                             tags=["Drift","Swale"] if terrain else ["Swale","Swale with Flush and WhortleFull"],
                             source=" / ".join(jobs[k] for k in versions)+
                                    ("  ·  6993e286 / 0585fa59" if terrain else "  ·  0585fa59")))
        return rows
    sources=("106-ValleyBaseA","106-ValleyFloorA")
    shots=[logs(s) for s in sources]
    if "VA_BOUND F1" not in shots[1]:
        raise ValueError("Missing terrain binding")
    for name in ("V05","V03","V01","V01-slope","V02","V02-path","V04","V05-strata"):
        frames=[]
        for tick in range(0,97,8):
            key=name+f"-{tick:03d}"
            poses=[re.findall("VALLEY_FRAME "+key+" (.*)",s) for s in shots]
            same(*poses)
            if len(poses[0])!=1 or "face=0 " not in poses[0][0] or "rain=0.0000 wet=0.0000" not in poses[0][0]:
                raise ValueError("Unexpected lighting "+key)
            links=[images(s,"Valley-"+key+".png") for s in sources]
            frames.append([*links,f"{tick/24:.2f} s  ·  tick {tick:03d}"])
        rows.append(dict(label="Windward "+name,frames=frames,walk=True,
                         tags=["Original  ·  7b30ca9c","Gneiss and Duff  ·  24f2bdd7"],
                         note="Morning Stillness. Forward and reverse at three captured frames per second. "
                              "FloorA also includes Terra’s shelf and the grove. The canopy control is unchanged.",
                         source="106-ValleyBaseA / 106-ValleyFloorA"))
    for name,first in (("Pool",29),("Divide",35),("Grove",19),("Margin",21),("Crag",23)):
        drift=first>=29
        jobs=["118-WildwoodWalkRoam"+c for c in ("DE" if drift else "AC")]
        shots=[logs(s) for s in jobs]
        poses=[re.findall("REGION_SITE name="+name+" (.*)",s) for s in shots]
        same(*poses)
        tags=["Litter","Drift"] if drift else ["Catchment","Litter"]
        for log,tag in zip(shots,tags):
            if len(poses[0])!=1 or "digest=845b1ddb" not in poses[0][0] or "soil=MI_"+tag not in log:
                raise ValueError("Unexpected Wildwood route "+name)
            if tag!="Catchment" and log.index("WILDWOOD_LITTER bound=1")>=log.index(poses[0][0]):
                raise ValueError("Missing canopy binding "+name)
        frames=[[*[images("BookRoute-"+s,f"ScreenShot{n:05d}.png") for s in jobs],f"Hold {n}"]
                for n in (first,first+1)]
        note=("The right bank loses its sharp boundary. The bright reflection remains." if name=="Pool" else
              "The repeated dots recede, but the meadow loses too much detail." if name=="Divide" else
              "Look at the surface between plants. Golden thatch persists beneath the trees." if name=="Grove" else
              "Compare exposed ground between grass clumps." if name=="Margin" else
              "The diagonal fine grain still crosses the larger fractures.")
        rows.append(dict(label="Wildwood "+name,frames=frames,walk=False,tags=tags,note=note+
                         " These are two stationary holds. Other vegetation and landscape layers vary.",
                         source=" / ".join(jobs)+("  ·  c15a3565 / 6993e286" if drift else "  ·  db5178aa")))
    return rows


PAGE="""<!doctype html>
<html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<meta http-equiv="Content-Security-Policy" content="default-src 'none'; img-src file:; style-src 'unsafe-inline'; script-src 'unsafe-inline'; base-uri 'none'">
<title>Windward and Wildwood · Matched gameplay</title>
<style>
:root{color-scheme:dark;--ink:#eeeeea;--muted:#b0bfb9;--accent:#ddc393}
*{box-sizing:border-box}body{margin:auto;max-width:1600px;padding:clamp(14px,2.5vw,38px);background:#121c1b;color:var(--ink);font:16px/1.5 system-ui,sans-serif}
header,nav,footer{display:flex;gap:16px;align-items:center;flex-wrap:wrap}header,footer{justify-content:space-between}
h1{font:normal clamp(26px,3vw,40px) Georgia,serif;margin:4px 0 8px}
small,footer{color:var(--muted);font-size:14px}strong{font-weight:600;color:var(--accent)}
select,button{font:inherit;background:#24342f;border:1px solid #54635c;padding:7px 12px;border-radius:5px;cursor:pointer}
button:hover,select:hover{background:#314a42}button[aria-pressed=true],#play{background:var(--accent);color:#19241e}
main{position:relative;margin:20px 0 10px;display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:12px}
figure{margin:0;position:relative}figcaption{padding:5px 0;color:var(--muted)}a{color:var(--ink)}
img{display:block;width:100%;aspect-ratio:16/9;object-fit:contain;background:#0a100f}
main.wipe{display:block;max-width:1280px;margin-inline:auto}
.wipe figure:last-child{position:absolute;inset:0;clip-path:inset(0 0 0 var(--cut,50%));border:none}
.wipe figcaption{visibility:hidden}.wipe:after{content:'';position:absolute;left:var(--cut,50%);width:2px;top:0;bottom:34px;background:white;pointer-events:none}
input[type=range]{accent-color:var(--accent);min-width:140px;flex:1;cursor:pointer}
#slice{width:100%;max-width:1280px;margin:auto}#slice:not([hidden]){display:flex;align-items:center;gap:10px}
output{font-variant-numeric:tabular-nums;min-width:11em;text-align:right}
nav{padding:14px 0;border-bottom:1px solid #394845}p{max-width:90ch}
@media(max-width:720px){main:not(.wipe){grid-template-columns:1fr}output{min-width:0}}
</style>
<header><div><small>THE UNWRITTEN LANDS  /  VERDANT V4</small><h1>Matched gameplay</h1></div>
<select id="route" aria-label="Camera station"></select>
<button id="toggle" aria-pressed="false">Compare with slider</button></header>
<main id="scene">
<figure><img alt="Earlier capture"><figcaption>Before · <a target="_blank" rel="noopener"></a></figcaption></figure>
<figure><img alt="Later capture"><figcaption>After · <a target="_blank" rel="noopener"></a></figcaption></figure>
</main>
<div id="slice" hidden>Before <input type="range" id="cut" aria-label="Before and after split" value="50"> After</div>
<nav><button id="play">Play walk</button><button id="prev" aria-label="Previous frame">←</button>
<input type="range" id="seek" aria-label="Capture number" min="0" value="0" step="1">
<button id="next" aria-label="Next frame">→</button><output id="tick"></output></nav>
<p id="note"></p><footer><span id="source"></span><span>Unreal Editor · original 1280 × 720 PNGs · local files required</span></footer>
<script>
const stations=STATIONS;
const el=id=>document.getElementById(id);
const route=el('route'),seek=el('seek'),play=el('play'),scene=el('scene'),toggle=el('toggle');
const links=[...document.querySelectorAll('figcaption a')], pictures=[...document.querySelectorAll('img')];
let timer=0,station,initial;
stations.forEach((s,i)=>route.add(new Option(s.label,i)));
function stop(){clearInterval(timer);timer=0;play.textContent='Play walk'}
function show(i){
  const index=Math.max(0,Math.min(station.frames.length-1,i)), pair=station.frames[index];
  initial=false; seek.value=index;
  pictures.forEach((img,k)=>{img.src=links[k].href=pair[k];links[k].textContent=station.tags[k]});
  el('tick').textContent=pair[2];
  if(index===station.frames.length-1) stop();
}
function select(){
  stop();station=stations[Number(route.value)];seek.max=station.frames.length-1;play.hidden=!station.walk;
  el('note').textContent=station.note;el('source').textContent=station.source;show(station.walk?6:0);initial=true;
}
play.onclick=()=>{
  if(timer){stop();return}
  if(+seek.value===+seek.max || initial) show(0);
  play.textContent='Pause';
  timer=setInterval(()=>{if(pictures.every(im=>im.complete)) show(+seek.value+1)},1000/3);
};
seek.oninput=()=>{stop();show(+seek.value)};
el('next').onclick=()=>{stop();show(+seek.value+1)};
el('prev').onclick=()=>{stop();show(+seek.value-1)};
toggle.onclick=()=>{
  const on=scene.classList.toggle('wipe');
  toggle.setAttribute('aria-pressed',String(on));toggle.textContent=on?'Side by side':'Compare with slider';
  el('slice').hidden=!on;
};
el('cut').oninput=e=>scene.style.setProperty('--cut',e.target.value+'%');
pictures.forEach(im=>im.onerror=()=>{stop();el('note').textContent='Capture unavailable. Check the original evidence directory.'});
route.onchange=select;select();
</script></html>"""


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root",type=Path,help="Parent of Evidence and Tests")
    parser.add_argument("--swale",action="store_true",help="Drumlins Roam E/F/G holds only")
    args=parser.parse_args()
    stations=pairs(args.root,args.swale)
    document=PAGE.replace("STATIONS",json.dumps(stations,ensure_ascii=True).replace("<","\\u003c"))
    target=Path(__file__).resolve().parent/"Generated/Review"/("Swale.html" if args.swale else "Wildwood.html")
    target.parent.mkdir(parents=True,exist_ok=True)
    if target.exists() and target.read_text(encoding="utf-8")==document:
        print("Verified",target)
    else:
        with target.open("x",encoding="utf-8",newline="\n") as handle:
            handle.write(document)
    print(target,len(stations),"routes",sum(len(x["frames"]) for x in stations),"pairs")
