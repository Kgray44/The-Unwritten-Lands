"""Private red deer rig qualification and animation authoring.

python -B Stag.py <approved-stag.glb> reads only. No Blender or UE dependency.
Optional --stage <new.glb> is for an admitted authoring session only. The result
is still full resolution and requires art review, reduction and native import.
See Stag.md for the CC0 source, measurements, and native inspection route.
"""
import argparse
import hashlib
import json
import math
from pathlib import Path
import struct

parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument('source',type=Path)
parser.add_argument('--stage',type=Path)
args=parser.parse_args()
model=args.source
if __debug__ is False:
    raise RuntimeError('All rig checks must be enabled')
assert model.stat().st_size==16430492
fh=model.open('rb')
assert hashlib.file_digest(fh,'sha256').hexdigest()=='38e6ab533258c65d242ac473cdf35a0f52c3b01a761de4b8ac61cf061c128231'
fh.seek(0)
magic,vers,sz,l,kind=struct.unpack('<4sIII4s',fh.read(20))
assert magic==b'glTF' and sz==model.stat().st_size and kind==b'JSON' and l<1500000
g=json.loads(fh.read(l))
assert fh.read(8)[4:]==b'BIN\0'
body=fh.tell()
nodes=g['nodes']
skin=g['skins'][0]
parentOf={c:i for i,n in enumerate(nodes) for c in n.get('children',())}
def acc(i):
    a=g['accessors'][i]; v=g['bufferViews'][a['bufferView']]
    fmt={5126:'f',5123:'H',5121:'B',5125:'I'}[a['componentType']]
    k={'VEC4':4,'VEC3':3,'VEC2':2,'SCALAR':1,'MAT4':16}[a['type']]
    st=struct.Struct('<'+str(k)+fmt)
    delta=v.get('byteStride',st.size)
    start=body+v.get('byteOffset',0)+a.get('byteOffset',0)
    return a['count'],st,delta,start
def row(i,j):
    count,st,delta,start=acc(i)
    assert 0<=j<count
    fh.seek(start+j*delta)
    return st.unpack(fh.read(st.size))

def add(u,v):
    return tuple(a+b for a,b in zip(u,v))
def rotate(q,v):
    x,y,z,w=q
    a,b,c=v
    i,j,k=2*(y*c-z*b),2*(z*a-x*c),2*(x*b-y*a)
    return (a+w*i+y*k-z*j,b+w*j+z*i-x*k,c+w*k+x*j-y*i)
def mul(q,r):
    x,y,z,w=q
    a,b,c,d=r
    return (x*d+w*a+y*c-z*b,y*d+w*b+z*a-x*c,z*d+w*c+x*b-y*a,w*d-x*a-y*b-z*c)
def pose(frame):
    out={}
    for i in [49]+skin['joints']:
        local=frame[i]
        t=local.get('translation',(0.,0.,0.))
        q=local.get('rotation',(0.,0.,0.,1.))
        assert max(abs(x-1.) for x in local.get('scale',(1,1,1)))<.0001
        assert abs(math.hypot(*q)-1)<1e-5
        if i!=49:
            p,r=out[parentOf[i]]
            t,q=add(p,rotate(r,t)),mul(r,q)
        out[i]=t,q
    return out
def sample(anim):
    channels=[(c['target']['node'],c['target']['path'],anim['samplers'][c['sampler']]) for c in anim['channels']]
    clock=max((s['input'] for _,_,s in channels),key=lambda i: acc(i)[0])
    times=[row(clock,j)[0] for j in range(acc(clock)[0])]
    frames=[list(map(dict,nodes)) for _ in times]
    for bone,path,s in channels:
        n=acc(s['input'])[0]
        assert n==acc(s['output'])[0]
        assert n in (1,2,len(times))
        if n!=len(times):
            assert math.dist(row(s['output'],0),row(s['output'],n-1))<1e-4
        for j,t in enumerate(times):
            if n==len(times):
                assert abs(row(s['input'],j)[0]-t)<1e-6
            if n!=len(times):
                a,b=row(s['output'],0),row(s['output'],1)
                u=t/times[-1] if s['interpolation']=='LINEAR' else float(t==times[-1])
                frames[j][bone][path]=tuple(x+(y-x)*u for x,y in zip(a,b))
            else:
                frames[j][bone][path]=row(s['output'],j)
    return times,frames
