"""Recover green strips across the three installed SM_Marram reductions."""
from pathlib import Path
from hashlib import sha256
import re
import numpy as np

ROOT=Path(__file__).resolve().parents[2]
ASSET=ROOT/'Content/UnwrittenLands/Environment/SM_Marram.uasset'
TABLE=ROOT/'Source/UnwrittenLands/Wildlife/MarramFaces.inl'
# The cook need not carry CPU-readable grass data. Check the source asset
# even when a reimport preserved the three buffer counts.
PINS=(
    'b1ae9d88a17987c8049ba50dde683f7ac47231655a5c4f530744942a4ef287b2',
    '9f537d82635a288ea54eadfa782b723a192db84d4aeea6256859fc44fa63c1cd',
    'e81864c15c2c4e668c3e98086397e944e43f33f32905b77c806750d1ef8bcde8',
)


def verify(asset,faces,centres):
    for name,data,pin in zip(('SM_Marram','faces','centres'),(asset,faces,centres),PINS):
        if sha256(data).hexdigest()!=pin:
            raise ValueError(f'{name} changed. Verify all three levels against a fresh -RabbitSward capture.')


def files():
    return ASSET.read_bytes(),TABLE.read_bytes(),TABLE.with_name('MarramCentres.inl').read_bytes()


def geometry(text):
    groups=[]
    for level in range(3):
        n,tot=map(int,re.findall(fr'WILDS_SWARD lod={level} vertices=(\d+) indices=(\d+)',text)[0])
        vertices=re.findall(fr'WILDS_BLADE_VERTEX lod={level} i=(\d+) p=(\S+) rgba=(\S+)',text)
        triangles=re.findall(fr'WILDS_BLADE_TRI lod={level} i=(\d+) v=(\S+)',text)
        assert len(vertices)==n and len(triangles)*3==tot
        assert all(int(v[0])==i for seq in (vertices,triangles) for i,v in enumerate(seq))
        p=np.array([v[1].split(',') for v in vertices],float)
        c=np.array([v[2].split(',') for v in vertices],int)
        f=np.array([v[1].split(',') for v in triangles],int)
        assert f.min()>=0 and f.max()<n and np.isfinite(p).all()
        island=[{i} for i in range(n)]
        for face in f:
            combined=set.union(*(island[j] for j in face))
            for i in combined:
                island[i]=combined
        groups.append((p,c,f,[sorted(g) for i,g in enumerate(island) if min(g)==i]))
    return groups


def shared(levels):
    p,c,f,groups=levels[0]
    for h in groups:
        if not (c[h,1]>c[h,0]).all(): continue
        a,b,d,e=sorted(h,key=lambda i:p[i,2])[:4]
        tops=p[[d,e]]
        if abs(tops[0,2]-tops[1,2])>.001:continue
        base=p[[a,b]].mean(0)
        top=tops.mean(0)
        roots=[]
        refs=[]
        shapes=[]
        for q,colors,faces,_ in levels:
            match=[np.flatnonzero((abs(q-pt)<.0001).all(1)) for pt in tops]
            if any(len(x)!=1 for x in match):break
            ia,ib=[x[0] for x in match]
            connected=faces[((faces==ia)|(faces==ib)).any(1)]
            feet=np.unique(connected[q[connected,2]<-5.])
            if len(feet) not in (1,2) or np.linalg.norm(base-q[feet].mean(0))>1:break
            if not (colors[[*feet,ia,ib],1]>colors[[*feet,ia,ib],0]).all():break
            links=connected[np.isin(connected,[*feet,ia,ib]).all(1)]
            if len(links)!=len(feet):break
            # Keep the triangles for checking actual geometry in the jaw frame.
            labs=np.array([*feet,ia,ib])
            mask=np.isin(faces,labs).all(1)
            index=np.flatnonzero(mask)
            if len(index)!=len(feet) or len(np.unique(faces[index]))!=len(labs):break
            refs.extend([int(index[0]),int(index[-1])])
            shapes.append((q[labs],np.array([[list(labs).index(v) for v in face] for face in faces[index]]),len(feet)))
            roots.append(q[feet].mean(0))
        if len(roots)==3:
            yield h[0],np.array(roots),top,refs,shapes


def header(levels):
    return ''.join('    {'+','.join(map(str,[k,*ref]))+'},\n' for k,_,_,ref,_ in shared(levels))


def installed(text):
    assert '-RabbitSward' in text
    levels=geometry(text)
    assert [len(level[2]) for level in levels]==[1140,570,285]
    table=TABLE
    assert table.read_text()==header(levels)
    assert table.with_name("MarramCentres.inl").read_text()==centres(levels)
    result={key:shapes for key,_,_,_,shapes in shared(levels)}
    assert len(result)==113
    verify(*files())
    return result


def centres(levels):
    def vec(p):
        return 'FVector('+','.join(f'{x:.7f}' for x in p)+')'
    return ''.join('    {'+str(k)+',{'+','.join(map(vec,roots))+'},'+vec(top)+'},\n'
                   for k,roots,top,_,_ in shared(levels))


if __name__=='__main__':
    inputs=files()
    verify(*inputs)
    for i,data in enumerate(inputs):
        k=len(data)//2
        bad=list(inputs)
        bad[i]=data[:k]+bytes([data[k]^1])+data[k+1:]
        try:
            verify(*bad)
        except ValueError:
            continue
        raise RuntimeError('Unrecognised source change')
    print('Marram asset and both grazing tables match. Three same-size edits refused.')
