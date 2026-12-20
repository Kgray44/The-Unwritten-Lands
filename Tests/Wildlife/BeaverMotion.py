"""Read-only measurements for the exact approved beaver GLB, cm in UE axes.

Run in private staging with the project root. No DCC, writes, or imports.
The endpoints are toe joints, so stance drift is a screening measurement.
"""
from pathlib import Path
from math import dist, hypot, isfinite
import hashlib
import json
import runpy
import struct
import sys

original=runpy.run_path(str(Path(__file__).with_name('BeaverImport.py')))
check=original['check']
rotate=original['SHARED']['rotate']
cm=original['SHARED']['cm']
digest=original['APPROVED']
file=original['FILENAME']
binding=dict(front_left='frontToe.L',front_right='frontToe.R',
             rear_left='rearToe.L',rear_right='rearToe.R',pelvis='hips',
             head='head',chest='chest',tail_base='tail_01',tail_tip='tail_06')
paddle=('tail_01','tail1','tail2','tail4','tail_05','tail_06')


def source(path):
    check(path.stat().st_size==17797244,'unexpected file size')
    raw=path.read_bytes()
    check(hashlib.sha256(raw).hexdigest()==digest,'unexpected source file')
    n=struct.unpack_from('<I',raw,12)[0]
    doc=json.loads(raw[20:20+n])
    return doc,memoryview(raw)[28+n:]


def vectors(doc,binary,i):
    a=doc['accessors'][i]
    view=doc['bufferViews'][a['bufferView']]
    width={'SCALAR':1,'VEC3':3,'VEC4':4}[a['type']]
    check(a['componentType']==5126 and a['count']<=128,'unexpected motion data')
    start=view.get('byteOffset',0)+a.get('byteOffset',0)
    return [struct.unpack_from('<%df'%width,binary,start+j*view.get('byteStride',4*width))
            for j in range(a['count'])]


def poses(doc,binary,clip=None):
    nodes=doc['nodes']
    parent={child:i for i,node in enumerate(nodes) for child in node.get('children',[])}
    check(len(parent)==45 and all('matrix' not in n for n in nodes),'inspect hierarchy')
    tracks={}
    times=[0.]
    if clip:
        for channel in clip['channels']:
            target=channel['target']
            sampler=clip['samplers'][channel['sampler']]
            t=[v[0] for v in vectors(doc,binary,sampler['input'])]
            values=vectors(doc,binary,sampler['output'])
            check(len(t)==len(values),'track length mismatch')
            if len(t)==2:
                check(dist(*values)<1.e-6,'nonconstant endpoint track')
            else:
                check(sampler['interpolation']=='LINEAR' and (times==[0.] or times==t),'unmatched key grid')
                times=t
            tracks[target['node'],target['path']]=(values,t,sampler['interpolation'])
    for frame,t in enumerate(times):
        values={}
        for ij,(v,clock,kind) in tracks.items():
            if len(v)>2:
                out=v[frame]
            else:
                check(clock==[0.,times[-1]] and kind in ('LINEAR','STEP'),'bad endpoints')
                f=t/times[-1] if kind=='LINEAR' else float(t==times[-1])
                out=tuple(x+f*(y-x) for x,y in zip(*v))
            if ij[1]=='rotation':
                size=hypot(*out)
                out=tuple(x/size for x in out)
            values[ij]=out
        matrix=mats(nodes,parent,values)
        yield t,{name:cm(apply(mat,(0.,0.,0.))) for name,mat in matrix.items()},matrix


def apply(m,v):
    x,y,z=v
    return tuple(r[0]*x+r[1]*y+r[2]*z+r[3] for r in m)


def skin_samples(doc,binary):
    # Hash-pinned interleaved data in the original glTF Y-up frame.
    skin=doc['skins'][0]
    a=doc['accessors']
    verts=doc['bufferViews'][a[0]['bufferView']]
    check(verts['byteStride']==52 and all(a[k]['bufferView']==3 for k in (0,3,4)) and
          [a[k]['byteOffset'] for k in (0,3,4)]==[0,32,36],'unexpected vertex layout')
    start=doc['bufferViews'][a[skin['inverseBindMatrices']]['bufferView']]['byteOffset']
    inv=[]
    for j in range(44):
        columns=struct.unpack_from('<16f',binary,start+j*64)
        inv.append(tuple(columns[k::4] for k in range(3)))
    marks=[]
    worst=0.
    names=[doc['nodes'][i]['name'] for i in skin['joints']]
    for idx in range(0,a[0]['count'],257):
        data=struct.unpack_from('<3f20x4B4f',binary,verts.get('byteOffset',0)+idx*52)
        xyz=data[:3]
        weights=data[-4:]
        total=sum(weights)
        worst=max(worst,abs(total-1.))
        check(min(weights)>=0 and abs(total-1.)<.001,'skin weights')
        weights=[w/total for w in weights]
        lanes=[(names[j],w,apply(inv[j],xyz)) for j,w in zip(data[3:7],weights) if w>0]
        main=max(lanes,key=lambda v:v[1])[0]
        if main in paddle or main.startswith(('frontFoot.','frontToe.','rearFoot.','rearToe.')):
            group='paddle' if main in paddle else main.replace('Toe','').replace('Foot','')
            marks.append((group,cm(xyz),lanes))
    print("sampled maximum weight sum error before normalization",worst)
    return marks


