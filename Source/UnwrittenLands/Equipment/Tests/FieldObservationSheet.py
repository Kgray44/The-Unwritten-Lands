"""Local gallery of verified ordinary shutter prints. No thumbnails or PNG copies."""
from pathlib import Path
import json
import re
import sys

from CheckFieldPair import verify
from CheckObservation import check

base=Path(__file__).resolve().parents[4]
folder=base/"Saved/Screenshots/WindowsEditor"
walk,pair=sys.argv[1:]
assert re.fullmatch("FCWalk[0-9]+",walk) and re.fullmatch("FCPair[0-9]+",pair)
before=walk=="FCWalk401"
images=check(base/"Local"/(walk+".log"),folder,before)
portraits=verify((base/"Local"/(pair+".log")).read_text(encoding="utf-8-sig",errors="replace"),folder)
assert len(portraits) in (4,5)
sections={}


def add(group,key,title):
    file,_,mm,cm,bias,*_=images[key]
    sections.setdefault(group,[]).append([title,file,f"{mm:.0f} mm   ·   f/4   ·   {cm*.01:.2f} m   ·   {bias:+.1f} EV",walk])


for key,title in zip("coast morning squall tempest moon".split(),
                     ["Golden Coast","Morning Stillness","Passing Squall","Ocean Tempest","Moonlit Waters"]):
    add("Five Faces",key,title)
for key,title in zip("golden morning-bank coast-bank squall-bank moon-sky".split(),
                     ["Low sun","Mouth of the stream","Along the bank","A change of wind","Moonrise"]):
    add("Shoreline",key,title)
for kind in (["ridge"] if before else ["inlet","ridge"]):
    add("Focal length",kind+"-wide",kind.title()+" at 24 mm")
    add("Focal length",kind+"-long",kind.title()+" at 99 mm")
if not before:
    add("Focus","shore-detail","Focus on the sand")
    add("Focus","recompose","Hold F and look up")
    add("Focus","refocused","Release F on the ridge")
    for key,title in zip("sunset-minus golden sunset-plus sunset-return".split(),
                         ["One stop under","Neutral","One stop over","Back to neutral"]):
        add("Exposure",key,title)
for row,title in zip(portraits[2:],["Through the peer’s lens","Through the host’s lens","After putting the camera away"]):
    mm,_,wb=row["lens"]
    temp=f"{wb} K" if wb else "Scene WB"
    if mm in (55,75):
        temp+="   ·   f/2.8   ·   −1 EV"
    sections.setdefault("Portraits",[]).append([title,row["file"].stem,
        f"{mm:.0f} mm   ·   {row['focus']*.01:.2f} m   ·   {temp}",pair])
assert all(re.fullmatch("ScreenShot[0-9]+",r[1]) for group in sections.values() for r in group)
page="""<!doctype html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>Windward · Field notes</title>
<style>
*{box-sizing:border-box}body{margin:auto;padding:2.4vh 4vw;max-width:1450px;background:#101615;color:#eeeada;font:15px/1.5 system-ui}
header,nav,section,footer{display:flex;flex-wrap:wrap;align-items:center;justify-content:space-between;gap:10px}
h1,h2{font:normal clamp(22px,3vw,38px) Georgia;margin:.1em 0}
h2{font-size:clamp(20px,2vw,27px)}
nav{justify-content:start;gap:3px}small,footer{color:#a0b1a9}small{letter-spacing:.16em;font-size:11px}
button,a{color:inherit;cursor:pointer;font:inherit}button{border:1px solid transparent;padding:6px 11px;background:transparent;border-radius:3px}
button:hover,button:focus-visible{background:#32413c}button[aria-pressed=true]{background:#e5d5a9;color:#19231f}
figure{margin:2vh 0 1vh;background:#0b0e0d}figure img{display:block;width:100%;height:58vh;object-fit:contain}
#rail{display:flex;gap:10px;overflow-x:auto;padding:12px 0}#rail button{padding:3px}#rail img{display:block;width:clamp(74px,11vw,133px);height:8vh;object-fit:contain;background:#0b0e0d}
footer{font-size:13px;border-top:1px solid #33443f;padding:12px 0}#meta{color:#e3cd99;font-variant-numeric:tabular-nums}
@media(max-width:700px){figure img{height:38vh}body{font-size:13px}#rail img{width:65px;height:46px}}
</style>
<header><div><small>THE UNWRITTEN LANDS &nbsp; / &nbsp; FIELD CAMERA</small><h1>Windward</h1></div>
<nav id="nav" aria-label="Series"></nav></header>
<figure><a id="open" target="_blank" rel="noopener"><img id="photo" alt=""></a></figure>
<section aria-live="polite"><h2 id="title"></h2><div id="meta"></div><div><button id="prev" aria-label="Previous">←</button>
<span id="number"></span><button id="next" aria-label="Next">→</button></div></section>
<div id="rail"></div>
<footer><span id="source"></span><span>Unreal PIE · Use ← → to compare. Select the photo to open the original PNG.</span></footer>
<script>
const sets=DATA, el=id=>document.getElementById(id), src=file=>'../Saved/Screenshots/WindowsEditor/'+file+'.png'
let category,index
function show(i){
 const rows=sets[category]
 index=(i+rows.length)%rows.length
 const [title,file,lens,log]=rows[index]
 el('photo').src=el('open').href=src(file)
 el('photo').alt=el('title').textContent=title
 el('meta').textContent=lens
 el('source').textContent=log+'   /   '+file+'.png'
 el('number').textContent=(index+1)+' / '+rows.length
 Array.from(el('rail').children).forEach((b,k)=>b.setAttribute('aria-pressed',k===index))
}
function select(name){
 category=name
 Array.from(el('nav').children).forEach(b=>b.setAttribute('aria-pressed',b.textContent===name))
 el('rail').replaceChildren()
 sets[name].forEach(([caption,file],i)=>{
  const b=document.createElement('button'),thumb=document.createElement('img')
  thumb.src=src(file);thumb.alt=b.title=caption;b.append(thumb);b.onclick=()=>show(i);el('rail').append(b)
 })
 show(0)
}
Object.keys(sets).forEach(name=>{
 const b=document.createElement('button');b.textContent=name;b.onclick=()=>select(name);el('nav').append(b)
})
el('prev').onclick=()=>show(index-1)
el('next').onclick=()=>show(index+1)
document.onkeydown=e=>{if(e.key==='ArrowLeft'||e.key==='ArrowRight'){e.preventDefault();show(index+(e.key==='ArrowRight'?1:-1))}}
select(Object.keys(sets)[0])
</script></html>"""
out=base/"Local"/(walk+"-"+pair+"-Windward.html")
out.write_text(page.replace("DATA",json.dumps(sections)),encoding="utf-8")
print(out.name,len(set(r[1] for group in sections.values() for r in group)),"distinct originals")
