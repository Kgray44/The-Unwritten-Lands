"""Compare the real editor prefix and two capture clocks. No file writes."""
from pathlib import Path
import hashlib
import json
import math
import re
import sys
import PineContinuation as link
import PineGlade
from PineContinuation import test,require,np,FORMAT,home
import PineAttendCheck as watch


def installed(data,rate,baseline):
    require(len(PineGlade.check(data)[0])==22,'incorrect live survey')
    # Witness the existing six clips, same installed pair and same 38.
    def one(pattern):
        rows=re.findall(pattern,data)
        require(len(rows)==1,'wrong visit')
        return rows[0]
    ticket=one(r'WILDS_WINDFALL pass=1 diagnostic=1 ticket=(\d+) tree=876185976927 log=9537249463941399647 '
               r'candidate=4065573845 member=2624965040 existing=38 ')
    require(one(r'WILDS_SPRING pass=1 ticket=(\d+) log=9537249463941399647 low=2\.886426 steps=10 ')==ticket and
            one(r'WOODLAND_STORM linked=1 generation=(\d+) event=9537249463941399647 standing=876185976927')==ticket and
            one(r'PINE_READY generation=(\d+) start=')==ticket,'different support or host')
    args=one(r'LogInit: Command Line: (.+)').split()
    require({'-PineGladeMotion','-PineGlade','-PineSpring','-PineWindfall','-fps=24'}<=set(args) and
            ('-PineGladeDetail' in args)==(rate==60),'wrong camera rate')
    frames=re.findall(r'PINE_PREVIEW generation=(\d+) event=9537249463941399647 frame=(\d+) action=(\d+) '
                      r'phase=([\d.]+) plants=22\b',data)
    n=link.PREFIX[rate][0]
    require(len(frames)==data.count('PINE_PREVIEW ')==n and len(baseline)==n*FORMAT.size,'prefix length')
    for j,((seen,index,k,t),(role,phase,*_)) in enumerate(zip(frames,FORMAT.iter_unpack(baseline))):
        require(seen==ticket and int(index)==j and int(k)==role and abs(float(t)-phase)<.000002,
                'changed crossing clock')


class Rig:
    def __init__(self,raw,names):
        n=int.from_bytes(raw[12:16],'little')
        self.doc=d=json.loads(raw[20:20+n])
        binary=memoryview(raw)[28+n:]
        self.skin=test.check.Skin(raw)
        self.nodes=d['nodes']
        self.parents={j:i for i,p in enumerate(self.nodes) for j in p.get('children',[])}
        require(tuple(a['name'] for a in d['animations'])==names,'wrong clip order')
        self.tracks={}
        for i,clip in enumerate(d['animations']):
            tracks=self.tracks[i]={}
            for ch in clip['channels']:
                s=clip['samplers'][ch['sampler']]
                j=ch['target']['node']
                require(s['interpolation']=='LINEAR' and ch['target']['path']=='rotation' and
                        j not in tracks,'wrong joint or root translation')
                clock=home.land.rig['vectors'](d,binary,s['input'])
                seq=home.land.rig['vectors'](d,binary,s['output'])
                require(len(clock)==len(seq)==97 and
                        all(abs(value[0]-k/96.)<1.e-6 for k,value in enumerate(clock)),'different keys')
                tracks[j]=seq

    def compare(self,old):
        require(self.nodes==old.nodes and all(np.array_equal(getattr(self.skin,k),getattr(old.skin,k))
                for k in ('faces','ids','weights','points','inverse')),'original skin changed')
        require(all(self.tracks[k]==v for k,v in old.tracks.items()),'original poses changed')

    def sample(self,role,t):
        require(0.<=t<=1.,'bad phase')
        j=min(95,int(t*96.))
        u=t*96.-j
        values={}
        for node,track in self.tracks[role].items():
            a,b=track[j:j+2]
            theta=math.acos(min(1.,home.land.dot(a,b)))
            require(theta<.5,'angular discontinuity')
            f=u if theta<1.e-5 else math.sin(theta*u)/(math.sin(theta*u)+math.sin(theta*(1.-u)))
            values[node,'rotation']=home.land.unit(home.land.add(a,home.land.mul(home.land.sub(b,a),f)))
        return self.skin.vertices(home.land.rig['mats'](self.nodes,self.parents,values))


def placement(entry,bridge):
    role,t,x,y,z,*axes=entry
    require(role in range(11) and 0.<=t<=1.,'unsigned role')
    a,b=np.array(axes).reshape(2,3)
    # MakeFromXZ holds X fixed and re-orthogonalizes Z.
    require(abs(a@b)<1.e-6 and abs(a@a-1.)<1.e-6 and abs(b@b-1.)<1.e-6,'corrupt frame')
    f=a/np.linalg.norm(a)
    left=np.cross(b,f)
    left/=np.linalg.norm(left)
    up=np.cross(f,left)
    base=np.array([x,y,z])+6.4*up
    rot=bridge.frame.T
    return bridge.zero+rot@base,rot@f,rot@left,rot@up


