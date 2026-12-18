"""Open verified matched Windward stills directly from the local walk folders."""
import argparse
import html
import json
import os
from pathlib import Path
import re
from urllib.parse import quote

import Compare as cmp


def link(target, output):
    target=target.resolve(strict=True)
    try:
        return quote(Path(os.path.relpath(target,output.parent)).as_posix())
    except ValueError:
        return target.as_uri()


def frames(control,candidate,tick):
    cmp.require(control.keys()<=candidate.keys(),"missing candidate frame")
    cmp.require(not cmp.pairs(control,candidate),"unmatched pose, lens, ground or weather")
    if tick is not None:
        cmp.require(set(range(tick-4,tick+4))<=control.keys(),"missing control during switch")
    sections={
        "The ford":(0,48,107,119,133,159,176) if 551 in control else (0,48,107,133,159,176),
        "The walk back":(215,252,322),
        "The sprint":(355,372,397,460,520),
        "The coast":(689,705,738,803,820,843),
        "The Five Faces":(1127,1415,1703,1991,2279)
    }
    steps=[(name,cmp.WARMUP+t) for name,times in sections.items() for t in times]
    arrival=set() if tick is None else set(range(tick-4,tick+4))
    steps+=[("Arrival",k) for k in sorted(arrival|{26,152})]
    return steps


def gallery(args):
    cmp.require(not args.page.exists(),"choose a new page path")
    cmp.matching_run(args.before,args.after,film=args.film)
    stock,stand=cmp.read(args.before,0,args.film,ground=args.ground),cmp.read(args.after,1,args.film,visual_only=args.visual_only,ground=args.ground)
    body=args.after.read_text(encoding="utf-8-sig",errors="replace")
    tick=None if args.ground else int(re.search(r"LANDSCAPE swap frame=(\d+)",body)[1])
    shots=[]
    sizes=set()
    for region,k in frames(stock,stand,tick):
        row=stand[k]
        pose="First person" if row[6]=="1" else "Third person"
        names=[args.stock/f"Stock-{k:04d}.png",args.stand/f"Stand-{k:04d}.png"]
        sizes.update(cmp.size(p) for p in names)
        title=row[8] if region=="The Five Faces" else f"Frame {k:04d}"
        if region=="Arrival" and k==tick:
            title+=" · canopy switch"
        shots.append(dict(region=region,title=title,frame=k,pose=pose,weather=row[8],fov=row[5],
                          files=[link(p,args.page) for p in names]))
    cmp.require(len(sizes)==1,"different image sizes")
    w,h=sizes.pop()
    cmp.require(bool(re.fullmatch("[a-f0-9]{8,40}",args.revision)),"revision")
    info=f"Editor standalone  ·  {args.revision}  ·  {w} × {h}  ·  fixed 24 Hz simulation"
    data=json.dumps(shots,ensure_ascii=True).replace("<",r"\u003c")
    page=TEMPLATE.replace("@DATA@",data).replace("@INFO@",html.escape(info))
    if args.ground:
        page=page.replace("Offshore formations appear only in the solo trial. The arrival section includes the frame when the new trees were submitted for display.",
                          "Both runs use the same original forest. Compare the low plants, bank, upper sand and outcrops. Neither arm adds offshore formations.")
    warning=cmp.notice(body,args.ground)
    page=page.replace("@WARNING@",f'<p role="alert"><strong>{html.escape(warning)}</strong></p>' if warning else "")
    film=""
    if args.movie:
        cmp.require(args.film and args.movie.is_file() and args.movie.stat().st_size,
                    "provide the verified paired film")
        film=f"""<section><h2>The crossing and the cove</h2>
        <small>Original on the left &middot; Trial on the right</small></section>
        <video controls preload="metadata" playsinline src="{html.escape(link(args.movie,args.page))}"></video>
        <p>Two unbroken stretches of simulated walking and running, with a cut between them.
        Silent, played at the simulation rate. No measurements of real-time performance.</p>"""
    page=page.replace("@FILM@",film)
    with args.page.open("x",encoding="utf-8") as out:
        out.write(page)


