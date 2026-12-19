"""A41 vs A31. Only the proposed grade-safe 101s change.

Run at level 1 with Arbor 88f15d70 and the three Dense134 controls.
No extra midstory. The same release holdout coordinates establish
the reference reading for each eye before any difference is accepted.
"""
import csv
from pathlib import Path
import sys

import Enclosure as E

np=E.np


def sample(folder,world,alpha,out):
    from CheckBelt import steepest
    prefix=folder/(world+"Mixed")
    land=np.fromfile(str(prefix)+"Cm.bin","<i4").reshape(257,257)
    trees=E.Stand(str(prefix))
    initial=E.Stand(str(prefix)+"Preview")
    assert len(initial.rows)=={"Wildwood":473,"Corrie":378,"Ridge":494}[world]
    trees.keys=[E.model_key(row,True) for row in trees.rows]
    candidates=np.array([k for k,r in enumerate(trees.rows) if int(r["Form"])==101])
    x,y,z=trees.pos[candidates].T
    scale=np.asarray([float(trees.rows[k]["Scale"]) for k in candidates])
    assert np.allclose(E.ground(land,x,y),z,atol=1.e-9,rtol=0.)
    grade=steepest(.01*land,x,y,2.91*scale)
    eligible=scale*(2.17-2.91*np.maximum(0.,grade-.46))>=1.92
    for k in candidates[eligible]:
        module,slot=trees.keys[k]
        assert module=="Canopy"
        trees.keys[k]=("Underbough",slot)

    with (folder/"ReleaseCoverage.csv").open(newline="") as stream:
        sample_rows=[r for r in csv.DictReader(stream) if r["World"]==world and r["Stratum"]=="dense"]
    assert len(sample_rows)==32
    for r in sample_rows:
        eye=np.asarray([float(r[k]) for k in ("X","Y","GroundZ")])
        floor=E.screen(land,eye)
        pitch=(np.arange(E.N)-(E.N-1)*.5)*E.Pitch
        xg,yg=np.meshgrid(eye[0]+pitch,eye[1]+pitch)
        origin=E.ground(land,xg.ravel(),yg.ravel())+1.58-eye[2]
        top,depth=initial.cast(eye,alpha,origin,True)
        base,d=trees.cast(eye,alpha,origin,True)
        trial,h=trees.cast(eye,alpha,origin,False)
        d=np.minimum(depth,d)
        h=np.minimum(depth,h)
        before=(d<=20.)&(d<floor)
        after=(h<=20.)&(h<floor)
        assert before.mean()==float(r["At20"]) and (base|top).mean()==float(r["Top"])
        gain=after & ~before & (h>=5.)
        lost=before & ~after & (d>=5.)
        passing=(trees.d2(*eye[:2])[candidates[eligible]]<=400.).sum()
        out.writerow([world,*eye,len(scale),eligible.sum(),passing,(base|top).mean(),
                      (trial|top).mean(),before.mean(),after.mean(),gain.sum(),lost.sum(),
                      *(gain.sum(axis=1)),(after & ~before & (h<5.)).sum(),
                      (before & ~after & (d<5.)).sum()])


def main(arbor,folder):
    sys.path[:0]=[str(Path(arbor)/part) for part in
                  ("Tools/Verdant/Arbor","Tools","Tests/Verdant/Arbor")]
    import Branchlets
    alpha=np.frombuffer(Branchlets.build(),np.uint8).reshape(1024,1024,4)[:,:,3].astype(float)/255.
    E.validate(alpha)
    with open("UnderboughEyes.csv","x",newline="") as dst:
        out=csv.writer(dst)
        out.writerow("World,X,Y,GroundZ,Spruce,Eligible,Nearby20,Top,TopWith,At20,At20With,"
                     "Gain5to20,Loss5to20,Low,Eye,High,GainNear,LossNear".split(","))
        for place in ("Wildwood","Corrie","Ridge"):
            sample(Path(folder),place,alpha,out)
            dst.flush()


if __name__=="__main__":
    if not __debug__:
        raise RuntimeError("enable assertions")
    main(*sys.argv[1:])
