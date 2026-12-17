"""Generate a local frame viewer from two completed, matching solo UE studies.

Run from the worktree. Images stay in the original WindowsEditor directory.
The viewer accepts no network input and does not change game data.
"""
import argparse
from ast import literal_eval
import json
from pathlib import Path
import re

import numpy as np

from EmbodimentIris import check
from EmbodimentTurn import read


def details(portrait, flags, skin):
    check(portrait)
    a = portrait.read_text(encoding="utf-8-sig",errors="replace")
    if "EMBODY_OUTFIT FAIL" in a or "GENESIS_REVIEW YIELD" in a:
        raise ValueError("Check editor log")
    command, = re.findall(r"LogInit: Command Line: (.+)",a)
    face = {t.lower() for t in command.split()}
    if (not {"-explorerwren","-explorerswing","-explorersmile","-explorerdetail"}<=face or
            any((key in flags)!=(key in face) for key in ("-explorersienna","-explorerchestnut","-explorerdrapehair","-explorerfullhair","-explorerlark","-explorerfinch"))):
        raise ValueError("Choose the same Wren complexion, hair finish and motion")
    if "-explorerdrapehair" in flags and "EMBODY_DRAPE gravity=0.860 jaw=1" not in a:
        raise ValueError("Unverified hair contact in close-up")
    if "-explorerfullhair" in flags and a.count("EMBODY_FIELD frame=-1 row=")!=14:
        raise ValueError("Missing live full hair field")
    actions = [literal_eval(row.strip()) for row in re.findall(r"EMBODY_DETAIL frame=.*? values=(.+)",a)]
    if len(actions)!=7 or actions[0]!=actions[-1]:
        raise ValueError("Expected seven looks with a return to the first")
    for i,look in enumerate(actions):
        expect = ["44615b" if i in (1,5) else "463e2a","845944" if i in (2,5) else skin,
                  "824223" if i in (3,5) else "332218"]
        for row,color in zip(look[:3],expect):
            expected = ((np.asarray(list(bytes.fromhex(color)))/255.+.055)/1.055)**2.4
            if not np.allclose(expected,row,rtol=0.,atol=.004):
                raise ValueError("Swatch mismatch")
        if tuple(look[3])!=((1.8,.63,1.42) if i in (4,5) else (.45,.76,1.)):
            raise ValueError("Unexpected hair response")
    shots = re.findall(r'Tracing Screenshot "ScreenShot(\d+)"',a)
    return shots[-7:]


def build(portrait, reel, control=None, rest=None):
    flags,frames,pose,tips = read(reel,True)
    if {"-hairreststudy","-hairlowstudy"}&flags:
        raise ValueError("Use the moving full-detail take for the viewer")
    skin = "996f54" if "-explorersienna" in flags else "ae886c"
    shots = details(portrait,flags,skin) if portrait else []
    prior = None
    full = "-explorerfullhair" in flags
    lark = "-explorerlark" in flags
    finch = "-explorerfinch" in flags
    if control:
        options,previous,base,offsets = read(control,True)
        change = "-explorerfinch" if finch else "-explorerlark" if lark else "-explorerfullhair"
        if (not full or options!=flags-{change} or set(previous)&set(frames)
                or not np.allclose(base,pose,rtol=0.,atol=[.02,.02,.001])):
            raise ValueError("Compare matching turns in the same weather with only one change")
        prior = dict(first=int(previous[0].stem[10:]),
                     drift=np.round(np.linalg.norm(offsets[:,2],axis=1),2).tolist())
    frozen = None
    if rest:
        if not (lark and control):
            raise ValueError("Use the Lark take and original sweep with a rest study")
        from EmbodimentLocks import reel as compare
        compare(reel,control,lark=True,finch=finch)
        compare(reel,rest,check_pixels=True,lark=True,finch=finch)
        _,still,_,_ = read(rest,True)
        frozen = dict(first=int(still[0].stem[10:]),drift=[0.]*312)
    return dict(frozen=frozen,stills=shots,first=int(frames[0].stem[10:]),skin=skin,full=full,prior=prior,lark=lark,finch=finch,
                moisture=np.round(pose[:,2]*100,1).tolist(),
                yaw=np.round(pose[:,0]-pose[0,0],1).tolist(),
                drift=np.round(np.linalg.norm(tips[:,2],axis=1),2).tolist())


