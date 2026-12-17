"""Open original Unreal daylight pairs and local gameplay footage without a server.

From the worktree, pass the completed Rinse log and a fresh .html filename
under Local. Optional movies are already encoded, verified local captures.
"""
import argparse
import json
from pathlib import Path
import re

from EmbodimentMantle import require


def read(log):
    raw = log.read_text(encoding="utf-8-sig")
    require("Log file closed" in raw and raw.count("EMBODY_RINSE PASS 5 matched daylight views")==1
            and not re.search(r": Error:|LogMaterial: Warning:|EMBODY_\w+ (?:FAIL|DEFER)|GENESIS_REVIEW YIELD",raw),
            "Incomplete daylight review")
    events = re.findall(r'EMBODY_LIGHT (.*)$|Tracing Screenshot "ScreenShot(\d+)" taken with size: (\d+) x (\d+)',raw,re.M)
    require(len(events)==20,"Need five views before and after the storm")
    frames = []
    for index in range(10):
        msg = events[index*2][0]
        _,number,w,h = events[index*2+1]
        match = re.fullmatch(r"shot=(\d+) view=(\w+) clock=[\d.]+ camera_cm=([-\d.,]+) "
                             r"hair,tunic,hem,boots,hair_red,tunic_red=([\d.,]+)",msg)
        require(number and match and int(match[1])==index and int(w)>0 and int(h)>0,"Unmatched daylight shot")
        label = match[2]
        camera = tuple(map(float,match[3].split(",")))
        moisture = tuple(map(float,match[4].split(",")))
        require(len(moisture)==6 and all(0<=x<=1 for x in moisture) and
                label==("portrait","mantle","nape","back","boots")[index%5],"Invalid view or measurement")
        file = Path("Saved/Screenshots/WindowsEditor")/("ScreenShot"+number+".png")
        require(file.is_file() and file.stat().st_size>4000,"Missing original shot")
        if index:
            require(int(number)==int(frames[-1]["id"])+1 and (w,h)==frames[-1]["size"],"Discontinuous film")
        if index>=5:
            require(camera==frames[index-5]["camera"] and min(moisture[:4])>.19,"Unmatched wet view")
        else:
            require(max(moisture[:4])<.06,"Unexpected starting exposure")
        frames.append(dict(id=number,src="../"+file.as_posix(),camera=camera,size=(w,h),
                           amount=[round(v*100) for v in moisture[:4]]))
    return frames


