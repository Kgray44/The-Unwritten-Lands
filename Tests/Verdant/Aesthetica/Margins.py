"""Check real SaplingsA/MarginsA root positions and dry woodland coverage.

BankSurvey.cpp with /fp:precise, default plus /DVERDANT_CORRIES_SURVEY.
Crown and terrain inputs as in UnderstoryScale.py. The material estimate
uses the interpolated grade proxy and 3.5 mm width, with no streamed mip,
shadow, occlusion, rain or exposure model. Never moves a single plant.
"""
import argparse
from hashlib import sha256
from pathlib import Path
import re

import numpy as np

import BankScale
from FractureScale import Bake,read
from UnderstoryScale import CASES, LitterScale, field, ground, load, u

ROUTES = (("SaplingsA","845b1ddb","Rill204/BankA.bin",BankScale.DIGEST),
          ("MarginsA","996ef6ce","Rill232/BankA.bin",
           "4bccc33b4e04b9ed3497d9aafc86bb23c2dfab675606dce1eb184439ecc19fe1"))
NAMES = ("Fir","Hemlock","Rush","Bluejoint")
FORMS = ("Juvenile_CandleFir","Juvenile_BowHemlock","Wetland_SoftRush","Wetland_Bluejoint")


def positions(evidence,route):
    tag,digest = route[:2]
    src = evidence/("118-WildwoodWalk"+tag+".log")
    text = src.read_text(errors="replace")
    assert "VERDANT_SURFACES rock=MI_Gneiss soil=MI_Litter" in text
    prior = text.index("WILDWOOD_LITTER bound=1")
    for i,(name,form) in enumerate(zip(NAMES,FORMS)):
        shot = 16+i*2
        plant = text.index("REGION_PLANT mesh=SM_"+form+" ")
        pattern = "REGION_SITE name="+name+" digest="+digest+r" xyz=(\S+) target=(\S+)"
        match, = re.finditer(pattern,text)
        assert prior<plant<match.start()
        prior = text.index(f'Tracing Screenshot "ScreenShot{shot+1:05d}"',match.end())
        eye,aim = (np.fromstring(v,sep=",")*.01 for v in match.groups())
        pivot = aim-[0.,0.,.43 if name=="Bluejoint" else .26]
        assert abs(np.linalg.norm((pivot-eye)[:2])-1.46)<.0002
        f = (aim-eye)/np.linalg.norm(aim-eye)
        r = np.array([-f[1],f[0],0.])
        up = np.cross(f,r/np.linalg.norm(r))
        py = 359.5-640.*((pivot-eye)@up)/(np.tan(np.deg2rad(41.5))*((pivot-eye)@f))
        yield name,shot,pivot,py


def mantle(site,canopy,tilt,room,width,wet,mask):
    z,_,_,rock,_,deposit,nz,_,_,woods,gap,_ = site.T
    x,y,_,_,tx,_ = tilt
    needles,leaves,_,bare = canopy.T
    receive = u(.015,.18,room)*u(.35,.64,woods-.25*gap)
    receive *= (1.-u(.035,.10,1.-nz))*(1.-u(.08,.27,rock))
    receive *= (1.-u(.50,.52,deposit))*(1.-u(0.,.01,wet))
    receive *= (1.-u(0.,.05,mask))*u(3.86,4.42,z)*(1.-u(.018,.045,width))
    held = receive*u(.06,.50,needles+leaves)*(1.-bare)*np.clip(.78+.31*x-.22*y+.13*tx,.48,.90)
    return receive,held


