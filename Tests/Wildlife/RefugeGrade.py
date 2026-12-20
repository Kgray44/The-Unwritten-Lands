"""Fit the original 14-clip rabbit to Wildwood 2712963596's recorded triangle.
Offline only. No terrain changes, import, new residents or retreat authority.
"""
from pathlib import Path
import csv
import hashlib
import math
import os
import struct
import sys
for k in ('OMP_NUM_THREADS','OPENBLAS_NUM_THREADS','MKL_NUM_THREADS'):
    os.environ[k] = '1'
import numpy as np
import BrushRefugeImport as trial

study,review,require = trial.study,trial.review,trial.require
SIZE = study['prior']['scale'](study['KEY'])
RATE = study['RATE']
UP = np.array([0.,0.,1.])
ROLES = ('Duck','LowIn','LowHold','PivotLeft','PivotRight','LowOut','Brake','Retreat')


def support(offers,terrain):
    require(hashlib.sha256(offers.read_bytes()).hexdigest() ==
            'be47279eaff90581028002be5a52d58322f170452edd70ee91a85554f9ef9bc0','unknown mouths')
    data = terrain.read_bytes()
    require(hashlib.sha256(data).hexdigest() ==
            'eaaeac7e0dd18def7606ebf02050ec684e6252afc6e0719abda51415b02af752','unknown valley')
    with offers.open(encoding='utf-8-sig') as f:
        row, = [r for r in csv.DictReader(f) if int(r['Key'])==study['KEY']]
    require(row['Name']=='Wildwood' and int(row['Id'])==10167019767438754,'wrong home')
    x,y,z,u,v = [float(row[k]) for k in ('X','Y','Z','OutX','OutY')]
    u,v = u/math.hypot(u,v),v/math.hypot(u,v)
    h = struct.unpack('<66049i',data)
    i,j = math.floor((x+512)/4),math.floor((y+512)/4)
    a = j*257+i
    dx,dy = (x+512)%4,(y+512)%4
    east,north = (h[a+1]-h[a])/400.,(h[a+257]-h[a])/400.
    require(dx+dy<4. and abs(h[a]*.01+dx*east+dy*north-z)<1.e-9,'different floor')
    n = np.array([-east,-north,1.])
    n /= np.linalg.norm(n)
    length = math.hypot(1.,u*east+v*north)
    f = np.array([-u,-v,-(u*east+v*north)])/length
    fixed = np.array([f,np.cross(n,f),n])
    level = np.array([[-u,-v,0.],[v,-u,0.],UP])
    # Exact three half-spaces of this single accepted terrain facet,
    # relative to the lip in cm. The lowest is the limiting edge.
    edges = np.array([[1.,0.,0.],[0.,1.,0.],[-1.,-1.,0.]])
    limits = np.array([dx,dy,4.-dx-dy])*100.
    return fixed,level,length,edges,limits


class Body:
    def __init__(self,src):
        _,doc,data,_,_,bind,self.reach = src
        obj, = doc['meshes'][0]['primitives']
        def channel(i,dtype,size):
            acc = doc['accessors'][i]
            v = doc['bufferViews'][acc['bufferView']]
            return np.frombuffer(data,dtype=dtype,count=size*acc['count'],
                                 offset=v['byteOffset']).reshape(-1,size)
        ids = doc['skins'][0]['joints']
        self.names = [doc['nodes'][j]['name'] for j in ids]
        attr = obj['attributes']
        p = channel(attr['POSITION'],'<f4',3).astype(float)[:,(0,2,1)]*100.
        self.i = channel(attr['JOINTS_0'],'u1',4)
        w = channel(attr['WEIGHTS_0'],'<f4',4)
        offset = p[:,None,:]-np.array([bind[k] for k in self.names])[self.i]
        self.local = np.concatenate((offset*w[:,:,None],w[:,:,None]),axis=2)
        require(len(self.names)==27 and len(p)==1660 and obj.get('mode',4)==4,'wrong body')

    def vertices(self,m):
        matrix = np.array([(*m[k][1],m[k][0]) for k in self.names])
        return np.einsum('ijk,ijkl->il',self.local,matrix[self.i])*SIZE