def deform(marks,matrices):
    for role,bind,lanes in marks:
        x=y=z=0.
        for joint,w,xyz in lanes:
            a,b,c=apply(matrices[joint],xyz)
            x+=a*w
            y+=b*w
            z+=c*w
        yield role,bind,cm((x,y,z))


def mats(nodes,parent,values):
    world={}
    def at(i):
        if i in world:
            return world[i]
        def value(k,default):
            return values.get((i,k),nodes[i].get(k,default))
        scale=value('scale',(1.,1.,1.))
        rot=value('rotation',(0.,0.,0.,1.))
        loc=value('translation',(0.,0.,0.))
        axes=[rotate(rot,tuple(scale[j] if j==k else 0. for k in range(3))) for j in range(3)]
        if i in parent:
            up=at(parent[i])
            axes=[tuple(dot(row[:3],v) for row in up) for v in axes]
            loc=apply(up,loc)
        world[i]=tuple(zip(*axes,loc))
        return world[i]
    return {node['name']:at(i) for i,node in enumerate(nodes)}


def dot(a,b):
    return sum(x*y for x,y in zip(a,b))


def gait(doc,binary,clip,marks):
    frames=list(poses(doc,binary,clip))
    samples=[dict() for _ in frames]
    for row,(_,_,matrix) in zip(samples,frames):
        for group,_,point in deform(marks,matrix):
            row.setdefault(group,[]).append(point[2])
    result={}
    for group in sorted(samples[0]):
        lowest=[min(row[group]) for row in samples]
        result[group]=tuple(round(v,3) for v in (min(lowest),max(lowest)))
    series=[{k:pose[j] for k,j in binding.items()} for _,pose,_ in frames]
    changes=original['inspect_stride'](series)
    loops={k:round(dist(series[0][k],series[-1][k]),3) for k in changes}
    tips=[pose[paddle[-1]][2] for _,pose,_ in frames]
    print('tip height cm',round(min(tips),3),round(max(tips),3))
    print(clip['name'],len(frames),round(frames[-1][0],5),'endpoint errors cm',loops,
          'sampled lowest surface ranges cm',result)
    return changes,loops,result


def evaluate(path):
    doc,binary=source(path)
    nodes=doc['nodes']
    parents={nodes[c]['name']:n['name'] for n in nodes for c in n.get('children',[])}
    _,rest,world=next(poses(doc,binary))
    yaw=original['anatomy'](rest,parents,binding)
    check(len(doc['skins'][0]['joints'])==44 and all(parents[b]==a for a,b in zip(paddle,paddle[1:])),'tail chain')
    print('bind yaw',round(yaw,3),'cm',{k:tuple(round(v,2) for v in rest[b]) for k,b in binding.items()})
    print('paddle segments cm',[round(dist(rest[a],rest[b]),3) for a,b in zip(paddle,paddle[1:])])
    marks=skin_samples(doc,binary)
    error=max(dist(p,q) for _,p,q in deform(marks,world))
    check(error<.001,'inverse bind mismatch')
    print('sampled bind cm error',error,'markers',{k:sum(n==k for n,_,_ in marks) for k in {n for n,_,_ in marks}})
    report={c['name']:gait(doc,binary,c,marks) for c in doc['animations'] if c['name'] in ('walk','run')}
    # These assertions characterize this precise source, including known failures.
    check(max(report['walk'][1].values())<.01 and 7.29<report['run'][1]['rear_left']<7.31,
          'unexpected source loop, investigate before promotion')
    check(report['walk'][2]['rear.R'][0]<-2.,'reinspect ground intersection')
    return rest


if __name__=='__main__':
    evaluate(Path(sys.argv[1])/'Local'/'Fauna'/file)