def verify(bridge,rig,raw,rate,side,contact):
    prefix=link.pc.crossing(rate)
    n=len(prefix)//FORMAT.size
    require(raw.startswith(prefix) and len(raw)==(77 if rate==24 else 190)*FORMAT.size,'tape')
    rows=list(FORMAT.iter_unpack(raw))[n:]
    seq=[6,7,7,7,7,8,9 if side<0 else 10]
    # Test every cut in packed float coordinates including the repeated role.
    trail=bridge.trail
    prior=test.check.place(rig.sample(5,1.),home.spring.frame('ForestReady',1.))@bridge.frame+bridge.zero
    seam=0.
    for i,role in enumerate(seq):
        p,q=[test.check.place(rig.sample(role,t),placement(FORMAT.unpack(bridge.packet(i,t,side)),bridge))
             for t in (0.,1.)]
        seam=max(seam,np.linalg.norm(prior-p,axis=1).max())
        prior=q
    require(seam<.001,'wrong portal or join')
    cm=np.array(trail.cm)
    low=1.e5
    gap=1.e5
    loss=0.
    s=-1
    last,phase=-1,-1.
    model,_=test.setup()
    tree=test.shaft(0)
    ids=np.concatenate([test.check.foot_vertices(model,k) for k in home.PAWS])
    plants=[math.inf]*5
    for j,row in enumerate(rows):
        role,t,*_=row
        if role!=last or t<phase:
            s+=1
            require(s<len(seq) and role==seq[s],'skipped stride')
        last,phase=role,t
        form=placement(row,bridge)
        target=bridge.segment(s,t)
        error=np.linalg.norm(np.array(form)-np.array(target),axis=1).max()
        loss=max(loss,error)
        require(error<.0001,'misregistered origin')
        points=test.check.place(rig.sample(role,t),form)
        floor=test.ground(points,cm)
        low=min(low,floor.min())
        if s<=5:
            if s<=4 and t>=.5:plants[s]=min(plants[s],floor[ids].min())
            if s>=1 and t<.5:plants[s-1]=min(plants[s-1],floor[ids].min())
        if s>=5:
            local=trail.local(points)
            gap=min(gap,test.cylinder(local,rig.skin.faces))
            if s==6:
                watch.contact(local,model,rig.skin.faces,tree)
    require(s==6 and phase==1. and low>.01 and gap>.03,'floor, body or final hold')
    require(loss<.0001 and np.isfinite(plants).all(),'transform or skipped plant')
    if contact:require(max(plants)<.05,'missed ground plant')
    else:require(max(plants)>1.4,'missing temporal control')
    print(rate,side,contact,'poses',len(rows),'ground, proxy, seam, transform mm',
          *(round(x*10.,6) for x in (low,gap,seam,loss)),'closest plant mm',np.round(np.array(plants)*10.,4))
    return plants


def run(folder,log,source,normal,detail):
    raw=source.read_bytes()
    require(len(raw)==link.pc.PIN[0] and hashlib.sha256(raw).hexdigest()==link.pc.PIN[1],'source digest')
    model=link.encode()
    print('candidate bytes and digest',len(model),hashlib.sha256(model).hexdigest())
    require((len(model),hashlib.sha256(model).hexdigest())==link.PIN[:2],'different candidate')
    rig=Rig(model,link.ROLES)
    rig.compare(Rig(raw,link.pc.ROLES))
    bridge=link.Link(link.walk.read(folder,log))
    rejected=0
    def refuse(fn):
        try:fn()
        except ValueError:return 1
        raise AssertionError('unexpected pass')
    for rate,record in ((24,normal),(60,detail)):
        log_text=record.read_text(errors='replace')
        original=link.pc.crossing(rate)
        installed(log_text,rate,original)
        for a,b in [('existing=38 ','existing=37 '),('low=2.886426','low=2.886425'),
                    ('frame=2 action=','frame=1 action='),('frame=0 action=0','frame=0 action=1')]:
            require(a in log_text,'different evidence schema')
            rejected+=refuse(lambda:installed(log_text.replace(a,b,1),rate,original))
        for side in (-1,1):
            for fitted in (False,True):
                tape=bridge.tape(rate,side,contacts=fitted)
                print(hashlib.sha1(tape).hexdigest(),end=' ')
                verify(bridge,rig,tape,rate,side,fitted)
        # Plausible wrong placements and role rewrites should fail even
        # with an unmodified 38/95 frame editor sequence.
        at=len(original)
        first=list(FORMAT.unpack_from(tape,at))
        for field,delta in ((0,1),(1,.1),(3,.2),(8,1.)):
            bad=first.copy()
            bad[field]+=delta
            corrupted=original+FORMAT.pack(*bad)+tape[at+FORMAT.size:]
            rejected+=refuse(lambda:verify(bridge,rig,corrupted,rate,1,True))
    print('PASS refused',rejected,'control checks the six-action editor prefix')


if __name__=='__main__':
    run(*map(Path,sys.argv[1:]))