def curve(role,t):
    a = study['smooth'](t)
    lift = trial.height(role,t)
    here = 52.-study['SHORT']
    if role=='Duck':
        return -55.,0.,lift
    if role=='LowIn':
        return -55.+107.*a,0.,lift
    if role=='LowHold':
        return 52.,0.,lift
    if role=='PivotLeft':
        return 52.,-math.pi*a,lift
    if role=='PivotRight':
        return here,math.pi+math.pi*a,lift
    if role=='LowOut':
        return 52.-107.*a,math.pi,lift
    if role=='Brake':
        return here,math.pi,lift
    require(role=='Retreat','unknown phase')
    return here+study['SHORT']*a,0.,lift


def compare(src,frame):
    fixed,level,length,edges,limits = frame
    skin = Body(src)
    result = {}
    for role,t,actual in review['frames'](trial.LABEL,src):
        if role not in ROLES:
            continue
        x,yaw,lift = curve(role,t)
        c,s = math.cos(yaw),math.sin(yaw)
        local = skin.vertices(actual) @ np.array([[c,s,0.],[-s,c,0.],[0.,0.,1.]])
        origin = fixed[0]*(x*length)+UP*(.12+lift)
        points = local @ fixed+origin
        lip = points @ fixed.T
        flat = (local @ level+origin) @ fixed[2]
        # Entire tilted body against the terrain and the V6 open lane.
        # Compare the previous level assumption at the identical root.
        lim = np.array([np.min(flat),lip[:,2].min(),50.-lip[:,2].max(),
                        24.-np.abs(lip[:,1]).max(),87.-lip[:,0].max(),
                        (points @ edges.T+limits).min(),lip[:,0].min()+70.])
        result[role] = np.minimum(result.get(role,lim),lim)
    return result


def bounds(src,role,tracks,reach,length):
    # Each orientation link is a product of unit quaternion rotations.
    # Over one key interval the operator norm of its second derivative
    # is bounded by (sum angular travels)^2 plus external yaw acceleration.
    # Use the maximum link error under each terminal weighted joint.
    _,_,_,_,parents,bind,_ = src
    pivot = role.startswith('Pivot')
    root = (6.*107.*length+8.*1.56) if role in ('LowIn','LowOut','Retreat') else (6.*1.56 if role=='Brake' else 0.)
    accel = 6.*math.pi/RATE**2 if pivot else 0.
    yaw = 1.5*math.pi/RATE if pivot else 0.
    speed,dev = {},{}
    maximum = np.zeros(RATE)
    for k,p in bind.items():
        parent = parents.get(k)
        speed[k] = speed.get(parent,yaw)
        dev[k] = dev.get(parent,0.)
        if parent:
            dev[k] = dev[k]+math.dist(p,bind[parent])*(speed[k]**2+accel)/8.
        if k in tracks:
            q = np.array(tracks[k])
            norm = np.linalg.norm(q,axis=1)
            require(np.all(np.abs(norm-1.)<1.e-6),'non-unit key')
            q /= norm[:,None]
            dots = (q[1:]*q[:-1]).sum(axis=1)
            require(np.min(dots)>0.,'bad sign')
            speed[k] = speed[k]+2.*np.arccos(np.minimum(1.,dots))
        maximum = np.maximum(maximum,dev[k]+reach[k]*(speed[k]**2+accel)/8.)
    return SIZE*maximum+root/(8.*RATE**2)+.001


