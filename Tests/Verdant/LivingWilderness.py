"""Compare signed Windows walks, including all eleven floor groups in the owner's 128 survey."""
import json
from pathlib import Path
import re
import sys

PLACES = ("Wildwood","Corrie","Ridge")
NAMES = ("Wildwood","High Corrie","Wildwood Ridge")
LABELS = ("Curled maple leaves","Maple lace","Gold birch leaves","Torn birch leaves",
          "Needle deposits","Shed sprays","Forked twigs","Storm sticks","Bark curls","Decaying wood","Moss hummocks")


def read(root, build, place):
    evidence = root/"Evidence"
    job, published = [json.loads((evidence/f"{build}-{kind}.json").read_text())
                      for kind in ("verified","published")]
    assert job == published and job["id"] == build
    log = (evidence/f"{build}-{place}Smoke.log").read_text(errors="replace")
    assert "LogExit: Exiting." in log and "Fatal error" not in log
    (digest, trees, ids), = re.findall(r"WILDWOOD_FOREST digest=(\w+) trees=(\d+).*? ids=(\w+)",log)
    values = {int(code):int(n) for code,n in re.findall(r"WILDWOOD_YOUNG code=(\d+) form=\w+ total=(\d+)", log)}
    frames = [int(n) for n in re.findall(r'CsvExecCommand : Shot" \[Frame (\d+)\]',log)]
    pics = sorted((root/"Tests"/f"BookRoute-{place}{build}"/"Saved/Screenshots/Windows").glob("ScreenShot*.png"))
    assert len(pics) == len(frames)+3
    pictures = {}
    for frame, photo in zip(frames,pics[3:],strict=True):
        assert photo.stat().st_size > 10000
        with photo.open("rb") as stream:
            assert stream.read(24)[16:] == bytes.fromhex("00000500000002d0")
        if 907<=frame<=1075:
            pictures[frame] = photo.as_uri()
    assert len(pictures)==9
    begin=log.index('CsvExecCommand : Shot" [Frame 820]')
    end=log.index('CsvExecCommand : Input.-key W" [Frame 1098]',begin)
    poses=re.findall(r"FindFloor: BP_ThirdPersonCharacter.*?location ([^\r\n]+)",log[begin:end])
    assert len(poses)>=265
    def count(token):
        return sum(map(int,re.findall(token,log)))
    extra = count(r"WOODLAND_MIDSTORY ready=1 count=(\d+)")
    small = sum(sum(map(int,m)) for m in re.findall(
        r"WOODLAND_NURSERY patches=\d+ fir=(\d+) birch=(\d+) pine=(\d+) beech=(\d+)",log))
    if build>=138:
        assert extra and small and "WOODLAND_NURSERY_READY complete=1" in log
    print(place,build,trees,ids,extra,small,[values[k] for k in range(401,412)])
    return dict(build=build, digest=digest, trees=int(trees), ids=ids, revision=job["sha"][:8],poses=poses,
                extra=extra,small=small, pictures=pictures, floor=[values[k] for k in range(401,412)])


def compare(root,out,builds):
    runs = [[read(root,n,p) for n in builds] for p in PLACES]
    for group in runs:
        poses=[r.pop("poses") for r in group]
        assert all(p==poses[0] for p in poses), "Different paths, compare separately"
        assert all(r["pictures"].keys()==group[0]["pictures"].keys() for r in group)
        assert len({r["digest"] for r in group})==1
        assert len({r["ids"] for r in group if r["build"]>=131})==1
    data = json.dumps(dict(names=NAMES, labels=LABELS, runs=runs))
    out.write_text(PAGE.replace("/*records*/",data),encoding="utf8")


