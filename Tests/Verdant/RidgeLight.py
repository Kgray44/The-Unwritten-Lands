"""Measure two independent landscapes. Require matching eye, light and world clock for paired crops."""
from pathlib import Path
import re
import sys

import numpy as np
from PIL import Image

from ForestWalk import walk
from Roam import audit, REMOTE


def read(log):
    data=log.read_text(errors="replace")
    eyes=audit(log)
    run=walk(log)
    assert run["sites"]==list(REMOTE) and "-WildwoodStudy" in data
    assert "-Deterministic -fps=24" in data and "-CorrieRelief" not in data
    assert run["digest"] in ("cdc194a5","974c7610","359cb47d")
    assert len(eyes)==12 and len(run["views"])==36
    assert "GENESIS_DISCHARGE rate_m3_s=0.50555 sections=675 " in data
    commands=re.findall(r'CsvExecCommand : ([^"]+)" \[Frame (\d+)\]',data)
    target=[int(i) for c,i in commands if c=="Genesis.BookRoute RidgeEye"]
    captures=re.findall(r"RIDGE_EYE detached=(\d) xyz=([-,.\d]+) direction=([-,.\d]+) fov=([.\d]+) sun=([-,.\d]+) cloud=([-.\d]+) rain=([.\d]+)",data)
    if target:
        assert target==[1032,1053,1074,2061]
        assert [entry[0] for entry in captures]==list("0001")
        assert captures[-1][3]=="83.000" and captures[-1][1:3]==eyes[-2][2:]
    source=log.parents[1]/"Tests"/("BookRoute-"+log.stem)/"Saved/Screenshots/WindowsEditor"
    result={}
    for n,k in ((9,1033),(10,1054),(11,1075),(32,2063),(33,2077)):
        path=source/f"ScreenShot{n:05d}.png"
        assert run["views"][k]==path.as_uri()
        with Image.open(path) as img:
            rgb=np.asarray(img.convert("RGB"),dtype=float)
        y=rgb@np.array([.2126,.7152,.0722])
        # Foreground foliage, penumbra and exposed rock all count. Do not
        # classify a pixel as a rock surface or infer collision from colour.
        areas=(((748,300,948,354),(1080,72,1270,168)) if n<12 else
               ((215,430,415,620),(500,210,650,330)))
        for box in areas:
            x,t,r,b=box
            v=y[t:b,x:r]
            print(n,box,"mean, sd, horizontal/vertical step",
                  *(round(float(m),2) for m in (v.mean(),v.std(),abs(np.diff(v,axis=1)).mean(),abs(np.diff(v,axis=0)).mean())))
        result[n]=y
    return run,commands,captures,result


def check_cliff(before,after):
    # Material comparisons need stricter registration than two separate
    # landforms. Compare every hold and the actual installed population.
    baseline=before.read_text(errors="replace")
    trial=after.read_text(errors="replace")
    assert "-WildwoodMassif" not in baseline and "-WildwoodMassif" in trial
    assert "soil=MI_Mulch" in baseline and "soil=MI_Massif" in trial
    for marker in ("CANOPY parents","FOREST digest","COPSE proposed","REGROWTH proposed",
                   "LOWBUSH mesh","SCARPS accepted","RIVER film"):
        def rows(data):
            records=re.findall("WILDWOOD_"+marker+r"=[^\r\n]+",data)
            assert records,marker
            return sorted(re.split(r" (?:placement|work|submit)_ms=",row)[0] for row in records)
        assert rows(baseline)==rows(trial),marker


def streaks(before,after):
    # A dark streak must persist for 20 screen rows, not just one edge.
    # This also picks up changing shadows. Use with the matched captures.
    a,b=before[60:364,765:1265],after[60:364,765:1265]
    dim=(b<.75*a) & (a>=40.)
    hit=np.logical_and.reduce([dim[i:i+len(dim)-20] for i in range(0,21,5)])
    return tuple(round(100*float(v.mean()),3) for v in (dim,hit))


def compare(left,right):
    a,b=read(left),read(right)
    cliff=a[0]["digest"]==b[0]["digest"]
    if cliff:
        check_cliff(left,right)
        assert a[0]["poses"]==b[0]["poses"] and a[0]["eyes"]==b[0]["eyes"] and a[2]==b[2]
    else:
        assert (a[0]["digest"],b[0]["digest"]) in (
            ("cdc194a5","974c7610"),("cdc194a5","359cb47d"),("974c7610","359cb47d"))
        for flag in ("-WildwoodMassif","-WildwoodSubdued","-WildwoodLamina"):
            assert (flag in left.read_text(errors="replace"))==(flag in right.read_text(errors="replace"))
    assert a[1]==b[1] and len(a[2])==len(b[2])==4
    for i,(one,two) in enumerate(zip(a[2],b[2])):
        assert one[0]==two[0] and one[3:]==two[3:],(one,two)
        # Prior frame only on the moving approach. No subpixel registration claim.
        for j,tol in ((1,.1),(2,.01)):
            assert np.allclose(np.fromstring(one[j],sep=","),np.fromstring(two[j],sep=","),atol=tol,rtol=0),(i,one,two)
    for n in a[3]:
        if cliff and n<=11:
            print(n,"right face, darkened and persistent %",*streaks(a[3][n],b[3][n]))
        diff=np.abs(a[3][n]-b[3][n])
        crop=diff[:420,670:1060] if n<=11 else diff
        print(n,"fraction with luma change >=12",round(float(np.mean(crop>=12)),4))
    print("PASS approach probes and Divide, including sun, cloud and rain.",
          "Matched terrain and population." if cliff else "Different terrain and populations.")


if __name__=="__main__":
    if len(sys.argv)==2:
        read(Path(sys.argv[1]))
    else:
        compare(*map(Path,sys.argv[1:]))
