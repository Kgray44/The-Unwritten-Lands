"""Section checks against the approved nominal 454 envelope, never admission."""
from pathlib import Path
from math import hypot,dist
import runpy

rabbit=runpy.run_path(str(Path(__file__).with_name('BrushBody.py')))
reader=runpy.run_path(str(Path(__file__).with_name('PineReview.py')))
rig=reader['rig']
stage=reader['stage']
art=reader['art']
require=stage['require']
keys=(2712963596,1941026589,1394687182,2388174875)


def scramble(x):
    x=((x^(x>>16))*0x7feb352d)&0xffffffff
    x=((x^(x>>15))*0x846ca68b)&0xffffffff
    return x^(x>>16)


def scale(key):
    member=scramble(key^scramble(1))
    return .94+.12*((scramble(member)>>8)/16777216.)


def controls(bounds=False,capture=None):
    m=rabbit['build']()
    raw=rabbit['study'](m)
    n=int.from_bytes(raw[12:16],'little')
    doc=stage['json'].loads(raw[20:20+n])
    data=memoryview(raw)[28+n:]
    print('body',len(m.bind),'joints',len(m.points),'vertices',len(m.faces),'triangles',len(raw),'bytes')
    print('scales',[(k,round(scale(k),6)) for k in keys])
    samples={}
    maximum=[0.,0.]
    for clip in doc['animations']:
        name=clip['name']
        rows=list(reader['decode'](doc,data,clip))
        samples[name]=[(t,{j:p[j] for j in m.bind}) for t,p,_ in rows]
        extrema=[]
        for t,p,matrix in rows:
            for foot in ('front_left','front_right','rear_left','rear_right'):
                require(dist(p[foot],m.bind[foot])<.0001,'foot drift')
            # Fit the actual authored vertices. A convex cylinder or box
            # contains the whole triangle if it contains all three vertices.
            frame=[]
            for at,_,weights in m.points:
                pos=(0.,0.,0.)
                for k,w in weights.items():
                    local=stage['gl'](art['sub'](at,m.bind[k]))
                    xyz=rig['cm'](rig['apply'](matrix[k],local))
                    pos=art['add'](pos,art['mul'](xyz,w))
                frame.append(pos)
            if capture:
                capture(name,frame)
            extrema.append((min(z for _,_,z in frame),max(z for _,_,z in frame),
                            max(hypot(x,y) for x,y,_ in frame),max(abs(y) for x,y,_ in frame)))
        low=min(r[0] for r in extrema)
        height,radius,half=[max(r[j] for r in extrema) for j in (1,2,3)]
        print(name,'zmin, zmax, radius, half width',*(round(v,3) for v in (low,height,radius,half)))
        maximum=[max(maximum[0],radius),max(maximum[1],height)]
        require(low>=0.,'below plane')
        for size in [scale(k) for k in keys]+[1.06]:
            require(radius*size<23. and half*size<21. and height*size<44.,'nominal envelope')
            if name=='LowHold':
                require(radius*size<21. and height*size<27.,'inspect existing screen extents')
    for a,b in zip(rabbit['ACTIONS'],('Duck','LowHold','Rise','Listen')):
        reader['compare'](samples[a][-1][1],samples[b][0][1],.0001)
    return (m,samples,maximum) if bounds else (m,samples)


def review(mesh,actions):
    return reader['compare_native'](mesh,actions,*controls())


if __name__=='__main__':
    controls()