def continuous(raw,src,frame):
    import TestBrushTurn as angles
    skin = Body(src)
    fixed,level,length,edges,limits = frame
    normals = np.vstack((fixed[2],-fixed[2],fixed[1],-fixed[1],-fixed[0],fixed[0],edges))
    offsets = np.array([0.,50.,24.,24.,87.,75.,*limits])
    # InstalledWalk probes this support rectangle at its four corners,
    # four edge samples and the origin. A high vertex lies above the
    # normal projection and may fall outside it when projected vertically.
    # Check both in the same test.
    vertical=fixed[:2] - (fixed[:2]@UP)[:,None]*fixed[2]/fixed[2,2]
    normals=np.vstack((normals,vertical[0],-vertical[0],vertical[1],-vertical[1]))
    offsets=np.r_[offsets,75.,87.,24.,24.]
    scale=np.linalg.norm(normals,axis=1)
    results = {}
    for role,tracks,matrices in angles.decode(raw):
        if role not in ROLES:
            continue
        err = bounds(src,role,tracks,skin.reach,length)
        # The same time law and signed anchor as the fourteen-clip export.
        # Both signs of a half turn are certified at both anchors.
        best = np.full(len(scale),1.e6)
        spans = [role] if not role.startswith('Pivot') else ['PivotLeft','PivotRight']
        # A rapid hock movement makes a whole-key chord inconclusive.
        # Subdivide only these intervals and use true spherical interpolation.
        extra = 0
        peak = 0.
        for i in range(RATE):
            n = max(1,math.ceil(math.sqrt(err[i]/.035)))
            require(n<=16,'excessive angular speed')
            extra += n-1
            peak = max(peak,err[i])
            def interp(values,f):
                p,q = values[i],values[i+1]
                if f==0.: return p
                if f==1.: return q
                theta = math.acos(min(1.,angles.rig['dot'](p,q)))
                if theta<1.e-8: return p
                a,b = math.sin((1.-f)*theta)/math.sin(theta),math.sin(f*theta)/math.sin(theta)
                return tuple(a*x+b*y for x,y in zip(p,q))
            for part in range(n+1):
                # Handle shared endpoints once, with the more conservative bound.
                if part==n and i<RATE-1: continue
                guard = .001+(err[i]-.001)/(n*n)
                if part==0 and i:
                    prev = max(1,math.ceil(math.sqrt(err[i-1]/.035)))
                    guard = max(guard,.001+(err[i-1]-.001)/(prev*prev))
                f = part/n
                m = matrices({k:interp(values,f) for k,values in tracks.items()})
                indices = (0,2,1)
                actual = {k:(angles.rig['cm'](angles.rig['apply'](m[k],(0.,0.,0.))),
                             tuple(tuple(m[k][r][c] for r in indices) for c in indices)) for k in skin.names}
                source = skin.vertices(actual)
                for anchor in spans:
                    t = (i+f)/RATE
                    x,yaw,lift = curve(anchor,t)
                    if role!=anchor:
                        yaw = (0. if anchor=='PivotLeft' else math.pi) + (1. if role=='PivotRight' else -1.)*math.pi*study['smooth'](t)
                    c,s = math.cos(yaw),math.sin(yaw)
                    local = source @ np.array([[c,s,0.],[-s,c,0.],[0.,0.,1.]])
                    points = local @ fixed+fixed[0]*(x*length)+UP*(.12+lift)
                    best = np.minimum(best,((points@normals.T).min(axis=0)+offsets)/scale-guard)
        results[role] = best
        print(role,'extra',extra,'initial_error_cm',round(peak,6))
    return results


def check(offers,terrain):
    import TestBrushRefuge as prior
    frame = support(offers,terrain)
    fixed,_,_,edges,limits = frame
    cover = np.array([(x,y,0.) for x in (-75.,0.,87.) for y in (-24.,0.,24.)]) @ fixed
    dist = np.min((cover@edges.T+limits)/np.linalg.norm(edges,axis=1))
    require(dist>4.84,'probe leaves signed facet')
    print('installed probes to nearest edge mm',dist*10.)
    raw = study['study']()
    src = review['checked'](trial.LABEL,raw)
    skin = Body(src)
    require(abs(frame[2]-1.00390492363)<1.e-8 and abs(SIZE-.961894565)<1.e-8,'changed grade or resident')
    require(np.allclose(frame[0]@frame[0].T,np.eye(3),rtol=0.,atol=1.e-12)
            and np.linalg.det(frame[0])>.999999,'bad basis')
    measured = compare(src,frame)
    guarantee = continuous(raw,src,frame)
    require(set(measured)==set(guarantee)==set(ROLES),'missing action')
    key = np.min(list(measured.values()),axis=0)
    lower = np.min(list(guarantee.values()),axis=0)
    print('keys mm level fitted roof sides rear raw_edge outer',np.round(key*10.,5))
    print('bounded mm floor roof left right rear outer three terrain edges and vertical rectangle',np.round(lower*10.,5))
    before = skin.vertices(prior.cut(raw))
    after, = [skin.vertices(m) for role,t,m in review['frames'](trial.LABEL,src)
              if role=='Brake' and t==0.]
    jump = np.linalg.norm(before-after,axis=1)
    require(np.allclose(curve('Brake',0.),curve('LowOut',study['STOP']),atol=1.e-10,rtol=0.),
            'late stop moved root')
    print('interrupted join mm worst / rms',jump.max()*10.,np.sqrt(np.mean(jump**2))*10.)
    require(measured['LowOut'][0]<-.8 and key[1]>0. and np.all(lower>0.) and jump.max()<.002,
            'lost level control, grade clearance or interruption')
    print('PASS source geometry only')


if __name__=='__main__':
    require(len(sys.argv)==3,'expected Offers.csv WildwoodMixedCm.bin')
    check(Path(sys.argv[1]),Path(sys.argv[2]))
