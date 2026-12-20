"""Read the actual 156 Saddle skin, both original tracks and the A31 lower mesh."""
from pathlib import Path
import hashlib
import math
import sys
import TestSaddle as saddle
import SaddleStep as climb
from TestPineContinuation import Rig,watch

np,lower,home,t,require=saddle.np,saddle.pc,saddle.h,saddle.t,saddle.require
ROOT='8f1ee32f199ee5c936f3cb60a12fda7f998d65ade6d190114eba2acd53cc5a67'
SHA='c724b42852973e9c3f74600a887b0fdde851a048e9c2993fc404a5233d505b9b'


class Body:
    def __init__(self,base):
        self.model,self.bind=t.setup()
        self.tree=saddle.bark()
        original=(base/'PineSaddle-147.glb').read_bytes()
        require(hashlib.sha256(original).hexdigest()==ROOT,'unverified native control source')
        before=Rig(original,lower.ROLES)
        self.first=t.local(before.sample(10,1.))
        old=t.gaps(self.first+[16.,0.,0.],self.model,self.tree)
        require(old[3]>1.2 and min(old)>.40,'fixed pads no longer miss')
        print('static grip at +16 cm, gaps mm',np.round(np.array(old)*10.,3))
        new=climb.study()
        require(len(new)==915960 and hashlib.sha256(new).hexdigest()==SHA,'changed study')
        self.rig=Rig(new,lower.ROLES+climb.EXTRA)
        self.rig.compare(before)
        self.faces=self.rig.skin.faces
        self.soles={p:t.check.foot_vertices(self.model,p) for p in home.PAWS}
        self.low,self.high=100.,0.
        self.wall=self.tail=self.slack=100.
        self.seam=self.slip=0.
        self.count=0
        self.anchors={}

    def local(self,role,phase):
        return t.local(self.rig.sample(role,phase))+[climb.travel(phase) if role==11 else 16.,0.,0.]

    def verify(self,pts,phase):
        _,locked,slack=climb.pose(self.bind,phase)
        self.slack=min(self.slack,slack)
        require(slack>1. and any(a in locked and b in locked for a,b in
                (('front_left','rear_right'),('front_right','rear_left'))),'lost diagonal support')
        # Ensure all vertices remain inside the measured vertical range.
        z=pts[:,0]/home.SCALE+56.
        require(z.min()>-5. and z.max()<110.,'no measured bark here')
        gap=t.cylinder(pts,self.faces)
        self.wall=min(self.wall,gap)
        a,b=self.model.parts['brush']
        self.tail=min(self.tail,np.hypot(pts[a:b,1],pts[a:b,2]).min()-t.RAD)
        require(gap>.08 and not t.check.intersections(pts[self.faces],self.tree),'carrier or visual clash')
        for paw,(station,*_) in locked.items():
            foot=pts[self.soles[paw]]
            depth=t.check.gaps(foot,self.tree).min()
            require(.03<depth<.105,'held paw missed or buried')
            self.low,self.high=min(self.low,depth),max(self.high,depth)
            ref=self.anchors.setdefault((paw,station),foot.copy())
            self.slip=max(self.slip,np.linalg.norm(foot-ref,axis=1).max())
        self.count+=1

    def dense(self):
        self.seam=float(np.linalg.norm(self.first-self.local(11,0.),axis=1).max())
        for role in (12,13):
            for end in (0.,1.):
                self.seam=max(self.seam,np.linalg.norm(self.local(11,1.)-self.local(role,end),axis=1).max())
        require(self.seam<.0001,'jump in silhouette')
        ref=self.rig.skin.weights
        packed=[watch.pack(self.rig.skin,n,b) for n in (255,65535) for b in (0.,.99)]
        for role in (11,12,13):
            for j in range(193):
                u=j/192.
                stage=u if role==11 else 1.
                self.verify(self.local(role,u),stage)
                # Held-out phases stress weight remapping on ears and limbs.
                if j in (0,19,54,98,117,164,192):
                    for weights in packed:
                        self.rig.skin.weights=weights
                        self.verify(self.local(role,u),stage)
                    self.rig.skin.weights=ref
        require(len(self.anchors)==sum(map(len,climb.STATIONS)),'missing contact')

    def tapes(self,base,bridge):
        floor=math.inf
        for rate in (24,60):
            prior=(base/f'PineReturn-147.{rate}frames').read_bytes()
            require(prior==bridge.tape(rate,1),'host no longer matches')
            for side in (-1,1):
                raw=climb.append(prior,rate,side)
                rows=list(lower.FORMAT.iter_unpack(raw[len(prior):]))
                require(raw.startswith(prior) and len(rows)==rate*3//4,'lost or duplicated catch')
                for j,row in enumerate(rows,1):
                    role,u=row[:2]
                    above=j>rate//2
                    phase=(j-rate//2)*4./rate if above else j*2./rate
                    require(role==((12 if side<0 else 13) if above else 11) and
                            abs(phase-u)<1.e-7,'wrong time or direction')
                    # Reconstruct the packed frame independently. The
                    # incoming roll belongs to the fallen log, not the tree.
                    root=np.array(row[2:5])
                    x=bridge.frame.T@np.array(row[5:8])
                    z=bridge.frame.T@np.array(row[8:11])
                    y=np.cross(z,x)
                    require(np.linalg.norm(y)>.99999 and abs(x@z)<.000001,'bad packed axes')
                    x/=np.linalg.norm(x)
                    y/=np.linalg.norm(y)
                    z=np.cross(x,y)
                    frame=(bridge.zero+bridge.frame.T@root+6.4*z,x,y,z)
                    world=t.check.place(self.rig.sample(role,u),frame)
                    floor=min(floor,t.ground(world,np.array(bridge.trail.cm)).min())
                    local=bridge.trail.local(world)
                    require(np.linalg.norm(local-self.local(role,u),axis=1).max()<.0001,'root space drift')
                    self.verify(local,1. if above else u)
                print(rate,side,len(raw)//lower.FORMAT.size,hashlib.sha256(raw).hexdigest())
            for wrong in (prior[:-1],prior[:-3]+b'bad',bytes(len(prior))):
                try:climb.append(wrong,rate,1)
                except ValueError:continue
                raise AssertionError('accepted different landing')
        require(floor>40.,'swept below the original grip')
        print('min floor cm',floor)


def draft():
    import SaddleStepReview as review
    label,audit=review.select()
    raw=climb.study()
    src=review.review['checked'](label,raw)
    rig=Rig(raw,review.PIN[4])
    for row in review.review['frames'](label,src):
        audit.frame(*row)
    def between(role,u):
        j=math.floor(u*96.)
        require(abs((u*96.-j)-.5)<1.e-6,'expected half key')
        q={}
        for k,curve in rig.tracks[review.PIN[4].index(role)].items():
            a,b=curve[j:j+2]
            require(home.land.dot(a,b)>0.,'rotation reversal')
            q[k,'rotation']=home.land.unit(home.land.add(a,b))
        m=home.land.rig['mats'](rig.nodes,rig.parents,q)
        order=(0,2,1)
        return {k:(home.land.rig['cm'](home.land.rig['apply'](m[k],(0.,0.,0.))),
                tuple(tuple(m[k][j][i] for j in order) for i in order)) for k in src[-2]}
    example=between(climb.ROLE,.5/96.)
    for joint in ('front_right','claw_rear_left'):
        edited=example.copy()
        edited[joint]=((0.,0.,0.),edited[joint][1])
        try:review.Audit().grip(climb.ROLE,.5/96.,edited)
        except ValueError:continue
        raise AssertionError('missing support accepted')
    print(audit.complete(between,src[-1]))


def test(folder,log,base):
    draft()
    body=Body(base)
    body.dense()
    body.tapes(base,lower.Link(lower.walk.read(folder,log)))
    print('poses and stations',body.count,len(body.anchors))
    print('mm paw min, max, carrier, tail, limb slack, join, planted drift',
          np.array([body.low,body.high,body.wall,body.tail,body.slack,body.seam,body.slip])*10.)
    require(body.count==789 and body.slip<.03,'paw shifted or skipped samples')


if __name__=='__main__':
    test(*map(Path,sys.argv[1:]))
