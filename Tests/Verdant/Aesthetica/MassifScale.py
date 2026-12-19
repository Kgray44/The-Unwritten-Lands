"""Frame 1075 dry cliff study. Original PNG measurements and a separate
numerical sensitivity test. Never edits captures or fabricates a game frame.
The four windows are analysis coordinates, never material inputs.
"""
import argparse
from hashlib import sha256
import json
from pathlib import Path

import numpy as np
from PIL import Image

from CragScale import Y, field, load, pyramid, read, u, unit
from DriftScale import ground, sample, weight
from Tools.Verdant.Aesthetica import Bake, Escarpment, MassifField as M

WINDOWS = ((748,300,948,354),(952,208,1192,284),(1080,72,1270,168),(926,188,1086,236))
WORLD = (
    ("845b1ddb","866.845","Drumlins204/Survey.bin",
     "9fe163356af984d7ec360e6346a43298c7ac8ff8b7b2114016182697e7c31b11"),
    ("cdc194a5","877.811","Aretes09ddb4ae/Survey.bin",
     "d93f56ed74a997f42d59f5a72ffee0ae7b0716610d83a24a50af2e729d9b6fc3"),
    ("974c7610","877.811","Cuesta7fb039c9/Survey.bin",
     "963978a1707e589b6fa72848988e71205fc51f934b7607fb880e896fd655e45c"),
)
U = np.array(Escarpment.AXES)
D = np.array(Escarpment.DIP)
FOLD = np.array([[1.16,0.],[.44,.35]])


def evidence(root):
    for run in ("LightNoon","BentNoon","LightCloud","BentCloud","Wildwood125","Ridge125"):
        windows = run.endswith("125")
        tag = run if windows else "118-WildwoodWalk"+run
        log = "125-"+run[:-3]+"Smoke" if windows else tag
        text = (root/"Evidence"/(log+".log")).read_text(errors="replace")
        marker = text.index('"CsvExecCommand : Shot" [Frame 1075]')
        digest,z,*_ = WORLD[run=="Ridge125"]
        assert "VALLEY_READY recipe=8 available=1" in text[:marker] and "digest="+digest in text[:marker]
        assert "VERDANT_SURFACES rock=MI_Gneiss soil=MI_Mulch" in text[:marker]
        assert "at location X=4347.604 Y=0.000 Z="+z in text[marker:marker+1800]
        if not windows:
            profile = "Noon" if run.endswith("Noon") else "Cloud"
            assert "Cmd: Genesis.BookRoute "+profile in text[:marker]
            assert 'Tracing Screenshot "ScreenShot00014"' in text[marker:]
            sun = "9.0" if profile=="Noon" else "2.0"
            assert "WOODLAND_LIGHT elevation=61.0 kelvin=6500 sun="+sun in text[marker:]
        platform = "Windows" if windows else "WindowsEditor"
        src = root/"Tests"/("BookRoute-"+tag)/"Saved/Screenshots"/platform/"ScreenShot00014.png"
        im = np.asarray(Image.open(src),dtype=float)[:,:,:3]@Y
        assert im.shape==(720,1280)
        rows = []
        for l,t,r,b in WINDOWS:
            y = im[t:b,l:r]
            # Luma level, dispersion, horizontal and vertical 8-pixel change.
            rows.append([y.mean(),y.std(),abs(y[:,8:]-y[:,:-8]).mean(),abs(y[8:]-y[:-8]).mean()])
        print(run,sha256(src.read_bytes()).hexdigest()[:16],np.round(rows,2).tolist())


def shoot(grid,eye,rect,step=2):
    # Ordinary 90 degree view, +X. Intersect in order at every possible
    # triangle change on the 4 m split, linear gap within each segment.
    l,t,r,b = rect
    y,x = np.mgrid[t:b:step,l:r:step].reshape(2,-1)
    d = np.column_stack((np.ones(len(x)),(x-639.5)/640.,(359.5-y)/640.))
    return intersect(grid,eye,d,(np.array([0,1./640,0]),np.array([0,0,-1./640])))


