"""Build a private contact sheet from a verified field walk, keeping existing PNGs in place."""
from pathlib import Path
from AuditFieldWalk import evidence, png_size
from CheckFieldHistogram import stats
import re
import json
import sys

base = Path(__file__).resolve().parents[4]
name = sys.argv[1]
assert re.fullmatch(r"FC(?:Walk|Joint)[0-9]+",name)
log = (base/"Local"/(name+".log")).read_text(encoding="utf-8-sig",errors="replace")
root = base/"Saved/Screenshots/WindowsEditor"
prints = evidence(log,root)
survey = "FIELD_SURVEY PASS" in log
clarity = "FIELD_CLARITY PASS" in log
assert len(prints)==(7 if clarity else 8 if survey else 14)
assert clarity or survey or "FIELD_APERTURE PASS" in log
lens = re.findall(r"FIELD_LENS mm=([\d.]+) horizontal=([\d.]+) focusCm=([\d.]+) f=([\d.]+) bias=([-\d.]+) kelvin=(\d+)",log)
counts = re.findall(r"FIELD_HIST pixels=(\d+) saturated=(\d+) peak=(\d+)",log)
assert len(lens)==len(counts)==len(prints)
filenames = re.findall(r'Tracing Screenshot "(ScreenShot\d+)" taken with size:',log)
titles = ["At the clearing","Third-person finder","Seaward","First-person grip","First-person finder","Meadow focus",
          "Landscape reference","One stop brighter","Cool white balance","Telephoto","Near focus","Wide aperture","Reset",
          "Physical instrument","Morning Stillness","Golden Coast","Passing Squall","Ocean Tempest","Moonlit Waters","Quick capture"]
pairs = {2:1,5:4,7:6,8:6,9:6,10:9,11:10,12:6,15:14,16:14,17:14,18:14,19:18}
groups = {0:'Perspectives',6:'Optics',13:'Character',14:'Weather & light'}
start = 2
if survey:
    from CheckFieldReview import verify
    verify(log,root)
    profile = "FIELD_PROFILE right" in log
    titles = titles[:6]
    if profile:
        titles.insert(1,"Right side")
    canopy = len(titles)
    titles.extend(["Treetops at 24 mm","In-finder review"])
    pairs = {2+profile:1+profile,5+profile:4+profile,canopy+1:canopy}
    if "-FieldMarks" in log:
        titles.extend(["Edges and highlights","Plain preview restored"])
        pairs.update({canopy+2:canopy+1,canopy+3:canopy+2})
    shore = len(titles)+1
    titles.extend(["Meadow floor","Shore in rain","Ocean Tempest","Rain at 200 mm","Moonlit Waters"])
    pairs[shore+2] = shore+1
    groups = {0:"Perspectives",canopy:"In the clearing",shore:"At the water"}
    start = shore+1
if clarity:
    from CheckFieldClarity import inspect
    inspect(log,root)
    titles = ["Equip prompt","Front glass","Support hand","24 mm finder","24 mm treetops","29 mm finder",
              "Ground at 29 mm","Manual focus","Near focus at 99 mm","Refocus prompt","Autofocus at 99 mm",
              "Tracking nearby","Tracking far","Lens controls","Clean view","First-person grip",
              "First-person finder","First-person 24 mm"]
    if "FIELD_COAST dry beach" in log:
        titles[4]="Inland from the shore"
        titles[6]="Beach at 29 mm"
    pairs = {4:3,6:5,8:7,9:7,10:8,12:11,14:13,17:16}
    groups = {0:"Equip and hold",3:"Wide angles",7:"Focus at 99 mm",13:"Guides",15:"First person"}
    start = 10
assert len(filenames)==len(titles)==len(set(filenames))
rows = []
for i,n in enumerate(filenames):
    p = root/(n+".png")
    assert p.resolve().parent==root.resolve() and not p.is_symlink() and p.stat().st_size<=32*1024**2
    size = png_size(p)
    d = dict(name=p.name,title=titles[i],size=" × ".join(map(str,size)))
    j = next((k for k,r in enumerate(prints) if r[0]==p),None)
    if j is not None:
        mm,angle,focus,f,bias,wb=map(float,lens[j])
        px,saturated,peak=map(int,counts[j])
        assert stats(p)==(px,saturated,peak)
        d["info"] = [f"{mm:g} mm",f"f/{f:g}",f"{focus/100:.2f} m",f"{bias:+.1f} EV",f"{wb:.0f} K" if wb else "Scene WB",f"{angle:.2f}°"]
        d["note"] = f"Verified PNG  ·  {saturated*100/px:.2f}% of pixels have a channel at maximum"
    else:
        d["info"] = ["Quick capture" if i==19 else "Editor reference"]
        d["note"] = "Separate O control" if i==19 else "Visible framing and body reference"
    rows.append(d)
