"""Decode the exported squirrel, including skin weights, rather than trusting the rig.
Run beside PineWindfall.py. Inputs are the same pinned historical files.
"""
from pathlib import Path
import hashlib
import os
for name in ('OPENBLAS_NUM_THREADS','MKL_NUM_THREADS','OMP_NUM_THREADS'):
    os.environ[name] = '1'
import numpy as np
import PineLanding as land
import PineWindfall as walk

import PineLandingImport as bridge
import struct
require = land.require


class Skin:
    def __init__(self,raw):
        n = int.from_bytes(raw[12:16],'little')
        doc = land.stage['json'].loads(raw[20:20+n])
        buf = memoryview(raw)[28+n:]

        def channel(i,dtype,size):
            acc = doc['accessors'][i]
            v = doc['bufferViews'][acc['bufferView']]
            a = np.frombuffer(buf,dtype=dtype,count=size*acc['count'],offset=v['byteOffset'])
            return a.reshape((-1,size))

        skin = doc['skins'][0]
        self.names = [doc['nodes'][i]['name'] for i in skin['joints']]
        self.inverse = channel(skin['inverseBindMatrices'],'<f4',16).reshape((-1,4,4)).transpose(0,2,1)
        obj, = doc['meshes'][0]['primitives']
        attr = obj['attributes']
        self.ids = channel(attr['JOINTS_0'],'u1',4)
        self.weights = channel(attr['WEIGHTS_0'],'<f4',4)
        p = channel(attr['POSITION'],'<f4',3)
        self.points = np.column_stack((p,np.ones(len(p))))
        self.faces = channel(obj['indices'],'<u2',1).reshape((-1,3))
        require(len(self.names)==43 and len(p)==2150 and len(self.faces)==4128,'skin identity')
        require(np.allclose(self.weights.sum(axis=1),1.) and np.min(self.weights)>=0.,'bad weights')

    def vertices(self,mats):
        palette = np.array([mats[name] for name in self.names]) @ self.inverse
        linear = np.einsum('ijkl,ij->ikl',palette[self.ids],self.weights)
        return np.einsum('ijk,ik->ij',linear,self.points)*100.


def place(p,frame):
    c,f,s,u = frame
    return (p-(0.,6.4,0.)) @ np.array((f,u,s)) + c


def separation(faces,wood):
    # Separating plane per triangle, normal through its centroid and the
    # closest point on the capsule axis. A positive bound clears the whole
    # triangle, a negative result is inconclusive. Distances in cm.
    centre = faces.mean(axis=1)
    r = np.linalg.norm(faces-centre[:,None,:],axis=2).max(axis=1)
    lo,hi = faces.min(axis=(0,1)),faces.max(axis=(0,1))
    best = 5.
    for row in wood:
        a,b,radius = row[:3],row[3:6],row[6]
        if np.any(np.minimum(a,b)-radius-hi>=best) or np.any(lo-np.maximum(a,b)-radius>=best):
            continue
        delta = b-a
        t = np.clip(((centre-a) @ delta)/(delta @ delta),0.,1.)
        q = centre-a-t[:,None]*delta
        lengths = np.linalg.norm(q,axis=1)
        mask = lengths-r-radius < best
        if not mask.any():
            continue
        require(np.all(lengths[mask]>1.e-9),'centroid on shaft')
        normal = q[mask]/lengths[mask,None]
        plane = np.einsum('ijk,ik->ij',faces[mask],normal).min(axis=1)
        best = min(best,float((plane-np.maximum(normal @ a,normal @ b)-radius).min()))
    return best


def bark(wood,level):
    # Revision 3303 changes the arch rib. 3302 changes plate tips only.
    # Extract the common bole including pegs, forks and shelves in isolation.
    model = wood.Mesh()
    wood.bole(model,level,False)
    require(len(model.faces)==(10780,3907,1200,684)[level],'unexpected bole')
    tri = np.array(model.points,dtype=np.float32).astype(float)[np.array(model.faces)]
    lo, hi = tri.min(axis=1),tri.max(axis=1)
    return tri,lo,hi