feet=[0,6,30,35]

assert nodes[49]['extras']['license']=='CC0-1.0'
assert len(skin['joints'])==48 and len(g['animations'])==5
assert [nodes[j]['name'] for j in feet]==['frontToe.L','frontToe.R','rearToe.L','rearToe.R']
assert acc(5)[0]==900000
scale=1.60/(g['accessors'][0]['max'][2]-g['accessors'][0]['min'][2])
bind=pose(nodes)
for k,j in enumerate(skin['joints']):
    m=row(skin['inverseBindMatrices'],k)
    origin=tuple(-sum(m[12+b]*m[a*4+b] for b in range(3)) for a in range(3))
    assert math.dist(origin,bind[j][0])<1.e-5
    assert abs(bind[j][1][3])>.99999  # authored axes in glTF frame

def minus(a,b):
    return tuple(x-y for x,y in zip(a,b))
def times(a,s):
    return tuple(x*s for x in a)
def dot(a,b):
    return sum(x*y for x,y in zip(a,b))
def unit(v):
    return times(v,1./math.hypot(*v))
def inverse(q):
    return (-q[0],-q[1],-q[2],q[3])
def arc(u,v):
    a,b,c=unit(u)
    x,y,z=unit(v)
    return unit((b*z-c*y,c*x-a*z,a*y-b*x,1.+a*x+b*y+c*z))
def pitch(deg):
    a=math.radians(deg*.5)
    return (math.sin(a),0.,0.,math.cos(a))
def yaw(deg):
    a=math.radians(deg*.5)
    return (0.,math.sin(a),0.,math.cos(a))

# A single joint named "jaw" is 42 cm behind the visible nose. Inspect an
# actual skinned vertex near the muzzle and one upper antler as sentinels.
def landmark(index):
    v=row(0,index)
    influences=[]
    for r,w in zip(row(3,index),row(4,index)):
        if w:
            j=skin['joints'][r]
            local=rotate(inverse(bind[j][1]),minus(v,bind[j][0]))
            influences.append((j,w,local))
    assert abs(sum(w for _,w,_ in influences)-1.)<1.e-4
    def evaluate(p):
        result=(0.,0.,0.)
        for j,w,local in influences:
            result=add(result,times(add(p[j][0],rotate(p[j][1],local)),w))
        return result
    assert math.dist(evaluate(bind),v)<1.e-5
    return evaluate
nose=landmark(1424)
horn=landmark(59363)
print('lead scale %.6f, bind shoulder %.3fm, muzzle %.3fm' % (scale,bind[5][0][1]*scale,nose(bind)[1]*scale))
def gap(poses):
    return max(math.dist(poses[0][j][0],poses[-1][j][0]) for j in skin['joints'])
for clip in g['animations']:
    clock,source=sample(clip)
    seq=list(map(pose,source))
    print('source %s duration %.3f seam %.4fm front toe max %.4fm' %
          (clip['name'],clock[-1],gap(seq),max(p[j][0][1] for p in seq for j in feet[:2])))
    if clip['name']=='run':
        assert gap(seq)>.28

# Three rigid segments to the pastern. Carry the distal link with the
# shoulder-to-foot line, then solve elbow/stifle with the signed bind pole.
# Feet counter-rotate to keep the toe and sole level throughout stance.
def solve(frame,toe,shift,goal):
    base,knee,hock,foot=range(toe+4,toe,-1)
    a,b,c,d=[bind[j][0] for j in (base,knee,hock,foot)]
    axis=minus(goal,add(a,shift))
    swing=arc(minus(d,a),axis)
    outer=minus(axis,rotate(swing,minus(d,c)))
    length=math.hypot(*outer)
    v=unit(outer)
    u=rotate(swing,minus(b,a))
    pole=unit(minus(u,times(v,dot(u,v))))
    l,r=math.dist(a,b),math.dist(b,c)
    assert abs(l-r)<length<l+r,(toe,length,l+r)
    x=(length*length+l*l-r*r)/(2*length)
    mid=add(times(v,x),times(pole,math.sqrt(l*l-x*x)))
    first=arc(minus(b,a),mid)
    second=arc(minus(c,b),minus(outer,mid))
    for j,q in [(base,first),(knee,mul(inverse(first),second)),(hock,mul(inverse(second),swing)),(foot,inverse(swing))]:
        frame[j]['rotation']=mul(q,nodes[j].get('rotation',(0.,0.,0.,1.)))