def intersect(grid,eye,d,axes):
    planes = np.array([[1.,0.,1.],[0.,1.,1.],[0.,0.,0.]])
    signed = d@planes
    distance = 4.-(np.sign(signed)*(eye@planes))%4.
    rate = abs(signed)
    assert (rate>1.e-8).all()
    edge = distance/rate
    prior = np.zeros(len(d))
    gap = eye[2]-field(np.broadcast_to(eye,d.shape),grid[:,:,:1])[:,0]
    assert gap.min()>0.
    hit = np.zeros(len(d))
    for _ in range(350):
        ids = np.flatnonzero(hit==0.)
        if not len(ids):
            break
        end = np.min(edge[ids],axis=1)
        at = eye+d[ids]*end[:,None]
        dz = at[:,2]-field(at,grid[:,:,:1])[:,0]
        down = dz<=0.
        k = ids[down]
        hit[k] = prior[k]+(end[down]-prior[k])*gap[k]/(gap[k]-dz[down])
        prior[ids],gap[ids] = end,dz
        edge[ids] += (edge[ids]<=end[:,None])*4./rate[ids]
    p = eye+d*hit[:,None]
    assert hit.min()>0. and abs(p[:,2]-field(p,grid)[:,0]).max()<1.e-8
    h = grid[:,:,0]
    dy,dx = np.gradient(h,4.)
    n = unit(field(p,unit(np.stack((-dx,-dy,np.ones_like(dx)),axis=-1))))
    i,j = np.floor(p[:,:2]/4+128).astype(int).T
    f = ((p[:,0]+p[:,1])/4+256-i-j>1.).astype(int)
    v,a,b = h[j+f,i+f],h[j,i+1],h[j+1,i]
    face = unit(np.column_stack((np.where(f,b-v,v-a),np.where(f,a-v,v-b),np.full(len(p),4.))))
    jac = np.stack([hit[:,None]*(axis-d*((face@axis)/(face*d).sum(1))[:,None])
                    for axis in axes],axis=1)
    return p,n,jac,hit


def mask(grid,p,n,jac,swale):
    z,channel,_,rock,_,deposit,*_ = field(p,grid).T
    assert np.min(channel)>26. and np.min(z)>7.
    uv = p[:,:2]+p[:,2:]*[.14,-.19]
    dx,dy = (jac[:,:,:2]+jac[:,:,2:]*[.14,-.19]).transpose(1,0,2)
    foot = np.maximum(np.linalg.norm(dx,axis=1),np.linalg.norm(dy,axis=1))
    x,y,a,*_ = ground(p,foot)[1]
    far = weight(dx,dy,z)
    y = (1.-far)*y+far*sample(swale,uv,dx,dy)[0][:,1]
    a *= 1.-far
    slope = 1.-n[:,2]
    loose = np.maximum(u(.52,.86,deposit),.61*(1.-u(.14,.48,deposit)))*(1.-u(.27,.51,slope))
    apron = u(.085,.82,loose*(1.+.61*x-.38*y+.26*a))
    outcrop = u(.20,.72,rock+.16*x+.09*y+.04*a+.34*u(.10,.37,slope))
    outcrop *= u(.035,.165,slope)*(1.-.84*apron)
    return np.maximum(outcrop,u(.17,.38,slope)*(1.-apron)),slope,rock


def gain(cover,slope,rock,width,damp=0.,bank=0.,mix=1.,size=1024):
    return (mix*u(.05,.40,cover)*u(.105,.235,slope)*u(.12,.43,rock)*(1.-u(0.,.01,bank))
            *(1.-u(0.,.05,damp))*(1.-u(.30,.95,width))*u(32.,128.,size))