TEMPLATE="""<!doctype html>
<html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>Windward · Living Landscape</title>
<style>
:root{color-scheme:dark;font:16px system-ui;background:#101716;color:#edf1ea}
body{margin:2vh auto;max-width:1280px;padding:0 2vw}header,nav,footer,section{display:flex;align-items:center;gap:1em;flex-wrap:wrap}
header,section,footer{justify-content:space-between}h1{font:2rem Georgia;margin:.2em 0}
p,small{color:#b4c4bf;font-size:.875rem}button,select{font:inherit;padding:.48em .7em;border:1px solid #4b645b;border-radius:.3em;background:#1d2c28}
button:hover,select:hover{border-color:#99c7b3}figure{position:relative;margin:.9rem 0}img,video{display:block;width:100%}h2{font:1.5rem Georgia;margin:.3em 0}
#after{position:absolute;inset:0}input{width:100%;accent-color:#e9ca87;cursor:ew-resize}
p[role=alert]{color:#ffdb9e;border-left:3px solid;padding:.5em 1em;background:#28261b}a{color:#e9ca87}section{margin-top:.45rem}#status{color:#e9ca87}small{line-height:1.45}
</style>
<header><h1>Windward</h1><small>@INFO@</small></header>
@WARNING@
<nav><button id="prev" aria-label="Previous frame">←</button><select id="choice" aria-label="Route and frame"></select><button id="next" aria-label="Next frame">→</button><small id="status" aria-live="polite"></small></nav>
<figure><img id="before" alt="Original Windward"><img id="after" alt="Living Landscape trial"></figure>
<input type="range" min="0" max="100" value="50" id="split" aria-label="Slide between original on the left and trial on the right">
<section><a id="stock">Original PNG</a><button id="all">Show trial</button><button id="half">Split view</button><button id="none">Show original</button><a id="stand">Trial PNG</a></section>
<p>Move the slider to compare the same view. Both links open the original game captures. The route uses scripted controller inputs and turns. Offshore formations appear only in the solo trial. The arrival section includes the frame when the new trees were submitted for display.</p>
@FILM@
<script>
const shots=@DATA@, el=id=>document.getElementById(id);
const menu=el("choice"), groups=new Map();
shots.forEach((s,i)=>{
  if(!groups.has(s.region)){const g=document.createElement("optgroup");g.label=s.region;groups.set(s.region,g);menu.append(g)}
  groups.get(s.region).append(new Option(s.region+" · "+s.title,i));
});
function select(i){
  i=(i+shots.length)%shots.length;menu.value=String(i);const s=shots[i];
  el("stock").href=el("before").src=s.files[0];el("stand").href=el("after").src=s.files[1];
  el("status").textContent=s.pose+"  ·  "+s.weather+"  ·  "+Number(s.fov).toFixed(1)+"°  ·  "+s.frame;
}
function split(v){el("split").value=v;el("after").style.clipPath="inset(0 0 0 "+v+"%)"}
menu.onchange=()=>select(+menu.value);
el("prev").onclick=()=>select(+menu.value-1);el("next").onclick=()=>select(+menu.value+1);
el("split").oninput=e=>split(e.target.value);
el("all").onclick=()=>split(0);el("half").onclick=()=>split(50);el("none").onclick=()=>split(100);
select(0);split(50);
</script></html>"""

if __name__=="__main__":
    ap=argparse.ArgumentParser(description=__doc__)
    for item in ("before","after","stock","stand","page"):
        ap.add_argument(item,type=Path)
    ap.add_argument("revision")
    ap.add_argument("--ground",action="store_true",help="Expect the original forest and only the ground layer")
    ap.add_argument("--film",action="store_true")
    ap.add_argument("--visual-only",action="store_true",help="Show contact failure beside the stills")
    ap.add_argument("--movie",type=Path)
    gallery(ap.parse_args())
