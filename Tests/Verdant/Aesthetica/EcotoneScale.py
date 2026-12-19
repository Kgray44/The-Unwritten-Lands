"""Dry response at original 4 m nodes and over the same floor with Belt parents.

Optionally specify the Biosphere --belt or --mixed raster directory.
Use only near, full-weight soil for the pigment and read-count comparison.
The inset excludes bank, cliff, sand, scree and partial alpha transitions.
A second calculation uses mean noise at a broad footprint beyond near relief.
No fitting, PBR lighting, BC encoding, occlusion, post, mips or GPU timings.
"""
import argparse
from hashlib import sha256
import json
from pathlib import Path

import numpy as np

from UnderstoryScale import CASES, LitterScale, load
from CatchmentScale import Bake, Y, blend, ground, sat, soil, u
from Tools.Verdant.Aesthetica import Ecotone

# CatchmentSurvey.cpp and LitterField.cpp. The Ridge control uses coarse
# Aretes, without nested terrain or changes from the later Cuesta study.
CONTROLS = (
    ("Wildwood",*CASES[0][1:5]),
    ("Corrie",*CASES[1][1:5]),
    ("Ridge","Aretes09ddb4ae/Coarse.bin","Aretes09ddb4ae/Survey.bin",
     "375f16a33ccff1f0de9ffa79294032fc4bb74260c7f359060cfacbe1700d49c1",
     "d93f56ed74a997f42d59f5a72ffee0ae7b0716610d83a24a50af2e729d9b6fc3"),
)
# 5f2e1d11 + c645d318. Never silently substitute a different population.
BELT = ("62c22f9e0c28f10dca7aba7bfef9890cc26abc0ad382ada1f7d9097422b2ddde",
        "32105eeb4dabef65e3cb803404f8e345cbc185e517ec8ec50438d7b189c77de4",
        "24e0aa8132654f1e509b0783b73aeda5ee018a6a5a77edf466acc336d932e619")


# 488b3c1f mixed form trial, same 4 m heights and 513 x 513 samples.
MIXED = ("a22532b08ecb7d19fcc2178861591175ad83e8f93f7b66c87c75f1ea78b505cd",
         "3461bee3d4b063cd47877f390a82d02cfabd210d0c084eb0ab51ab8f4132468e",
         "28f11188cc729842d892dada6b0d7ec782b65a57dd133f1e2bbb3c3ba0e90dff")


def atlas(channel):
    name = "T_Litter_"+channel+".tga"
    spec = json.loads(Path(Bake.__file__).with_name("Litter.json").read_text())
    return load("Litter/"+name,spec["files"][name]["sha256"],(-1,),np.uint8)[18:].reshape(
        2048,2048,4)[:,:,[2,1,0,3]]


def dry(z,disturbance,stone=0.,apron=0.,water=0.,mask=0.):
    return (u(4.5,7.,z)*(1.-stone)*(1.-apron)*(1.-u(0.,.01,water))*
            (1.-u(0.,.05,mask))*(1.-u(.12,.57,disturbance)))


def response(base,canopy,wind,damp,opening,rock,noise,basin,weight,near):
    red,green,blue,_ = canopy.T
    drop = u(.018,.58,red+green)
    fir = red/np.maximum(.09,red+green)
    growth = u(.08,.80,.34+.59*damp+.17*opening-.22*wind-.18*rock+.53*noise)
    wood = u(.024,.46,(red+green)*(1.+.53*noise))
    moss = u(.13,.71,blue+.29*damp-.15*wind+.46*noise-.38*basin)*(.19+.73*wood)
    meadow = blend([.082,.081,.035],[.039,.096,.030],growth)
    mould = blend([.088,.058,.026],[.052,.040,.023],fir)
    felt = blend([.040,.094,.026],[.026,.064,.030],fir)
    target = blend(blend(meadow,mould,wood),felt,moss)
    value = np.clip(.23+10.*(base@Y),.35,1.64)
    raised = near*u(.045,.225,basin)
    gain = weight*(.84+wood*(.20*moss-.15))*(1.-raised*(.31+.44*drop))
    result = blend(base,target*value[:,None],gain)
    assert np.all((gain>=0.)&(gain<=.875))
    assert np.all((result>0.)&(result<1.))
    return result


def limits():
    assert dry(7.,0.)==1.
    for k in ("stone","apron","water","mask"):
        assert dry(7.,0.,**{k:1.})==0.
    assert dry(4.5,0.)==dry(8.,.57)==0.
    # Identical incident light, source colour, grade and substrate.
    a = np.array([[0.,0.,0.,0.]]*3+[[.61,0.,.1,0.],[0.,.61,.1,0.],[0.,.61,.85,0.]])
    base = np.full((6,3),.073)
    args = (base,a,np.array([0.,0.,1.,0.,0.,0.]),np.array([.0,.84,.84,.6,.6,.6]),
            .2,.08,0.,0.)
    assert np.array_equal(response(*args,0.,0.),base)
    b = response(*args,1.,0.)
    assert b[1,0]<b[2,0]<b[0,0] and b[1,1]>b[1,0]
    assert b[3,0]<b[4,0] and b[5,1]>b[4,1] and b[5,1]>b[5,0]


