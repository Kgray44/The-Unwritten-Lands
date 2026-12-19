"""Build a local split view from the original Unreal screenshots and matching CSV walk."""
from pathlib import Path
import json
import re
import sys
from html import escape
from CoveDetail import capture, summary, TIMES, GAUGES


def walk(log,settled=False):
    text=log.read_text(errors="replace")
    assert "LogExit: Exiting." in text and "Fatal error" not in text
    assert "REGION_REJECT" not in text and ": Error:" not in text and "Ensure condition" not in text
    start=text.index('CsvExecCommand : Shot" [Frame 820]')
    end=text.index('CsvExecCommand : Input.-key W" [Frame 1098]',start)
    segment=text[start:end]
    floor=re.findall(r"FindFloor: BP_ThirdPersonCharacter.*?location ([^\r\n]+)",segment)
    assert len(floor)>=265
    eyes=re.findall(r"REGION_EYE digest=(\w+) detached=(\d) xyz=([-,.\d]+) direction=([-,.\d]+)",text)
    key,=re.findall(r"WILDWOOD_FOREST digest=(\w+) trees=",text[:start])
    first=907 if settled=="mixed" else 886 if settled else 820
    ready=text.index(f'CsvExecCommand : Shot" [Frame {first}]')
    assert "WILDWOOD_FLOOR roots=" in text[:ready]
    package=re.fullmatch(r"(\d+)-(Wildwood|Corrie|Ridge)Smoke",log.stem)
    root=log.parents[1]
    if package:
        build=package[1]
        receipts=[json.loads((root/"Evidence"/(build+"-"+label+".json")).read_text())
                  for label in ("verified","published")]
        assert receipts[0]==receipts[1] and str(receipts[0]["id"])==build
        assert key=={"Wildwood":"845b1ddb","Corrie":"996ef6ce","Ridge":"cdc194a5"}[package[2]]
        save=root/"Tests"/("BookRoute-"+package[2]+build)/"Saved"
        folder="Windows"
        name=f"Windows {build} · {package[2]} · {receipts[0]['sha'][:8]}"
    else:
        save=root/"Tests"/("BookRoute-"+log.stem)/"Saved"
        folder="WindowsEditor"
        name=log.stem
    frameset=sorted((save/"Screenshots"/folder).glob("ScreenShot*.png"))
    shots=[int(i) for i in re.findall(r'CsvExecCommand : Shot" \[Frame (\d+)\]',text)]
    offset=0 if "-WildwoodStudy" in text else 3
    assert len(frameset)==len(shots)+offset
    views={}
    for photo,frame in zip(frameset[offset:],shots):
        with photo.open("rb") as stream:
            assert stream.read(24)[16:24]==bytes.fromhex("00000500000002d0")
        if first<=frame<1098 or (eyes and frame>1120):
            views[frame]=photo.as_uri()
    rows=[]
    for csv in (save/"Profiling/CSV").glob("*.csv"):
        with csv.open(encoding="utf-8-sig") as stream:
            header,frames,meta=capture(stream)
        events=[i for i,r in enumerate(frames,1) if "CsvExecCommand : Shot" in r[0]]
        if events!=shots:
            continue
        assert not rows
        rows=[frames[i-1] for i in range(max(first,831),1098) if all(abs(i-j)>4 for j in shots)]
        assert len(rows)==(114 if settled=="mixed" else 126 if settled else 168)
        counters={}
        for k in TIMES+GAUGES+("TextureStreaming/WantedMips","CPUUsage_Idle"):
            if k in header:
                values=[float(r[header.index(k)]) for r in rows]
                counters[k]=round(summary(values)["p95"],3)
                if k=="FrameTime":
                    counters["above16"]=sum(v>1000/60 for v in values)
                    counters["above33"]=sum(v>1000/30 for v in values)
    assert rows
    print(log.stem,len(floor),key,counters)
    sites=re.findall(r"REGION_SITE name=(\w+) digest=",text)
    glide="-WoodlandRunCheck" in text and "REGION_SITE name=Glide" in text
    if glide:
        assert len(eyes)==1 and len(sites)==(51 if "-RiffleHold" in text else 50)
    elif eyes:
        assert len(sites)+3==len(eyes)
    relief=re.findall(r"CORRIE_RELIEF version=(\w+) layout=(\w+) shape=(\w+)",text[:start])
    if "-CorrieRelief" in text:
        expected=("54530113","fcff4eba","b8b9f9b5") if "-CorrieHeadwall" in text else ("54530111","8d90676a","962f9de9")
        if "-WildwoodAretes" in text:
            assert key=="cdc194a5" and "-CorrieHeadwall" not in text and "-WildwoodTors" not in text
            expected=("54530117","0b17c1a0","f63f6d30")
        if "-WildwoodTors" in text:
            assert key=="04c24188" and "-CorrieHeadwall" not in text
            expected=("54530115","b51a92f9","663fe2ee")
        assert relief==[expected] and "CORRIE_CONTACT verified=1" in text[:start]
    else:
        assert not relief
    return dict(glide=glide,views=views,eyes=eyes,sites=sites,poses=floor,digest=key,relief=relief,stats=counters,name=name,platform=folder)


