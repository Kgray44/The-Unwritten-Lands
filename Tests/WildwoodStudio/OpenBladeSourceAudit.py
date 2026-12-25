"""Exact raw local Poly Haven medium_01 tiny A/B/C source audit; no import/copy."""
import hashlib,json,math,pathlib,collections,argparse
import numpy as np
G='aed63929a83fb694e6884e3a5c0fdb962ab8cf9153830247c8201a482ff02664'
B='f4587cabdb96a2e96d8be644923dc954a248edfaaa717a0ff224cacb898bee1f'
NAMES=['grass_medium_01_tiny_'+k+'_LOD0' for k in 'abc']
TRIS=[79,28,40];ROOTS=[4,1,2]
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def audit(gltf,include_corners=False):
    assert sha(gltf)==G
    j=json.loads(gltf.read_bytes());bin=gltf.parent/j['buffers'][0]['uri'];assert sha(bin)==B
    data=bin.read_bytes()
    def values(i):
        a=j['accessors'][i];v=j['bufferViews'][a['bufferView']];dt=np.dtype({5126:'<f4',5125:'<u4',5123:'<u2'}[a['componentType']]);n={'SCALAR':1,'VEC2':2,'VEC3':3}[a['type']]
        return np.ndarray((a['count'],n),dtype=dt,buffer=data,offset=v.get('byteOffset',0)+a.get('byteOffset',0),strides=(v.get('byteStride',n*dt.itemsize),dt.itemsize))
    rows=[]
    for k,name in enumerate(NAMES):
        nd=next(n for n in j['nodes'] if n.get('name')==name);pr=j['meshes'][nd['mesh']]['primitives'];assert len(pr)==1;pr=pr[0]
        pos=values(pr['attributes']['POSITION']);nor=values(pr['attributes']['NORMAL']);uv=values(pr['attributes']['TEXCOORD_0']);ix=values(pr['indices']).reshape(-1,3)
        assert len(ix)==TRIS[k] and len(pos)==len(nor)==len(uv) and np.max(ix)<len(pos) and np.isfinite(pos).all() and np.isfinite(nor).all() and np.isfinite(uv).all()
        parent=list(range(len(pos)))
        def root(i):
            while parent[i]!=i:parent[i]=parent[parent[i]];i=parent[i]
            return i
        def join(a,b):parent[root(a)]=root(b)
        seen={}
        for i,x in enumerate(pos):join(i,seen.setdefault(tuple(np.round(x,6)),i))
        for a,b,c in ix:join(a,b);join(b,c)
        groups=collections.defaultdict(list)
        for i in range(len(pos)):groups[root(i)].append(i)
        groups=sorted(groups.values(),key=min);assert len(groups)==ROOTS[k]
        verts={};roots=[]
        for i,group in enumerate(groups):
            for v in group:verts[v]=i
            g=pos[group];base=g[np.argmin(g[:,1])];foot=g[g[:,1]<=base[1]+.001];center=foot.mean(axis=0);center[1]=base[1]
            assert -.004<base[1]<.001 and np.linalg.norm(np.ptp(foot[:,[0,2]],axis=0))<=.002 and np.linalg.norm(center-base)<=.002
            roots.append(dict(ordinal=i,source_nominal_xyz_m=center.tolist(),source_bottom_xyz_m=base.tolist(),source_component_max_y_m=float(g[:,1].max()),source_root_foot_vertices=len(foot)))
        assert all(len({verts[i] for i in tri})==1 for tri in ix)
        radius=float(np.max(np.linalg.norm(pos[:,[0,2]],axis=1)))
        assert radius<.1
        # Upper bound on the existing native CPD heel-anchored WPO at the
        # highest true root: h^2*gain*height, with conservative 1.10 vector
        # factor. Native graph/CPD actual readback remains independently required.
        low,high=float(pos[:,1].min()),float(pos[:,1].max());height=high-low
        bound=1.10*.33*height*((max(r['source_bottom_xyz_m'][1] for r in roots)-low)/height)**2
        assert bound<.00002
        rows.append(dict(name=name,native_grass_variant=11+k,triangles=len(ix),vertices=len(pos),root_count=len(roots),source_bounds_min_m=pos.min(axis=0).tolist(),source_bounds_max_m=pos.max(axis=0).tolist(),source_radius_m=radius,root_components=roots,root_wpo_formula_upper_bound_m=bound,source_corner_sha256=hashlib.sha256(pos.tobytes()+nor.tobytes()+uv.tobytes()+ix.tobytes()).hexdigest(),native_transform_verified=False))
        if include_corners:rows[-1]['source_corners']=[[dict(p=pos[v].tolist(),n=nor[v].tolist(),uv=uv[v].tolist(),root=verts[v]) for v in tri] for tri in ix]
    return dict(status='EXACT_RAW_OPEN_BLADE_GEOMETRY_SOURCE_ONLY',gltf_sha256=G,bin_sha256=B,source='Poly Haven Grass Medium 01 (CC0), owned local original; not a distinct taxonomic species',coordinate='raw glTF Y up; actual native mesh basis readback required',texture_alpha='existing raw source JPG UV0 no alpha; native original is opaque physical blade geometry, no alpha invention',rows=rows,native_authority=False,native_motion_qualified=False,release_eligible=False)
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('gltf',type=pathlib.Path);p.add_argument('--output',type=pathlib.Path);p.add_argument('--corners',action='store_true');a=p.parse_args();r=audit(a.gltf,a.corners)
    if a.output:
        assert not a.output.exists() and a.output.drive.upper()=='D:';a.output.write_text(json.dumps(r,indent=2)+'\n')
    print(json.dumps(r,indent=2))