assert sum(r["note"].startswith("Verified") for r in rows)==len(prints)
page = """<!doctype html><html lang="en"><meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Windward · Field Camera</title>
<style>
*{box-sizing:border-box}body{margin:0 auto;width:min(96%,1350px);background:#101917;color:#ede7d3;font:15px system-ui}
header,footer,nav,.tools{display:flex;align-items:center;gap:12px;flex-wrap:wrap}
header{padding:24px 0 18px}h1{font:32px Georgia;margin:0 auto 0 0}small,.muted{color:#b1bfb4}small{letter-spacing:.12em;text-transform:uppercase}
button,a{padding:8px 12px;background:transparent;font:inherit;color:inherit;border:1px solid #54665a;border-radius:5px;cursor:pointer;text-decoration:none}
button[aria-pressed=true],button:hover,a:hover{background:#eee1bf;color:#16231a}
main{display:grid;grid-template-columns:minmax(0,1fr) 235px;gap:20px}nav{align-content:start;gap:5px;display:grid;grid-template-columns:1fr}
nav button{text-align:left;border-color:transparent;padding:5px 9px}nav small{margin-top:10px}
#stage{position:relative;overflow:hidden;background:#0c1210}#stage img{display:block;width:100%;height:auto}#left{position:absolute;inset:0}
.tools{margin:14px 0}#divider{accent-color:#ecd798;flex:1}#facts{font-variant-numeric:tabular-nums;color:#ead3a3}#details{margin:10px 0 20px}footer{margin:10px 0 20px;border-top:1px solid #384b41;padding-top:14px}
h2{margin:16px 0 12px;font:26px Georgia}button:focus-visible,a:focus-visible{outline:3px solid #ffe198}
@media(max-width:850px){main{grid-template-columns:1fr}nav{display:flex}nav small{width:100%}h1{font-size:26px}}
</style>
<header><h1>Windward &nbsp; / &nbsp; Field Camera</h1><small>Private &nbsp; · &nbsp; RUN_NAME &nbsp; · &nbsp; COUNT_HERE photographs</small></header>
<main><section>
<div id="stage"><img id="right" alt=""><img id="left" alt=""></div>
<div class="tools"><span id="comparison"></span><input type="range" id="divider" aria-label="Reveal comparison" min="0" max="100" value="50"><a id="full" target="_blank">Original PNG ↗</a></div>
<h2 id="title"></h2><div id="facts"></div><p id="details" class="muted"></p>
<button id="prev">← Previous</button> <button id="next">Next →</button></section>
<nav id="index" aria-label="Photographic studies"></nav></main>
<footer class="muted">The divider reveals the comparison frame on the left. Wind, light and water continue to change between photographs. This sheet shows real editor frames and makes no frame-rate claim.</footer>
<script>
const shots=ROWS_HERE, pairs=PAIRS_HERE, groups=GROUPS_HERE;
const $=id=>document.getElementById(id), url=i=>'../Saved/Screenshots/WindowsEditor/'+shots[i].name;
let current=0;
function reveal(){$('left').style.clipPath='inset(0 '+(100-$('divider').value)+'% 0 0)'}
function show(i){
 current=(i+shots.length)%shots.length;const r=shots[current], other=pairs[current];
 $('right').src=url(current);$('right').alt=r.title;$('full').href=url(current);
 $('title').textContent=r.title;$('facts').textContent=r.info.join('     ·     ');
 $('details').textContent=[r.name,r.size,r.note].join('   /   ');
 $('left').style.display=other===undefined?'none':'block';$('divider').hidden=other===undefined;
 $('comparison').textContent=other===undefined?'':'Left   /   '+shots[other].title;
 if(other!==undefined){$('left').src=url(other);$('left').alt=shots[other].title;$('divider').value=50;reveal()}
 document.querySelectorAll('nav button').forEach((b,k)=>b.setAttribute('aria-pressed',k===current));
}
shots.forEach((r,i)=>{
 let group=groups[i];
 if(group){let t=document.createElement('small');t.textContent=group;$('index').append(t)}
 let b=document.createElement('button');b.textContent=r.title;b.onclick=()=>show(i);$('index').append(b)
});
$('divider').oninput=reveal;$('prev').onclick=()=>show(current-1);$('next').onclick=()=>show(current+1);
document.addEventListener('keydown',e=>{if(e.target===$('divider'))return;if(e.key==='ArrowRight')show(current+1);if(e.key==='ArrowLeft')show(current-1)});
show(START_HERE);
</script></html>"""
out = base/"Local"/(name+"-Prints.html")
with out.open("x",encoding="utf-8") as stream:
    stream.write(page.replace("ROWS_HERE",json.dumps(rows)).replace("RUN_NAME",name)
                 .replace("COUNT_HERE",str(len(prints))).replace("PAIRS_HERE",json.dumps(pairs))
                 .replace("GROUPS_HERE",json.dumps(groups)).replace("START_HERE",str(start)))
print(out)
