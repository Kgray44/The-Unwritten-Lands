"""First contact under actual 101 bark. Simulated weights and quantization only."""
from pathlib import Path
import sys
import hashlib
import math

import PineHomeCheck as test
import PineAttend as attend

home,land,np,check=test.home,test.land,test.np,test.check
require=home.require


def pack(skin,unit,bias):
    # Every blended vertex has two weights. Test both possible roundings
    # of the first weight and assign the exact remainder to the other.
    w=skin.weights
    require((w[:,2:]==0).all() and (w[:,1]>0).sum()==342,'different blend layout')
    n=np.floor(np.rint(w[:,0]*100.)*unit/100.+bias)
    require((n>=0).all() and (n<=unit).all(),'weight bounds')
    return np.column_stack((n,unit-n,np.zeros((len(n),2))))/unit


def compress(mat):
    # Simulate rounding matrix components in model space, then
    # renormalize. Translation quantization to 1/100 mm. Neither models
    # actual ACL nor certifies the Unreal importer.
    packed={}
    for name,v in mat.items():
        q=np.array(v,dtype=float)
        b=np.rint(q[:3,:3]*32767.)/32767.
        x=b[:,0]/np.linalg.norm(b[:,0])
        z=np.cross(x,b[:,1])
        z/=np.linalg.norm(z)
        q[:3,:3]=np.column_stack((x,np.cross(z,x),z))
        q[:3,3]=np.rint(q[:3,3]*1e5)*1.e-5
        packed[name]=q
    return packed


def contact(pts,model,faces,bark):
    interval=test.gaps(pts,model,bark)
    require(min(interval)>.03 and max(interval)<.105,'grip lost')
    require(test.cylinder(pts,faces)>.08,'physical proxy crossed')
    require(not check.intersections(pts[faces],bark),'visible bark penetration')
    return min(interval),max(interval)


def proof(trail,model):
    raw=attend.study(model)
    previous=home.study(model,0)
    require(hashlib.sha256(previous).hexdigest()=='ae1b30bcc9cf9aac6607cf83c22e1655ade39cdd1a8e1a9ff7effdffe63bd351',
            'changed catch')
    prior=test.end(previous,home.ROLES)
    bark=test.shaft(0)
    skin=check.Skin(raw)
    ref=skin.weights.copy()
    weights=[pack(skin,unit,bias) for unit in (255,65535) for bias in (0.,.99)]
    support=np.concatenate([check.foot_vertices(model,paw) for paw in home.PAWS])
    held=err=shift=worst=0.
    peak={}
    min_cm=100.
    count=packed=0
    # The reported gap is at the pads. It is measured against source
    # triangles separately from the whole-skin collision test.
    contact(prior,model,skin.faces,bark)
    for samples in (check.samples(raw,attend.ROLES),test.cuts(raw)):
        for r,t,pose in samples:
            count+=1
            skin.weights=ref
            p=test.local(skin.vertices(pose))
            if t in (0.,1.):
                require(np.linalg.norm(p-prior,axis=1).max()<.001,'catch seam')
            held=max(held,np.linalg.norm(p[support]-prior[support],axis=1).max())
            if t==.5:
                peak[r]=float(100.*pose['nose'][2][3])
            changed=skin.faces[np.any((p!=prior).any(axis=1)[skin.faces],axis=1)]
            a,b=contact(p,model,changed if len(changed) else skin.faces,bark)
            min_cm=min(min_cm,a)
            worst=max(worst,b)
            # Select different interior poses from each motion. Never
            # replace the full uncompressed motion with this sub-sample.
            if count%23 and t not in (0.,.5,1.):continue
            adjusted=compress(pose)
            for w in weights:
                packed+=1
                skin.weights=w
                v=test.local(skin.vertices(adjusted))
                err=max(err,np.linalg.norm(v-p,axis=1).max())
                shift=max(shift,np.linalg.norm(v[support]-prior[support],axis=1).max())
                a,b=contact(v,model,skin.faces,bark)
                min_cm=min(min_cm,a)
                worst=max(worst,b)
    print('SHA256',hashlib.sha256(raw).hexdigest(),len(raw))
    print('time',attend.DURATION,'contact',count,'packed',packed,'nose cm',peak)
    print('max drift, packed, skin, gap cm',held,shift,err,min_cm,worst)
    require(count==578 and packed>=110 and held<.001 and shift<.01 and err<.025 and
            peak[attend.ROLES[0]]<-.6 and peak[attend.ROLES[1]]>.6,'unverified response')
    # The aperture margin at touchdown can be smaller than the static
    # gap. Keep the whole brush and the curved feet through the last
    # moving catch frames under the same simulated influence roundings.
    old=check.Skin(previous)
    sweep=0
    simple=100.
    for r,t,mat in check.samples(previous,home.ROLES):
        if r!='SpireCatch' or t<.75 or (round(192*t)%4):continue
        frame=trail.rise(t)
        pose=compress(mat)
        for weights_for_frame in weights:
            old.weights=weights_for_frame
            p=trail.local(check.place(old.vertices(pose),frame))
            require(not check.intersections(p[old.faces],bark),'packed entry hits wood')
            simple=min(simple,test.cylinder(p,old.faces))
            sweep+=1
    require(sweep==52 and simple>.08,'packed grip hits carrier')
    print('packed catches',sweep,'minimum carrier cm',simple)
    # Reject contamination by rest, an unsupported higher station, or
    # a mismatched visible tier. Do not infer higher clearance from the toe.
    for gap,stem in ((np.array([0.,0.,-.65]),bark),
                     (np.array([50.*home.SCALE,0.,0.]),bark),
                     (np.zeros(3),test.shaft(3))):
        try:contact(prior+gap,model,skin.faces,stem)
        except (AssertionError,RuntimeError,ValueError):pass
        else:raise AssertionError('wrong surface or station passed')
    require(test.walk.clear((home.PORTAL,56.),(home.PORTAL,106.)),'higher recovery changed')
    upper=prior+np.array([50.*home.SCALE,0.,0.])
    print('unchanged offsets at high grip cm',test.gaps(upper,model,bark))
    print('PASS first planted interval only')


if __name__=='__main__':
    src=test.walk.read(Path(sys.argv[1]),Path(sys.argv[2]))
    proof(test.Trail(src),test.setup()[0])
