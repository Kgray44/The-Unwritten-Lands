"""Actual 101 crown and first grip. Check the pinned lower section offline."""
from pathlib import Path
import hashlib
import math
import sys
import PineContinuation as pc
from TestPineContinuation import Rig,watch

t,h,np,require=pc.test,pc.home,pc.np,pc.require


REFERENCE=Path(__file__).with_name('SaddleBase.csv')


def extract():
    # Optional independent comparison with the original A31 source.
    import Canopy
    trunk=Canopy.model('Saddle',0)
    require(len(trunk.faces)==25176,'different close mesh')
    tri=np.array(trunk.points,dtype=np.float32).astype(float)[np.array(trunk.faces)]
    return tri[(tri[:,:,2].min(axis=1)<=110)&(tri[:,:,2].max(axis=1)>=-5)]


def bark():
    tri=np.loadtxt(REFERENCE,delimiter=',',dtype='<f4').reshape(-1,3,3)
    require(len(tri)==1519 and hashlib.sha256(tri.tobytes()).hexdigest()==
            '4b9c435981cb09ea34584dc9f8e93302e474a89d7aa127fcaecefb4b93babfb7','changed Saddle base')
    tri=tri.astype(float)
    c,s=math.cos(h.PORTAL),math.sin(h.PORTAL)
    b=(tri-(4.,-2.,56.))@np.array([[0.,s,c],[0.,-c,s],[1.,0.,0.]])*h.SCALE
    return b,b.min(axis=1),b.max(axis=1)


def run(folder,log):
    source=pc.walk.read(folder,log)
    trail=t.Trail(source)
    model,_=t.setup()
    tree=bark()
    prior=pc.encode()
    require(hashlib.sha256(prior).hexdigest()==pc.PIN[1],'lost original')
    control=Rig(prior,pc.ROLES)
    original=t.local(control.sample(8,1.))
    old=t.gaps(original,model,tree)
    require(old[2]>.39 and old[3]>.18,'missing rear misses')
    raw=pc.encode(saddle=True)
    pc.pc.selection(['-PineReturnReview'])
    pc.pc.review['checked']('PineReturn',raw)
    rig=Rig(raw,pc.ROLES)
    control.tracks={k:v for k,v in control.tracks.items() if k<8}
    rig.compare(control)
    # Check the entire skin including the rise and both alert orientations.
    tested=0
    lo,hi=float('inf'),0.
    minimum=100.
    cm=np.array(trail.cm)
    for k in (8,9,10):
        for j in range(193):
            phase=j/192.
            p=t.check.place(rig.sample(k,phase),trail.rise(phase if k==8 else 1.))
            pts=trail.local(p)
            minimum=min(minimum,t.ground(p,cm).min(),t.cylinder(pts,rig.skin.faces))
            if k>8 or j==192:
                a,b=watch.contact(pts,model,rig.skin.faces,tree)
                lo,hi=min(lo,a),max(hi,b)
            else:
                require(not t.check.intersections(pts[rig.skin.faces],tree),'rise crossed bark')
            tested+=1
    require(minimum>.01 and tested==579,'lost ground or trunk clearance')
    print('PASS',tested,'source and midpoints, old mm',np.array(old)*10,
          'new mm',lo*10,hi*10,'minimum carrier or floor mm',minimum*10)
    return raw


if __name__=='__main__':
    verified=run(Path(sys.argv[1]),Path(sys.argv[2]))
    if sys.argv[3:]==['--export']:
        with (Path(__file__).resolve().parents[2]/'Local/Fauna/PineSaddle-147.glb').open('xb') as out:
            out.write(verified)
