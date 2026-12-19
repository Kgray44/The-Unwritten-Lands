"""Compare V4's canopy proxy with Woodland.h's shade estimate on accepted stems.

Inputs are MixedWooda72f CSV exports, mesh surveys and three MixedA logs.
These are tests of dry floor shading inputs, not rendered shadow or closure.
"""
from argparse import ArgumentParser
from hashlib import sha256
from pathlib import Path
import re

import numpy as np
from EcotoneScale import CONTROLS, MIXED, load, u

TRIALS = (
    ("845b1ddb","2f28620e5b94821d","7a44f0a524e30890","22dc23bb97facbdc65c81907c3b8b27b18f2ed8acb1670d281c7118309684db9"),
    ("996ef6ce","bd81ec3a3c469280","e42f6a24afc9ca47","512570f2ca76188b2c930ed314ca6216c3f7ad79929e38890d36fdf93e700ca2"),
    ("cdc194a5","0e1d287073a85e52","e9206c1404374d35","ca028ef529c5cedd52d920e66171f5e0e3185122e1a0b1bacdd116e240f9983f"),
)


def shade(stems,x,y):
    # Woodland::Canopy::Read at dry 4 m nodes, using signed ascending IDs.
    # Crown radius is the actual exported Arbor CrownM times accepted scale.
    forms,sx,sy,crown = stems.T
    assert set(forms)<={101,102,103,201,202,203,301,302}
    age = np.where(forms==101,.73,np.where(np.isin(forms,[201,301]),.19,1.))
    density = np.select([forms==103,forms<200,forms==302],[.49,.89,.69],default=.81)
    values = []
    for a,b in zip(x,y):
        squared = (sx-a)**2+(sy-b)**2
        inside = squared<64.
        r2 = crown[inside]**2
        intercept = 1.-u(.04*r2,1.56*r2,squared[inside])
        values.append(1.-np.prod(1.-intercept*age[inside]*density[inside]))
    return np.asarray(values)


def shelter(n,l,m,d,moisture):
    caught = .86*u(.09,.77,n+.83*l+.08*d)
    bed = u(.13,.84,m)*u(0.,.36,n+l)
    return caught+.57*u(.19,.59,moisture)*(bed-caught)


def compare(folder,logs):
    for case,pin,trial in zip(CONTROLS,MIXED,TRIALS):
        name,_,grid,_,digest = case
        terrain_id,signature,snapshot,trees = trial
        terrain = load(grid,digest,(257,257,12),"<f4")
        raster = load(folder/(name+"MixedCanopy.rgba"),pin,(513,513,4),np.uint8)
        csv = folder/(name+"Mixed.csv")
        assert sha256(csv.read_bytes()).hexdigest()==trees
        rows = np.loadtxt(csv,delimiter=",",skiprows=1,usecols=(0,1,2,3,12))
        assert (np.diff(rows[:,0])>0.).all()
        if logs:
            log = (logs/("118-"+name+"WalkMixedA.log")).read_text(errors="replace")
            run = re.search(f"WILDWOOD_FOREST digest=(\\w+) trees={len(rows)} .+ ids={signature} ",log)
            assert run
            anchor = log.index("WILDWOOD_LITTER building=1 digest="+run[1]+" snapshot="+snapshot,run.end())
            assert "VERDANT_SURFACES rock=MI_Gneiss soil=MI_Mulch" in log[run.end():anchor]
            assert "WILDWOOD_LITTER bound=1" in log[anchor:].split("WILDWOOD_LITTER building=",2)[1]
        for tag,points in (("walk",np.mgrid[125:132,128:145]),("off",np.mgrid[8:249:4,8:249:4]),
                           ("held",np.mgrid[10:249:4,10:249:4])):
            j,i = points.reshape(2,-1)
            ground = terrain[j,i]
            keep = (ground[:,0]>4.5)&(ground[:,1]>26.)
            if tag!="walk":
                keep &= abs(j-128)>12
            j,i = j[keep],i[keep]
            estimate = shade(rows[:,1:],4.*i-512.,4.*j-512.)
            n,l,m,d = raster[j*2,i*2].T/255.
            old = u(.024,.46,n+l)*(.32+.68*m)
            proxy = shelter(n,l,m,d,terrain[j,i,4])
            assert np.all(proxy[n+l==0.]==0.)
            assert abs(estimate-proxy).mean()<abs(estimate-old).mean()
            assert proxy[estimate==0.].mean()<old[estimate==0.].mean()
            # Estimate maximum possible cavity response before hollow, masks
            # and the solar factor. Keep all empty or bare observations.
            bound = .09*.875*abs(estimate-proxy)
            print(name,tag,len(i),"shade/proxy means, old/new MAE, p95 AO delta bound, no shade",
                  np.round([estimate.mean(),proxy.mean(),abs(estimate-old).mean(),abs(estimate-proxy).mean(),
                            np.percentile(bound,95),np.mean(estimate==0.)],4))
            assert np.all((0.<=estimate)&(estimate<=1.))


if __name__=="__main__":
    args = ArgumentParser(description=__doc__)
    args.add_argument("archive",type=Path)
    args.add_argument("--logs",type=Path)
    parsed = args.parse_args()
    compare(parsed.archive,parsed.logs)
