"""Independent cuts through registered Marram poses in a rabbit's local frame."""
from math import atan2,cos,sin,isfinite
from pathlib import Path
import sys
from BrowseGrass import blades

stems=list(blades())


def point(text):
    p=tuple(map(float,text.split(',')))
    assert len(p)==3 and all(map(isfinite,p))
    return p


def options(d):
    o,u,v,w=[point(d[k]) for k in 'ouvw']
    def local(p):
        return tuple(a+p[0]*b+p[1]*c+p[2]*e for a,b,c,e in zip(o,u,v,w))
    for blade,root,end in stems:
        a=local(root)
        hits=[]
        for t in (.46,.53,1.):
            b=[x+t*(y-x) for x,y in zip(root,end)]
            b[2]+=20*t*(1.-t)
            b=local(b)
            if not a[2]<2.746<b[2]:
                break
            s=(2.746-a[2])/(b[2]-a[2])
            hits.append(complex(*(x+(y-x)*s for x,y in zip(a[:2],b[:2]))))
        if len(hits)==3:
            yaw=max(-.34,min(.34,atan2(hits[0].imag,hits[0].real-6.417)))
            jaw=6.417+7.047*complex(cos(yaw),sin(yaw))
            yield max(abs(h-jaw) for h in hits),int(d['item']),blade,yaw


def reduced(d,table):
    import numpy as np
    o,u,v,w=np.array([point(d[k]) for k in 'ouvw'])
    axes=np.array((u,v,w))
    origins,ends,keys=table
    r=origins@axes+o
    t=ends@axes+o
    valid=(r[:,:,2].max(axis=1)<2.746)&(t[:,:,2].min(axis=1)>2.746)
    r,t=r[valid],t[valid]
    cut=r+(t-r)*((2.746-r[:,:,2:])/(t[:,:,2:]-r[:,:,2:]))
    a=np.clip(np.arctan2(cut[:,:,1].mean(axis=1),cut[:,:,0].mean(axis=1)-6.417),-.34,.34)
    gap=np.hypot(cut[:,:,0]-6.417-7.047*np.cos(a[:,None]),
                 cut[:,:,1]-7.047*np.sin(a[:,None])).max(axis=1)
    for miss,key,angle in zip(gap,keys[valid],a):
        yield float(miss),int(d['item']),int(key),float(angle)


def read(text):
    assert 'Engine exit requested' in text and '-RabbitBlade' in text
    assert 'Fatal error' not in text and 'Ensure condition failed' not in text
    visit=text.split('VALLEY_GENESIS recipe=8 digest=845b1ddb')[1]
    table=None
    if '-RabbitSward' in text:
        import numpy as np
        from Sward import installed
        strips=installed(text)
        table=(np.array([[p[:n].mean(0) for p,f,n in layers] for layers in strips.values()]),
               np.array([[p[n:].mean(0) for p,f,n in layers] for layers in strips.values()]),
               np.array(list(strips)))
    limit=.15 if table else 2.
    pending=None
    events=[]
    for line in visit.splitlines():
        if not any('WILDS_'+role+' ' in line for role in ('FORAGE','FORAGE_PATCH','BROWSE')):
            continue
        tag,fields=line.split('WILDS_',1)[1].split(' ',1)
        d=dict(f.split('=') for f in fields.split())
        frame=int(line.split(']LogTemp:')[0].rsplit('[',1)[1])
        if tag=='FORAGE':
            assert pending is None
            pending=frame,d['xy_cm']
            seen=set()
            picks=[]
        else:
            assert pending and frame==pending[0]
            if tag=='FORAGE_PATCH':
                key=d['tile'],int(d['item'])
                assert key not in seen and len(seen)<16
                seen.add(key)
                picks.extend(reduced(d,table) if table else options(d))
            else:
                best=min(picks,default=(float('inf'),-1,-1,0.),key=lambda p:p[0])
                expected=best[1:] if best[0]<limit else (-1,-1,0.)
                assert (int(d['item']),int(d['blade']))==expected[:2]
                assert abs(float(d['yaw'])-expected[2])<.00001
                events.append((best[0],d['id'],pending[1],len(seen),len(picks),expected[1]))
                pending=None
    assert pending is None and events
    return events


if __name__=='__main__':
    rows=read(Path(sys.argv[1]).read_text(errors='replace'))
    print('searches',len(rows),'with patches',sum(bool(r[3]) for r in rows),
          'with cuts',sum(bool(r[4]) for r in rows),'accepted',sum(r[5]>=0 for r in rows))
    print('closest by position, cm in model space')
    shown=set()
    for r in sorted(rows):
        if r[1:3] not in shown:
            print(r)
            shown.add(r[1:3])
            if len(shown)>=6:
                break
