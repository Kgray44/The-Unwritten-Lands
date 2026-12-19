"""Replay the near floor, using held Roam and Corries ground targets.

Separate full near atlas coverage from a walk-back through the broader
soil tint. No weather, grading, compression, occlusion or GPU timing.
"""
from hashlib import sha256

import numpy as np

import LitterScale
from CatchmentScale import Bake, DIGEST, Y, blend, duff, field, ground, read, sat, soil, u


CASES = (
    ("Drumlins","WoodlandCore/CrownBDrum.bin","Drumlins204/Survey.bin",
     "241f046a10d39d68aa0bc8bbf83db16c7a6299d7b46fdb166df93475b6765792",DIGEST,
     [(-268,-180),(-192,140),(-184,152),(-148,-308)]),
    ("Corries","Canopy232/CoverA.bin","Canopy232/CorriesA.bin",
     "ae203dbcabefc5c148b672deb7440a29130812f88363247662f8c5cd6cc52b73",
     "1364f2f06b0156c96ba5237ac663b621b77797982a4ef9b2986d9eb0f6047589",
     [(-64,352),(172,224),(156,36),(-88,-308)]),
)


def load(name,digest,shape,dtype):
    raw = (Bake.DEST/name).read_bytes()
    assert sha256(raw).hexdigest()==digest
    return np.frombuffer(raw,dtype).reshape(shape)


def compare(a,g,p,maps):
    site = field(p,g)
    d,m = site[:,5],site[:,4]
    damp = u(.19,.74,m+.12*(1.-u(.14,.48,d))-.08*u(.52,.86,d))
    h = np.column_stack((site[:,9:11],damp,np.ones(len(p))))
    old = h.copy()
    old[:,3] = 0.
    before = LitterScale.replay(a,*maps,p,old)
    after = LitterScale.replay(a,*maps,p,h)
    # New page choice applies to residual hay only. Changes to its height
    # can affect neighbours' weights, never create a new tree contribution.
    assert np.array_equal(before[1][:,1:3]>0.,after[1][:,1:3]>0.)
    assert np.max(abs(after[1].sum(axis=1)-1.))<1.e-8
    assert np.min(after[0][:,6])>.37 and np.min(after[0][:,7])>.44
    return before,after


def walk_back(a,g,maps,duff,point,project=ground,tail=(.016,.028),fade=False):
    # Compare both layers at the same XY as the projected footprint grows.
    # Flat, dry, unobstructed ground with sea zero. One isotropic texel per
    # screen pixel at mips 2, 3 and 4, then two points beyond the atlas.
    y,x = np.mgrid[0:60,0:60]
    p = point+np.column_stack((x.ravel(),y.ravel()))*(2.4/59)-1.2
    site = field(p,g)
    z,dist,_,rock,_,deposit,nz,_,delta,woods,gaps,_ = site.T
    assert np.all((dist>26.)&(z>5.)&(delta>.063)&(nz>.96)&(deposit<=.5))
    pos = np.column_stack((p,z))
    needles,leaves,moss,bare = LitterScale.bilinear(a,p*.5+256.).T
    drop = u(.018,.58,needles+leaves)
    profile = u(.35,.59,woods-.36*gaps+.15*moss-.26*bare)
    pigment,packed = maps
    history = []
    for level in range(1,6):
        if level<=4:
            n = len(pigment)//2
            pigment,packed = (f.reshape(n,2,n,2,4).mean((1,3),dtype=np.float32)
                              for f in (pigment,packed))
        if level<2:
            continue
        # Optional wider sampling of a matched distance treatment.
        for width in (tail if level==5 else (.000875*2**level,)):
            foot = np.full(len(p),width)
            uv,signals = project(pos,foot)
            x,y,grain,w,tx,ty = signals
            coast = z+1.75*(.65*x+.45*y+.28*grain+.16*w)
            assert coast.min()>3.86
            roots,peat,damp,sediment,silt,turf,litter,_ = soil(site,signals)
            apron = u(.085,.82,.61*(1.-u(.14,.48,deposit))*(1.+.61*x-.38*y+.26*grain))
            wall = u(.20,.72,rock+.16*x+.09*y+.04*grain)*u(.035,.165,1.-nz)*(1.-.84*apron)
            land = u(4.5,7.,z)
            layer = (1.-land*apron)*(1.-land*wall)
            # Grove is full cover. A partial apron at Margin can only
            # change the common substrate, outside the new term.
            gradients = [project(pos+d,foot)[0]-uv for d in
                         ([width,0.,0.],[0.,width,0.])]
            chart = read(duff[0],uv,*gradients,0)[0]
            occlusion = read(duff[1],uv,*gradients,0)[0][:,0]
            r,_,b,height = chart.T
            high = height-.5
            near = 1.-u(.005,.016,foot)
            reach = 1.-u(.012,.066,foot)
            amount = .88*(1.+land*(reach-1.))*(1.-u(.14,.94,layer)*near)
            rise = amount*reach
            chip = sat(19.*(b-.53*r)+1.56*high)
            grit = blend(silt,chart[:,:3]*(.83+.35*sediment[:,None]),rise*chip)
            mat = sat(roots+rise*(.27*ty-1.60*high-.78*chip))
            light = 1.+rise*(np.clip(.53+5.5*r-1.24*high+2.2*(occlusion-.91)
                                     +.30*tx+.37*ty+.20*w,.32,1.84)-1.)
            fine = blend(litter,chart[:,:3]*[.91,.88,.79],rise*sat(.32+3.2*high-.72*chip))
            organic = u(.25,.78,damp*(.37+.52*peat)+.37*y+.44*tx-.64*high*amount)
            bulk = blend(grit,blend(turf,blend(fine,[.046,.066,.024],organic),peat),mat)*light[:,None]
            conifer = blend([.082,.048,.021],[.130,.074,.032],leaves/np.maximum(.001,needles+leaves))
            dew = sat(.26*damp+.88*moss)
            tone = np.clip(1.+.45*x-.33*y+.24*tx,.66,1.42)
            reach_tint = 1.-u(.045,.121,foot) if fade else 1.
            result = []
            for toggle in (0.,1.):
                under = sat(.31*peat+drop-.28*bare+.44*toggle*profile*(1.-drop)*reach_tint)
                floor = blend(blend(turf,conifer,under),[.051,.067,.025],.47*dew)
                floor = blend(floor,silt,bare)*tone[:,None]
                direct = blend(bulk,floor,layer*(.28+.59*drop))
                if near.max()>0:
                    h = np.column_stack((woods,gaps,damp,np.full(len(p),toggle)))
                    atlas = LitterScale.replay(a,pigment,packed,p,h)[0]
                    weight = near*layer
                    edge = sat(weight*(1.+(1.-weight)*2.9*atlas[:,3]))
                    direct = blend(direct,atlas[:,:3]*tone[:,None],edge)
                result.append(direct)
            if not np.any(profile):
                assert np.array_equal(*result)
            else:
                # Disallow outside influences in the Grove computation.
                assert layer.min()>.9999
            if fade and width>=.121:
                assert np.array_equal(*result)
            history.append([np.mean(c@Y) for c in result])
    return np.asarray(history)


