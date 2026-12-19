"""Static A31 plus A35 before and after the fresh community release.

Run beside Dense134 outputs. Arguments are the A35 Arbor tree, the
unchanged W/C Survey133B control folder and the 206-part Ridge control.
Neither these observations nor their selection feed back into growth.
"""
from collections import Counter
import csv
from pathlib import Path
import sys

import Enclosure as E

np = E.np


def rights(prefix,control):
    def read(folder):
        with open(folder/(prefix+"PreviewBounds.csv"),newline="") as inp:
            rows=list(csv.DictReader(inp))
        lower={}
        prefix_rows=[]
        for r in rows:
            kind=r["Kind"]
            if kind in ("initial","event","A32"):
                prefix_rows.append(r)
            else:
                assert r["Id"] not in lower
                lower[r["Id"]]=r
        return prefix_rows,lower
    old,a=read(control)
    new,b=read(Path("."))
    assert new[:len(old)]==old and all(r["Kind"]=="A32" for r in new[len(old):])
    assert (control/(prefix+"Preview.csv")).read_bytes()==Path(prefix+"Preview.csv").read_bytes()
    kept={k for k,v in a.items() if v["Realized"]=="1"}
    held={k for k,v in b.items() if v["Realized"]=="1"}
    shifted=sum(a[k]!=b[k] for k in kept&held)
    print(prefix,"fixed",len(old),"new",len(new)-len(old),"lower",len(kept),len(held),
          "lost",len(kept-held),"gained",len(held-kept),"shifted",shifted,
          "lostKinds",dict(Counter(a[k]["Kind"] for k in kept-held)),flush=True)


def measure(world,alpha,control,out):
    prefix=world+"Mixed"
    rights(prefix,control)
    land=np.fromfile(prefix+"Cm.bin","<i4").reshape(257,257)
    trees,first,more=(E.Stand(prefix+s) for s in ("","Preview","DenseOnly"))
    with open(prefix+"Holdout.csv",newline="") as src:
        sample=list(csv.DictReader(src))
    pitch=(np.arange(E.N)-(E.N-1)*.5)*E.Pitch
    for p in sample:
        eye=np.array([float(p[k]) for k in ("X","Y","GroundZ")])
        assert abs(E.ground(land,*eye[:2])-eye[2])<1.e-7
        floor=E.screen(land,eye)
        x,y=np.meshgrid(pitch+eye[0],pitch+eye[1])
        origin=E.ground(land,x.ravel(),y.ravel())+1.58-eye[2]
        a,adult=trees.cast(eye,alpha,origin,True)
        b,mid=first.cast(eye,alpha,origin,True)
        c,added=more.cast(eye,alpha,origin,True)
        baseline=np.minimum(adult,mid)
        final=np.minimum(baseline,added)
        def count(d,r):
            return ((d<floor)&(d<=r)).mean()
        first_hit=(added<floor)&(added<baseline)&(added>=5.)&(added<=20.)
        new=first_hit&~((baseline<floor)&(baseline<=20.))
        close=more.d2(*eye[:2])
        n=int(np.sum(close<=400.))
        nearest=float(np.sqrt(close.min()))
        row=[(a|b).mean(),(a|b|c).mean(),count(baseline,5.),count(final,5.),
             count(baseline,10.),count(final,10.),count(baseline,20.),count(final,20.),
             first_hit.mean(),new.mean(),np.isfinite(floor).mean()]
        assert all(row[i+1]>=row[i] for i in range(0,8,2))
        out.writerow([world,p["Stratum"],*eye,p["Closure"],p["Density"],p["Adults"],n,nearest,*row])


def main(arbor,controls,ridge):
    sys.path[:0]=[str(Path(arbor)/p) for p in
                  ("Tools/Verdant/Arbor","Tools","Tests/Verdant/Arbor")]
    import Branchlets
    alpha=np.frombuffer(Branchlets.build(),np.uint8).reshape(1024,1024,4)[:,:,3].astype(float)/255.
    E.validate(alpha)
    for name,n in (("Steeple",3562),("Curtain",2644),("Gilded",1847)):
        assert len(E.geometry("Layered",name)[0])==n
    with open("ReleaseCoverage.csv","x",newline="") as dst:
        out=csv.writer(dst)
        out.writerow("World,Stratum,X,Y,GroundZ,Closure,Density,Adults,Extra20,Nearest,"
                     "Top,TopWith,At5,At5With,At10,At10With,At20,At20With,First5to20,New5to20,Terrain".split(","))
        for island in ("Wildwood","Corrie","Ridge"):
            measure(island,alpha,Path(ridge if island=="Ridge" else controls),out)
            dst.flush()


if __name__=="__main__":
    if not __debug__:
        raise RuntimeError("enable assertions")
    main(*sys.argv[1:])