def compare(out,before,after=None,*,settled=False):
    a=walk(before,settled)
    sequence=after is None
    if sequence:
        from Roam import audit
        assert a["eyes"] and a["eyes"]==audit(before)
    b=a if sequence else walk(after,settled)
    assert a["platform"]==b["platform"] and a["glide"]==b["glide"]
    fixed=False
    if a["glide"]:
        from WhiteRun import check
        assert not sequence
        data=after.read_text(errors="replace")
        fixed="-RiffleHold" in data
        if fixed:
            assert check(before,False,fixed=True)==check(after,False,crests=True,fixed=True)
        else:
            trial="-SpindriftWater" in data
            assert check(before,not trial)==check(after,False,trial)
    title={"cdc194a5":"Wildwood Ridge","996ef6ce":"High Corrie","845b1ddb":"Wildwood"}.get(a["digest"],"Verdant")
    if a["digest"]!=b["digest"]:
        title="Verdant"
    same=a["digest"]==b["digest"] and a["relief"]==b["relief"]
    if same:
        assert a["poses"]==b["poses"]
    # An extended survey inserts its extra holds before the return. Pair
    # only common shot slots with matching roles, poses and site names.
    def roles(run):
        return [None,None,*run["sites"],"return"]
    left,right=roles(a),roles(b)
    held={i for i,(u,v) in enumerate(zip(a["eyes"],b["eyes"]))
          if u[1:]==v[1:] and left[i]==right[i]}
    pretty={"NeedleFloor":"Spruce litter","LeafFloor":"Broadleaf litter","Fell":"High ground","Spring":"Spring source","Catchment":"Upper valley","Bark":"Bark and moss","Seedling":"Young birch","Bedside":"Worn trail",
            "Berm":"Storm berm","Bay":"Wave cut","Boil":"Rock wake","Stillwater":"Pool",
            "SpruceBase":"Spruce roots","MapleBase":"Maple roots","BirchBase":"Birch roots",
            "TurnBank":"River bend","Reach":"Upstream","Slope":"Hillside","Stand":"Under the canopy","ShadeSpruce":"Spruce seedling","ShadeFern":"Shade fern",
            "Fir":"Candle fir","Hemlock":"Bow hemlock","ShadeFir":"Shade fir","LayerHemlock":"Layer hemlock",
            "Margin":"Meadow edge","Crag":"Exposed rock","Gravel":"Gravel bar"}
    labels=["Across the slope","Underfoot",*(pretty.get(s,s) for s in a["sites"]),"Back on foot"]
    frames=[]
    for k,u in a["views"].items():
        if a["glide"] and k>=1120:
            assert k in b["views"]
            if fixed and k in range(1300,1313):
                name=f"Current · {k-1300:02}"
            elif k in range(1190,1239,4):
                name=f"Riffle · {k-1190:02}"
            else:
                assert k==(1391 if fixed else 1321)
                name="Back on foot"
            frames.append([name,u,b["views"][k]])
            continue
        if k not in b["views"] or (k>=1120 and (k-1120)//88 not in held):
            continue
        name=f"Approach  ·  {k}" if k<1120 else labels[(k-1120)//88]+("  ·  II" if (k-1120)%88>70 else "")
        frames.append([name,u,b["views"][k]])
    if sequence:
        frames=[]
        for i,label in enumerate(labels):
            first=1120+88*i+63
            frames.append([label,a["views"][first],a["views"][first+14]])
        assert len(frames)==len(a["eyes"])
    else:
        assert len(frames)>=(9 if settled=="mixed" else 10 if settled else 12)
        if settled:
            assert after and same and not held
    data=json.dumps(frames).replace("<",r"\u003c")
    desc=("Matching ground contacts through the approach" if same else
          "Same walking inputs · different terrain and footing")
    if settled:
        desc+=" / settled walk from frame "+("907" if settled=="mixed" else "886")
    if a["glide"]:
        assert len(frames)==(39 if fixed else 26)
        desc+=" · 13 photographs along a 2.4 m camera pass"
        if fixed:
            desc+=" · 13 consecutive frames from one fixed eye"
    elif held:
        desc+=f" · {len(held)} matching camera holds"
    stats="".join(f"<span>{label} <b>{x['stats']['FrameTime']:.2f} ms</b> · GPU {x['stats']['GPUTime']:.2f} ms</span>"
        for label,x in (("Before",a),("After",b)))
    if sequence:
        desc="Single editor visit · 14 simulation steps between photographs · detached sites between Underfoot and Back on foot"
        stats=stats.split("</span>")[0].replace("Before","Approach")+"</span>"
        b={**a,"name":"14 frames later"}
        a={**a,"name":a["name"]+" · first exposure"}
    page="""<!doctype html><html lang=en><meta charset=utf-8><meta name=viewport content="width=device-width, initial-scale=1">
<title>Wildwood · Field comparison</title><style>
*{box-sizing:border-box}body{background:#101a19;color:#f2f2e6;max-width:1420px;margin:auto;padding:2.4vw;font:16px/1.5 system-ui}
header,nav,footer{display:flex;gap:12px;align-items:center;flex-wrap:wrap;justify-content:space-between}h1{font:normal 38px Georgia;margin:0}p{color:#b5cac2;margin:4px 0 16px}
button,select{font:inherit;background:#253935;border:1px solid #719687;color:inherit;padding:7px 14px;border-radius:6px;cursor:pointer}
figure{margin:14px auto;position:relative;aspect-ratio:16/9;overflow:hidden;background:#172422}img{width:100%;position:absolute;inset:0}
#old{clip-path:inset(0 50% 0 0)}#cut{position:absolute;left:50%;height:100%;border-left:2px solid #f6d697;pointer-events:none}
input{width:100%;margin:0;accent-color:#f6d697;cursor:ew-resize;min-height:25px}a{color:#ffdf9b}small{color:#b5cac2}footer{margin-top:18px}
</style><header><h1>Wildwood</h1><nav><button id=prev>←</button><select aria-label="View" id=scene></select><button id=next>→</button></nav></header>
<p>DESC</p><nav><a id=left>LEFT</a><a id=right>RIGHT</a></nav>
<figure id=pair><img id=newer alt="After"><img id=old alt="Before"><div id=cut></div></figure>
<input id=slider type=range min=0 max=100 value=50 aria-label="Reveal before image">
<nav><button id=before>Before</button><small>Drag the divider or use the slider. Open either original above.</small><button id=after>After</button></nav>
<footer>STATS</footer><small>Frame and GPU p95 · 168 moving frames outside screenshot windows · PLATFORM · 1280 × 720</small>
<script>
const pictures=DATA;
pictures.forEach(([name],i)=>scene.add(new Option(name,i)));
function show(i){scene.selectedIndex=(i+pictures.length)%pictures.length;let v=pictures[scene.selectedIndex];
old.src=left.href=v[1];newer.src=right.href=v[2]}
function split(p){p=Math.min(100,Math.max(0,p));slider.value=p;cut.style.left=p+'%';old.style.clipPath='inset(0 '+(100-p)+'% 0 0)'}
slider.oninput=()=>split(+slider.value);before.onclick=()=>split(100);after.onclick=()=>split(0);
prev.onclick=()=>show(scene.selectedIndex-1);next.onclick=()=>show(scene.selectedIndex+1);scene.onchange=()=>show(scene.selectedIndex);
function drag(e){const r=pair.getBoundingClientRect();split(100*(e.clientX-r.left)/r.width)}
pair.onpointerdown=e=>{e.preventDefault();pair.setPointerCapture(e.pointerId);drag(e)};
pair.onpointermove=e=>{if(pair.hasPointerCapture(e.pointerId))drag(e)};show(11)
</script></html>"""
    if sequence:
        page=page.replace("Before","Earlier").replace("After","Later").replace("show(11)","show(2)")
    if a["glide"]:
        page=page.replace("show(11)","show(18)")
    if settled:
        page=page.replace("168 moving","114 moving" if settled=="mixed" else "126 moving").replace("show(11)",f"show({len(frames)-1})")
    out.write_text(page.replace("Wildwood",title).replace("DESC",desc).replace("LEFT",escape(a["name"])).replace("RIGHT",escape(b["name"]))
                   .replace("PLATFORM","Windows Development" if a["platform"]=="Windows" else "standalone editor")
                   .replace("STATS",stats).replace("DATA",data),encoding="utf-8")


if __name__=="__main__":
    if len(sys.argv)==2: walk(Path(sys.argv[1]))
    elif len(sys.argv)==5 and sys.argv[1]=="--mixed": compare(*map(Path,sys.argv[2:]),settled="mixed")
    elif len(sys.argv)==5 and sys.argv[1]=="--settled": compare(*map(Path,sys.argv[2:]),settled=True)
    elif len(sys.argv)==4 and sys.argv[1]=="--holds": compare(*map(Path,sys.argv[2:]))
    elif len(sys.argv)==4: compare(*map(Path,sys.argv[1:]))
    else: raise SystemExit("Use WALK.log, [--mixed|--settled] OUTPUT.html BEFORE.log AFTER.log, --holds OUTPUT.html WALK.log or OUTPUT.html BEFORE.log AFTER.log")