def chart(p,i,axes,dip,warp):
    a,b = unit(U[i]),unit(D)
    turn = np.stack((.187*a+.093*b,-.137*a+.269*b),axis=1)
    wave = p@turn
    basis = np.stack((axes[i],dip),axis=1)
    return p@basis+np.sin(wave)@warp,basis+(turn*np.cos(wave)[:,None,:])@warp


def sample_charts(p,n,jac,maps,minimum=0):
    # Old section, shorter joint map and the new field. Compare on the
    # same triangle differential. Source trilinear, no GPU assumptions.
    x,y = np.square(n@np.cross(unit(U),unit(D)).T).T
    w = u(.225,.775,x/np.maximum(1.e-6,x+y))
    section,joint,beds = np.zeros((3,len(p),2))
    folds,fissures,tilt = np.zeros((3,len(p),3))
    lod,condition = np.zeros((2,len(p)))
    def decode(rgba,limit):
        xy = rgba[:,:2]*2.-1.
        return xy/np.sqrt(np.maximum(limit,1.-(xy*xy).sum(1)))[:,None]
    for i,m in enumerate((w,1.-w)):
        def project(q,basis,scale,offset,levels,floor=0):
            d = jac@basis/scale
            return read(levels,q/scale+offset,d[:,0],d[:,1],floor)
        def lift(basis,gradient):
            return (basis@gradient[:,:,None])[:,:,0]*m[:,None]
        q,basis = chart(p,i,unit(U),unit(D),np.diag([.88,.52]))
        offset = np.array(((.37,.21),(.68,.87))[i])
        small,_ = project(q,basis,24.,offset,maps[0])
        mirror = np.array([-.437,.437])
        large,_ = project(q*mirror,basis*mirror,24.,offset*mirror+[.17,.56],maps[0])
        section += m[:,None]*(.58*small[:,2:]+.42*large[:,2:])
        folds += lift(basis,.79*decode(small,.28)+.59*decode(large,.28)*[-1.,1.])
        q,basis = chart(p,i,unit(U),unit(D),np.array([[1.42,-.18],[.43,.92]]))
        fine,_ = project(q,basis,12.8,((.13,.41),(.72,.27))[i],maps[1])
        joint += m[:,None]*fine[:,2:]
        fissures += lift(basis,decode(fine,.29))
        m = u(.20,.80,m)
        q,basis = chart(p,i,U,D,FOLD)
        data,mip = project(q,basis,48.,((.17,0.),(.71,0.))[i],maps[2],minimum)
        lod += m*mip
        rg = 2.*data[:,:2]-1.
        shear = u(.11,.6,abs(rg[:,0]))*(1.-u(.18,.53,abs(rg[:,1])))
        beds[:,0] += m*np.clip(data[:,2]-.21*shear,0.,1.)
        beds[:,1] += m*data[:,3]
        tilt += lift(basis,rg/np.sqrt(1.+.72*(rg*rg).sum(1))[:,None])
        tangent = basis-n[:,:,None]*np.sum(n[:,:,None]*basis,axis=1,keepdims=True)
        s = np.linalg.svd(tangent,compute_uv=False)
        condition += m*s[:,0]/np.maximum(1.e-8,s[:,1])
    return section,joint,beds,folds,fissures,tilt,lod,condition,w