def evaluate(grid,crown,xy,*,substrate=False):
    site = field(xy,grid)
    z,_,_,rock,_,deposit,nz,sand,delta,woods,gap,_ = site.T
    near = np.full(len(site),.0035)
    p = np.column_stack((xy,z))
    signals = ground(p,near)[1]
    x,y,a,b,_,_ = signals
    inland = u(1.38,3.86,z+1.75*(.65*x+.45*y+.28*a+.16*b))
    coast = (1.-inland)
    stone = 1.-u(.017,.063,delta)
    shell = u(.07,.93,sand+.23*x+.17*a+.08*b)
    beach = coast*shell*(1.-stone)
    stone += (1.-stone)*coast*(1.-shell)
    land = u(4.5,7.,z)
    grade = 1.-nz
    loose = np.maximum(u(.52,.86,deposit),.61*(1.-u(.14,.48,deposit)))*(1.-u(.27,.51,grade))
    apron = u(.085,.82,loose*(1.+.61*x-.38*y+.26*a))
    face = u(.20,.72,rock+.16*x+.09*y+.04*a+.34*u(.10,.37,grade))
    face *= u(.035,.165,grade)*(1.-.84*apron)*land
    bluff = u(.17,.38,grade)*(1.-apron)*u(1.18,2.38,z)*(1.-u(0.,.08,beach))
    wall = np.maximum(face,bluff)
    capacity = u(1.18,1.76,z)*inland*(1.-wall)*(1.-u(.08,.24,grade))
    old = capacity*(1.-stone)*(1.-land*apron)
    room = np.maximum(0.,capacity-old)
    canopy = LitterScale.bilinear(crown,xy*.5+256.)
    mask = np.maximum(wall,beach)
    wet = np.zeros_like(z)
    allowed,fraction = mantle(site,canopy,signals,room,near,wet,mask)
    hold = fraction*capacity
    new = old+hold*room
    assert np.all((0.<=old)&(old<=new)&(new<=capacity+1.e-7))
    if substrate:
        return new,stone,apron,mask,site,canopy
    protected = ((woods-.25*gap<=.35)|(grade>=.10)|(rock>=.27)|(deposit>=.52)
                 |(z<=3.86)|(mask>=.05)|(canopy[:,:2].sum(axis=1)<=.06))
    assert np.array_equal(new[protected],old[protected])
    for width,water in ((.0035,.01),(.045,0.),(.20,1.)):
        assert not np.any(mantle(site,canopy,signals,room,z*0.+width,z*0.+water,mask)[0])
    assert not np.any(mantle(site,canopy,signals,room*0.,near,wet,mask)[0])
    assert not np.any(mantle(site,canopy*0.,signals,room,near,wet,mask)[1])
    # A partly enabled layer cannot occlude the full apron.
    for mix in (0.,.03,.25,.5,.75,1.):
        held = mantle(site,canopy,signals,room*mix,near,wet,mask)[1]*capacity*mix
        assert np.all((held<=mix)&(held<=hold))
    return old,new,allowed,hold,land*apron,canopy


def chips(grid,xy,apron,held):
    # The two dry Drumlins windows only. Full signed coverage, sea zero,
    # no bank input. Approximate the footprint over the sloping plane.
    raw = (Bake.DEST/"F2/T_Shingle_ORH.tga").read_bytes()
    assert sha256(raw).hexdigest()=="f3f2ea16edc5c22d613cbec946d28cd9a059c12d8003ad4211680148df7ec2dd"
    mips = [np.frombuffer(raw,np.uint8,offset=18).reshape(1024,1024,3)[:,:,:1]/255.]
    for power in reversed(range(10)):
        n = 2**power
        mips.append(mips[-1].reshape(n,2,n,2,1).mean((1,3)))
    def chart(pos):
        z,nz,sand,delta = field(pos,grid)[:,[0,6,7,8]].T
        _,(x,y,a,b,_,_) = ground(np.column_stack((pos,z)),np.full(len(pos),.0035))
        # At Hemlock a small amount of shore potential remains, but
        # vertex rock excludes sand. Verify the actual maximum inputs.
        coast = 1.-u(1.38,3.86,z+1.75*(.65*x+.45*y+.28*a+.16*b))
        beach = coast*u(.07,.93,sand+.23*x+.17*a+.08*b)*u(.017,.063,delta)
        assert not np.any(beach) and (1.-nz).max()<.035
        uv = pos@np.array([[.96,.28],[-.28,.96]])/1.28
        uv += np.column_stack((.137*x+.042*y,.118*x-.031*y))
        return uv,u(-.25,.27,.72*x-.53*y+.24*a)
    uv,bar = chart(xy)
    dx,dy = [chart(xy+step)[0]-uv for step in ([.0035,0.],[0.,.0035])]
    high = np.clip(.22+2.55*(read(mips,uv,dx,dy,0)[0][:,0]-.5),0.,1.)
    def mix(share):
        zone = .88*apron*(.78+.22*bar)*(1.-share)
        return np.clip(zone*(.67+.28*bar+(.88*high-.21)*(1.-zone)),0.,1.)
    print("dry shingle weight at 3.5 mm, control and proposed",np.round([mix(0.).mean(),mix(held).mean()],4))
    # Keep the surface inputs fixed to isolate the residency crossfade.
    for size in (64.,128.,256.,2048.):
        resident = u(64.,256.,size)
        prev = mix(held*resident)
        for width in np.linspace(.005,.016,121):
            w = mix(held*resident*(1.-u(.005,.016,width)))
            assert abs(w-prev).max()<.013
            if size==64. or width>=.016:
                assert np.array_equal(w,mix(0.))
            prev = w


