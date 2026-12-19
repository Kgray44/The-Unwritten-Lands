"""Dry, unlit Drumlins material inputs from CatchmentSurvey.cpp, not UE.

Sea zero, default swash envelope, no channel fit. Report dry island weights
outside the channel corridor and a continuously sampled 204 arrival strip.
No lighting, weather, post, cooked compression, instance or residency model.
"""
from hashlib import sha256
from collections import namedtuple
from pathlib import Path
import sys

import numpy as np

from HumusScale import Bake, duff, field, ground, read, sat, u
from FaciesScale import geology
from Bindings import check_wildwood_uv

Y = np.array([.2126,.7152,.0722])
DIGEST = "9fe163356af984d7ec360e6346a43298c7ac8ff8b7b2114016182697e7c31b11"


def blend(a,b,t):
    return Bake.mix(np.asarray(a),np.asarray(b),t[:,None])


def check_route(grid):
    point,uv = namedtuple("Point","x y z"),namedtuple("UV","x y")
    points = [point(400*(i-128),400*(j-128),round(100.*grid[j,i,0])) for j,i in np.ndindex((257,257))]
    values = [uv(*pair) for pair in grid[:,:,9:11].reshape(-1,2)]
    assert check_wildwood_uv(points,values)==6
    # Fractional banks can reorder vertices or repeat a seam.
    points.reverse()
    values.reverse()
    assert check_wildwood_uv(points+points[:2],values+values[:2])==6
    for bad in (values[:-1],[uv(0.,0.)]*len(points),[uv(-1.,1.)]+values[1:],
                [uv(y,x) for x,y in values],[uv(np.nan,0.)]+values[1:]):
        try:
            check_wildwood_uv(points,bad)
        except ValueError:
            continue
        raise AssertionError("Accepted invalid UV0")
    print("UV0 six anchors, reorder and five rejection probes passed")


def soil(site,signals):
    _,_,hard,rock,m,d,_,_,_,woods,openings,_ = site.T
    x,y,z,_,tx,_ = signals
    fines,talus = 1.-u(.14,.48,d),u(.52,.86,d)
    forest = u(.10,.86,woods+4.*woods*(1.-woods)*(.23*x-.16*y))
    gaps = u(.05,.82,openings+4.*openings*(1.-openings)*(.21*y-.12*z))
    damp = u(.19,.74,m+.12*fines-.08*talus)
    roots = sat(.57+.42*gaps+.27*damp-.63*rock-.43*talus+.39*x-.24*y+.32*tx)
    layers = geology(hard,x,y)
    sediment = sat(.23+.85*fines-.61*talus+.28*y)
    dust = layers@[[.146,.095,.047],[.077,.075,.065],[.137,.127,.102]]
    silt = blend(dust,[.085,.055,.033],sediment)
    hay = blend([.132,.106,.046],[.157,.146,.063],gaps)
    turf = blend(hay,[.040,.076,.030],damp)
    litter = blend([.090,.054,.029],[.047,.035,.022],damp)
    return roots,forest*(1.-talus),damp,sediment,silt,turf,litter,gaps