def material():
    info = json.loads(Path(M.__file__).with_name("Massif.json").read_text())
    file = Bake.DEST/"Massif"/M.NAME
    assert sha256(file.read_bytes()).hexdigest()==info["sha256"]
    for path in (Path(M.__file__),Path(Bake.__file__)):
        assert sha256(path.read_bytes().replace(b"\r",b"")).hexdigest()==info["sources"][path.name]
    h,tone = M.section(Bake.Tile(M.SEED))
    data = M.pack(h,tone)
    assert data.shape==(1024,1024,4)
    levels = pyramid(file,1024)
    assert np.array_equal(np.rint(levels[0]*255),data)
    # Test every wrap against a large interior step of the same field.
    for axis in (0,1):
        delta = abs(h-np.roll(h,1,axis))
        boundary = np.take(delta,0,axis=axis)
        assert np.percentile(boundary,99)<np.percentile(delta,99.99)
    print("source m range",np.round([h.min(),h.max()],4),"all BC7 mip bytes",
          sum(max(1,len(level)//4)**2*16 for level in levels))
    for opts in (dict(mix=0.),dict(damp=.05),dict(bank=.01),dict(size=32)):
        assert gain(1.,.3,.7,.03,**opts)==0.
    assert gain(1.,.3,.7,.03)==1. and gain(1.,.3,.7,.96)==0.
    assert gain(0.,.3,.7,.03)==0. and gain(1.,.10,.7,.03)==0. and gain(1.,.3,.12,.03)==0.
    # Fold Jacobian incl. oblique section. Probe both axes at varied points.
    p = np.random.default_rng(21).uniform(-512.,512.,(4096,3))
    for i in range(2):
        _,matrix = chart(p,i,U,D,FOLD)
        for k,off in enumerate(np.eye(3)*1.e-4):
            a,b = [chart(point,i,U,D,FOLD)[0] for point in (p+off,p-off)]
            assert abs((a-b)/.0002-matrix[:,k]).max()<2.e-8
        oriented = np.cross(matrix[:,:,0],matrix[:,:,1])@unit(np.cross(U[i],D))
        assert oriented.min()>.55
    # Complementary smooth weights. The broader parent chart is always
    # live before the narrower one, including at either end of the fade.
    a = np.linspace(0.,1.,4097)
    assert abs(u(.2,.8,a)+u(.2,.8,1.-a)-1.).max()<1.e-12
    assert np.max(np.diff(u(.2,.8,a)))<.00062
    return levels


def response(p,n,jac,maps,masks,minimum=0,mix=1.,relief=1.):
    cover,slope,rock = masks
    major,width = np.linalg.svd(jac,compute_uv=False).T
    g = gain(cover,slope,rock,width,mix=mix,size=1024>>minimum)
    s,j,m,fold,joints,tilt,lod,condition,w = sample_charts(p,n,jac,maps,minimum)
    # Restricted to the mineral signals. Hold the underlying stone neutral
    # (.10 linear), so no claim about final pixel colours or auto-exposure.
    k = 1.-u(.135,.38,width)
    patch = np.clip(.36+1.17*s[:,0],.42,1.41)
    cleft = np.clip(2.4*(.938-s[:,1]),0.,1.)*.78
    control = np.maximum(.022,.10*patch)*(1.-.31*cleft)
    fracture = 1.+(np.clip(.16+1.36*j[:,0],.31,1.31)-1.)*k*cover
    factor = np.clip(.86+1.58*(m[:,0]-.50),.36,1.32)
    pigment = [.80,.92,1.04]+np.outer(u(.24,.69,m[:,0]),[.24,.09,-.07])
    trial = np.clip((control*factor)[:,None]*pigment,.019,.34)@Y
    # Background on the margins is held at the same neutral value.
    old = (.10*(1.-cover)+control*cover)*fracture
    new = old+cover*g*(trial-control)*fracture
    before = 1.52*.91*fold+1.12*k[:,None]*joints
    after = before+(1.55*.91*relief*g[:,None])*tilt
    def normal(t):
        projected = t-n*(t*n).sum(1,keepdims=True)
        return unit(n+3.15*.87*.205*.78*cover[:,None]*projected)
    a,b = normal(before),normal(after)
    change = np.rad2deg(np.arccos(np.clip(np.sum(a*b,axis=1),-1.,1.)))
    # Two trilinear chart weights can sum to one plus a double ULP.
    # Reject any material error before restoring the UNorm limit.
    assert m[:,1].min()>=.399 and m[:,1].max()<=1.+1.e-12
    ao = 1.+cover*g*(np.minimum(1.,m[:,1])-1.)
    extra = (g>0.)*(1+((w>.20)&(w<.80)).astype(int))
    assert (new>0.).all() and ao.min()>=.399 and ao.max()<=1.
    return old,new,a,b,ao,change,extra,condition,lod,major,width,w


def diffuse(n,alt,key):
    # Sensitivity only. UE directional light points along -alt at yaw
    # 157. A neutral diffuse fill is held fixed across each comparison.
    el,az = np.deg2rad([alt,157.])
    sun = np.array([-np.cos(el)*np.cos(az),-np.cos(el)*np.sin(az),np.sin(el)])
    return 1.+key*np.maximum(0.,n@sun)


def pairs(box,p,n,old,new):
    # Pairs on the same terrain at 0.6 +/- 0.08 m, within 15 degrees of
    # strike or rise. Compare albedo variation after removing mean value.
    l,t,r,b = box
    ids = np.arange(len(p)).reshape((b-t)//2,(r-l)//2)
    dip = unit(D-n*(n@D)[:,None])
    result = np.zeros((2,3))
    for y in range(15):
        for x in range(1 if y==0 else -14,15):
            i = ids[:len(ids)-y,max(0,-x):ids.shape[1]-max(0,x)].ravel()
            j = ids[y:,max(0,x):ids.shape[1]-max(0,-x)].ravel()
            length = np.linalg.norm(p[i]-p[j],axis=1)
            take = abs(length-.60)<.08
            i,j = i[take],j[take]
            along = abs(((p[i]-p[j])*dip[i]).sum(1))/length[take]
            for axis,keep in enumerate((along<.25882,along>.96593)):
                a,b = i[keep],j[keep]
                result[axis] += [len(a),abs(old[a]-old[b]).sum()/old.mean(),
                                 abs(new[a]-new[b]).sum()/new.mean()]
    return result


def motion(grid,eye,p,n,jac,maps,swale):
    # Measure filtering at the *same* visible material points for a 2 m
    # change in eye X. No new geometry, gait, visibility or TAA assumed.
    face = unit(np.cross(jac[:,0],jac[:,1]))
    views = []
    for delta in (-1.,1.):
        offset = p-eye-[delta,0.,0.]
        depth = offset[:,:1]
        d = offset/depth
        deriv = np.stack([depth*(axis-d*((face@axis)/(d*face).sum(1))[:,None])
                          for axis in (np.array([0,1./640,0]),np.array([0,0,-1./640]))],axis=1)
        x,y,a,b,*_ = response(p,n,deriv,maps,mask(grid,p,n,deriv,swale))
        views.append((y-x,b-a))
    pigment = abs(views[1][0]-views[0][0])
    delta = np.linalg.norm(views[1][1]-views[0][1],axis=1)
    return np.column_stack((pigment,delta))


def toe(grid,z,maps,swale):
    # Dry mineral-to-grass edge just above the right boulder and beside it.
    # Terrain only. A ledge or grass can occlude the actual receiver.
    for box in ((990,304,1138,378),(1120,316,1248,400)):
        eye = np.array([43.61604,0.,.01*float(z)+.64])
        p,n,jac,_ = shoot(grid,eye,box,1)
        masks = mask(grid,p,n,jac,swale)
        old,new,a,b,ao,turn,extra,*_ = response(p,n,jac,maps,masks)
        width = box[2]-box[0]
        shape = (-1,width)
        ratio = (new/old).reshape(shape)
        rows = np.median(ratio,axis=1)
        gain_y = gain(*masks,np.linalg.svd(jac,compute_uv=False)[:,1])*masks[0]
        assert rows.min()>.93 and abs(np.diff(rows)).max()<.04
        active = extra>0
        assert np.array_equal(old[~active],new[~active])
        assert np.array_equal(a[~active],b[~active])
        print("toe",box[0],"mean effective weight, row median min/max, worst median step, ratio p05",
              np.round([np.mean(gain_y),rows.min(),rows.max(),abs(np.diff(rows)).max(),
                        np.percentile(ratio,5)],4))


def review(grid,z,maps,swale):
    results,walk = [],[]
    neighbours = np.zeros((2,3))
    for box in WINDOWS:
        eye = np.array([43.61604,0.,.01*float(z)+.64])
        p,n,jac,hit = shoot(grid,eye,box)
        masks = mask(grid,p,n,jac,swale)
        old,new,a,b,ao,turn,extra,cond,lod,major,width,w = response(p,n,jac,maps,masks)
        neighbours += pairs(box,p,n,old,new)
        walk.append(motion(grid,eye,p,n,jac,maps,swale))
        assert np.isfinite(turn).all() and extra.max()<=2
        print(box[0],"depth m, mm major/minor, fine weight, 95% condition, mip, reads before/after",
              np.round([hit.min(),hit.max(),1000*np.median(major),1000*np.median(width),
                        (1.-u(.0075,.041,width)).mean(),np.percentile(cond,95),lod.mean(),
                        1.+np.mean((w>0.)&(w<1.)),extra.mean()],3))
        results.append(np.column_stack([old,new,a,b,ao,turn,extra]))
        # Streaming and strong foreshortening. No stability claim for TAA.
        if box==WINDOWS[0]:
            for mip in (1,3,4,5):
                x,y,na,nb,vis,*_ = response(p,n,jac,maps,masks,mip)
                print("minimum mip",mip,"mean |delta|",round(float(abs(y-x).mean()),5))
                if mip==5:
                    assert np.array_equal(x,y) and np.array_equal(na,nb) and np.all(vis==1.)
    allrows = np.concatenate(results)
    old,new = allrows[:,:2].T
    a,b = allrows[:,2:5],allrows[:,5:8]
    ao,turn,extra = allrows[:,8:].T
    print("rays",len(turn),"reads",np.bincount(extra.astype(int)),"angle p50 p95 max",
          np.round(np.percentile(turn,[50,95,100]),2),"mean AO factor",round(float(ao.mean()),3))
    variation = neighbours[:,1:]/neighbours[:,:1]
    assert np.all(variation[:,1]>variation[:,0])
    print("pairs along/across",neighbours[:,0].astype(int),"mean changes",np.round(variation,4).tolist())
    stability = np.percentile(np.concatenate(walk),[50,95],axis=0)
    assert stability[1,0]<.001 and stability[1,1]<.01
    print("motion p50 p95 delta Y, delta normal",np.round(stability,5).tolist())
    assert np.percentile(turn,95)<20. and turn.max()<32.
    for name,alt,key in (("reflectance",0.,0.),("noon",61.,9./1.15),
                         ("cloud",61.,2./1.35),("low",9.,8./1.3)):
        x,y = old*diffuse(a,alt,key),new*diffuse(b,alt,key)
        print(name,"mean ratio, CV old/new, ratio p05 p50 p95",
              np.round([y.mean()/x.mean(),x.std()/x.mean(),y.std()/y.mean(),
                        *np.percentile(y/x,[5,50,95])],3))
        assert .57<y.mean()/x.mean()<1. and y.std()/y.mean()>x.std()/x.mean()


def main(root):
    if root:
        evidence(root)
    swale = [x-.5 for x in pyramid(Bake.DEST/"Swale/T_Swale_Field.tga",512)]
    maps = (pyramid(Bake.DEST/"Escarpment/T_Fissure_Field.tga",1024),
            pyramid(Bake.DEST/"Fracture/T_Fracture_Field.tga",2048),material())
    for digest,z,file,key in WORLD:
        print(digest)
        grid = load(file,key,(257,257,12),"<f4").astype(float)
        review(grid,z,maps,swale)
        toe(grid,z,maps,swale)


if __name__=="__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root",type=Path,help="Managed root containing Evidence and Tests")
    main(parser.parse_args().root)
