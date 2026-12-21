"""Publish a local, standalone review page alongside the preserved 179 gallery."""
import argparse
from pathlib import Path
import re
import json
import shutil


def publish(root,first,final,movie,replays,sweep="Sweep",climate="Climate"):
    folder=root/"Evidence"
    old=folder/"Highwood179Original.html"
    dest=folder/"Highwood179.html"
    original=old if old.exists() else dest
    original_data=original.read_text(encoding="utf8")
    packet=original_data.split('const data=',1)[1].split(';\nconst $',1)[0]
    payload=json.loads(packet)
    assert payload["runs"][0]["key"]=="Cache" and len(payload['runs'])>=24
    keys=["Cache","GIA","Eye2","Eye3","Eye4","AutoA","AutoB"]
    payload["names"].update(dict(Cache="A · Original Hardware GI",GIA="B · Hardware GI replay",
        Eye2="C · Eye +2 EV",Eye3="D · Eye +3 EV",Eye4="E · Eye +4 EV",
        AutoA="F · Forest eye · first pass",AutoB="G · Forest eye · refined",
        EyeRepeat="Eye +3 · repeat",FourRepeat="Eye +4 · repeat",ZeroRepeat="Original · repeat",AutoFloor="G · Forest eye · ground check"))
    for key in ("GIB","GIC","GID","GIE","GIF","GIG","GIH","GII"):
        payload["names"][key]=payload["names"][key].split(" · ",1)[-1]
    runs={s["key"]:s for s in payload["runs"]}
    for path in [first,final,*replays]:
        item=json.loads(path.read_text())
        assert item['frames']==payload['frames']
        for run in item['runs']:
            assert run['key'] in payload['names'] and run['key'] not in runs
            assert len(run['shots'])==27 and len(run['exposure'])==1901
            runs[run['key']]=run
    for k in ('AutoA','AutoB'):
        assert len(runs[k]['course'])==1901 and len(runs[k]['stops'])==27
    payload['pick']='AutoB'
    if 'AutoFloor' in runs:
        payload["names"]["AutoB"]="Refined · earlier meter"
        payload['pick']='AutoFloor'
        keys[-1]='AutoFloor'
    payload['runs']=[runs[k] for k in keys+list(k for k in runs if k not in keys)]
    payload['movie']=json.loads(movie.read_text())
    field={}
    weather=["Morning mist","High noon","Overcast","Afternoon","Passing squall",
             "Ocean tempest","Golden coast","Sunset","Moonlit waters"]
    labels={"Sweep":["Fifteen seconds under cover","Down at the path","Low through the trees",
        "Across the slope","Opening off axis","Low to the right","Across the trunks",
        "Into the crown","Back toward the clearing"],
        "Climate":["Before optics","Field camera","Back to the walk"]+
            [f"{name} · {step}" for name in weather for step in ("transition","settled")]}
    if sweep!="SweepB" and final.with_name("SweepB.json").exists():
        labels["SweepB"]=["Before meter fix · "+title for title in labels["Sweep"]]
    for key,titles in labels.items():
        key=sweep if key=="Sweep" else climate if key=="Climate" else key
        assert re.fullmatch("[A-Za-z0-9]+",key)
        source=final.with_name(key+".json")
        if not source.exists():
            continue
        rows=json.loads(source.read_text())[key]
        for i,(row,title) in enumerate(zip(rows,titles,strict=True)):
            assert (root/"Tests"/f"BookRoute-Height179{key}"/"Saved/Screenshots/WindowsEditor"/f"ScreenShot{i+8:05d}.png").is_file()
            row["title"]=title
        field[key]=rows
    if field:
        payload["field"]=field
    for k in ("MovieAuto","MovieFixed"):
        assert len(payload['movie'][k])==864
    for k in [*runs,"MovieAuto","MovieFixed"]:
        frames=root/"Tests"/f"BookRoute-Height179{k}"/"Saved/Screenshots/WindowsEditor"
        assert all((frames/f"ScreenShot{i:05d}.png").is_file() for i in range(864 if k.startswith("Movie") else 27))
    page=Path(__file__).with_name("Highwood179.html").read_text(encoding="utf8")
    for video in set(re.findall(r'Highwood1[78]\d\w+\.mp4',page))|{"Highwood179FourWalk.mp4","Highwood179DarkWalk.mp4","Highwood179SunWalk.mp4"}:
        assert (folder/video).stat().st_size>10000,video
    assert page.count("PAYLOAD")==1
    if not old.exists():
        shutil.copyfile(dest,old)
    assert old.read_text(encoding="utf8")==original_data
    page=page.replace("PAYLOAD",json.dumps(payload,separators=(',',':'),allow_nan=False))
    if payload["pick"]=="AutoFloor":
        page=page.replace('data-right="AutoB"','data-right="AutoFloor"')
    tmp=dest.with_suffix(".180.tmp")
    tmp.write_bytes(page.encode())
    tmp.replace(dest)
    print(dest,len(runs),"walks",len(runs)*27,"stills")


if __name__=="__main__":
    p=argparse.ArgumentParser()
    for field in ("root","first","final","movie"):
        p.add_argument(field,type=Path)
    p.add_argument("replays",type=Path,nargs="*")
    p.add_argument("--sweep",default="Sweep")
    p.add_argument("--climate",default="Climate")
    publish(**vars(p.parse_args()))