def island(grid):
    # The entire 26 m corridor is omitted. No physical bank assumption.
    j,i = np.nonzero((grid[:,:,0]>0.)&(grid[:,:,1]>26.))
    site = grid[j,i]
    h,_,hard,rock,_,deposit,nz,sand,delta,woods,meadow,_ = site.T
    p = np.column_stack((i*4.-512.,j*4.-512.,h))
    _,signals = ground(p,np.full(len(i),.008))
    x,y,z,w,tx,ty = signals
    roots,peat,_,sediment,_,_,_,gaps = soil(site,signals)
    mix = u(1.18,1.76,h)
    inland = u(1.38,3.86,h+1.75*(.65*x+.45*y+.28*z+.16*w))
    exposed = 1.-u(.017,.063,delta)
    potential = u(.07,.93,sand+.23*x+.17*z+.08*w)
    beach = mix*(1.-inland)*potential*(1.-exposed)
    talus = u(.52,.86,deposit)
    loose = np.maximum(talus,.61*(1.-u(.14,.48,deposit)))*(1.-u(.27,.51,1.-nz))
    apron = u(.085,.82,loose*(1.+.61*x-.38*y+.26*z))
    wall = u(.20,.72,rock+.16*x+.09*y+.04*z+.34*u(.10,.37,1.-nz))
    wall *= u(.035,.165,1.-nz)*(1.-.84*apron)*u(4.5,7.,h)
    bluff = u(.17,.38,1.-nz)*(1.-apron)*u(1.18,2.38,h)*(1.-u(0.,.08,(1.-inland)*potential*(1.-exposed)))
    section = np.maximum(wall,bluff)
    skirt = mix*(1.-section)*u(4.5,7.,h)*apron
    stone = exposed+(1.-exposed)*(1.-inland)*(1.-potential)
    earth = mix*inland*(1.-stone)*(1.-section)*(1.-u(4.5,7.,h)*apron)
    union = beach+earth+skirt+mix*section
    assert np.all((union>=0.)&(union<=1.+1.e-6)) and not np.any(union[h<=1.18])
    labels = ("woodland","meadow","dry sand","loose","cliff")
    weights = (earth*roots*peat,earth*roots*(1.-peat)*gaps,
               beach,skirt,mix*section)
    print("dry uncarved vertices outside corridor",len(i),"mixed >.5",np.sum(union>.5))
    for label,weight in zip(labels,weights):
        print(label,"weight>.5",np.sum(weight>.5))
        assert np.sum(weight>.5)>50
    # Only inspect dry active grains, not the original wave response.
    layers = geology(hard,x,y)
    heavy = u(-.17,.24,.59*x-.78*y+.27*z+.53*tx+.30*ty+.24*layers[:,1]-.15*sediment)
    print("upper strand heavy fraction p10/50/90",np.percentile(heavy[beach>.5],[10,50,90]))
    assert np.all(peat[woods==0.]==0.)
    assert np.all(gaps[meadow==0.]==0.)
    assert np.all(beach[h<=1.18]==0.) and np.all(beach[exposed==1.]==0.)


def off_route(grid,ordinal=5212377):
    """Stratify by substrate before choosing any pixels. XY targets only."""
    # Classify in the stored precision, including the 2.70 m shore limit.
    z,channel,_,rock,_,d,nz,s,_,w,f,_ = np.asarray(grid,dtype="<f4").transpose(2,0,1)
    j,i = np.indices(z.shape)
    radius = np.hypot(i-128,j-128)*4.
    outer = (z>0.)&(channel>26.)&(radius>112.)
    rng = np.random.default_rng(ordinal)
    for label,valid in (
        ("forest",outer&(w>.86)&(z>8)&(nz>.978)&(d>.39)),
        ("meadow",outer&(f>.75)&(w<.15)&(z>8)&(nz>.979)),
        ("shore",outer&(s>.76)&(z>1.84)&(z<2.7)&(nz>.978)),
        ("face",outer&(rock>.8)&(nz<.66)&(d<.64)&(z>9)),
        ("scree",outer&(rock>.53)&(d>.72)&(nz>.73)&(nz<.87)),
        ("bank",(radius>88.)&(z>4.)&(channel>7.)&(channel<=12.)&(nz>.978))):
        candidates = np.flatnonzero(valid)
        if not len(candidates):
            continue
        row,col = divmod(int(rng.choice(candidates)),257)
        yield label,4*col-512,4*row-512


