"""Replay small, deterministic square-metre plots outside all BookRoutes.

The canopy and terrain inputs are pinned by EcotoneScale. Use the raw atlas
at full resolution. No camera, light, residency or compression is simulated.
Check the grazing footprint separately so new work cannot be hidden in a
near-average metric. Coordinates are for Core's subsequent V09 inspection.
"""
from argparse import ArgumentParser
from hashlib import sha256
from pathlib import Path

import numpy as np

from EcotoneScale import CONTROLS, MIXED, atlas, dry, load
from CatchmentScale import Bake, Y, blend, field, ground, sat, soil, u
from LitterScale import bilinear, replay
from FloorShade import shelter as shade_proxy, sun_fixture
from Tools.Verdant.Aesthetica import ForestFloor


def footprints():
    # One 1280-wide 90 degree horizontal view, standing over level earth.
    # Width and length of a pixel footprint along a central ground ray.
    horizontal = np.linspace(1.,7.,601)
    minor = horizontal/640.
    major = horizontal**2/(640.*1.65)
    longer = np.maximum(minor,major)
    effective = np.sqrt(np.maximum(.36*(minor**2+major**2),minor*major))
    before,after = (1.-u(.005,.016,d) for d in (longer,effective))
    assert np.all(after>=before)
    assert np.max(longer[after>0.])<32*.84/960.
    assert np.max(abs(np.diff(after)))<.025
    # Include a diagonal skim where both screen gradients run down the
    # same world direction. The old per-derivative bound missed this case.
    a,b,angle = np.meshgrid(np.linspace(0.,.04,45),np.linspace(0.,.04,45),np.linspace(0.,np.pi,21))
    area = a*b*abs(np.sin(angle))
    trace = a*a+b*b
    longest = np.sqrt(.5*(trace+np.sqrt(np.maximum(0.,trace*trace-4.*area*area))))
    first = np.maximum(.60*np.maximum(a,b),np.sqrt(area))
    safe = np.sqrt(np.maximum(.36*trace,area))
    assert np.any((first<.016)&(longest>=.028))
    assert np.all(longest[safe<.016]<.028)
    assert np.all(safe<=np.maximum(a,b)+1.e-12)
    print("diagonal probes, peak footprint m",longest.size,longest[safe<.016].max())
    print("near > .5 m, newly active near samples",horizontal[before>.5][-1],
          horizontal[after>.5][-1],sum((before==0.)&(after>0.)))


def tint(site,c,signals,pack,wind,room,climate=None):
    n,l,m,d = c.T
    x,y,f,w,tx,ty = signals
    _,_,damp,_,_,_,_,gap = soil(site,signals)
    patch = .54*x-.35*y+.32*tx+.18*f
    wood = u(.024,.46,(n+l)*(1.+.53*patch))
    fir = n/np.maximum(.09,n+l)
    if climate is None:
        shelter = shade_proxy(n,l,m,d,site[:,4])
        lichen = site[:,3]*(1.-m)*(.3+.44*wind)
        renewal = wood*(1.-wood)*2.
    else:
        # Optional offline sensitivity only. Leave sun to the renderer.
        shelter,_,lichen,renewal = climate.T
    growth = u(.08,.80,.30+.57*damp+.17*gap+.17*renewal
               -.22*wind-.18*site[:,3]+.53*patch)
    detail = .33*f+.30*w+.45*ty
    basin = 1.5*pack[:,3]
    raised = u(.045,.225,basin)
    hollow = u(.18,.75,.36+.35*patch+.61*detail-.96*basin)
    dew = sat(.67*damp+.33*m+.13*shelter)
    colony = u(.16,.73,m+.24*dew-.15*wind+.41*patch+.26*detail+.18*hollow-.39*basin)
    moss = colony*(.19+.73*wood)*(1.-.57*raised)
    rot = wood*dew*hollow*(1.-raised)
    crust = lichen*u(.36,.64,.38+detail+.35*patch)*(1.-moss)*(1.-hollow)
    grass = blend([.082,.081,.035],[.039,.096,.030],growth)
    mould = blend([.088,.058,.026],[.052,.040,.023],fir)
    felt = blend([.048,.073,.021],[.026,.064,.030],fir)*(1.+.22*detail+.15*hollow)[:,None]
    cover = blend(blend(grass,mould,wood),[.056,.035,.019],.73*rot)
    cover = blend(blend(cover,felt,moss),[.135,.139,.087],.57*crust)
    base = pack[:,:3]*np.clip(1.+.45*x-.33*y+.24*tx,.66,1.42)[:,None]
    value = np.clip(.23+10.*(base@Y),.35,1.64)
    drop = u(.018,.58,n+l)
    gain = room*(.84+wood*(.20*moss-.15))*(1.-raised*(.31+.44*drop))
    albedo = blend(base,cover*value[:,None],gain)
    ao = pack[:,7]*(1.-gain*hollow*(.09*shelter+.07*rot))
    rough = Bake.mix(pack[:,6],.82+.07*moss-.08*drop-.062*rot,.37*gain)
    slope = 1.+gain*(.18*growth-.24*moss+.12*crust)
    assert np.all((albedo>0.)&(albedo<1.)) and np.all((rough>.35)&(rough<1.))
    assert np.all((ao<=pack[:,7])&(ao>=.86*pack[:,7]))
    assert np.all((slope>.78)&(slope<1.27))
    return albedo,ao,moss,rot