PAGE = """<!doctype html>
<html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>After the squall · The Unwritten Lands</title>
<style>
*{box-sizing:border-box}body{margin:0;background:#101b1a;color:#f3ecdc;font:15px/1.5 system-ui,sans-serif}
main{width:min(94%,1080px);margin:3vh auto 4vh}header,nav,footer,.bar{display:flex;align-items:center;gap:8px;flex-wrap:wrap}
header,footer,.bar{justify-content:space-between}small{font:600 11px/1.6 system-ui;letter-spacing:.22em;text-transform:uppercase;color:#d4be91}
h1{font:normal clamp(28px,4vw,45px)/1.06 Georgia,serif;margin:8px 0 12px}
button,a{color:inherit;font:inherit;cursor:pointer}button{background:#172927;border:1px solid #49635d;border-radius:5px;padding:7px 13px}
button[aria-pressed=true]{background:#d5bc85;color:#182320;border-color:#e1c792}button:hover{border-color:#efdaaa}
figure{margin:12px 0;position:relative;background:#071110;overflow:hidden;border-radius:7px;aspect-ratio:1014/550}
img,video{display:block;width:100%;height:100%;object-fit:contain}video{background:black}
[hidden]{display:none!important}input{width:100%;accent-color:#efd795;cursor:ew-resize}
#wrapper{position:absolute;inset:0;clip-path:inset(0 0 0 50%)}
#line{position:absolute;inset:0 auto 0 50%;background:#ffe5a6;width:2px;pointer-events:none}
figcaption{position:absolute;inset:10px 12px auto;display:flex;justify-content:space-between;pointer-events:none}
figcaption span{font-size:12px;background:#101b1ae6;padding:3px 9px;border-radius:4px}
.bar{margin-top:12px}#levels{display:flex;flex-wrap:wrap;gap:12px 27px;margin:12px 0}
b{font-weight:500;color:#e6ce98;font-variant-numeric:tabular-nums;margin-left:7px}
footer{font-size:13px;border-top:1px solid #384f4c;padding-top:12px;color:#bbccc4}a{color:#ead4a3}
@media(max-width:620px){button{padding:6px 9px;font-size:13px}main{margin-top:16px}#levels{gap:4px 10px;font-size:13px}}
</style>
<main>
<header><div><small>The Unwritten Lands &nbsp; / &nbsp; Windward</small><h1>After the squall</h1></div>
<nav id="media" aria-label="Captures"></nav></header>
<figure>
<img id="dry" alt="Dry outfit in Golden Coast daylight">
<div id="wrapper"><img id="wet" alt="Damp outfit after rain in Golden Coast daylight"></div>
<div id="line"></div><figcaption id="key"><span>Dry</span><span>After rain</span></figcaption>
<video id="film" hidden controls playsinline preload="metadata"></video>
</figure>
<section id="compare">
<input type="range" min="0" value="50" max="100" id="slider" aria-label="Reveal dry image">
<div class="bar"><nav id="poses" aria-label="Angles"></nav><nav id="states" aria-label="Compare">
<button data-p="100">Dry</button><button data-p="50">Split</button><button data-p="0">After rain</button></nav></div>
<div id="levels"></div>
<footer><span>Moisture after rain · All four started dry. The camera is matched. Wind and idle motion continue.</span>
<nav><a id="left">Dry frame</a> · <a id="right">Wet frame</a></nav></footer></section>
<section id="motion" hidden><footer><span id="details"></span><nav><button id="slow">Half speed</button><a id="mp4">Open video</a></nav></footer></section>
</main>
<script>
const frames=FRAMES_HERE, movies=MOVIES_HERE;
const heading=document.querySelector('header small'),island=heading.textContent;
const q=id=>document.getElementById(id);
function menu(id,names,fn){
 names.forEach((name,i)=>{const b=document.createElement('button');b.textContent=name;
 b.onclick=()=>{for(const other of q(id).children)other.setAttribute('aria-pressed',String(b===other));fn(i)};
 q(id).append(b)})
}
function split(){
 let p=Number(q('slider').value);
 q('wrapper').style.clipPath='inset(0 0 0 '+p+'%)';q('line').style.left=p+'%';
 q('line').hidden=p===0||p===100;
 q('key').children[0].style.visibility=p?'visible':'hidden';
 q('key').children[1].style.visibility=p<100?'visible':'hidden';
 for(const b of q('states').children)b.setAttribute('aria-pressed',String(Number(b.dataset.p)===p))
}
q('slider').oninput=split;for(const b of q('states').children)b.onclick=()=>{q('slider').value=b.dataset.p;split()};
menu('poses',['Portrait','Tunic','Hair','Cloak','Boots'],i=>{
 const before=frames[i],after=frames[i+5];
 q('left').href=q('dry').src=before.src;q('right').href=q('wet').src=after.src;
 q('levels').innerHTML=['Hair','Tunic','Hem','Boots'].map((label,k)=>'<span>'+label+'<b>'+after.amount[k]+'%</b></span>').join('');
});
const v=q('film');
menu('media',['Daylight',...movies.map(m=>m.title)],i=>{
 heading.textContent=island+(i?' · Unreal Engine 5':' · CUT_HERE daylight');
 v.pause();v.hidden=q('motion').hidden=!i;
 for(const name of ['dry','wrapper','key','compare'])q(name).hidden=!!i;
 if(i){q('line').hidden=true;const m=movies[i-1];v.src=q('mp4').href=m.src;q('details').textContent=m.caption;
 v.playbackRate=1;q('slow').setAttribute('aria-pressed','false')}
 else split();
});
q('slow').onclick=()=>{v.playbackRate=v.playbackRate===1?.5:1;q('slow').setAttribute('aria-pressed',String(v.playbackRate===.5))};
q('poses').children[1].click();q('media').children[0].click();
</script></html>"""


if __name__=="__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("log",type=Path)
    p.add_argument("output",type=Path)
    p.add_argument("--weather",type=Path)
    p.add_argument("--hair",type=Path)
    p.add_argument("--folds",type=Path)
    p.add_argument("--seated",type=Path)
    p.add_argument("--wren",type=Path)
    p.add_argument("--guides",type=Path)
    a = p.parse_args()
    require(a.output.parent.resolve()==Path("Local").resolve() and a.output.suffix==".html","Save under Local")
    cut = "Finch" if "EMBODY_RINSE fit=SM_FinchFace" in a.log.read_text(encoding="utf-8-sig") else "Wren"
    clips = []
    for movie,title,caption in (
            (a.hair,"Hair in motion",cut+" · Two turns, rain and clearing · 24 Hz PIE"),
            (a.guides,"Guide comparison",cut+" · Same poses with hair guides off and on · Half speed"),
            (a.wren,"Earlier hair test","Wren · Earlier tip response and full motion in the same wind · Half speed"),
            (a.weather,"Run & rain","Wren · Sprint, jump, tailwind and clearing · 24 Hz PIE"),
            (a.folds,"Cape comparison","Wren · Watch the lower edge at 3.5 seconds · Half speed"),
            (a.seated,"Sitting","Wren · Sitting and rising on the level test course · 24 Hz PIE")):
        if movie:
            require(movie.resolve().parent==a.output.parent.resolve() and movie.is_file() and
                    re.fullmatch(r"[A-Za-z0-9_-]+\.mp4",movie.name),"Expected a local MP4")
            clips.append(dict(src=movie.name,title=title,caption=caption))
    page = PAGE.replace("FRAMES_HERE",json.dumps(read(a.log))).replace("MOVIES_HERE",json.dumps(clips))
    with a.output.open("x",encoding="utf-8") as out:
        out.write(page.replace("CUT_HERE",cut))
    print("PASS daylight viewer",a.output,len(clips),"clips")