def broad(site,canopy,wind,room):
    # Mean filtered noise at width >= .121 m. No near colour or relief.
    zeros = np.zeros(len(site))
    roots,peat,damp,_,silt,turf,litter,gaps = soil(site,[zeros]*6)
    needles,leaves,moss,bare = canopy.T
    drop = u(.018,.58,needles+leaves)
    duff = blend(litter,[.046,.066,.024],u(.25,.78,damp*(.37+.52*peat)))
    bulk = blend(silt,blend(turf,duff,peat),roots)
    autumn = blend([.082,.048,.021],[.130,.074,.032],leaves/np.maximum(.001,needles+leaves))
    floor = blend(turf,autumn,sat(.31*peat+drop-.28*bare))
    floor = blend(floor,[.051,.067,.025],.47*sat(.26*damp+.88*moss))
    before = blend(bulk,blend(floor,silt,bare),.28+.59*drop)
    after = response(before,canopy,wind,damp,gaps,site[:,3],0.,0.,room,0.)
    return before,after


def compare(terrain,cover,maps,coords):
    j,i = coords
    data = terrain[j,i]
    valid = ((data[:,0]>5.6)&(data[:,1]>26.)&(data[:,8]>.063)&
             (data[:,6]>.965)&(data[:,5]>=.48)&(data[:,5]<=.52))
    j,i = j[valid],i[valid]
    site = data[valid].astype(float)
    z,_,_,bed,_,_,_,_,_,woods,meadow,_ = site.T
    p = np.column_stack((4.*i-512.,4.*j-512.))
    canopy = cover[2*j,2*i]/255.
    room = dry(z,canopy[:,3])
    dx = (terrain[j,i+1,0]-terrain[j,i-1,0])/8.
    wind = u(.16,.61,.2+.41*u(12.,103.,z)-.15*dx)
    signals = ground(np.column_stack((p,z)),np.full(len(z),.000875))[1]
    x,y,f,w,tilt,_ = signals
    assert np.all(z+1.75*(.65*x+.45*y+.28*f+.16*w)>3.86)
    noise = .54*x-.35*y+.32*tilt+.18*f
    tone = np.clip(1.+.45*x-.33*y+.24*tilt,.66,1.42)
    _,_,damp,_,_,_,_,gaps = soil(site,signals)
    h = np.column_stack((woods,meadow,damp,np.ones_like(z)))
    old,old_mass,old_cost = LitterScale.replay(cover,*maps,p,h)
    new,new_mass,new_cost = LitterScale.replay(cover,*maps,p,h,room)
    assert np.array_equal(old_mass[:,1:3]>0.,new_mass[:,1:3]>0.)
    assert np.all(new_mass[:,0]>=old_mass[:,0]-1.e-7)
    assert np.all(new_mass[:,3]<=old_mass[:,3]+1.e-7)
    extra = new_cost-old_cost
    assert np.all((abs(extra)<=6)&(extra%2==0.))
    assert np.all(extra[room==1.]<=0.)
    assert np.array_equal(old[room==0.],new[room==0.])
    before = old[:,:3]*tone[:,None]
    after = response(new[:,:3]*tone[:,None],canopy,wind,damp,gaps,bed,noise,1.5*new[:,3],room,1.)
    far = broad(site,canopy,wind,room)
    print(len(z),"sites. Thatch",old_mass[:,0].mean().round(3),"to",new_mass[:,0].mean().round(3),
          "atlas read change mean/min/max/increased",round(extra.mean(),3),extra.min(),extra.max(),sum(extra>0.))
    print("near, broad RGB means",np.array([v.mean(axis=0) for v in (before,after,*far)]).round(4).tolist())
    return before,after,canopy


def study(belt,mixed):
    limits()
    src = Bake.DEST.parents[3]/"Content/UnwrittenLands/Verdant/Aesthetica/Mulch/M_Mulch.uasset"
    body, = [x.decode("ascii") for x in src.read_bytes().split(b"\0") if b"float vkMat" in x]
    code = Ecotone.derive(body)
    assert sha256(code.encode()).hexdigest()=="995aad0e9a6167bbe3a8d9bd54653d84ccf5bcdef5507eb17bce13f4c578e5fd"
    assert body.count(".Sample")==code.count(".Sample")==26
    maps = atlas("Pigment"),atlas("Field")
    walk = np.mgrid[125:132,128:145].reshape(2,-1)
    rest = np.mgrid[8:249:4,8:249:4].reshape(2,-1)
    rest = rest[:,(abs(rest[0]-128)>3)|(rest[1]<128)|(rest[1]>144)]
    for case,digest,mix in zip(CONTROLS,BELT,MIXED):
        name,cfile,gfile,csha,gsha = case
        grid = load(gfile,gsha,(257,257,12),"<f4")
        fields = [("control",load(cfile,csha,(513,513,4),np.uint8))]
        if belt is not None:
            fields.append(("slope",load(belt/(name+"Canopy.rgba"),digest,(513,513,4),np.uint8)))
        if mixed is not None:
            for suffix in ("Cm.bin","MixedCm.bin"):
                cm = np.fromfile(mixed/(name+suffix),dtype="<i4").reshape(257,257)
                assert np.array_equal(np.rint(100.*grid[:,:,0]),cm)
            fields.append(("mixed",load(mixed/(name+"MixedCanopy.rgba"),mix,(513,513,4),np.uint8)))
        for label,cover in fields:
            pts = cover[2*walk[0],2*walk[1]]/255.
            print(name,label,"walk RGBA",pts.mean(axis=0).round(4),
                  "low litter",sum(pts[:,:2].sum(axis=1)<.05),"/",len(pts))
            before,after,c = compare(grid,cover,maps,walk)
            gap = c[:,:2].sum(axis=1)<.05
            assert gap.any() and after[gap,1].mean()>after[gap,0].mean()
            compare(grid,cover,maps,rest)


if __name__=="__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--belt",type=Path)
    parser.add_argument("--mixed",type=Path)
    args = parser.parse_args()
    study(args.belt,args.mixed)
