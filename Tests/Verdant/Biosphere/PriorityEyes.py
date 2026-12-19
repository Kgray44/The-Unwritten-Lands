"""Compare the same community selector under fixed and tentative herb priority.

Run beside the Priority135 outputs. Inputs are Arbor's matching source,
Dense134 (held-out eyes), Survey133B and the corrected Ridge control.
"""
import csv
from pathlib import Path
import sys

import Enclosure as E

np = E.np


def read(path):
    with open(path,newline="") as src:
        return list(csv.DictReader(src))


def compare(prefix,control):
    previous=read(control/(prefix+"PreviewBounds.csv"))
    current=read(prefix+"PreviewBounds.csv")
    declined=read(prefix+"Unselected.csv")
    omit={int(q["Ordinal"]) for q in declined}
    assert len(omit)==len(declined)
    for r in declined:
        old=previous[int(r["Ordinal"])]
        assert old["Kind"]=="initial" and all(r[k]==old[k] for k in ("X","Y","RadiusM"))
        assert int(r["Slot"]) in {5,6,13,14,15,16,*range(31,43),47,48}
    protected=[p for i,p in enumerate(previous) if i not in omit and p["Kind"] in ("initial","A32","event")]
    assert current[:len(protected)]==protected
    assert (control/(prefix+"Preview.csv")).read_bytes()==Path(prefix+"Preview.csv").read_bytes()
    def realized(table):
        return {r["Id"]:r for r in table if r["Kind"] not in ("event","initial","A32") and r["Realized"]=="1"}
    a,b=realized(previous),realized(current)
    for table,groups in ((previous,a),(current,b)):
        assert len(groups)==sum(r["Realized"]=="1" and r["Kind"] not in ("event","initial","A32") for r in table)
    shifted=sum(a[k]!=b[k] for k in a.keys()&b.keys())
    return len(a)-len(b),len(a.keys()-b.keys()),len(b.keys()-a.keys()),shifted


def run(world,old,control,alpha,out):
    prefix=world+"Mixed"
    churn=compare(prefix,control)
    assert (old/(prefix+"Holdout.csv")).read_bytes()==Path(prefix+"Holdout.csv").read_bytes()
    baseline=[r for r in read(old/"ReleaseCoverage.csv") if r["World"]==world]
    samples=read(prefix+"Holdout.csv")
    assert len(samples)==len(baseline)==88
    land=np.fromfile(prefix+"Cm.bin","<i4").reshape(257,257)
    adult,leaders,hard,new=(E.Stand(prefix+suffix) for suffix in ("","Preview","Hard","DenseOnly"))
    pitch=(np.arange(E.N)-(E.N-1)*.5)*E.Pitch
    for p,reference in zip(samples,baseline):
        eye=np.array([float(p[k]) for k in ("X","Y","GroundZ")])
        assert all(float(reference[k])==float(p[k]) for k in ("X","Y","GroundZ"))
        x,y=np.meshgrid(pitch+eye[0],pitch+eye[1])
        origin=E.ground(land,x.ravel(),y.ravel())+1.58-eye[2]
        floor=E.screen(land,eye)
        a,u=adult.cast(eye,alpha,origin,True)
        b,v=leaders.cast(eye,alpha,origin,True)
        h,i=hard.cast(eye,alpha,origin,True)
        c,j=new.cast(eye,alpha,origin,True)
        control_depth=np.minimum(u,v)
        def rays(arr):
            return (arr<floor)&(arr<=20.)
        before=rays(control_depth)
        once=rays(np.minimum(control_depth,i))
        twice=rays(np.minimum(control_depth,j))
        assert before.mean()==float(reference["At20"]) and (a|b).mean()==float(reference["Top"])
        assert not (before & ~(once & twice)).any()
        first=(j<floor)&(j<control_depth)&(j>=5.)&(j<=20.)
        gained=first & ~before
        change=((twice & ~once)&(j>=5.)).mean()
        loss=((once & ~twice)&(i>=5.)).mean()
        d=new.d2(*eye[:2])
        out.writerow([world,p["Stratum"],*eye,*churn,int((d<=400.).sum()),np.sqrt(d.min()),
                      (a|b).mean(),(a|b|h).mean(),(a|b|c).mean(),before.mean(),once.mean(),twice.mean(),
                      first.mean(),gained.mean(),change,loss])


def main(arbor,old,controls,ridge):
    sys.path[:0]=[str(Path(arbor)/part) for part in
                  ("Tools/Verdant/Arbor","Tools","Tests/Verdant/Arbor")]
    import Branchlets
    alpha=np.frombuffer(Branchlets.build(),np.uint8).reshape(1024,1024,4)[:,:,3].astype(float)/255.
    E.validate(alpha)
    with open("PriorityEyes.csv","x",newline="") as dst:
        out=csv.writer(dst)
        out.writerow("World,Stratum,X,Y,GroundZ,LowerNetLoss,Dropped,Added,Shifted,Extra20,Nearest,"
                     "Top,TopHard,TopWith,At20,At20Hard,At20With,First5to20,New5to20,GainVsHard,LossVsHard".split(","))
        for place in ("Wildwood","Corrie","Ridge"):
            run(place,Path(old),Path(ridge if place=="Ridge" else controls),alpha,out)
            dst.flush()


if __name__=="__main__":
    if not __debug__:
        raise RuntimeError("enable assertions")
    main(*sys.argv[1:])
