"""In-memory glTF skin trial. No file writes or game registration.

Run directly to test a neutral skeleton and two stationary grip poses.
Local X nose and Z dorsal, remapped to glTF Y-up and metres. The receiver
mounts the whole animal on the approved support. A hold is not a turn.
"""
import json
import math
import struct
from pathlib import Path
import runpy

art=runpy.run_path(str(Path(__file__).with_name('PineBody.py')))
add,sub,cross,unit=(art[k] for k in ('add','sub','cross','unit'))


def require(ok,reason):
    if not ok:
        raise ValueError(reason)


def gl(p):
    return (p[0]*.01,p[2]*.01,p[1]*.01)


def moments(descending,t):
    # Two held poses. Hind pad origins match the same signed Grip.Sole targets.
    # Never interpolate a planted 180 degree turn. Release and retake each
    # contact separately under the existing grip controller in a later trial.
    q={}
    def z(angle): return (0.,0.,math.sin(angle*.5),math.cos(angle*.5))
    wave=t*math.tau
    previous=0.
    for i in range(12):
        u=(i+.5)/12.
        angle=.29+2.50*u+.07*u*math.sin(wave-2.1*u)
        q['tail_base' if not i else f'tail_{i:02d}']=z(previous-angle)
        previous=angle
    for side,sign in (('left',-1.),('right',1.)):
        q['rear_'+side]=(0.,sign,0.,0.) if descending else (0.,0.,0.,1.)
        q['ear_'+side]=z(.115*max(0.,math.cos(wave+.63*sign))**6)
    q['neck']=z(-.036*math.sin(wave))
    return q


def linear(value):
    v=value/255.
    return v/12.92 if v<=.04045 else ((v+.055)/1.055)**2.4


def package(m,transfers=None):
    studies={'BarkWatch':lambda t:moments(False,t),'HeadDownHold':lambda t:moments(True,t)}
    if transfers:
        require(set(transfers)=={'PrepareDescent','RetakeUpright'},'unexpected transfer')
        studies.update(transfers)
    return encode(m,studies,'PineSquirrel','PineCoat','PineBody')


def encode(m,studies,title,material,skin_name,rate=24):
    names=list(m.bind)
    require(len(names)<256 and len(m.points)<65536,'index width')
    groups={k:i for i,k in enumerate(names)}
    binary=bytearray()
    views=[]
    accessors=[]
    def emit(rows,form,fmt='f',bounds=False):
        while len(binary)%4:
            binary.append(0)
        start=len(binary)
        for row in rows:
            binary.extend(struct.pack('<'+fmt*len(row),*row))
        views.append(dict(buffer=0,byteOffset=start,byteLength=len(binary)-start))
        a=dict(bufferView=len(views)-1,componentType={'f':5126,'B':5121,'H':5123}[fmt],
               count=len(rows),type=form)
        if bounds:
            a.update(min=list(map(min,zip(*rows))),max=list(map(max,zip(*rows))))
        accessors.append(a)
        return len(accessors)-1

    nodes=[]
    inverse=[]
    for k in names:
        parent=m.parent[k]
        point=gl(m.bind[k])
        offset=sub(point,gl(m.bind[parent])) if parent else point
        node=dict(name=k,translation=offset)
        children=[groups[j] for j,p in m.parent.items() if p==k]
        if children:
            node['children']=children
        nodes.append(node)
        inverse.append((1.,0.,0.,0.,0.,1.,0.,0.,0.,0.,1.,0.,-point[0],-point[1],-point[2],1.))
    matrix=emit(inverse,'MAT4')
    xyz=[gl(p) for p,_,_ in m.points]
    normals=[(0.,0.,0.)]*len(xyz)
    for a,b,c in m.faces:
        n=cross(sub(xyz[b],xyz[a]),sub(xyz[c],xyz[a]))
        require(math.hypot(*n)>1.e-11,'collapsed triangle')
        for i in (a,b,c):
            normals[i]=add(normals[i],n)
    joints=[]
    weights=[]
    colors=[]
    for _,pigment,skin in m.points:
        require(0<len(skin)<=4 and min(skin.values())>=0 and abs(sum(skin.values())-1.)<1.e-6,'weights')
        joints.append([groups[k] for k in skin]+[0]*(4-len(skin)))
        weights.append(list(skin.values())+[0.]*(4-len(skin)))
        colors.append([linear((pigment>>k)&255) for k in (16,8,0)]+[1.])
    attributes=dict(POSITION=emit(xyz,'VEC3',bounds=True),
                    NORMAL=emit([unit(n) for n in normals],'VEC3'),
                    COLOR_0=emit(colors,'VEC4'),JOINTS_0=emit(joints,'VEC4','B'),
                    WEIGHTS_0=emit(weights,'VEC4'))
    index=emit([(n,) for f in m.faces for n in f],'SCALAR','H')
    mesh=dict(name=title,primitives=[dict(attributes=attributes,indices=index,material=0)])
    mat=dict(name=material,pbrMetallicRoughness=dict(metallicFactor=0.,roughnessFactor=.87))
    skin=dict(name=skin_name,inverseBindMatrices=matrix,skeleton=0,joints=list(range(len(names))))
    nodes.append(dict(name=title,mesh=0,skin=0))
    clips=[]
    clock=[(i/rate,) for i in range(rate+1)]
    times=emit(clock,'SCALAR',bounds=True)
    for name,sample in studies.items():
        values=[sample(t) for t, in clock]
        clip=dict(name=name,channels=[],samplers=[])
        for bone in sorted(values[0]):
            out=emit([row[bone] for row in values],'VEC4')
            clip['channels'].append(dict(sampler=len(clip['samplers']),target=dict(node=groups[bone],path='rotation')))
            clip['samplers'].append(dict(input=times,output=out,interpolation='LINEAR'))
        clips.append(clip)
    doc=dict(asset=dict(version='2.0',generator='Living Wilds original '+('pine' if title=='PineSquirrel' else title)+' study'),
             nodes=nodes,scenes=[dict(nodes=[0,len(names)])],scene=0,
             meshes=[mesh],materials=[mat],skins=[skin],animations=clips,accessors=accessors,
             bufferViews=views,buffers=[dict(byteLength=len(binary))])
    meta=json.dumps(doc,separators=(',',':'),allow_nan=False).encode()
    meta+=b' '*(-len(meta)%4)
    binary.extend(b'\0'*(-len(binary)%4))
    return (struct.pack('<4sIII4s',b'glTF',2,len(meta)+len(binary)+28,len(meta),b'JSON')+
            meta+struct.pack('<I4s',len(binary),b'BIN\0')+binary)