def intersections(mesh,branch):
    # Use closed triangles, not vertices alone. Broad phase in local cm,
    # supporting axes of both faces and all nine edge crosses. Coplanar
    # uncertain contacts remain vetoes. No wide all-pairs matrix.
    tree,lo,hi = branch
    a,b = mesh.min(axis=1),mesh.max(axis=1)
    close = np.flatnonzero(((hi>=a.min(axis=0)) & (lo<=b.max(axis=0))).all(axis=1))
    hits = []
    if not len(close):
        return hits
    ids = np.flatnonzero(((b>=lo[close].min(axis=0)) & (a<=hi[close].max(axis=0))).all(axis=1))
    for j in close:
        pair = ids[((b[ids]>=lo[j]) & (a[ids]<=hi[j])).all(axis=1)]
        if not len(pair):
            continue
        s,t = mesh[pair],tree[j]
        d = np.roll(s,-1,axis=1)-s
        e = np.roll(t,-1,axis=0)-t
        normals = np.concatenate((np.cross(d[:,0],d[:,1])[:,None,:],
                                  np.broadcast_to(np.cross(e[0],e[1]),(len(pair),1,3)),
                                  np.cross(d[:,:,None,:],e).reshape((-1,9,3))),axis=1)
        first = np.einsum('ijk,ilk->ijl',normals,s)
        second = normals @ t.T
        eps = np.linalg.norm(normals,axis=2)*1.e-6
        clear = (first.max(axis=2)+eps < second.min(axis=2)) | (second.max(axis=2)+eps < first.min(axis=2))
        hits.extend((i,j) for i in pair[~clear.any(axis=1)])
    return hits


def gaps(pts,branch):
    # Highest visible surface below the paw's XY. Calculate in small batches.
    tree,lo,hi = branch
    near = ((hi[:,:2]>=pts[:,:2].min(axis=0)) & (lo[:,:2]<=pts[:,:2].max(axis=0))).all(axis=1)
    a,b,c = tree[near].transpose(1,0,2)
    u,v = b-a,c-a
    cross = u[:,0]*v[:,1]-u[:,1]*v[:,0]
    valid = np.abs(cross)>1.e-9
    cross = np.where(valid,cross,1.)
    x,y = (pts[:,None,:2]-a[:,:2]).transpose(2,0,1)
    s = (x*v[:,1]-y*v[:,0])/cross
    t = (y*u[:,0]-x*u[:,1])/cross
    supported = valid & (s>=-1.e-8) & (t>=-1.e-8) & (s+t<=1.+1.e-8)
    height = np.where(supported,a[:,2]+u[:,2]*s+v[:,2]*t,-np.inf).max(axis=1)
    require(np.isfinite(height).all(),'missing vertical surface')
    return pts[:,2]-height


def foot_vertices(m,paw):
    return np.concatenate([np.arange(a,b) for name,(a,b) in m.parts.items()
                           if name.startswith(('pad_'+paw,'digit_'+paw))])


def read_track(doc,buf,j,fmt,grid):
    a = doc['accessors'][j]
    v = doc['bufferViews'][a['bufferView']]
    start = v['byteOffset']
    require(a['count']==grid+1 and v['byteLength']==a['count']*struct.calcsize(fmt),'grid')
    return list(struct.iter_unpack(fmt,buf[start:start+v['byteLength']]))