def random_squares(name,g,canopy):
    """Lock sites before looking at parent cover, grade or treatment masks."""
    from Margins import evaluate
    rng = np.random.default_rng(541909)
    # Sub-metre centres without snapping to the 4 m field lattice. Select
    # only by the existing dry upland domain and distance from the approach.
    centres = rng.uniform(-500.,500.,(512,2))
    offsets = np.mgrid[-.5:.5:9j,-.5:.5:9j].reshape(2,-1).T
    points = centres[:,None,:]+offsets
    terrain = field(points.reshape(-1,2),g).reshape(len(centres),len(offsets),-1)
    eligible = (terrain[:,:,0]>4.5)&(terrain[:,:,1]>26.)&(abs(points[:,:,1])>48.)
    sample = np.flatnonzero(eligible.all(axis=1))[:24]
    assert len(sample)==24
    xy = points[sample].reshape(-1,2)
    layer,stone,_,mask,site,c = evaluate(g,canopy,xy,substrate=True)
    room = dry(site[:,0],c[:,3],stone,u(.52,.86,site[:,5]),0.,mask)
    weight = layer*room
    assert np.all((weight>=0.)&(weight<=layer))
    assert np.all(weight[(stone==1.)|(mask>=.05)]==0.)
    mean = weight.reshape(len(sample),-1).mean(axis=1)
    mineral = (mask>=.05)|(stone==1.)|(u(.52,.86,site[:,5])>=.67)|(1.-site[:,6]>=.24)
    assert mineral.reshape(len(sample),-1)[mean==0.].all()
    parents = c[:,:2].sum(axis=1).reshape(len(sample),-1).max(axis=1)
    # Retain zeros in the printed sequence so a missing observation cannot
    # quietly become a more photogenic plot on a subsequent visit.
    print(name,"random dry squares, first two xy m",np.round(centres[sample[:2]],3).tolist(),
          "no litter signal",sum(parents==0.),"mineral exclusions",sum(mean==0.),
          "mean support per plot",np.round(mean,3).tolist())


