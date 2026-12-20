"""Local cm, original 454. With the verified Arbor tools on PYTHONPATH:
python -B Tests/Verdant/Relics/DenViews.py [--skin]
No Unreal, asset load, write, camera or pose overrides.
"""
from itertools import product
import json
from pathlib import Path
import sys
import numpy as np
import ArchFit

# Wilds f1570e78 Den149G first and second visit, Den149H restart.
# Rounded to the printed 0.001 cm. Local feet 52.203, 0, 0 in all nine.
CONTROL = json.loads(Path(__file__).with_name('Den149.json').read_text(encoding='utf-8'))
EYES, FACES, DEPTH = (CONTROL[k] for k in ('eyes','faces','ribCm'))
ENDS = np.array(list(product((31.203,52.203,73.203),(-11.,0.,11.),(11.82,27.))))
PHYSICAL = CONTROL['physical']


def require(ok, reason):
    if not ok:
        raise ValueError(reason)


def identical(reference, proposed):
    # No alteration even to a hidden back face, a shared seam or a foot.
    for name, dtype in (('points','<f4'), ('normals','<f4'), ('faces','<i4')):
        a,b = (np.asarray(getattr(m,name), dtype=dtype) for m in (reference, proposed))
        require(a.shape==b.shape and a.tobytes()==b.tobytes(),name)


def hits(mesh):
    faces = np.asarray(mesh.faces)
    pts = np.asarray(mesh.points,dtype='<f4').astype(float)
    require(np.isfinite(pts).all() and faces.min()>=0 and faces.max()<len(pts),'bad positions')
    a,b,c = pts[faces].transpose(1,0,2)
    u,v = b-a,c-a
    def first(eye, end):
        d = np.subtract(end, eye)
        # Two-sided finite segment. Never count a hit behind the animal.
        p = np.cross(d,v)
        det = np.sum(u*p,axis=1)
        inv = np.divide(1.,det,out=np.zeros_like(det),where=np.abs(det)>1.e-10)
        r = eye-a
        q = np.cross(r,u)
        s = inv*np.sum(r*p,axis=1)
        t = inv*np.sum(q*d,axis=1)
        f = inv*np.sum(v*q,axis=1)
        valid = (inv!=0.) & (s>=0.) & (t>=0.) & (s+t<=1.) & (f>=0.) & (f<=1.)
        if not valid.any():
            return np.inf, None
        face = int(np.argmin(np.where(valid,f,np.inf)))
        return f[face]*np.linalg.norm(d), face
    return first


def check(provider):
    n = changed = touched = 0
    for lod in range(4):
        reference = ArchFit.model('Undercut',lod)
        require(len(reference.faces)==FACES[lod], 'wrong 3303')
        mesh = provider.model('Undercut',lod) if provider else reference
        require(ArchFit.REVISION==3303 and ArchFit.fit.signature(reference)==ArchFit.HOSTS['Undercut'][3][lod],
                'reference changed')
        identical(reference,mesh)
        if provider:
            require(provider.REVISION==7901 and provider.MATERIAL=='MI_RedSpruceC_Break','variant')
            require(ArchFit.fit.signature(mesh)==provider.SIG[lod],'unsigned skin')
            base,skin = np.asarray(reference.colors),np.asarray(mesh.colors)
            require(np.array_equal(base[:,3],skin[:,3]),'rigidity')
            stained = (base!=skin).any(axis=1) | (np.asarray(reference.uv)!=mesh.uv).any(axis=1)
            require(stained.sum()==(306,212,164,140)[lod], 'unexpected stain coverage')
            affected = stained[np.asarray(mesh.faces)].any(axis=1)
        cast = hits(mesh)
        depth, _ = cast((52.,0.,15.),(52.,65.,15.))
        require(abs(depth-DEPTH[lod])<.0001, ('rib',lod,depth))
        for visit,views in enumerate(EYES):
            for view,eye in enumerate(views):
                mask = 0
                for i,end in enumerate(ENDS):
                    _,face = cast(eye,end)
                    if face is not None:
                        mask |= 1<<i
                        if provider and affected[face]:
                            touched += 1
                expected = CONTROL['mesh'][view][lod]
                require(mask==expected, ('difference',visit,view,lod,mask,expected))
                n += 18
                changed += (mask^PHYSICAL[view]).bit_count()
        print('tier',lod,'faces',len(mesh.faces),'rib cm',round(depth,6))
    require((n,changed)==(648,39), (n,changed))
    if provider:
        require(touched==350, ('first hits',touched))
        print('rays first hitting stained faces',touched)
    print('render rays',n,'known physics differences',changed,'variant',provider is not None)


if __name__=='__main__':
    if sys.argv[1:]==['--skin']:
        import RootSkin
        check(RootSkin)
    else:
        require(len(sys.argv)==1,'expected --skin or no arguments')
        check(None)