# Phase is measured in cycles of the existing server stride. Match speed
# at lift-off and landing, including across phase zero. Offsets describe
# the four contacts of a walk or the hind push and fore catch of flight.
def hoof(t,run):
    contact=.22 if run else .60
    stride=(1.76 if run else .72)/scale
    u=max(0.,(t-contact)/(1.-contact))
    lift=(.235 if run else .115)*math.sin(math.pi*u)**2
    along=stride*(.5*contact-t+u*u*(3.-2.*u))
    return (0.,lift,along)

def animate(action,u):
    frame=list(map(dict,nodes))
    q=math.tau*u
    run=action=='Flight'
    moving=run or action=='Walk'
    shift=(0.,0.,0.)
    if moving:
        drop=.091+.033*math.cos(2*q-2.2) if run else .071+.011*math.cos(2*q)
        shift=(.010*math.sin(q),-drop,0.)
        frame[47]['translation']=add(bind[47][0],shift)
        offsets=(.44,.55,.00,.11) if run else (.25,.75,.00,.50)
        for j,start in zip(feet,offsets):
            goal=add(bind[j+1][0],hoof((u-start)%1.,run))
            solve(frame,j,shift,goal)
    # Preserve all skinned skull/ear/jaw influences as a unit. The weight
    # map would shear the muzzle if the labelled ears flicked separately.
    if action=='Browse':
        bend=(72.+2.*math.sin(q),23.,-4.,-11.+1.3*math.cos(3*q))
        sweep=7.*math.sin(q)
    elif action=='Watch':
        bend=(-6.,-4.,3.,3.)
        sweep=19.*math.sin(q)+4.*math.sin(2*q)
    elif moving:
        bend=(12.+3.*math.sin(2*q),6.,-5.,-3.) if run else (3.+1.8*math.sin(2*q),0.,0.,-1.)
        sweep=1.6*math.sin(q)
    else:
        bend=(1.4*math.sin(q),1.,0.,0.)
        sweep=4.*math.sin(q)
    for j,angle in zip((26,25,24,23),bend):
        frame[j]['rotation']=mul(yaw(sweep if j==26 else 0.),pitch(angle))
    frame[43]['rotation']=mul(yaw(6.*math.sin(2*q)),pitch((-24. if run else -4.)+3.*math.sin(q)))
    return frame

sequences={}
for action,duration in [('Rest',4.),('Browse',3.),('Watch',3.5),('Walk',.75),('Flight',.375)]:
    count=72 if action in ('Walk','Flight') else 48
    frames=[animate(action,i/count) for i in range(count+1)]
    seq=list(map(pose,frames))
    heights=[nose(p)[1]*scale for p in seq]
    error=0.
    for i,p in enumerate(seq):
        for j in feet:
            target=bind[j][0]
            if action in ('Walk','Flight'):
                run=action=='Flight'
                start=((.44,.55,.00,.11) if run else (.25,.75,.00,.50))[feet.index(j)]
                target=add(target,hoof((i/count-start)%1.,run))
            error=max(error,math.dist(p[j][0],target))
    print('%s seam %.6f toe error %.6f muzzle %.3f..%.3fm antler min %.3fm' %
          (action,gap(seq),error,min(heights),max(heights),min(horn(p)[1] for p in seq)*scale))
    assert gap(seq)<.00001 and error<.00001
    if action=='Browse':
        assert min(heights)>.08 and max(heights)<.38
        assert min(horn(p)[1] for p in seq)*scale>.28
    sequences[action]=duration,frames

