"""Inspect the metric swatches and replay the LitterLayer near sampling rule.

Input is a .bin emitted by LitterField.cpp. This checks uncompressed data,
interpolation and control flow. No lighting, streaming or timing simulation.
"""
from hashlib import sha256
import json
from pathlib import Path
import sys
import numpy as np

from Check import Bake, Catchment, Escarpment, Fracture, LitterLayer, SOURCE, Surfaces, Watershed
from Tools.Verdant.Aesthetica import Litter


def maps(folder):
    manifest = json.loads(Path(Litter.__file__).with_suffix(".json").read_text())
    assert manifest==json.loads((folder/"bake.json").read_text())
    for p in (Path(Litter.__file__),Path(Bake.__file__)):
        assert manifest["sources"][p.name]==sha256(p.read_bytes().replace(b"\r",b"")).hexdigest()
    result = []
    for key in ("Pigment","Field"):
        name = "T_Litter_"+key+".tga"
        raw = (folder/name).read_bytes()
        assert len(raw)==16777234 and raw[16:18]==b"\x20\x28"
        assert manifest["files"][name]["sha256"]==sha256(raw).hexdigest()
        image = np.frombuffer(raw,np.uint8,offset=18).reshape(2048,2048,4)[:,:,[2,1,0,3]]
        result.append(image)
        for k in range(4):
            x,y = k%2*1024,k//2*1024
            patch = image[y:y+1024,x:x+1024].astype(np.float32)
            # Exact periodic guard up to and including a 32 texel footprint.
            for edge in [32,16,8,4,2,1]:
                inside = patch[edge:-edge,edge:-edge]
                assert np.array_equal(patch,np.pad(inside,((edge,edge),(edge,edge),(0,0)),mode="wrap"))
                patch = patch.reshape(len(patch)//2,2,-1,2,4).mean(axis=(1,3))
    pigment,field = result
    for k,name in enumerate(Litter.TYPES):
        x,y = k%2*1024+32,k//2*1024+32
        page = np.s_[y:y+960,x:x+960]
        rgbh,attr = [m[page].astype(np.float32)/255 for m in result]
        z = (rgbh[:,:,3]-.5)*48
        tilt = (attr[:,:,:2]-.5)*2
        assert z.min()>-24. and z.max()<24.
        assert attr[:,:,2].min()>.37 and attr[:,:,2].max()<.98 and attr[:,:,3].min()>.44
        assert np.max(np.sum(tilt**2,axis=2))<1.01
        # Check sign convention and unit scale against re-differenced height.
        du,dv = [(np.roll(z,-1,i)-np.roll(z,1,i))/(2*Litter.MM) for i in (1,0)]
        n = -np.stack((du,dv),axis=-1)/np.sqrt(1.+du*du+dv*dv)[...,None]
        err = np.sqrt(np.mean((tilt-n)**2))
        assert err<.048
        print(name,"normal RMS vs stored height",round(float(err),4),"mean roughness AO",
              np.round(np.mean(attr[:,:,2:],axis=(0,1),dtype=np.float64),4))
    return pigment,field


def bilinear(grid,p):
    x,y = p.T
    i,j = np.floor(x).astype(int),np.floor(y).astype(int)
    u,v = (x-i)[:,None],(y-j)[:,None]
    a,b = np.minimum(i+1,len(grid)-1),np.minimum(j+1,len(grid)-1)
    return ((1.-v)*((1.-u)*grid[j,i]+u*grid[j,a])+v*((1.-u)*grid[b,i]+u*grid[b,a]))/255.


def replay(cover,pigment,field,p,habitat=None,ecotone=None):
    x,y = p.T
    xy = np.stack((x-.577350269*y,1.154700538*y),axis=1)/.62
    ij = np.floor(xy)
    f = xy-ij
    flip = (f.sum(axis=1)>=1.).astype(float)
    bary = np.abs(np.stack((1.-f.sum(axis=1),f[:,0]-flip,f[:,1]-flip),axis=1))
    assert np.max(np.abs(bary.sum(axis=1)-1.))<1.e-10
    mass = np.zeros((len(p),4))
    reads = np.zeros(len(p))
    channels = np.zeros((len(p),8))
    if habitat is not None:
        from CatchmentScale import u as ramp
        forest,meadow,damp,enable = habitat.T
        _,_,moss,bare = bilinear(cover,np.clip(p*.5+256,0,512)).T
        understory = (enable>=.5)*ramp(.35,.59,forest-.36*meadow+.15*moss-.26*bare)
    # Optional box-filtered atlas level. Preserve normalized texel centres.
    scale = len(pigment)/2048.
    assert scale in (1.,.5,.25,.125,.0625,.03125) and pigment.shape==field.shape
    d = np.stack((flip,flip),axis=1)
    for k,shift in enumerate((d,np.abs(d-[1,0]),np.abs(d-[0,1]))):
        active = bary[:,k]>.028
        ids = ij[active]+shift[active]
        centre = .62*np.stack((ids[:,0]+.5*ids[:,1],.866025404*ids[:,1]),axis=1)
        red,green,blue,alpha = bilinear(cover,np.clip(centre*.5+256,0,512)).T
        a,b = (ids+4096).astype(np.uint32).T
        h = (a*0x8da6b343)^(b*0xd8163841)
        h = (h^(h>>16))*0x7feb352d
        h = (h^(h>>15))*0x846ca68b
        h ^= h>>16
        pick = ((h&255)+.5)/256.
        drop = Bake.sat((red+green)*1.57)*(1.-.36*alpha)
        conifer = drop*red/np.maximum(.001,red+green)
        peat = drop+(1.-drop)*Bake.sat(.76*blue+.91*alpha)
        page = np.select([pick<conifer,pick<drop,pick<peat],[1,2,3],default=0)
        angle = ((h>>8)&255)/256.
        u = np.abs(np.mod(angle[:,None]+np.array([0.,.25]),1.)*4.-2.)-1.
        u /= np.linalg.norm(u,axis=1)[:,None]
        v = np.stack((-u[:,1],u[:,0]),axis=1)
        phase = np.stack(((h>>16)&255,h>>24),axis=1)/256.
        delta = (p[active]-centre)/.84
        q = np.mod(np.stack(((delta*u).sum(axis=1),(delta*v).sum(axis=1)),axis=1)+phase,1.)
        coord = (1024*np.stack((page%2,page//2),axis=1)+32.+960*q)*scale-.5
        base = bilinear(pigment,coord)
        base[:,:3] **= 2.
        attr = bilinear(field,coord)
        if habitat is not None:
            hay = page==0
            blend = understory[active]*hay
            if ecotone is not None:
                blend *= 1.-ecotone[active]*(drop<.31)
            base[:,:3] *= Bake.mix(1.,np.array([.43,.88,.68]),(hay*damp[active])[:,None])
            both = (blend>0.)&(blend<1.)
            reads[active] += 2*both
            # Reuse the same transformed position on page 11. For full
            # replacement only this pair of samples executes in the shader.
            hit = blend>0.
            humus = bilinear(pigment,coord[hit]+1024.*scale)
            humus[:,:3] **= 2.
            alpha = blend[hit]
            t = Bake.sat(alpha+alpha*(1.-alpha)*2.4*(humus[:,3]-base[hit,3]))
            base[hit] = Bake.mix(base[hit],humus,t[:,None])
            attr[hit] = Bake.mix(attr[hit],bilinear(field,coord[hit]+1024.*scale),t[:,None])
        base[:,3] -= .5
        n = attr[:,:2]*2.-1.
        attr[:,:2] = (n[:,0:1]*u+n[:,1:2]*v)/np.sqrt(np.maximum(.28,1.-np.sum(n*n,axis=1)))[:,None]
        weight = (bary[active,k]-.028)**2*np.clip(1.+6.4*base[:,3],.31,2.4)
        channels[active] += weight[:,None]*np.hstack((base,attr))
        if habitat is not None:
            ix = np.flatnonzero(active)[hit]
            mass[ix,3] += weight[hit]*t
            weight[hit] *= 1.-t
        mass[np.flatnonzero(active),page] += weight
        reads[active] += 3
    total = mass.sum(axis=1,keepdims=True)
    assert np.all(total>.05)
    return channels/total,mass/total,reads+1


def inspect(cover,pigment,field):
    def sample(p):
        return replay(cover,pigment,field,p)
    r = np.random.default_rng(384781)
    # Check the diagonals and both families of cell boundaries, including negatives.
    ij = r.integers(-320,320,(7200,2))
    offset = r.random((7200,2))
    offset[:2400,0] = 0.
    offset[2400:4800,1] = 0.
    offset[4800:,1] = 1.-offset[4800:,0]
    x,y = (ij+offset).T
    pos = .62*np.stack((x+.5*y,y/1.154700538),axis=1)
    delta = r.normal(0.,.000000002,pos.shape)
    lo,hi = sample(pos-delta)[0],sample(pos+delta)[0]
    edge_error = np.abs(lo-hi).max()
    assert edge_error<.0002
    print("7200 triangle seam probes, max channel delta",round(float(edge_error),7))
    # Compare local microcontrast in a uniform habitat. A direct periodic
    # swatch would score 1.00 at every integer multiple of its own width.
    uniform = np.zeros_like(cover)
    uniform[:,:,1] = 199
    p = r.uniform(-116.,116.,(23040,2))
    def detail(q):
        return replay(uniform,pigment,field,q)[0][:,[0,3,4,5]]
    start = detail(p)
    lags = [[.84,0.],[0.,.84],[.62,0.],[.31,.62*.866025404],[1.68,0.],[0.,1.68],[1.28,0.]]
    corr = []
    for lag in lags:
        q = detail(p+lag)
        corr.append([np.corrcoef(start[:,k],q[:,k])[0,1] for k in range(start.shape[1])])
    assert np.max(np.abs(corr))<.09
    print("max abs height, pigment and projected tilt correlation at seven lags",round(float(np.max(np.abs(corr))),4))
    for c in range(4):
        j,i = np.where(cover[:,:,c]>=114)
        assert len(i)>40
        pts = 2.*(np.stack((i,j),axis=1)-256)+r.uniform(-.72,.72,(len(i),2))
        _,m,cost = sample(pts)
        print("observed high",c,len(i),"swatch weights",m.mean(axis=0).round(3),"mean near taps",round(float(cost.mean()),3))
        if c<2:
            assert m[:,c+1].mean()>.52
    for a,b in [(10.,18.),(26.,34.),(46.,54.)]:
        p = r.uniform([a,-1.],[b,1.],(4096,2))
        m = sample(p)[1].mean(axis=0)
        print("route",a,b,m.round(3))
    # Width is in projected world metres per pixel. A muted distant
    # canopy needs one field tap. The bed, full cliff and active bank need zero.
    widths = np.array([.002,.005,.01,.016,.07])
    assert np.array_equal(1.-Bake.smooth(.005,.016,widths[[0,1,3,4]]),[1.,1.,0.,0.])


def main():
    if not __debug__:
        raise RuntimeError("Assertions required")
    control = Catchment.derive(Fracture.derive(Escarpment.derive(
        Watershed.from_duff(Surfaces.derive('Duff',SOURCE['Duff'])))))
    trial = LitterLayer.derive(control)
    assert sha256(trial.encode()).hexdigest()=="1ee908f1a04668d7aee4877fcec344c030bf15a08ac9549c0022c894d75df854"
    assert trial.split("float absorption =")[1]==control.split("float absorption =")[1]
    assert trial.split("float vkFelt =")[0]==control.split("float vkFelt =")[0]
    assert trial.count("VgFieldSampler")==control.count("VgFieldSampler")+4
    assert trial.count("SampleLevel")==control.count("SampleLevel")+2
    assert LitterLayer.PARAMS["CanopyValid"]==0.
    # Equal signed heights must keep an identical basin in the middle of
    # the cross-fade. Blending the already faded coverage again halves it.
    assert "float vlBasin = vaAmount*vaHigh;" in trial
    assert "vlBasin += vlReplace*1.5*vlPack.z;" in trial
    assert "- 1.52*vlBasin" in trial
    fade,mm = np.meshgrid(np.linspace(0.,1.,81),[-12.,-2.,0.,4.,9.])
    basin = (1.-fade)*(mm/32.)+fade*1.5*(mm/48.)
    np.testing.assert_allclose(basin,mm/32.,atol=1.e-14)
    pigment,field = maps(Bake.DEST/"Litter")
    for path in sys.argv[1:]:
        cover = np.fromfile(path,np.uint8).reshape(513,513,4)
        print(Path(path).name)
        inspect(cover,pigment,field)


if __name__=="__main__":
    main()