def plots(name,g,canopy,maps,sun=None):
    random_squares(name,g,canopy)
    # Preselect by safety, then raw parent/moss values. Do not rank the
    # generated colour, visibility or apparent beauty. No stable IDs change.
    rng = np.random.default_rng(19082026)
    y,x = np.mgrid[1:256,1:256].reshape(2,-1)
    centre = np.column_stack((4*x-512.,4*y-512.))
    layer = canopy[2*y,2*x]/255.
    candidates = np.flatnonzero((g[y,x,0]>7.)&(g[y,x,1]>26.)&(abs(centre[:,1])>48.))
    rng.shuffle(candidates)
    points = np.mgrid[-.5:.5:17j,-.5:.5:17j].reshape(2,-1).T
    labels = ("needles","leaves","moss","gap")
    def fits(c,k):
        n,l,m,_ = c
        return (n>.34 and n>l,l>.34 and l>n,m>.40 and n+l>.16,n+l<.05)[k]
    for k,label in enumerate(labels):
        for ix in candidates:
            if not fits(layer[ix],k):
                continue
            p = centre[ix]+points
            site = field(p,g)
            z,ch,_,_,_,d,nz,_,delta,woods,opening,_ = site.T
            if np.all((z>7.)&(ch>26.)&(delta>.063)&(nz>.965)&(d>=.48)&(d<=.52)):
                break
        else:
            raise AssertionError((name,label))
        signal = ground(np.column_stack((p,z)),np.full(len(p),.000875))[1]
        c = bilinear(canopy,p*.5+256.)
        dx = (field(p+[4.,0.],g)[:,0]-field(p-[4.,0.],g)[:,0])/8.
        wind = u(.16,.61,.2+.41*u(12.,103.,z)-.15*dx)
        room = dry(z,c[:,3])
        h = np.column_stack((woods,opening,soil(site,signal)[2],np.ones_like(z)))
        a,ma,ca = replay(canopy,*maps,p,h)
        b,mb,cb = replay(canopy,*maps,p,h,room)
        assert np.array_equal(ma[:,1:3]>0.,mb[:,1:3]>0.)
        off = tint(site,c,signal,a,wind,room*0.)
        rgb,ao,moss,rot = tint(site,c,signal,b,wind,room)
        if sun is not None:
            climate = bilinear(sun,p*.5+256.)
            direct = tint(site,c,signal,b,wind,room,climate)
            delta = np.column_stack(((direct[0]-rgb)@Y,direct[1]-ao,direct[2]-moss,direct[3]-rot))
            assert np.isfinite(delta).all()
            print(name,label,"V3 mean absolute differences Y, AO, moss, rot and peak AO",
                  np.round([*abs(delta).mean(axis=0),abs(delta[:,1]).max()],6))
        assert np.array_equal(off[1],a[:,7])
        assert np.all(abs(ca-cb)<=6.)
        print(name,label,centre[ix].tolist(),"Y old/new, AO old/new, moss, rot, atlas read change",
              np.round([(off[0]@Y).mean(),(rgb@Y).mean(),a[:,7].mean(),ao.mean(),
                        moss.mean(),rot.mean(),(cb-ca).mean()],4))


def study(archive,sun=None):
    path = Bake.DEST.parents[3]/"Content/UnwrittenLands/Verdant/Aesthetica/Mulch/M_Mulch.uasset"
    source, = [x.decode("ascii") for x in path.read_bytes().split(b"\0") if b"float vkMat" in x]
    trial = ForestFloor.derive(source)
    assert sha256(trial.encode()).hexdigest()=="b3d80a5950f10a4be863e02e8b94aed551ee648f8f4bdf35f0621ff9d74ccbb4"
    footprints()
    maps = atlas("Pigment"),atlas("Field")
    for case,digest in zip(CONTROLS,MIXED):
        name,_,grid,_,pin = case
        plots(name,load(grid,pin,(257,257,12),"<f4"),
              load(archive/(name+"MixedCanopy.rgba"),digest,(513,513,4),np.uint8),maps,
              None if sun is None else sun_fixture(sun,name,digest))


if __name__=="__main__":
    args = ArgumentParser(description=__doc__)
    args.add_argument("archive",type=Path)
    args.add_argument("--sun",type=Path,help="Compare canopy shade, lichen and regrowth offline.")
    inputs = args.parse_args()
    study(inputs.archive,inputs.sun)
