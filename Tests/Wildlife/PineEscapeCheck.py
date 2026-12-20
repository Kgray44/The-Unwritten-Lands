"""Check the skinned PineEscape clip set against straight and curved support."""
import math
from pathlib import Path
import runpy

esc=runpy.run_path(str(Path(__file__).with_name('PineEscape.py')))
rig,stage,art,require=(esc[k] for k in ('rig','stage','art','require'))


def read(m,raw):
    n=int.from_bytes(raw[12:16],'little')
    doc=stage['json'].loads(raw[20:20+n])
    data=memoryview(raw)[28+n:]
    nodes=doc['nodes']
    parent={c:i for i,node in enumerate(nodes) for c in node.get('children',[])}
    index={node['name']:i for i,node in enumerate(nodes)}
    for clip in doc['animations']:
        tracks=esc['transfer']['pose_tracks'](doc,data,clip)
        times=rig['vectors'](doc,data,clip['samplers'][0]['input'])
        require(len(times)==97 and all(len(track)==97 for track in tracks.values()),'key count')
        for k,v in tracks.items():
            require(all(rig['dot'](p,q)>0 for p,q in zip(v,v[1:])),k+' quaternion flip')
        for i,(t,) in enumerate(times):
            values={(index[k],'rotation'):v[i] for k,v in tracks.items()}
            yield clip['name'],t,rig['mats'](nodes,parent,values)


def skin(m):
    result=[]
    for part,(first,last) in m.parts.items():
        for p,_,weights in m.points[first:last]:
            result.append((part,[(joint,w,stage['gl'](art['sub'](p,m.bind[joint])))
                                 for joint,w in weights.items()]))
    return result


def deform(points,matrices):
    for part,weights in points:
        x=y=z=0.
        for joint,w,(a,b,c) in weights:
            u,v,r=matrices[joint]
            x+=w*(u[0]*a+u[1]*b+u[2]*c+u[3])
            y+=w*(v[0]*a+v[1]*b+v[2]*c+v[3])
            z+=w*(r[0]*a+r[1]*b+r[2]*c+r[3])
        yield part,100*x,100*y,100*z


def surfaces(name,t,radius):
    # x travel, height of body centre, pitch, cylinder X position. The
    # local surface is rotated around the actual 6.4 cm body datum.
    if name in ('BarkDown','BarkUp'):
        sign=1. if name=='BarkDown' else -1.
        u=esc['step'](t)
        yield 0.,56.+(16.-u if sign>0 else u),-sign*math.pi/2,-sign*(radius+6.4)
    for index,(phase,span,h,_) in enumerate(esc['LEGS']):
        if phase!=name:
            continue
        u=esc['smooth'](0.,1.,t)
        x=span*u
        height=6.4+h*4*t*(1.-t)
        if name=='Drop':
            yield x,height+53.986*(1.-u),-.5*math.pi*(1.-u),-radius-6.4
        elif name=='Catch':
            yield x,height+45.257*u,.5*math.pi*u,span+radius+6.4
        else:
            yield x,height,0.,None


def measure(m,radius):
    bind=esc['binding'](m)
    require(radius==16.,'only signed common radius in this replay')
    raw=esc['study'](m)
    points=skin(m)
    summary={}
    poses={n:[] for n in esc['CLIPS']}
    error=0.
    fixed_points={}
    drift=0.
    extension=100.
    for name,t,frame in read(m,raw):
        pose={k:rig['cm'](rig['apply'](frame[k],(0.,0.,0.))) for k in m.bind}
        poses[name].append((t,pose))
        _,expected,slack=esc['animal'](bind,name,t,radius)
        extension=min(extension,slack)
        fixed=[]
        for k in esc['PAWS']:
            x,y,z=pose[k]
            error=max(error,math.dist((x,z,y),expected[k]))
            if name in ('BarkDown','BarkUp') and abs(math.hypot(radius+z,y)-radius)<.0001:
                fixed.append(k)
                # Stationary in the shaft frame even when the body travels.
                world=(x+esc['step'](t),y,z)
                if (name,k) in fixed_points:
                    drift=max(drift,math.dist(world,fixed_points[name,k]))
                else:
                    fixed_points[name,k]=world
            else:
                fixed_points.pop((name,k),None)
        if name in ('BarkDown','BarkUp'):
            require(any(a in fixed and b in fixed for a,b in (('front_left','rear_right'),
                                                               ('front_right','rear_left'))),'lost opposing pair')
        row=summary.setdefault(name,dict(floor=(999.,),bark=(999.,),tail=(999.,)))
        if t*96%4>.01 and t*96%4<3.99:
            continue
        geometry=list(deform(points,frame))
        for dx,h,angle,centre in surfaces(name,t,radius):
            c,s=math.cos(angle),math.sin(angle)
            for part,x,z,y in geometry:
                wx=dx+x*c-(z-6.4)*s
                wz=h+x*s+(z-6.4)*c
                row['floor']=min(row['floor'],(wz,part,t))
                if centre is not None:
                    gap=math.hypot(wx-centre,y)-radius
                    row['bark']=min(row['bark'],(gap,part,t))
                    if part=='brush':
                        row['tail']=min(row['tail'],(gap,part,t))
    require(error<.0001 and drift<.001 and extension>0.,'slide or extension')
    print('shaft drift cm',drift,'extension margin cm',extension)
    print('bytes',len(raw),'largest endpoint discrepancy cm',error)
    for k,v in summary.items():
        print(k,{a:(round(q,4),p,round(t,4)) for a,b in v.items() if len(b)==3 for q,p,t in (b,)})
    require(all(min(q[0] for q in values.values())>0. for values in summary.values()),'surface intersection')
    order=('BarkDown','Drop','Bound','Bound','Catch','BarkUp')
    seam=max(esc['reader']['compare'](poses[a][-1][1],poses[b][0][1],.0001) for a,b in zip(order,order[1:]))
    print('maximum landmark seam cm',seam)
    return summary,poses


def replay(path):
    import re
    data=Path(path).read_text(errors='replace')
    trip=data.split('WILDS_CROSS key=3364502891 t=40.542 source=4044 target=4045 ',1)[1]
    trip=trip.split('WILDS_CROSS key=3364502891 t=42.167 landed=4045',1)[0]
    rows=re.findall(r'WILDS_CROSS key=3364502891 t=[\d.]+ phase=(\d) threat=1 back=0 from=(.*?) to=(.*?) seconds=([\d.]+)',trip)
    require(len(rows)==4,'incomplete or unrelated route')
    def xyz(s):
        return tuple(float(v.split('=')[1]) for v in s.split())
    prev=None
    for (phase,a,b,duration),(kind,span,lift,seconds) in zip(rows,esc['LEGS']):
        require(kind=={'1':'Drop','2':'Bound','3':'Catch'}[phase] and float(duration)==seconds,'phase')
        a,b=xyz(a),xyz(b)
        require(prev is None or prev==a,'gap in observed trajectory')
        require(abs(math.dist(a[:2],b[:2])-span)<.002,'horizontal mismatch')
        if kind=='Drop':
            require(abs(a[2]-b[2]-53.986)<.002,'drop height')
        if kind=='Catch':
            require(abs(b[2]-a[2]-45.257)<.002,'grip height')
        prev=b
    print('PASS observed endpoints and durations, inferred local planes')


def review(mesh,actions):
    m=art['build']()
    return esc['reader']['compare_native'](mesh,actions,m,measure(m,16.)[1])


if __name__=='__main__':
    import sys
    if len(sys.argv)>1:
        replay(sys.argv[1])
    measure(art['build'](),16.)