def check_body(m,raw):
    from collections import Counter
    edges=Counter((a,b) for f in m.faces for a,b in zip(f,f[1:]+f[:1]))
    require(all(n==edges[b,a]==1 for (a,b),n in edges.items()),'open or non-manifold section')
    magic,v,size,n,kind=struct.unpack_from('<4sIII4s',raw)
    require((magic,v,size,kind)==(b'glTF',2,len(raw),b'JSON'),'header')
    doc=json.loads(raw[20:20+n])
    data=memoryview(raw)[28+n:]
    require(len(data)==doc['buffers'][0]['byteLength'],'size')
    def read(i):
        a=doc['accessors'][i]
        view=doc['bufferViews'][a['bufferView']]
        start=view['byteOffset']
        pattern={5126:'f',5123:'H',5121:'B'}[a['componentType']]
        width={'VEC3':3,'VEC4':4,'MAT4':16,'SCALAR':1}[a['type']]
        result=list(struct.iter_unpack('<'+width*pattern,data[start:start+view['byteLength']]))
        require(start%4==0 and len(result)==a['count'],'accessor count or alignment')
        return result
    mesh=doc['meshes'][0]['primitives'][0]
    points,normals,weights,joints=[read(mesh['attributes'][k]) for k in ('POSITION','NORMAL','WEIGHTS_0','JOINTS_0')]
    require(all(abs(math.hypot(*x)-1.)<1.e-6 for x in normals),'normal length')
    require(max(i[0] for i in read(mesh['indices']))<len(points),'bad topology')
    names=list(m.bind)
    inverse=read(doc['skins'][0]['inverseBindMatrices'])
    worst=0.
    for p,w,j in zip(points,weights,joints):
        require(abs(sum(w)-1.)<1.e-6 and max(j)<len(names),'influence mismatch')
        for q in j:
            worst=max(worst,math.dist(inverse[q][12:15],[-u for u in gl(m.bind[names[q]])]))
    require(worst<1.e-7,'inverse bind')
    require(min(p[1] for p in points)>=0.,'neutral ground intersection')
    for clip in doc['animations'][:2]:
        records={names[c['target']['node']]:read(clip['samplers'][c['sampler']]['output']) for c in clip['channels']}
        require(len(records)==17 and all(len(q)==25 and math.dist(q[0],q[-1])<1.e-6 for q in records.values()),'seam')
        for values in records.values():
            require(all(abs(math.hypot(*q)-1.)<1.e-6 for q in values),'quaternion')
        down=clip['name']=='HeadDownHold'
        for side in ('left','right'):
            key='rear_'+side
            for x,y,z,w in records[key]:
                require(x==z==0 and abs(1.-2.*y*y-(-1. if down else 1.))<1.e-6,'reversal')
        require(not set(records).intersection({'pelvis','root','front_left','front_right'}),'moving support')
    print('PASS in-memory sections',len(m.parts),'bones',len(names),'points',len(points),
          'triangles',len(m.faces),'bytes',len(raw),'max bind error m',worst)


if __name__=='__main__':
    body=art['build']()
    check_body(body,package(body))