def aretes(directory):
    """Hold the original parent controls fixed and exchange accepted canopies."""
    root = Path(directory)
    controls = load(root/"Survey.bin","d93f56ed74a997f42d59f5a72ffee0ae7b0716610d83a24a50af2e729d9b6fc3",
                    (257,257,12),"<f4").astype(float)
    coarse = load(root/"Coarse.bin","375f16a33ccff1f0de9ffa79294032fc4bb74260c7f359060cfacbe1700d49c1",
                  (513,513,4),np.uint8)
    fine = load(root/"Fine.bin","93e512c7eb250b999aa6a3e854d8a698d1ef8fb6f8a7d6947cd4af48b71c6fee",
                (513,513,4),np.uint8)
    changed = coarse!=fine
    print("changed canopy texels and channels",np.count_nonzero(changed.any(axis=2)),changed.sum(axis=(0,1)))
    j,i = np.nonzero((controls[:,:,0]>0.)&(controls[:,:,1]>26.))
    xy = np.column_stack((4.*i-512.,4.*j-512.))
    prior,trial,offer,kept,_,_ = evaluate(controls,fine,xy)
    stale = evaluate(controls,coarse,xy)[1]
    print("dry nodes, changed >.01, new site fetch, new near atlas branches",
          len(xy),np.sum(trial-prior>.01),np.sum((prior==0.)&(offer>0.)),np.sum((prior==0.)&(kept>0.)))
    delta = abs(stale-trial)
    print("stale map errors >.01, maximum and location",np.sum(delta>.01),delta.max(),xy[delta.argmax()])
    assert 0<np.sum(delta>.01)<np.sum(trial-prior>.01)<len(xy)*.10


def main(evidence):
    for route,(name,cover,mesh,cd,gd,_) in zip(ROUTES,CASES):
        grid = load(mesh,gd,(257,257,12),"<f4").astype(float)
        crown = load(cover,cd,(513,513,4),np.uint8)
        banks = load(*route[2:],(209,465,4),"<f4").astype(float)
        for label,shot,pivot,py in positions(evidence,route):
            tree = label in NAMES[:2]
            center = pivot[None,:2]
            site = field(center,grid)[0]
            if tree:
                assert site[1]>26.
                floor = site[0]
            else:
                assert -32.<pivot[0]<84. and -76.<pivot[1]<-24.
                floor,gravel,wet,depth = BankScale.at(center,banks)[0]
                assert gravel==wet==0. and depth<0.
            err = (pivot[2]-floor)*1.e3
            print(name,label,shot,"pivot minus fitted floor mm, projected row",round(err,4),round(py,2))
            assert abs(err)<.10
            if not tree:
                continue
            y,x = np.mgrid[-30:31,-30:31]
            support = center+np.column_stack((x.ravel(),y.ravel()))*.01
            before,after,_,held,apron,parents = evaluate(grid,crown,support)
            print("60 cm window, layer before, after, dry apron input before, after, parent mass",
                  np.round([before.mean(),after.mean(),apron.mean(),(apron*(1.-held)).mean(),
                            parents[:,:2].sum(axis=1).mean()],4))
            if name=="Drumlins":
                assert (after-before).mean()>.25
                chips(grid,support,apron,held)
            else:
                assert (after-before).mean()<.08

        # Count possible additional dynamic work, not texture residency.
        j,i = np.nonzero((grid[:,:,0]>0.)&(grid[:,:,1]>26.))
        xy = np.column_stack((4.*i-512.,4.*j-512.))
        prior,trial,offer,kept,_,_ = evaluate(grid,crown,xy)
        print(name,len(i),"dry nodes, changed >.01, new site fetch, new near atlas branches",
              np.sum(trial-prior>.01),np.sum((prior==0.)&(offer>0.)),np.sum((prior==0.)&(kept>0.)))
        assert 0<np.sum(trial-prior>.01)<len(i)*.10


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("evidence",type=Path,help="Core Evidence directory")
    main(parser.parse_args().evidence)