def samples(raw,roles=land.ROLES):
    # Verification interpolates the actual serialized quaternions. At the
    # halfway point normalized q0+q1 is the short-arc spherical midpoint.
    n = int.from_bytes(raw[12:16],'little')
    doc = land.stage['json'].loads(raw[20:20+n])
    buf = memoryview(raw)[28+n:]
    parents = {c:i for i,node in enumerate(doc['nodes']) for c in node.get('children',[])}
    require(tuple(c['name'] for c in doc['animations'])==roles,'clip identity')
    for clip in doc['animations']:
        tracks = {}
        for channel in clip['channels']:
            j = channel['target']['node']
            sampler = clip['samplers'][channel['sampler']]
            require(j not in tracks and channel['target']['path']=='rotation' and
                    sampler['interpolation']=='LINEAR','root motion or wrong track')
            keys = read_track(doc,buf,sampler['output'],'<4f',land.RATE)
            clock = read_track(doc,buf,sampler['input'],'<f',land.RATE)
            require(all(abs(t[0]-i/land.RATE)<1.e-6 for i,t in enumerate(clock)),'phase')
            require(all(land.dot(a,b)>0. for a,b in zip(keys,keys[1:])),'rotation discontinuity')
            tracks[j] = keys
        for i in range(2*land.RATE+1):
            k = i//2
            values = {(j,'rotation'):land.unit(land.add(v[k],v[k+1])) if i%2 else v[k]
                      for j,v in tracks.items()}
            yield clip['name'], i/(2*land.RATE), land.rig['mats'](doc['nodes'],parents,values)


def check(header):
    import Blowdown
    tiers = [bark(Blowdown,k) for k in range(4)]
    hits = [[] for _ in tiers]
    width_x = 99.
    count = 0
    m = land.esc['art']['build']()
    bind = land.esc['binding'](m)
    raw,source = bridge.source()
    skin = Skin(raw)
    wood = 100.*np.array(walk.near_wood(header))
    parts = m.parts['brush']
    tail = np.all((skin.faces>=parts[0]) & (skin.faces<parts[1]),axis=1)
    print('glb bytes',len(raw),'sha256',hashlib.sha256(raw).hexdigest())
    minima = {k:(999.,) for k in ('capsule','brush','width','ceiling','floor','rail')}
    slack, error, drift, held = 100.,0.,0.,0
    anchors, last = {}, None
    audit = bridge.Contacts()
    for role,t,expected in bridge.review['frames'](bridge.LABEL,source):
        audit.frame(role,t,expected)
    cuts = {}
    for role,t,mat in samples(raw):
        count += 1
        if role==land.ROLES[1] and (t*land.RATE)%1:
            cuts[t] = {k:(land.rig['cm'](land.rig['apply'](v,(0.,0.,0.))),None)
                       for k,v in mat.items()}
        frame = land.frame(role,t)
        pts = place(skin.vertices(mat),frame)
        _,pads,margin = land.sample(bind,role,t)
        slack = min(slack,margin)
        if role==land.ROLES[1] and t==0.:
            seam = np.max(np.linalg.norm(last-pts,axis=1))
        last = pts
        for paw,goal in pads.items():
            held += 1
            tip = place(100.*np.array(mat[paw])[:,3],frame)
            error = max(error,np.linalg.norm(goal-tip))
            drift = max(drift,np.linalg.norm(anchors.setdefault(paw,tip)-tip))
        def worst(k,value):
            minima[k] = min(minima[k],(float(value),role,round(t,5)))
        worst('floor',pts[:,2].min())
        tri = pts[skin.faces]
        for j,branch in enumerate(tiers):
            for i,k in intersections(tri,branch):
                v = skin.faces[i,0]
                part = next(n for n,(l,h) in m.parts.items() if l<=v<h)
                hits[j].append((role,t,part,i,k))
        worst('capsule',separation(tri,wood))
        worst('brush',separation(tri[tail],wood))
        if role==land.ROLES[1]:
            width_x = min(width_x,pts[:,0].min()-300.,345.-pts[:,0].max())
            x,y,z = pts.T
            worst('width',12.-np.max(np.abs(y-land.RAIL)))
            height = z - (39.784+land.GRADE*(x-300.)+land.ACROSS*(y-land.RAIL))
            worst('ceiling',35.8-height.max())
            worst('rail',height.min())
    print(audit.complete(lambda _,t:cuts[t],source[-1]))
    print('cm',minima)
    print('contact samples',held,'margin',slack,'cm, error/drift/seam',error,drift,seam)

    require(not any(hits),str([h[:1] for h in hits]))
    print('sampled poses',count,'longitudinal margin cm',width_x)
    # Compare the original single offset with a fixed anatomical set.
    # No per-frame tier switching or camera input.
    flat = land.study(m,(.4,)*4)
    baseline = Skin(flat)
    old = place(baseline.vertices(list(samples(flat))[-1][2]),
                land.frame(land.ROLES[1],1.))
    gap_table = []
    for paw in land.PAWS:
        v = foot_vertices(m,paw)
        row = np.array([(10.*min(gaps(old[v],branch)),10.*min(gaps(last[v],branch)))
                        for branch in tiers])
        print(paw,'before/after mm',row.round(4).tolist())
        gap_table.extend(row)
    before,after = np.array(gap_table).T
    print('max gap mm',before.max(),after.max(),'mean mm',before.mean(),after.mean())
    require(np.all(before>after) and after.min()>.6 and after.max()<4.5,'pad purchase')
    require(count==386 and held>600 and slack>1.7 and error<.01 and drift<.01 and seam<.001,'skin')
    require(minima['capsule'][0]>.5 and minima['brush'][0]>4.99 and
            minima['floor'][0]>.02 and width_x>0. and minima['width'][0]>6. and
            minima['ceiling'][0]>14.,'clearance')
    # A shifted paw actually crosses a triangle at each tier. Prove
    # the separating-axis test cannot report the lowered rig as clear.
    for branch in tiers:
        require(intersections((last-(0.,0.,.75))[skin.faces],branch),'missed low control')
    # The native comparator must also reject an altered planted target.
    bad = bridge.Contacts()
    hit = next(p for role,t,p in bridge.review['frames'](bridge.LABEL,source)
               if role==land.ROLES[1] and not t)
    pos,q = hit['front_left']
    hit['front_left'] = (land.add(pos,(0.,0.,.05)),q)
    try:
        bad.frame(land.ROLES[1],0.,hit)
    except ValueError as e:
        require('anchor' in str(e),'unrelated rejection')
    else:
        raise AssertionError('shifted paw accepted')
    print('PASS sampled windfall landing. Installed bodies and gameplay NOT RUN.')