PAGE = r"""<!doctype html>
<html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Wren · Portrait and motion</title>
<style>
*{box-sizing:border-box}body{margin:auto;width:min(1300px,94%);background:#121c1a;color:#f3e9d4;font:16px/1.55 Segoe UI,system-ui,sans-serif}
header,footer,.row{display:flex;justify-content:space-between;align-items:center;gap:1em;flex-wrap:wrap}
header{padding:2em 0 1.4em;border-bottom:1px solid #40514b}main{display:grid;grid-template-columns:minmax(0,1fr) minmax(16em,23em);gap:clamp(1em,3vw,3em);padding:1.7em 0}
h1,h2{font:normal 2.5em/1.13 Georgia,serif;letter-spacing:-.03em;margin:.15em 0}h2{font-size:2em;margin:.3em 0 .55em}
small,label,summary{color:#d9b989;font-weight:600;letter-spacing:.17em;font-size:.71rem;text-transform:uppercase}
aside{padding:.2em 0}figure{margin:0;aspect-ratio:1014/550;overflow:hidden;background:#23342e}img{display:block;width:100%;height:auto;transform-origin:45% 39%}
img.detail{transform:scale(1.85)}p{margin:.7em 0 1em;color:#b8c8be}button,input{font:inherit}nav{display:flex;gap:.45em;flex-wrap:wrap}
button{cursor:pointer;background:transparent;border:1px solid #5a7369;color:#e6eee8;border-radius:.24em;padding:.43em .88em}
button:hover,button[aria-pressed=true]{background:#e0c599;color:#14211d;border-color:#e0c599}
button:focus-visible,input:focus-visible,summary:focus-visible{outline:2px solid white;outline-offset:2px}a{color:#cfded4;text-underline-offset:4px}
footer{border-top:1px solid #40514b;font-size:.85em;color:#a9bfb5;padding:1.6em 0}.line{display:flex;justify-content:space-between;margin:1em 0;font-size:.85em;color:#b8c8be}
#command{display:block;resize:vertical;cursor:copy;width:100%;color:#ede4d4;background:#192b25;font:14px/1.4 Consolas,monospace;padding:.9em;border:1px solid #526a60;margin-top:.6em}
button i{display:inline-block;width:.95em;height:.95em;border:1px solid #fff6;border-radius:100%;margin-right:.6em;vertical-align:-.06em}
#options{display:grid;grid-template-columns:1fr 1fr;gap:.45em;margin:1em 0}#options button{text-align:left;padding:.55em}
dl{margin:1em 0}dl div{display:flex;justify-content:space-between;border-bottom:1px solid #43564d;padding:.6em 0}dd{margin:0;color:#eed5ac}
input[type=range]{width:100%;margin:.3em 0 1em;accent-color:#e3bd82}#curve{display:block;width:100%;height:46px}
[hidden]{display:none!important}#wide{margin-left:auto}.nums{font-variant-numeric:tabular-nums}
@media(max-width:880px){main{grid-template-columns:1fr;gap:1em}body{max-width:650px}header{padding-top:1em}h1{font-size:2em}h2{font-size:1.7em}main{padding-top:1em}header nav{width:100%}header button{padding:.45em .65em}aside{padding:0}button{min-height:2.5em}}
</style>
<header><div><small>The Unwritten Lands &nbsp; / &nbsp; Unreal Engine 5</small><h1>Wren, on the coast</h1></div>
<nav aria-label="Study"><button id="portrait">Portrait</button><button id="motion">Wind &amp; rain</button></nav></header>
<main><section><figure><img id="shot" alt="Wren in the Unreal inspection lens"></figure>
<div class="line nums"><span id="lens"></span><span id="index"></span></div>
<div id="timeline" hidden>
<svg id="curve" viewBox="0 0 311 100" preserveAspectRatio="none" role="img" aria-label="Hair moisture over the full take">
<path id="area" fill="#32574f"/><polyline id="plot" stroke="#9ac6ba" fill="none" vector-effect="non-scaling-stroke" stroke-width="1.5"/>
<line id="cursor" y1="0" y2="100" stroke="#f9c889" stroke-width="1"/></svg>
<input type="range" min="0" max="311" step="1" id="seek" aria-label="Unreal frame">
<nav><button id="prev" aria-label="Previous frame">←</button><button id="next" aria-label="Next frame">→</button><button id="play">Play</button><button id="slow">Half speed</button><button id="zoom" aria-pressed="false">Closer look</button></nav></div>
<div class="row" id="still"><button id="compare">Compare</button><button id="wide">Closer look</button></div>
</section>
<aside id="looks"><small>Daylight &nbsp; / &nbsp; 69 cm</small><h2 id="title"></h2>
<div id="options"></div><p id="note"></p>
<label for="command">Try this look in the solo preview</label>
<textarea id="command" rows="2" spellcheck="false" readonly></textarea><p>Select the line and copy it into the Unreal console. Each setting lasts for this session. Use <code>Wanderer reset</code> to return to the starting look.</p>
</aside>
<aside id="weather" hidden><small>Windward &nbsp; / &nbsp; 13 seconds</small>
<h2>A turn in the rain</h2><nav id="marks"></nav>
<dl class="nums"><div><dt>Hair moisture</dt><dd id="wet"></dd></div><div><dt>Head turn from start</dt><dd id="turn"></dd></div>
<div><dt>Nape movement</dt><dd id="shift"></dd></div></dl>
<p>Drag through the squall. Watch the ends of the hair settle against the jaw as the rain builds, then stay damp after the sky clears.</p>
<nav id="models" hidden aria-label="Hair simulation"><button id="full">Full cut</button><button id="prior">Three anchors</button><button id="frozen" hidden>Guides off</button></nav>
<p id="explain">The graph follows hair moisture. Nape movement measures the spring at the back of the neck. Individual strands can move less.</p></aside>
</main><footer><span>Original Unreal play frames &nbsp; · &nbsp; 1014 × 550 &nbsp; · &nbsp; Solo editor session</span>
__OUTFIT__</footer>
<script>
const d=__DATA__,q=id=>document.getElementById(id),yes=(id,val)=>q(id).setAttribute('aria-pressed',String(val))
const swatches=['Hazel','Sea green','Bronze','Auburn','Longer tips','All edits']
const titles=['Hazel and chestnut','Sea green irises','A deeper complexion','Warm auburn hair','Longer, looser ends','All six changes']
const colors=['463e2a','44615b','845944','824223','','']
const notes=['The starting look has muted brown eyes with a darker outer ring.','Only the irises change. Look for the grey green around the pupil.','A deeper skin tone with the original brown hair and hazel eyes.','Only the hair tint changes. Look at the hairline on the shaded side.','The ends extend 1.35 cm farther. This look also changes the response to wind and rain.','The bronze skin, green eyes and auburn hair are combined with the longer cut.']
let pick=d.skin==='996f54'?0:2,ref=2,n=0,speed=1,anim=0,lastTime=0,zoom=false,playing=false
function show(id,alt){
 q('shot').src='../Saved/Screenshots/WindowsEditor/ScreenShot'+String(id).padStart(5,'0')+'.png'
 q('shot').alt=alt
}
function view(i){
 if(i!==0)ref=i
 pick=i
 q('title').textContent=titles[i]
 q('note').textContent=notes[i]+' The expression shifts a little between captures.'
 q('command').value='Wanderer style '+[i===2||i===5?'845944':d.skin,i===1||i===5?'44615b':'463e2a',i===3||i===5?'824223':'332218',i>=4?'1.80 0.63 1.42':'0.45 0.76 1.00'].join(' ')
 q('compare').textContent=i===0?'Show '+swatches[ref].toLowerCase():'Show starting look'
 q('lens').textContent='Inspection camera · 45°'
 q('index').textContent='Frame '+d.stills[i]
 show(d.stills[i],titles[i]+' in natural daylight')
 swatches.forEach((_,j)=>yes('v'+j,i===j))
}
function add(id,text,where,fn,color){
 const b=document.createElement('button')
 b.id=id
 b.onclick=fn
 if(color){const dot=document.createElement('i');dot.style.background='#'+color;b.append(dot)}
 b.append(text);q(where).append(b)
}
swatches.forEach((s,i)=>add('v'+i,s,'options',()=>view(i),colors[i]))
q('compare').onclick=()=>view(pick?0:ref)
q('wide').onclick=()=>{zoom=!zoom;q('wide').textContent=zoom?'Full frame':'Closer look';q('shot').classList.toggle('detail',zoom)}
q('command').onclick=()=>q('command').select()
const line=d.moisture.map((v,i)=>i+','+(100-v)).join(' ')
q('plot').setAttribute('points',line)
q('area').setAttribute('d','M0,100 L'+line+' L311,100 Z')
const peak=d.moisture.indexOf(Math.max(...d.moisture))
const marks=[['Sun',24],['Rain',155],['Wettest',peak],['Clearing',311]]
let earlier=false,nearHair=false
q('zoom').onclick=()=>{
 nearHair=!nearHair
 yes('zoom',nearHair)
 q('zoom').textContent=nearHair?'Full frame':'Closer look'
 q('shot').classList.toggle('detail',nearHair)
}
q('portrait').hidden=!d.stills.length
if(!d.stills.length)n=155
let atRest=false
q('models').hidden=!d.prior
q('frozen').hidden=!d.frozen
q('frozen').onclick=()=>chooseModel(false,true)
if(d.lark){
 const cut=d.finch?'Finch':'Lark'
 document.title=cut+' · Portrait and motion'
 document.querySelector('h1').textContent=cut+', on the coast'
 q('full').textContent=cut
 q('prior').textContent=d.finch?'Lark':'Wren'
 q('models').setAttribute('aria-label','Haircut')
}
function chooseModel(value,rest=false){
 atRest=!!d.frozen&&rest
 earlier=!!d.prior&&value
 render(n)
}
q('full').onclick=()=>chooseModel(false)
q('prior').onclick=()=>chooseModel(true)
function render(i){
 n=Math.max(0,Math.min(311,i))
 q('seek').value=n
 q('cursor').setAttribute('x1',n);q('cursor').setAttribute('x2',n)
 q('wet').textContent=d.moisture[n].toFixed(1)+'%'
 const take=atRest?d.frozen:earlier?d.prior:d
 yes('prior',earlier);yes('full',!earlier&&!atRest);yes('frozen',atRest)
 if(atRest)q('explain').textContent='The head still turns and the ends still hang lower in rain. Select '+q('full').textContent+' to restore guide motion at this frame.'
 else if(d.finch)q('explain').textContent='Finch sits closer to the skull at the temples and crown. Compare the same moving locks on Lark.'
 else if(d.lark)q('explain').textContent='Lark adds finer locks at the part, behind the ears and down the nape. Switch to Wren for the previous cut in the same wind and rain.'
 else if(d.full)q('explain').textContent=earlier?'The original three anchors pull the tips. Switch to Full cut to check how the crown and underlayer flex during the same turn.':'Both layers follow 336 connected guides. Nape movement tracks one outer guide. Watch the part, the fringe and the hair below the ear.'
 q('shift').textContent=take.drift[n].toFixed(2)+' cm'
 q('turn').textContent=d.yaw[n].toFixed(1)+'°'
 q('lens').textContent=(d.full?q(atRest?'frozen':earlier?'prior':'full').textContent:'Inspection camera')+' · 92 cm'
 q('index').textContent=(n/24).toFixed(2)+' s · '+(n+1)+' / 312'
 show(take.first+n,'Turn in coastal weather, frame '+(n+1))
 marks.forEach((m,j)=>yes('m'+j,m[1]===n))
 q('prev').disabled=n===0;q('next').disabled=n===311
}
function stop(){
 cancelAnimationFrame(anim);playing=false;q('play').textContent='Play'
}
function go(i){stop();render(i)}
function tick(time){
 if(!playing)return
 if(time>=lastTime){
  if(n===311){stop();return}
  if(q('shot').complete){render(n+1);lastTime=Math.max(time,lastTime+1000/(24*speed))}
 }
 anim=requestAnimationFrame(tick)
}
marks.forEach(([s,i],j)=>add('m'+j,s,'marks',()=>go(i)))
q('prev').onclick=()=>go(n-1)
q('next').onclick=()=>go(n+1)
q('play').onclick=()=>{
 if(playing){stop();return}
 if(n===311)render(0)
 lastTime=performance.now()+1000/(24*speed);playing=true;q('play').textContent='Pause'
 anim=requestAnimationFrame(tick)
}
q('slow').onclick=()=>{speed=speed===1 ? .5 : 1;yes('slow',speed===.5)}
q('seek').oninput=()=>go(Number(q('seek').value))
document.addEventListener('visibilitychange',()=>{if(document.hidden)stop()})
function select(m){
 stop()
 for(const id of ['weather','timeline'])q(id).hidden=!m
 for(const id of ['looks','still'])q(id).hidden=m
 yes('motion',m);yes('portrait',!m);q('shot').classList.toggle('detail',m?nearHair:zoom)
 if(m)render(n);else view(pick)
}
function route(){
 const h=location.hash.slice(1)
 if(h==='rain')n=155
 if(h==='peak')n=peak
 if(h==='eyes')pick=0
 if(h==='bronze')pick=2
 select(!d.stills.length||['motion','rain','peak'].includes(h))
}
q('portrait').onclick=()=>location.hash='portrait'
q('motion').onclick=()=>location.hash='motion'
window.onhashchange=route
route()
</script></html>"""


if __name__=="__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("portrait",type=Path,nargs="?",help="Omit for a motion-only viewer")
    parser.add_argument("reel",type=Path)
    parser.add_argument("output",type=Path)
    parser.add_argument("--control",type=Path,help="Matching turn with the previous cut or solver")
    parser.add_argument("--rest",type=Path,help="Matching Lark motion control with LayerMotion zero")
    args = parser.parse_args()
    if args.output.parent.resolve()!=Path("Local").resolve() or args.output.suffix!=".html":
        raise ValueError("Use a new Local/*.html file")
    data = build(args.portrait,args.reel,args.control,args.rest)
    with args.output.open("x",encoding="utf8") as out:
        link = '<a href="Wren.html#outfit">See the traveling outfit and cloak →</a>' if Path("Local/Wren.html").is_file() else ""
        out.write(PAGE.replace("__OUTFIT__",link).replace("__DATA__",json.dumps(data,allow_nan=False)))
    print("PASS", "portrait and" if args.portrait else "motion only,", "312 samples",args.output)