def track(grid):
    # A two-metre strip sampled every 3.2 cm. At these vertices all rock,
    # channel, sand and apron paths are inactive. Default DetailStrength .88.
    a = grid[127:130,131:143]
    assert np.all((a[:,:,0]>5.5)&(a[:,:,1]>26.)&(a[:,:,6]>.965)&(a[:,:,8]>.063)&(a[:,:,5]==.5))
    yy,xx = np.mgrid[-1.024:1.024:.032,12.:56.:.032]
    p = np.column_stack((xx.ravel(),yy.ravel(),np.zeros(xx.size)))
    site = field(p,grid)
    p[:,2] = site[:,0]
    _,_,hard,_,moist,_,_,_,_,woods,meadow,red = site.T
    maps = duff()
    for span in (.008,.036,.066):
        foot = np.full(len(p),span)
        coord,signals = ground(p,foot)
        x,y,z,w,tx,ty = signals
        gradients = []
        for dim in range(2):
            q = p.copy()
            q[:,dim] += span
            q[:,2] = field(q,grid)[:,0]
            gradients.append(ground(q,foot)[0]-coord)
        packed = read(maps[0],coord,*gradients,0)[0]
        ao = read(maps[1],coord,*gradients,0)[0][:,0]
        r,_,b,height = packed.T
        high = height-.5
        roots,peat,damp,sediment,silt,turf,litter,_ = soil(site,signals)
        near = 1.-u(.012,.066,foot)
        land = u(4.5,7.,site[:,0])
        amount = .88*(1.+land*(near-1.))
        rise = amount*near
        chip = sat(19.*(b-.53*r)+1.56*high)
        grit = blend(silt,packed[:,:3]*(.83+.35*sediment[:,None]),rise*chip)
        mat = sat(roots+rise*(.27*ty-1.60*high-.78*chip))
        light = 1.+rise*(np.clip(.53+5.5*r-1.24*high+2.2*(ao-.91)+.30*tx+.37*ty+.20*w,.32,1.84)-1.)
        litter = blend(litter,packed[:,:3]*[.91,.88,.79],rise*sat(.32+3.2*high-.72*chip))
        moss = u(.25,.78,damp*(.37+.52*peat)+.37*y+.44*tx-.64*high*amount)
        duff_layer = blend(litter,[.046,.066,.024],moss)
        color = blend(grit,blend(turf,duff_layer,peat),mat)*light[:,None]
        rough = np.clip(.756+.12*mat*(.31+.46*peat+.23*moss)+.061*z+.059*(1.-light)-.036*damp,.58,.96)
        shade = 1.+.24*x+.17*y+.11*z
        assert np.isfinite(color).all() and color.min()>0 and color.max()<1 and shade.min()>0.
        strong = (woods>.64)&(meadow<.35)
        # Drumlins has an open swale rather than meadow on the start line.
        light_gap = woods<.30
        assert np.any(light_gap) and np.any(strong)
        for label,gate in (("swale",light_gap),("woods",strong)):
            rgb = color[gate].mean(0)
            print(span,label,int(gate.sum()),"RGB",rgb,"Y",round(rgb@Y,4),
                  "duff fraction",round(peat[gate].mean(),3),"rough",round(rough[gate].mean(),3))
        assert (color[strong]@Y).mean()<(color[light_gap]@Y).mean()
        if span==.008:
            # Compare the two dry palette inputs prior to overall strength,
            # loose flecks and lighting. Include the original mineral tint.
            band = .65*x+.45*y+.28*z+.16*w
            green = sat((.215-red)*5.5+.39*x)
            cover = u(-.21,.23,band+.24*green)
            sod = u(-.11,.115,.57*band+.47*z+.27*w+.07)
            humus = (1.-sod)*.88*.86*(.94-.27*cover)
            old = u(.12,.86,.52+band+.24*green-.56*humus+1.80*high)*(1.-.88*u(.125,.22,b))
            amount = (.079+.068*green)*np.clip(.40+r*6.4,.41,1.7)
            before = blend(packed[:,:3],amount[:,None]*[.70,.89,.40],.87*old)
            mineral = geology(hard,x,y)@[[1.28,1.025,.81],[.70,.79,.94],[1.19,1.18,1.14]]
            tint = blend([1.18,.94,.72],[.68,.90,.74],.13+.71*u(.18,.86,moist))
            before *= 1.+land[:,None]*(tint*(1.+.26*(mineral-1.))-1.)
            for label,c in (("Fracture",before),("Catchment",color)):
                tone = c@Y
                # Difference first to reject agreement from shared climate.
                # One 1.28 m tile is exactly (32,24) or (-24,32) cells.
                delta = np.diff(tone.reshape(xx.shape),axis=1)
                corr = [np.corrcoef(a.ravel(),b.ravel())[0,1] for a,b in (
                    (delta[:-24,:-32],delta[24:,32:]),(delta[:-32,24:],delta[32:,:-24]))]
                print(label,"mean swale/wood Y",round(tone[light_gap].mean(),4),round(tone[strong].mean(),4),
                      "3.2cm abs step p50/95",np.percentile(np.abs(delta),[50,95]),
                      "tile step correlations",np.array(corr))


if __name__=="__main__":
    data = Path(sys.argv[1]).read_bytes()
    if sha256(data).hexdigest()!=DIGEST:
        raise ValueError("Review changed Wildwood fields")
    inputs = np.frombuffer(data,dtype="<f4").reshape(257,257,12).astype(float)
    np.set_printoptions(precision=4,suppress=True)
    check_route(inputs)
    island(inputs)
    print("off-route substrate targets",list(off_route(inputs)))
    track(inputs)