PAGE = """<!doctype html><html lang=en><meta charset=utf-8>
<meta name=viewport content="width=device-width,initial-scale=1">
<title>Verdant II | Forest walks</title><style>
body{background:#0d1e1a;color:#f8f3df;font:16px/1.45 system-ui;margin:auto;padding:3vw;max-width:1320px}
header,nav,section{display:flex;align-items:center;justify-content:space-between;flex-wrap:wrap;gap:12px}
h1,h2{font-family:Georgia,serif;font-weight:400;margin:4px 0}h1{font-size:clamp(32px,4vw,56px)}
small,p{color:#b3c8bf}a,label,summary{color:#e0c384}small{letter-spacing:.1em}
button,select{background:#152f28;color:inherit;border:1px solid #536f63;border-radius:6px;padding:9px 14px;font:inherit;cursor:pointer}
[aria-pressed=true]{background:#eed79a;color:#142b22}figure{width:100%;aspect-ratio:16/9;position:relative;margin:10px 0;background:#182322}
img{display:block;position:absolute;width:100%;inset:0}i{position:absolute;top:0;bottom:0;width:2px;background:white}
input{width:100%;accent-color:#e6c47b}table{border-collapse:collapse;width:100%}td,th{padding:6px 12px;border-bottom:1px solid #334a41;text-align:right;font-variant-numeric:tabular-nums}td:first-child,th:first-child{text-align:left}
aside{max-width:45%}aside+aside{text-align:right}nav{margin:20px 0}
</style><header><div><small>THE UNWRITTEN LANDS &nbsp; / &nbsp; VERDANT II</small>
<h1>Three forest walks</h1></div><nav id=places></nav></header>
<section><label>Left <select id=a></select></label><select aria-label="Walk frame" id=frame></select><label>Right <select id=b></select></label></section>
<figure><img id=right alt="Right build"><img id=left alt="Left build"><i id=line></i></figure>
<input aria-label="Reveal left image" type=range id=split value=50>
<section><aside id=statsA></aside><aside id=statsB></aside></section>
<p>Slide to compare the same scripted step in two Windows builds. Ground positions match. Lighting, animation and wildlife may vary. Counts cover the whole destination. Tree counts exclude the two later sapling layers. Open an original above to inspect details.</p>
<details open><summary>Forest floor · registered groups and clusters</summary><table id=table></table></details>
<script>
const data=/*records*/;
const el=id=>document.getElementById(id);
let place=0;
function show(){
const get=id=>data.runs[place][+el(id).value],a=get("a"),b=get("b"),key=el("frame").value;
const stats=(r,side)=>{
const url=r.pictures[key];el(side).src=url;
return '<a href="'+url+'">Windows '+r.build+' · '+r.revision+' ↗</a><h2>'+r.trees.toLocaleString()+' trees</h2>'+(r.extra?r.extra+' taller saplings · '+r.small.toLocaleString()+' small trees':'Earlier forest layers')};
el("statsA").innerHTML=stats(a,"left");el("statsB").innerHTML=stats(b,"right");
el("table").innerHTML='<tr><th>Type</th><th>'+a.build+'</th><th>'+b.build+'</th></tr>'+data.labels.map((v,i)=>'<tr><td>'+v+'</td><td>'+a.floor[i]+'</td><td>'+b.floor[i]+'</td></tr>').join("");
[...el("places").children].forEach((o,i)=>o.setAttribute("aria-pressed",String(place===i)));
}
data.names.forEach((name,i)=>{const btn=document.createElement("button");btn.textContent=name;btn.onclick=()=>{place=i;show()};el("places").append(btn)});
for(const id of ["a","b"]){data.runs[0].forEach((r,i)=>el(id).add(new Option("Build "+r.build,i)));el(id).onchange=show}
el("b").selectedIndex=data.runs[0].length-1;
Object.keys(data.runs[0][0].pictures).forEach(k=>el("frame").add(new Option("Step "+k,k)));
el("frame").value="991";el("frame").onchange=show;
const slide=()=>{const x=el("split").value;el("left").style.clipPath="inset(0 "+(100-x)+"% 0 0)";el("line").style.left=x+"%"};
el("split").oninput=slide;slide();show();
</script></html>"""


if __name__=="__main__":
    compare(Path(sys.argv[1]),Path(sys.argv[2]),list(map(int,sys.argv[3:])))
