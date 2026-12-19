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


def transects(name,terrain,raster,stems,sun=None):
    """Compare the installed 2 m grid scale to exact crowns between texels.

    Keep the signed 4 m terrain split and masks. Reconstruct just the R
    channel of Biosphere's optional second layer, directly from its parents.
    A supplied native fixture must agree with all sampled R bytes.
    """
    from Margins import evaluate
    from EcotoneScale import dry
    from CatchmentScale import field
    x = np.arange(.125,64.,.25)
    walk = np.column_stack((x,.41*np.sin(.29*x+.3)))
    centre = {"Wildwood":(-216,-76),"Corrie":(-28,-268),"Ridge":(-168,108)}[name]
    moss = np.column_stack((.8*x-25.6,.61*x-19.52))+centre
    rng = np.random.default_rng(5409)
    off = rng.uniform(-482.,482.,(1536,2))
    for label,xy in (("approach",walk),("V09",moss),("random",off[abs(off[:,1])>48.])):
        site = field(xy,terrain)
        xy = xy[(site[:,0]>4.5)&(site[:,1]>26.)]
        uv = .5*xy+256.
        ij = np.floor(uv).astype(int)
        cells = ij[:,None,:]+np.array([[0,0],[1,0],[0,1],[1,1]])
        nodes,lookup = np.unique(cells.reshape(-1,2),axis=0,return_inverse=True)
        p = 2.*nodes-512.
        exact = shade(stems,*xy.T)
        at_nodes = shade(stems,*p.T)
        at_nodes[field(p,terrain)[:,0]<=0.] = 0.
        codes = (at_nodes*255.+.5).astype(np.uint8)
        if sun is not None:
            supplied = sun[nodes[:,1],nodes[:,0],0]
            assert np.array_equal(supplied,codes), (name,label,"V3 shade registration")
        dx,dy = (uv-ij).T
        values = codes[lookup].reshape(-1,4)/255.
        grid = ((1.-dy)*((1.-dx)*values[:,0]+dx*values[:,1])
                +dy*((1.-dx)*values[:,2]+dx*values[:,3]))
        layer,stone,_,mask,s,c = evaluate(terrain,raster,xy,substrate=True)
        weight = layer*dry(s[:,0],c[:,3],stone,u(.52,.86,s[:,5]),0.,mask)
        proxy = shelter(*c.T,s[:,4])
        assert weight.sum()>0. and np.all((grid>=0.)&(grid<=1.))
        # Only the direct shelter term in local AO, exclusive of moisture
        # feedback through pigment, decomposition and roughness.
        direct = .09*.875*weight*abs(grid-proxy)
        print(name,label,len(xy),"mean eligibility, weighted MAE proxy/grid, direct AO bound p95/max",
              np.round([weight.mean(),np.average(abs(proxy-exact),weights=weight),
                        np.average(abs(grid-exact),weights=weight),np.percentile(direct,95),direct.max()],5))


# 2e74f668, precise Biosphere Canopy2e74 companion textures.
SUN = {
    "Wildwood":"ebebaff811017bb15a304f9390cd37129320de20d6fe3a567adf7c7d19ca5dfe",
    "Corrie":"a2c8089fff0d4f9b03022460f788565f3deff0aab7a15b75a5f4322fdb86032d",
    "Ridge":"44e07634c28d797c07c45467162a7daa5eb7e9ac0517aa8d4f7765f27419a59b",
}


def check_shade(name,terrain,raster,stems,sun):
    """Scatter accepted crowns directly onto the 2 m grid in bounded batches."""
    cm = np.rint(terrain[:,:,0]*100.).astype(np.int32)
    heights = np.empty((513,513),dtype=np.int32)
    heights[::2,::2] = 2*cm
    heights[1::2,::2] = cm[1:]+cm[:-1]
    heights[::2,1::2] = cm[:,:-1]+cm[:,1:]
    heights[1::2,1::2] = cm[1:,:-1]+cm[:-1,1:]
    light = np.ones(heights.shape)
    di,dj = np.mgrid[-4:5,-4:5].reshape(2,-1)
    for first in range(0,len(stems),256):
        form,x,y,r = stems[first:first+256].T[:,:,None]
        i = np.floor(x*.5+256).astype(int)+di
        j = np.floor(y*.5+256).astype(int)+dj
        sq = (2*i-512.-x)**2+(2*j-512.-y)**2
        keep = (sq<64.)&(i>=0)&(j>=0)&(i<513)&(j<513)
        age = np.where(form==101,.73,np.where((form==201)|(form==301),.19,1.))
        opacity = np.select([form==103,form<200,form==302],[.49,.89,.69],default=.81)
        absorbed = age*opacity*(1.-u(.04*r*r,1.56*r*r,sq))
        np.multiply.at(light,(j[keep],i[keep]),1.-absorbed[keep])
    expected = np.where(heights>0,(1.-light)*255.+.5,0.).astype(np.uint8)
    assert np.array_equal(sun[:,:,0],expected)
    assert not np.any(sun[heights<=0])
    # Secondary bounds from Woodland::Read and byte rounding. Sun exposure
    # includes orientation. Moss attenuates the maximum possible lichen signal.
    sunlight = sun[:,:,1].astype(float)
    upper = light*1.10*255.+.5
    lower = light*.64*255.-.5
    assert np.all((sunlight<=upper)&((heights<=0)|(sunlight>=lower)))
    assert np.all(sun[:,:,2]<=256.-.71*raster[:,:,2])
    print(name,"native V3 shade matches",expected.size,"above sea level",np.count_nonzero(heights>0))


def sun_fixture(folder,name,pin):
    """Require both companion layers from the same precise forest export."""
    companion = folder/(name+"MixedCanopy.rgba")
    assert sha256(companion.read_bytes()).hexdigest()==pin
    source = folder/(name+"MixedSun.rgba")
    assert source.stat().st_size==513*513*4
    data = source.read_bytes()
    assert sha256(data).hexdigest()==SUN[name]
    return np.frombuffer(data,dtype=np.uint8).reshape(513,513,4)


def compare(folder,logs,probe=False,sun=None):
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
            assert run and run[1]==terrain_id
            anchor = log.index("WILDWOOD_LITTER building=1 digest="+run[1]+" snapshot="+snapshot,run.end())
            assert "VERDANT_SURFACES rock=MI_Gneiss soil=MI_Mulch" in log[run.end():anchor]
            assert "WILDWOOD_LITTER bound=1" in log[anchor:].split("WILDWOOD_LITTER building=",2)[1]
        if probe or sun is not None:
            layer = None if sun is None else sun_fixture(sun,name,pin)
            if layer is not None:
                check_shade(name,terrain,raster,rows[:,1:],layer)
            transects(name,terrain,raster,rows[:,1:],layer)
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
    args.add_argument("--transects",action="store_true",help="Reconstruct V3 shade at 2 m spacing.")
    args.add_argument("--sun",type=Path,help="Check the paired V3 MixedSun export against surveyed nodes.")
    parsed = args.parse_args()
    compare(parsed.archive,parsed.logs,parsed.transects,parsed.sun)
