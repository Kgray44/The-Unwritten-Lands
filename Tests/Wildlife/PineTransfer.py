"""Independent hind-pad transfers for the PineBody source study.

No locomotion, pawn movement, whole-body pivot, changing grips or world controls.
An open contact plane is required. The identity and terrain remain host-owned.
"""
import math
from pathlib import Path
import runpy

reviewer=runpy.run_path(str(Path(__file__).with_name('PineReview.py')))
stage,rig,art,require=(reviewer[k] for k in ('stage','rig','art','require'))


def smooth(a,b,t):
    u=min(1.,max(0.,(t-a)/(b-a)))
    return u*u*(3.-2.*u)


def grip(t,reverse):
    pose=stage['moments'](False,t)
    for side,sign,start in (('left',1.,0.),('right',-1.,.5)):
        u=(1.-t if reverse else t)-start
        # Lift on the heel, sweep outward away from the belly, then settle.
        # The opposite hind pad stays fixed throughout this half.
        lift=.49*(smooth(.015,.15,u)-smooth(.35,.485,u))
        angle=sign*math.pi*smooth(.15,.35,u)
        z,w=math.sin(lift*.5),math.cos(lift*.5)
        y,v=math.sin(angle*.5),math.cos(angle*.5)
        pose['hock_'+side]=(0.,0.,z,w)
        # inverse heel rotation times the desired component-space pad rotation
        pose['rear_'+side]=(z*y,w*y,-z*v,w*v)
    return pose


def channels():
    return dict(PrepareDescent=lambda t:grip(t,False),RetakeUpright=lambda t:grip(t,True))


def extended(m):
    return stage['package'](m,channels())


def pose_tracks(doc,data,clip):
    return {doc['nodes'][c['target']['node']]['name']:
            rig['vectors'](doc,data,clip['samplers'][c['sampler']]['output']) for c in clip['channels']}


def between(a,b,f):
    # glTF LINEAR rotation uses shortest-path unit quaternion interpolation.
    d=rig['dot'](a,b)
    require(d>0.,'ambiguous turn between keys')
    angle=math.acos(min(1.,d))
    if angle<1.e-7:
        return a
    return tuple((math.sin((1.-f)*angle)*x+math.sin(f*angle)*y)/math.sin(angle)
                 for x,y in zip(a,b))


def validate(m,raw,holds):
    n=int.from_bytes(raw[12:16],'little')
    doc=stage['json'].loads(raw[20:20+n])
    data=memoryview(raw)[28+n:]
    nodes=doc['nodes']
    parent={c:i for i,node in enumerate(nodes) for c in node.get('children',[])}
    index={node['name']:i for i,node in enumerate(nodes)}
    samples={}
    feet=('front_left','front_right','rear_left','rear_right')
    source=[(key,point,weights) for key,(start,end) in m.parts.items()
            if key.startswith(('digit_rear','pad_rear','heel_rear'))
            for point,_,weights in m.points[start:end]]
    for clip in doc['animations'][2:]:
        name=clip['name']
        down=name=='PrepareDescent'
        start,end=('BarkWatch','HeadDownHold') if down else ('HeadDownHold','BarkWatch')
        rows=list(reviewer['decode'](doc,data,clip))
        samples[name]=[(t,{k:p[k] for k in m.bind}) for t,p,_ in rows]
        for key,i in ((start,0),(end,-1)):
            reviewer['compare'](holds[key][i][1],samples[name][i][1],.0001)
        tracks=pose_tracks(doc,data,clip)
        low=math.inf
        clearance=math.inf
        peak=0.
        active=set()
        for j in range(97):
            i=min(23,j//4)
            pose={(index[k],'rotation'):between(v[i],v[i+1],j/4.-i) for k,v in tracks.items()}
            matrix=rig['mats'](nodes,parent,pose)
            def point(k):
                return rig['cm'](rig['apply'](matrix[k],(0.,0.,0.)))
            lifted=set()
            for k in feet:
                pad=point(k)
                claw=point('claw_'+k)
                if math.dist(pad,m.bind[k])>.0001:
                    lifted.add(k)
                if abs(claw[1]-pad[1])>.10:
                    require(('left' in k)==(claw[1]<pad[1]),'sweep toward body')
                    clearance=min(clearance,claw[2])
                peak=max(peak,pad[2])
            require(len(lifted)<=1 and not lifted.intersection(feet[:2]),'lost support')
            active.update(lifted)
            for key,p,weights in source:
                if not any(side in key for side in ('left','right') if 'rear_'+side in lifted):
                    continue
                z=0.
                for k,w in weights.items():
                    local=stage['gl'](art['sub'](p,m.bind[k]))
                    z+=w*100.*rig['apply'](matrix[k],local)[1]
                low=min(low,z)
        require(active==set(feet[2:]) and .6<clearance<2. and low>0.,'hind clearance')
        print(name,'peak pad cm',round(peak,4),'sweeping claw cm',round(clearance,4),
              'lowest moving geometry cm',round(low,4))
    require(samples.keys()==channels().keys(),'missing transfer')
    return samples


def controls():
    m,holds=reviewer['controls']()
    raw=extended(m)
    holds.update(validate(m,raw,holds))
    print('PASS two holds, two transfers, 194 subframe samples, bytes',len(raw))
    return m,holds


def review(mesh,actions):
    return reviewer['compare_native'](mesh,actions,*controls())


if __name__=='__main__':
    m,holds=controls()
    def unsafe(t):
        frame=grip(t,False)
        frame['hock_left']=(0.,0.,0.,1.)
        u=math.pi*.5*smooth(.15,.35,t)
        frame['rear_left']=(0.,math.sin(u),0.,math.cos(u))
        return frame
    try:
        validate(m,stage['package'](m,dict(channels(),PrepareDescent=unsafe)),holds)
    except ValueError as error:
        require(str(error)=='hind clearance','unexpected rejection '+str(error))
    else:
        raise AssertionError('accepted a planted sweep')
    print('PASS planted sweep rejected')
