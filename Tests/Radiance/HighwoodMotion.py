"""Check geometry, input and continuous cadence before encoding Highwood footage."""
import argparse
from pathlib import Path
import re
from ReadShelter import matched,pixels


def sample(root,key):
    log=(root/"Evidence"/f"Height179{key}.log").read_text(encoding="utf8",errors="replace")
    assert "LogExit: Exiting" in log and not re.search("Ensure condition failed|Fatal error|: Error:",log)
    assert "HIGHWOOD_READY revision=1 tops=3608 base=8594" in log and "WOODLAND_SEATS total=8922 missing=0" in log
    trees=re.findall(r"(?:AGE_ROW arm=5|HIGHWOOD_ROW) .*",log)
    aims=re.findall(r"LIFT_AIM pos=(.*)",log)
    lens=[s for s in re.findall(r"RAD_LENS (f=.*)",log) if 928<=int(s.split()[0][2:])<=1191]
    assert len(trees)==12530 and len(aims)==1 and len(lens)>=10
    state,=re.findall(r"RADIANCE_DEVICE allowed=1 requested=1 enabled=1 sun=(\d) lumen=1 lighting=0 fog=(\d) safe=0",log)
    assert state[0]==state[1]
    lights=re.findall("RADIANCE_SUN requested=(\\d) actual=(\\d) samples=(-?\\d+) fog=(\\d)",log)
    s,t,c,f=lights[-1]
    assert s==t==f==state[0] and (s=="0" or c=="1")
    view={int(n):(j,float(e)) for n,j,e in re.findall(r"RAD_VIEW f=(\d+) .*?primary=0,0,1600,900 .*?cut=0 jitter=(\S+) .*?exposure=([\d.]+) .*?hdr=0 ",log)}
    stamp=[view[i][0] for i in range(928,1192)]
    pp=[(int(n),float(v)) for n,v in re.findall(r"WOOD_PP f=(\d+) .*?indirect=1.000 leak=([.\d]+) .*?hw=1",log) if 928<=int(n)<=1191]
    assert len(pp)>=10
    folder=root/"Tests"/f"BookRoute-Height179{key}"/"Saved/Screenshots/WindowsEditor"
    paths=sorted(folder.glob("ScreenShot*.png"))
    assert [p.name for p in paths]==[f"ScreenShot{i:05d}.png" for i in range(264)]
    # Monitor the last two seconds looking into the dark scene.
    hold=[pixels(p)[0] for p in paths[-48:]]
    print(key,"sun/mist",s,"shade",pp,"landmarks",[pixels(paths[i])[0] for i in (22,69,122,158,230,263)])
    print("last 2 s min, max, peak step, max exposure change",min(hold),max(hold),
          round(max(abs(a-b) for a,b in zip(hold,hold[1:])),2),round(max(abs(view[i][1]-view[i-1][1]) for i in range(1145,1192)),3))
    return (trees,aims,lens),stamp


if __name__=="__main__":
    cli=argparse.ArgumentParser()
    cli.add_argument("root",type=Path)
    cli.add_argument("keys",nargs="+")
    args=cli.parse_args()
    runs=[sample(args.root,k) for k in args.keys]
    assert all(matched(runs[0][0],run) and jitter==runs[0][1] for run,jitter in runs[1:])
    print("Matched walks",len(runs))