# Encode only additional channels in memory. Keep the input file immutable.
# The derivative references the same bind, weights, textures and original clips.
base=g['buffers'][0]['byteLength']
assert base%4==0
payload=bytearray()
def stream(values,kind):
    start=len(payload)
    pack=struct.Struct('<'+str(len(values[0]))+'f')
    for v in values:
        payload.extend(pack.pack(*v))
    a=dict(type=kind,componentType=5126,count=len(values),bufferView=len(g['bufferViews']))
    if kind=='SCALAR':
        a.update(min=list(values[0]),max=list(values[-1]))
    g['bufferViews'].append(dict(buffer=0,byteOffset=base+start,byteLength=len(payload)-start))
    g['accessors'].append(a)
    return len(g['accessors'])-1

def encode(name,duration,frames):
    samplers,channels=[],[]
    time=stream([(duration*i/(len(frames)-1),) for i in range(len(frames))],'SCALAR')
    for j in skin['joints']:
        for path,kind in [('translation','VEC3'),('rotation','VEC4')]:
            default=nodes[j].get(path,(0.,0.,0.,1.) if kind=='VEC4' else (0.,0.,0.))
            track=[f[j].get(path,default) for f in frames]
            if all(v==default for v in track):
                continue
            if kind=='VEC4':
                assert all(dot(a,b)>.95 for a,b in zip(track,track[1:]))
            channels.append(dict(sampler=len(samplers),target=dict(node=j,path=path)))
            samplers.append(dict(input=time,output=stream(track,kind),interpolation='LINEAR'))
    return dict(name='Coastal_'+name,channels=channels,samplers=samplers)

def midpoint(a,b):
    frame=list(map(dict,nodes))
    for j in skin['joints']:
        for path in ('translation','rotation'):
            if path in a[j]:
                v=times(add(a[j][path],b[j][path]),.5)
                frame[j][path]=unit(v) if path=='rotation' else v
    return frame

soles=list(map(landmark,[115573,141752,189786,201677]))
for action,(duration,frames) in sequences.items():
    encoded=encode(action,duration,frames)
    g['animations'].append(encoded)
    # Decode the packed float tracks and measure actual weighted sole points
    # relative to their rest positions, including contact between keyframes.
    keys=[list(map(dict,nodes)) for _ in frames]
    for ch in encoded['channels']:
        s=encoded['samplers'][ch['sampler']]
        count,st,delta,offset=acc(s['output'])
        assert count==len(keys)
        for index,key in enumerate(keys):
            key[ch['target']['node']][ch['target']['path']]=st.unpack_from(payload,offset-body-base+delta*index)
    assert gap([pose(keys[0]),pose(keys[-1])])<1.e-5
    worst=0.
    for i in range(2*len(keys)-1):
        k=i//2
        p=pose(keys[k] if i%2==0 else midpoint(keys[k],keys[k+1]))
        run=action=='Flight'
        for sole,start in zip(soles,(.44,.55,.00,.11) if run else (.25,.75,.00,.50)):
            target=sole(bind)
            if action in ('Walk','Flight'):
                target=add(target,hoof((.5*i/(len(keys)-1)-start)%1.,run))
            worst=max(worst,scale*math.dist(sole(p),target))
    print('%s weighted sole error max %.3fmm' % (action,worst*1000))
    assert worst<.0025

g['buffers'][0]['byteLength']=base+len(payload)
meta=json.dumps(g,separators=(',',':')).encode('utf8')
meta+=b' '*(-len(meta)%4)
total=28+len(meta)+base+len(payload)
assert total<18*1024**2
print('PASS, animation bytes',len(payload),'new channels SHA256',hashlib.sha256(payload).hexdigest())
if args.stage:
    assert args.stage.suffix.lower()=='.glb'
    fh.seek(body)
    with args.stage.open('xb') as out:
        out.write(struct.pack('<4sIII4s',magic,vers,total,len(meta),kind))
        out.write(meta)
        out.write(struct.pack('<I4s',base+len(payload),b'BIN\0'))
        out.write(fh.read(base))
        out.write(payload)
        assert out.tell()==total
fh.close()
