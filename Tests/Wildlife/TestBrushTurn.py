"""Evaluate packed pivot tracks using the Wilds host's fixed-anchor time law."""
import hashlib
import json
import math
from pathlib import Path
import runpy
import struct

here = Path(__file__).resolve().parent
p = runpy.run_path(str(here/'BrushTurn.py'))
check = runpy.run_path(str(here/'PineEscapeCheck.py'))
rig = check['rig']
require = p['require']
rate = p['RATE']
identity = (0.,0.,0.,1.)


def decode(raw):
    n = int.from_bytes(raw[12:16],'little')
    doc = json.loads(raw[20:20+n])
    data = memoryview(raw)[28+n:]
    nodes = doc['nodes']
    parents = {child:i for i,node in enumerate(nodes) for child in node.get('children',[])}
    def rows(which,fmt):
        a = doc['accessors'][which]
        v = doc['bufferViews'][a['bufferView']]
        require(a['count']==rate+1 and v['byteLength']==struct.calcsize(fmt)*(rate+1),'grid')
        return list(struct.iter_unpack(fmt,data[v['byteOffset']:v['byteOffset']+v['byteLength']]))
    def matrices(q):
        return rig['mats'](nodes,parents,{(i,'rotation'):q[node['name']]
                                       for i,node in enumerate(nodes) if node['name'] in q})
    for clip in doc['animations']:
        tracks = {}
        for c in clip['channels']:
            channel = c['target']
            name = nodes[channel['node']]['name']
            s = clip['samplers'][c['sampler']]
            require(s['interpolation']=='LINEAR' and channel['path']=='rotation' and
                    name!='root' and name not in tracks,'unexpected track')
            require(all(abs(t-i/rate)<1.e-6 for i,(t,) in enumerate(rows(s['input'],'<f'))),'time')
            keys = rows(s['output'],'<4f')
            require(all(abs(math.hypot(*q)-1.)<1.e-6 for q in keys),'non-unit rotation')
            require(all(rig['dot'](a,b)>0. for a,b in zip(keys,keys[1:])),'rotation flip')
            tracks[name] = [p['unit'](q) for q in keys]
        yield clip['name'],tracks,matrices


def between(m,reach,old,new):
    # An ancestor's constant shortest-arc angular travel bounds the
    # operator norm of its rotation derivative on the unit interval.
    # Product rule gives the square of summed travel for each link's
    # second derivative. The maximum chord deviation is sup |p''| / 8.
    omega,extra = {},{}
    bound = 0.
    for k,base in m.bind.items():
        parent = m.parent[k]
        omega[k] = extra[k] = 0.
        if parent:
            omega[k] = omega[parent]
            extra[k] = extra[parent]+math.dist(base,m.bind[parent])*omega[parent]**2/8.
        if k in old:
            omega[k] += 2.*math.acos(min(1.,rig['dot'](old[k],new[k])))
        bound = max(bound,extra[k]+reach.get(k,0.)*omega[k]**2/8.)
    return bound


def inspect(m,raw):
    skin = check['skin'](m)
    reach = {}
    for _,weights in skin:
        require(min(w for _,w,_ in weights)>=0. and abs(sum(w for _,w,_ in weights)-1.)<1.e-6,'weights')
        for joint,_,off in weights:
            reach[joint] = max(reach.get(joint,0.),100.*math.hypot(*off))
    poses = {}
    for role,tracks,matrices in decode(raw):
        degrees = {'PivotLeft':-180.,'PivotRight':180.}[role]
        previous = {}
        margin = floor = 100.
        radius = slip = old = deviation = 0.
        count = 0
        rows = []
        for i in range(rate+1):
            q = {k:v[i] for k,v in tracks.items()}
            if previous:
                deviation = max(deviation,between(m,reach,previous,q))
            previous = q
            if i in (0,rate):
                neutral = p['brush']['posture'](0.,'LowHold')
                require(all(abs(abs(rig['dot'](v,neutral.get(k,identity)))-1.)<1.e-6
                            for k,v in q.items()),'bad join')
            for half in (0,1) if i<rate else (0,):
                t = (i+.5*half)/rate
                values = q if not half else {k:p['unit'](p['add'](v[i],v[i+1])) for k,v in tracks.items()}
                mat = matrices(values)
                _,feet,slack,yaw = p['sample'](m,t,degrees)
                margin = min(margin,slack)
                require(sum(active for _,_,active in feet.values())>=2,'unsupported')
                for foot,(heading,lift,held) in feet.items():
                    # The planted pad and a second point near the tip
                    # must both stay still in world space.
                    if not held:
                        continue
                    for x in (0.,1.9):
                        tip = (x,0.,0.)
                        bind = p['add'](p['back'](m.bind[foot]),tip)
                        point = p['mul'](rig['apply'](mat[foot],p['mul'](tip,.01)),100.)
                        wanted = p['rotate'](p['axis'](1,-heading),bind)
                        base = p['rotate'](p['axis'](1,-yaw),bind)
                        result = p['rotate'](p['axis'](1,-yaw),point)
                        old = max(old,math.dist(base,wanted))
                        slip = max(slip,math.dist(result,wanted))
                        count += 1
                for _,x,up,z in check['deform'](skin,mat):
                    floor = min(floor,up)
                    radius = max(radius,math.hypot(x,z,up-11.82))
                if not half:
                    rows.append((t,{k:rig['cm'](rig['apply'](mat[k],(0.,0.,0.))) for k in m.bind}))
        # 454 measurements and V6 maximum grade. The animal is upright,
        # centred within 1 mm and has zero host lift while pivoting.
        # Each key interval was bisected by its exact shortest arc midpoint.
        deviation *= .25
        extent = (radius+deviation+.01)*1.06
        incline = math.hypot(1.,.23)
        height = 11.82*1.06+.12+1.8
        side = 24.-(extent+.1*incline+height*.23/incline)
        behind = 87.-(52.*incline+extent+.1*incline+height*.23/incline)
        vertical = min(25.+(11.82*.94+.12-1.8)/incline-extent,50.-height-extent)
        print(role,'contact samples',count,'rigid vs planted cm',old,slip,'reach',margin)
        print('floor lower cm',floor-deviation-.01,'radius',radius,'chord bound',deviation,'prism cm',side,behind,vertical)
        require(floor>deviation+.01 and margin>.2 and slip<.02 and old>2.,'contact')
        require(min(side,behind,vertical)>.05,'turn envelope')
        poses[role] = rows
    require(set(poses)=={'PivotLeft','PivotRight'},'missing turn')
    return poses


def held_out(m):
    # Truncated starts and an independent angular time grid. No short
    # clips are authorized for playback from this source-only control.
    count = 0
    margin = 100.
    for angle in (1.,-26.,58.,-60.1,83.,112.,-119.9,121.,-143.,167.,-179.9):
        for i in range(114):
            _,feet,reach,_ = p['sample'](m,i/113.,angle)
            require(sum(held for _,_,held in feet.values())>=2,'support pair')
            margin = min(margin,reach)
            count += 1
    for t,angle in [(-.1,180.),(1.01,-180.),(.5,0.),(.5,181.),(.6,float('nan'))]:
        try:
            p['sample'](m,t,angle)
        except ValueError:
            continue
        raise AssertionError((t,angle))
    print('short turns',count,'reach cm',margin,'invalid inputs rejected 5')


def test():
    m = p['brush']['build']()
    raw = p['study'](m)
    print(len(raw),hashlib.sha256(raw).hexdigest())
    held_out(m)
    return inspect(m,raw)


if __name__=='__main__':
    test()