def run(arbor,bodies,live,log):
    import sys
    for name,expected in (('Blowdown','0dd55982a9c05078d207ed68de6dc9c3e1844eeb'),
                          ('Litter','40655671e9b59f1584a04ed6e57bd26c77c53f66')):
        data = (arbor/(name+'.py')).read_bytes().replace(b'\r\n',b'\n')
        key = hashlib.sha1(b'blob '+str(len(data)).encode()+b'\0'+data).hexdigest()
        require(key==expected and name not in sys.modules,'wrong Arbor revision')
    sys.path.insert(0,str(arbor.resolve()))
    header = bodies.read_text(encoding='utf-8')
    require(hashlib.sha256(header.encode()).hexdigest() ==
            '5f19c5cce3d9dad0a31f20a1e10b530d474c235d7a0afea82129b9d91a676677','wrong Relics body')
    src = walk.read(live,log)
    xy = src[-1]
    require(np.allclose(land.UP,[q[2] for q in xy.axes],rtol=0.,atol=1.e-10),'tilt')
    require(np.allclose(walk.approach(src,3.225)[1],xy(2.485,-.82),rtol=0.,atol=1.e-8),'approach')
    require(abs(walk.at(src[2],xy(2.485,-.82))[0]-xy.z-walk.dot(land.UP,(2.485,-.82)))<1.e-8,'floor')
    check(header)


if __name__=='__main__':
    import sys
    run(*map(Path,sys.argv[1:]))
