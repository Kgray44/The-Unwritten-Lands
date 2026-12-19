"""Local standing walk controls using unmodified game captures. No UE launch."""
import argparse
import json
from pathlib import Path
import re

from PIL import Image

from Evidence import PAGE

FRAMES = (820,857,886,907,928,949,970,991,1012,1033,1054,1075)


def route(root,name):
    windows = name.endswith("125")
    run = name if windows else "118-WildwoodWalk"+name
    folder = root/"Tests"/("BookRoute-"+run)/"Saved/Screenshots"/("Windows" if windows else "WindowsEditor")
    log = "125-"+name[:-3]+"Smoke" if windows else run
    text = (root/"Evidence"/(log+".log")).read_text(errors="replace")
    start = text.index('"CsvExecCommand : Shot" [Frame 820]')
    header = text[:start]
    if "WILDWOOD_LITTER bound=1" not in header or "VERDANT_SURFACES rock=MI_Gneiss soil=MI_Mulch" not in header:
        raise ValueError("Unexpected soil binding "+run)
    if not windows:
        profile = "Noon" if name.endswith("Noon") else "Cloud"
        if "Cmd: Genesis.BookRoute "+profile not in header:
            raise ValueError("No matching light selection "+run)
    signature = []
    for pattern in (r"VALLEY_READY recipe=8 available=1 producer=\w+ digest=\w+",
                    r"VALLEY_MESH points=\d+ faces=\d+ fields=1 sampled=\d+ stream=\d+ rate=[\d.]+",
                    r"WILDWOOD_FOREST digest=\w+ trees=\d+ bodies=\d+ outside=\d+ groups=\d+ ids=\w+",
                    r"WILDWOOD_LITTER building=1 digest=\w+ snapshot=\w+",
                    r"WILDWOOD_SCARPS accepted=\d+ visible=\d+ omitted=\d+ groups=\d+"):
        key, = re.findall(pattern,header)
        signature.append(key)
    path,poses = [],[]
    for i,frame in enumerate(FRAMES,3):
        event = f'"CsvExecCommand : Shot" [Frame {frame}]'
        anchor = text.index(event)+len(event)
        fn = f"ScreenShot{i:05d}"
        record = text[anchor:anchor+2000]
        pose = re.search(r"FindFloor: .*? at location X=([\d.-]+) Y=([\d.-]+) Z=([\d.-]+)",record)
        if not pose or (not windows and f'Tracing Screenshot "{fn}"' not in text[anchor:].split('"CsvExecCommand : Shot"',1)[0]):
            raise ValueError("Missing floor or shot "+fn)
        poses.append(pose.groups())
        image = folder/(fn+".png")
        with Image.open(image) as im:
            if im.format!="PNG" or im.size!=(1280,720):
                raise ValueError(fn)
            im.verify()
        path.append(image.resolve().as_uri())
    return signature,poses,path


def walks(root):
    runs = (("BentNoon","BentCloud"),("LightNoon","LightCloud"),("Wildwood125","Ridge125"))
    for left,right in runs:
        a,p,one = route(root,left)
        b,q,two = route(root,right)
        ridge = right=="Ridge125"
        if [v[:2] for v in p]!=[v[:2] for v in q] or (not ridge and (p!=q or a!=b)):
            raise ValueError("Mismatched controls")
        if "845b1ddb" not in a[0] or ("cdc194a5" if ridge else "845b1ddb") not in b[0]:
            raise ValueError("Unexpected terrain")
        note = ("Windows 125. Same route in plan. Terrain, elevation and vegetation change between islands."
                if ridge else "Editor. Matched pawn positions, terrain, trees and canopy. Compare the right wall under clear and overcast skies.")
        frames = [[x,y,f"{frame} · {float(pos[0])*.01:.1f} m"] for x,y,frame,pos in zip(one,two,FRAMES,p)]
        yield dict(label="Windows 125 · Wildwood / Ridge" if ridge else "Drumlins · "+left+" / "+right,
                   frames=frames,walk=True,note=note+" Both sides use Mulch. Massif awaits an engine comparison.",
                   tags=[left,right] if ridge else ["Noon","Overcast"],
                   source=f"{left} / {right} · 12 sampled positions · playback at 3 stills per second")


def cuesta(root):
    from ColluviumScale import STEPS, photos
    paths = []
    for name,digest,producer,forest in (("RockB","cdc194a5","54530116","128116e085d8e493"),
                                        ("CuestaA","974c7610","54530119","73759023e16cbb8d")):
        job = "118-WildwoodWalk"+name
        log = (root/"Evidence"/(job+".log")).read_text(errors="replace")
        if not all(token in log for token in ("producer="+producer+" digest="+digest,
                                              "VERDANT_SURFACES rock=MI_Gneiss soil=MI_Mulch",
                                              "groups=13 ids="+forest,
                                              "REGION_SITE name=Divide digest="+digest+
                                              " xyz=16400.00,-9700.00,11800.00 target=4200.00,0.00,1300.00")):
            raise ValueError("Unexpected terrain or ground "+name)
        folder = root/"Tests"/("BookRoute-"+job)/"Saved/Screenshots/WindowsEditor"
        paths.append({i:(folder/f"ScreenShot{i:05d}.png").resolve().as_uri() for i in photos(root,name,digest)})
    for walk,shots,label,note in (
        (True,(9,10,11),"Approach · standing height",
         "Watch the yellow lip below the right wall near pixel (1000,300). These are three samples of the approach."),
        (False,(32,33),"Divide · high view",
         "Compare the green cuts left of the creek near pixel (348,546). Both holds use the same high viewpoint.")):
        frames = [[paths[0][i],paths[1][i],f"Shot {i} · frame {STEPS[i-9][0]}" if walk else f"Hold {i}"] for i in shots]
        yield dict(label=label,frames=frames,walk=walk,tags=["RockB · Aretes","CuestaA · Cuesta"],
                   note=note+" Both use Mulch. The positions match. Terrain, trees and stones change.",
                   source="0080b3d3 · 118-WildwoodWalkRockB / CuestaA · UE editor")


if __name__=="__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root",type=Path,help="Parent of Evidence and Tests")
    parser.add_argument("--cuesta",action="store_true",help="Matched Aretes and Cuesta ground controls")
    args = parser.parse_args()
    data = list(cuesta(args.root) if args.cuesta else walks(args.root))
    page = PAGE.replace("STATIONS",json.dumps(data,ensure_ascii=True).replace("<","\\u003c"))
    page = page.replace("Before","Left").replace("After","Right").replace("Earlier capture","Left capture")
    page = page.replace("Later capture","Right capture").replace("Unreal Editor ·","Unreal ·")
    page = page.replace("Matched gameplay","Terrain and ground controls" if args.cuesta else "Cliff lighting controls")
    page = page.replace("station.walk?6:0","station.walk?station.frames.length-1:0" if args.cuesta else "station.frames.length-1")
    out = Path(__file__).resolve().parent/"Generated/Review"/("Cuesta.html" if args.cuesta else "CliffWalk.html")
    out.parent.mkdir(parents=True,exist_ok=True)
    if not out.exists() or out.read_text(encoding="utf-8")!=page:
        with out.open("x",encoding="utf-8",newline="\n") as stream:
            stream.write(page)
    print(out,sum(len(item["frames"]) for item in data),"pairs")
