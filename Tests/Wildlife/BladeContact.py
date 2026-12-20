"""Compare posed jaw and selected grass on a private Development Editor walk."""
import argparse
import re
from pathlib import Path
import BrowseWalk
import BrowseBed
from BrowseMouth import body,grass,np

FRAME=r'\[\s*(\d+)\]LogTemp: Display: WILDS_(BROWSE|NIBBLE|BED|BLADE|RABBIT) (.*)'
LIP=np.array([16.38,0.,14.03])


def mesh(glb):
    rig=body.Skin(glb)
    assert rig.art.parts['jaw']==(528,564)
    assert all(weights==[('jaw',1.)] for _,weights in body.weights.extract(glb)[528:564])
    jaw=rig.points[[f for f in rig.art.faces if min(f)>=528 and max(f)<564]]
    assert jaw.shape==(68,3,3)
    patches=[grass._patch(i) for i in range(3)]
    table={}
    for i,_,_ in grass.blades():
        levels=[]
        for m,start,n in zip(patches,(7*(12*(i//3)+i%3),5*(6*(i//3)+i%3),3*i),(7,5,3),strict=True):
            f=np.array([f for f in m.faces if min(f)>=start and max(f)<start+n])-start
            assert f.shape==(n-2,3) and len(np.unique(f))==n
            levels.append((np.asarray(m.points[start:start+n]),f))
        table[i]=levels
    return jaw,table


def crosses(a,b):
    # Proper intersections only. A grazing edge or coplanar overlap
    # remains unresolved. Test both directions and finite segments.
    p=a.reshape(-1,1,3)
    d=np.roll(a,1,axis=1).reshape(-1,1,3)-p
    origin,u,v=b.transpose(1,0,2)
    u,v=u-origin,v-origin
    r=p-origin
    h=np.cross(d,v)
    q=np.cross(r,u)
    dot=lambda x,y:(x*y).sum(axis=-1)
    det=dot(u,h)
    w=np.divide(1.,det,out=np.zeros_like(det),where=abs(det)>1.e-9)
    i,j,t=dot(r,h)*w,dot(d,q)*w,dot(v,q)*w
    return np.any((i>1.e-7)&(j>1.e-7)&(i+j<1.-1.e-7)&(t>1.e-7)&(t<1.-1.e-7))


def inspect(jaw,levels,origin,axes):
    assert np.isfinite(origin).all() and np.isfinite(axes).all()
    lengths=np.linalg.norm(axes,axis=1)
    assert lengths.min()>.01 and lengths.max()<10. and np.linalg.det(axes)>0.
    assert abs(axes@axes.T-np.diag(lengths**2)).max()<1.e-5
    worst=0.
    result=[]
    for verts,index,*roots in levels:
        points=verts@axes+origin
        leaf=points[index]
        n=roots[0] if roots else 2
        a=points[:n].mean(axis=0)
        d=points[n:n+2].mean(axis=0)-a
        length=np.clip((LIP-a)@d/(d@d),0.,1.)
        worst=max(worst,np.linalg.norm(LIP-a-length*d))
        # Every vertex on one side of a separating plane proves a miss.
        # Test normals from all blade faces, never infer separation just
        # from a missed edge witness.
        u,v,w=leaf.transpose(1,0,2)
        normal=np.cross(v-u,w-u)
        normal/=np.linalg.norm(normal,axis=1)[:,None]
        x=points@normal.T
        y=jaw.reshape(-1,3)@normal.T
        gap=max((x.min(0)-y.max(0)).max(),(y.min(0)-x.max(0)).max())
        hit=crosses(jaw,leaf) or crosses(leaf,jaw)
        assert not (hit and gap>.001)
        result.append('X' if hit else '-' if gap>.001 else '?')
    return ''.join(result),worst


def read(lines,source):
    jaw,table=source
    seen=set()
    items={}
    pending=None
    events=[]
    for line in lines:
        m=re.search(FRAME,line)
        if not m:
            assert 'WILDS_BLADE ' not in line
            continue
        frame,tag,payload=m.groups()
        data=dict(x.split('=',1) for x in payload.split())
        member=int(data['id'])
        row=member,data['time']
        if tag=='BROWSE':
            items[member]=int(data['item']),int(data['blade'])
        if tag=='NIBBLE':
            assert not pending and row not in seen
            pending=(frame,row,int(data['blade']),float(data['lip_cm']))
        elif tag=='BLADE':
            blade=int(data['blade'])
            assert pending and pending[:3]==(frame,row,blade)
            assert (int(data['item']),blade)==items[member] and blade in table
            transform=np.array([list(map(float,data[key].split(','))) for key in 'ouvw'])
            assert transform.shape==(4,3)
            states,gap=inspect(jaw,table[blade],transform[0],transform[1:])
            size=.94+.12*body.seed(member)
            assert abs(gap*size-pending[-1])<.002
            events.append((row,blade,states))
            seen.add(row)
            pending=None
        else:
            assert pending is None
    assert pending is None and events
    return events

def controls(glb,source):
    import BrowseMouth
    jaw,table=source
    positions,_=BrowseMouth.jaws(glb)
    rig=body.Skin(glb)
    # Recover the inverse rigid transform independently from all 36
    # skinned jaw positions. Do not assume an unrotated jaw bind.
    live=positions[11]
    rest=rig.points[528:564]
    u,_,vh=np.linalg.svd((live-live.mean(0)).T@(rest-rest.mean(0)))
    turn=u@vh
    move=rest.mean(0)-live.mean(0)@turn
    assert np.linalg.det(turn)>0. and abs(live@turn+move-rest).max()<1.e-6
    member=2670579147
    blade=10
    levels=table[blade]
    p=levels[0][0]
    root=p[:2].mean(0)
    h=p[-1]-root
    a=np.arctan2(h[1],h[0])
    c,s=np.cos(a),np.sin(a)
    rot=np.array([[c,-s,0.],[s,c,0.],[0.,0.,1.]])
    rows=[]
    answers=[]
    for k,bias in enumerate((1.95,.05,-.40)):
        x=13.464+bias-(2.746-root[2])*np.linalg.norm(h[:2])/h[2]
        origin=(np.array([x,0.,0.])-np.array([*root[:2],0.])@rot)@turn+move
        axes=rot@turn
        state,gap=inspect(jaw,levels,origin,axes)
        answers.append(state)
        data=' '.join(key+'='+','.join(f'{v:.9f}' for v in vector)
                      for key,vector in zip('ouvw',[origin,*axes],strict=True))
        fields=f'id={member} time={k}.00000'
        header=f'[{k}]LogTemp: Display: WILDS_'
        rows.extend([header+'BROWSE '+fields+' item=23 blade=10',
                     header+'NIBBLE '+fields+f' blade=10 lip_cm={gap*(.94+.12*body.seed(member)):.5f}',
                     header+'BLADE '+fields+' item=23 blade=10 '+data])
    print('triangle controls',answers)
    assert [e[2] for e in read(rows,source)]==answers
    assert answers[0]=='---' and 'XXX' in answers[1:]
    altered=[rows[:-1],rows+[rows[-1]],rows[1:]]
    for old,new in [('item=23','item=24'),('blade=10','blade=1'),('id=2','id=1'),
                    ('time=0','time=9'),('o=','o=nan,'),('[0]','[5]'),('u=','u=1,2,3 replaced=')]:
        altered.append(rows[:2]+[rows[2].replace(old,new)]+rows[3:])
    altered.append([rows[0],rows[1].split('lip_cm=')[0]+'lip_cm=0',*rows[2:]])
    for sample in altered:
        try:
            read(sample,source)
        except (AssertionError,ValueError,KeyError):
            continue
        raise AssertionError('wrong geometry or time accepted')
    print('refused',len(altered),'inconsistent records')


if __name__=='__main__':
    if not __debug__:
        raise SystemExit('Run without Python optimization')
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('glb',type=Path)
    parser.add_argument('--grid',type=Path)
    parser.add_argument('--log',type=Path)
    args=parser.parse_args()
    source=mesh(args.glb)
    if args.log or args.grid:
        from collections import Counter
        assert args.log and args.grid
        summary=BrowseWalk.visit(args.log)
        BrowseBed.compare(args.grid,args.log)
        text=args.log.read_text(errors='replace')
        assert '-RabbitBlade' in text and '-RabbitBed' in text
        first=text.split('VALLEY_GENESIS recipe=8 digest=845b1ddb')[1]
        if '-RabbitSward' in text:
            from Sward import installed
            source=source[0],installed(text)
        values=read(first.splitlines(),source)
        assert len(values)==summary[2]==first.count('WILDS_BLADE ')
        print('near, middle, far (X crossing, - separated, ? unresolved)',Counter(v[2] for v in values))
    else:
        controls(args.glb,source)