def study(maps,case,substrate):
    name,cover,grid,cd,gd,points = case
    a = load(cover,cd,(513,513,4),np.uint8)
    g = load(grid,gd,(257,257,12),"<f4").astype(float)
    y,x = np.mgrid[0:90,0:90]
    delta = np.column_stack((x.ravel(),y.ravel()))*(2.4/89)-1.2
    for i,t in enumerate(points):
        p = t+delta
        canopy = LitterScale.bilinear(a,p*.5+256.)
        (old,mass,r),(new,layers,b) = compare(a,g,p,maps)
        print(name,t,"canopy N/L/M/D",canopy.mean(0),"Hay/Spruce/Hardwood/Humus",
              mass.mean(0),"to",layers.mean(0),"linear RGB",old[:,:3].mean(0),new[:,:3].mean(0))
        if i<2:
            route = walk_back(a,g,maps,substrate,t)
            print("near -> broad unlit Y at 3.5/7/14/16/28 mm",route.T)
        if i==0:
            assert np.ptp(route[:,1])<.010 and np.ptp(route[:,0])>.018
            assert np.max(abs(np.diff(route[:,1])))<.009
            assert mass[:,0].mean()>.40 and layers[:,0].max()==0.
            assert new[:,0].mean()<.84*old[:,0].mean()
        if i==1:
            assert np.array_equal(route[:,0],route[:,1])
            assert np.array_equal(old,new) and np.array_equal(r,b)
        if i>1:
            assert layers[:,i-1].mean()>.69

    # A dry, low-grade subset of the canonical grid, by site rather than pixels.
    j,i = np.nonzero((g[:,:,0]>4.1)&(g[:,:,1]>26.)&(g[:,:,6]>.85)&
                     (g[:,:,3]<.35)&(g[:,:,8]>.05))
    p = np.column_stack((4.*i-512.,4.*j-512.))
    (old,_,r),(new,_,b) = compare(a,g,p,maps)
    extra = b-r
    print(name,len(i),"dry nodes, additional reads mean/max",extra.mean(),extra.max(),
          "zero extra",np.mean(extra==0))
    assert set(np.unique(extra))<={0.,2.,4.,6.} and extra.mean()<.68
    assert np.mean(extra==0)>.87
    assert np.isfinite(old).all() and np.isfinite(new).all()
    # A fractional value must never force two pages in complete woodland.
    sample = p[:2048]
    for v,middle in ((0.,.4999),(1.,.5)):
        h = np.broadcast_to([.95,0.,.3,v],(len(sample),4)).copy()
        first = LitterScale.replay(a,*maps,sample,h)
        h[:,3] = middle
        second = LitterScale.replay(a,*maps,sample,h)
        assert all(np.array_equal(a,b) for a,b in zip(first,second))
    # Also check the continuous habitat interpolation near both endpoints.
    blank = np.zeros_like(a)
    for v,d in ((.35,1.e-7),(.59,-1.e-7)):
        h = np.broadcast_to([v,0.,.3,1.],(len(sample),4)).copy()
        first = LitterScale.replay(blank,*maps,sample,h)[0]
        h[:,0] += d
        second = LitterScale.replay(blank,*maps,sample,h)[0]
        assert np.max(abs(second-first))<.00001


if __name__=="__main__":
    np.set_printoptions(precision=3,suppress=True)
    textures = LitterScale.maps(Bake.DEST/"Litter")
    inputs = duff()
    for entry in CASES:
        study(textures,entry,inputs)
